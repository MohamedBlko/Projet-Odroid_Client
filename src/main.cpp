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
bool darkMode = false; // <--- Nouveau : indique si on est en mode sombre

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
  const char *imgdir{"../images/"};
  std::string filename =
      std::string(imgdir) + "image-" + std::to_string(imgNum) + ".png";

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
  try {
    std::system("rm -rf images");
    mkdir("images", 0755);
    std::cout << "Répertoire images/ vidé et recréé proprement.\n";
  } catch (const std::exception &e) {
    std::cerr << "Erreur gestion dossier images/: " << e.what() << std::endl;
  }

  int clientSocket = ::socket(AF_INET, SOCK_STREAM, 0);
  if (clientSocket < 0) {
    perror("Échec de création du socket");
    return EXIT_FAILURE;
  }

  sockaddr_in serverAddress{};
  serverAddress.sin_family = AF_INET;
  serverAddress.sin_port = htons(PORT);
  if (inet_pton(AF_INET, SERVER_IP, &serverAddress.sin_addr) <= 0) {
    std::cerr << "Adresse IP invalide : " << SERVER_IP << std::endl;
    ::close(clientSocket);
    return EXIT_FAILURE;
  }

  if (::connect(clientSocket, reinterpret_cast<sockaddr *>(&serverAddress),
                sizeof(serverAddress)) < 0) {
    perror("Échec de connexion");
    ::close(clientSocket);
    return EXIT_FAILURE;
  }
  std::cout << "Connexion établie avec le serveur " << SERVER_IP << ":" << PORT
            << std::endl;

  cv::namedWindow("Surveillance vidéo", cv::WINDOW_AUTOSIZE);
  int height = 600, width = 800;
  char sendKey = 'r';
  ::send(clientSocket, &sendKey, 1, 0);
  ::send(clientSocket, &height, sizeof(int), 0);
  ::send(clientSocket, &width, sizeof(int), 0);
  while (true) {
    auto start = std::chrono::steady_clock::now();
    int key = cv::waitKey(FRAME_DELAY_MS);

    sendKey = 'c';
    char keyReceived = '\0';

    // --- Gestion des entrées utilisateur ---
    if (!darkMode) {
      // Touche 'q' = arrêt normal
      if (key == 'q') {
        std::cout << "Arrêt demandé par l’utilisateur." << std::endl;
        sendKey = 'k';
      }

      // Touche 'r' = changement de résolution
      if (key == 'r') {
        std::cout << "\n--- Choix de résolution ---" << std::endl;
        std::cout
            << "0 : 176 x 144\n1 : 432 x 240\n2 : 800 x 600\n3 : 960 x 720\n";
        std::cout << "Faites votre choix : ";
        int choix;
        std::cin >> choix;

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
        default:
          std::cout << "Choix invalide.\n";
          break;
        }

        sendKey = 'r';
        ::send(clientSocket, &sendKey, 1, 0);
        ::send(clientSocket, &height, sizeof(int), 0);
        ::send(clientSocket, &width, sizeof(int), 0);
        continue;
      }
    }

    // --- Envoi du message principal ---
    if (::send(clientSocket, &sendKey, 1, 0) <= 0)
      break;

    // --- Réception du code du serveur ---
    if (::recv(clientSocket, &keyReceived, 1, 0) <= 0)
      break;

    // --- Cas spéciaux Livrable 3 ---
    if (keyReceived == 'd') {
      darkMode = true;
      cv::Mat noir = cv::Mat::zeros(480, 640, CV_8UC3);
      cv::putText(noir, "Lumiere insuffisante", cv::Point(100, 240),
                  cv::FONT_HERSHEY_SIMPLEX, 1.2, cv::Scalar(255, 255, 255), 2);
      cv::imshow("Surveillance vidéo", noir);
      cv::waitKey(FRAME_DELAY_MS);
      continue; // sauter la réception d’image
    }

    if (keyReceived == 'p') {
      std::cout << "Fin urgence : arrêt du programme\n";
      ::close(clientSocket);
      return -1;
    }

    if (keyReceived == 'k')
      break;

    if (keyReceived == 'o') {
      darkMode = false; // la lumière est revenue
    }

    // --- Réception des métadonnées de l’image ---
    int rows = 0, cols = 0, type = 0;
    if (!recvAll(clientSocket, &rows, sizeof(int)))
      break;
    if (!recvAll(clientSocket, &cols, sizeof(int)))
      break;
    if (!recvAll(clientSocket, &type, sizeof(int)))
      break;

    cv::Mat frame(rows, cols, type);
    size_t dataSize = frame.total() * frame.elemSize();
    if (!recvAll(clientSocket, frame.data, dataSize))
      break;

    // --- Affichage de l’image normale ---
    cv::imshow("Surveillance vidéo", frame);

    if (keyReceived == 'b')
      std::thread(saveImageThread, frame.clone(), imageCounter++).detach();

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
