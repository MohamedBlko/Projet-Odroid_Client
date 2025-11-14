#include <arpa/inet.h>
#include <chrono>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <iostream>
#include <mutex>
#include <opencv2/opencv.hpp>
#include <sys/stat.h>
#include <thread>
#include <unistd.h>

// -----------------------------------------------------------------------------
// Constantes globales
// -----------------------------------------------------------------------------
constexpr int PORT = 4099;
constexpr const char *SERVER_IP = "192.168.7.2";
constexpr int FRAME_DELAY_MS = 30;

// -----------------------------------------------------------------------------
// Variables globales
// -----------------------------------------------------------------------------
int imageCounter = 0;
std::mutex saveMutex;

// -----------------------------------------------------------------------------
// Fonction de réception complète
// -----------------------------------------------------------------------------
bool recvAll(int sock, void *buffer, size_t length) {
  size_t total = 0;
  while (total < length) {
    ssize_t bytes =
        ::recv(sock, static_cast<char *>(buffer) + total, length - total, 0);
    if (bytes <= 0)
      return false;
    total += bytes;
  }
  return true;
}

// -----------------------------------------------------------------------------
// Thread secondaire pour sauvegarder une image
// -----------------------------------------------------------------------------
void saveImageThread(const cv::Mat frameCopy, int imgNum) {
  std::lock_guard<std::mutex> lock(saveMutex);
  const char *imgdir{"images/"};
  // Génération du nom de fichier
  std::string filename =
      std::string(imgdir) + "image-" + std::to_string(imgNum) + ".png";

  // Sauvegarde et vérification
  bool ok = cv::imwrite(filename, frameCopy);
  if (!ok)
    std::cerr << "Erreur : impossible d’écrire " << filename << std::endl;
  else
    std::cout << "Image sauvegardée : " << filename << std::endl;
}

// -----------------------------------------------------------------------------
// Fonction principale
// -----------------------------------------------------------------------------
int main() {
  // -------------------------------------------------------------------------
  // Nettoyage et création du répertoire images/
  // -------------------------------------------------------------------------
  try {
    std::system("rm -rf images");
    mkdir("images", 0755);
    std::cout << "Répertoire images/ vidé et recréé proprement.\n";
  } catch (const std::exception &e) {
    std::cerr << "Erreur gestion dossier images/: " << e.what() << std::endl;
  }

  // -------------------------------------------------------------------------
  // Création du socket TCP
  // -------------------------------------------------------------------------
  int clientSocket = ::socket(AF_INET, SOCK_STREAM, 0);
  if (clientSocket < 0) {
    perror("Échec de création du socket");
    return EXIT_FAILURE;
  }

  // Configuration de l’adresse du serveur
  sockaddr_in serverAddress{};
  serverAddress.sin_family = AF_INET;
  serverAddress.sin_port = htons(PORT);
  if (inet_pton(AF_INET, SERVER_IP, &serverAddress.sin_addr) <= 0) {
    std::cerr << "Adresse IP invalide : " << SERVER_IP << std::endl;
    ::close(clientSocket);
    return EXIT_FAILURE;
  }

  // Connexion au serveur
  if (::connect(clientSocket, reinterpret_cast<sockaddr *>(&serverAddress),
                sizeof(serverAddress)) < 0) {
    perror("Échec de connexion");
    ::close(clientSocket);
    return EXIT_FAILURE;
  }
  std::cout << "Connexion établie avec le serveur " << SERVER_IP << ":" << PORT
            << std::endl;

  // -------------------------------------------------------------------------
  // Envoi automatique de la résolution 800 x 600 au démarrage
  // -------------------------------------------------------------------------
  char initKey = 'r';
  int height = 600;
  int width = 800;

  ::send(clientSocket, &initKey, 1, 0);
  ::send(clientSocket, &height, sizeof(int), 0);
  ::send(clientSocket, &width, sizeof(int), 0);

  std::cout << "Résolution initiale envoyée : 800 x 600\n";
  // -------------------------------------------------------------------------
  // Création de la fenêtre OpenCV
  // -------------------------------------------------------------------------
  cv::namedWindow("Surveillance vidéo", cv::WINDOW_AUTOSIZE);

  // -------------------------------------------------------------------------
  // Boucle principale
  // -------------------------------------------------------------------------
  while (true) {
    auto start = std::chrono::steady_clock::now();
    int key = cv::waitKey(FRAME_DELAY_MS);

    char sendKey = 'c';      // Par défaut : continuer
    char keyReceived = '\0'; // Réponse du serveur

    // Gestion de la touche 'q' : arrêt
    if (key == 'q') {
      std::cout << "Arrêt demandé ." << std::endl;
      sendKey = 'k';
    }

    // Gestion de la touche 'r' : changement de résolution
    if (key == 'r') {
      std::cout << "\n--- Choix de résolution ---" << std::endl;
      std::cout << "0 : 176 x 144" << std::endl;
      std::cout << "1 : 432 x 240" << std::endl;
      std::cout << "2 : 800 x 600" << std::endl;
      std::cout << "3 : 960 x 720" << std::endl;

      int choix;
      // Boucle de lecture robuste : numérique ET entre 0 et 3
      while (true) {
        std::cout << "Faites votre choix (0-3) : " << std::flush;

        if (std::cin >> choix) {
          if (choix >= 0 && choix <= 3) {
            break; // choix valide
          } else {
            std::cout << "Choix invalide, recommencez.\n";
          }
        } else {
          // pas un nombre (ex: abc)
          std::cin.clear();
          std::cin.ignore(1024, '\n');
          std::cout << "Entrée invalide, recommencez.\n";
        }
      }

      int height = 800, width = 600; // Valeurs par défaut (au cas où)

      switch (choix) {
      case 0:
        height = 144;
        width = 176;
        break;
      case 1:
        height = 240;
        width = 432;
        break;
      case 2:
        height = 600;
        width = 800;
        break;
      case 3:
        height = 720;
        width = 960;
        break;
      }

      // Envoi du code 'r' suivi des dimensions
      sendKey = 'r';
      ::send(clientSocket, &sendKey, 1, 0);
      ::send(clientSocket, &height, sizeof(int), 0);
      ::send(clientSocket, &width, sizeof(int), 0);
      continue; // on saute l’affichage de l’image cette itération
    }

    // Envoi du caractère principal
    if (::send(clientSocket, &sendKey, 1, 0) <= 0)
      break;

    // Réception du caractère de réponse
    if (::recv(clientSocket, &keyReceived, 1, 0) <= 0)
      break;
    if (keyReceived == 'k')
      break;

    // Réception des métadonnées (taille + type)
    int rows = 0, cols = 0, type = 0;
    if (!recvAll(clientSocket, &rows, sizeof(int)))
      break;
    if (!recvAll(clientSocket, &cols, sizeof(int)))
      break;
    if (!recvAll(clientSocket, &type, sizeof(int)))
      break;

    // Réception de l'image
    cv::Mat frame(rows, cols, type);
    size_t dataSize = frame.total() * frame.elemSize();
    if (!recvAll(clientSocket, frame.data, dataSize))
      break;

    // Affichage dans la fenêtre
    cv::imshow("Surveillance vidéo", frame);

    // Si le serveur a envoyé 'b', lancer la sauvegarde dans un thread
    if (keyReceived == 'b') {
      std::thread(saveImageThread, frame.clone(), imageCounter++).detach();
    }

    // Calcul du temps de cycle
    auto end = std::chrono::steady_clock::now();
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start)
                  .count();
    std::cout << "Durée du cycle : " << ms << " ms" << std::endl;

    if (sendKey == 'k')
      break;
  }

  std::cout << "Programme client terminé." << std::endl;
  ::close(clientSocket);
  return EXIT_SUCCESS;
}
