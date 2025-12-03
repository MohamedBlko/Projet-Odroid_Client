
#include <arpa/inet.h>
#include <chrono>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <mutex>
#include <opencv2/opencv.hpp>
#include <sys/stat.h>
#include <sys/wait.h>
#include <thread>
#include <unistd.h>
#include <zbar.h> // <--- Ajout pour la détection de QR

// -----------------------------------------------------------------------------
// Constantes globales
// -----------------------------------------------------------------------------
constexpr int PORT_MAIN = 4099;  // flux vidéo normal
constexpr int PORT_CHILD = 4098; // canal de validation QR
constexpr const char *SERVER_IP = "192.168.7.2";
constexpr int FRAME_DELAY_MS = 30;

// -----------------------------------------------------------------------------
// Variables globales
// -----------------------------------------------------------------------------
int imageCounter = 0;
std::mutex saveMutex;
bool darkMode = false;

// -----------------------------------------------------------------------------
// Fonction utilitaire : réception complète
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
// Nouvelle fonction : analyse QR et envoi sur port 4098
// -----------------------------------------------------------------------------
void analyseQRAndSend(const std::string &imagePath) {
  try {
    // --- Création du socket vers le port 4098 ---
    int sock = ::socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) {
      perror("socket child");
      return;
    }

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(PORT_CHILD);
    inet_pton(AF_INET, SERVER_IP, &addr.sin_addr);

    if (::connect(sock, reinterpret_cast<sockaddr *>(&addr), sizeof(addr)) <
        0) {
      perror("connect child");
      ::close(sock);
      return;
    }

    // --- Lecture de l’image sauvegardée ---
    cv::Mat image = cv::imread(imagePath, cv::IMREAD_COLOR);
    if (image.empty()) {
      std::cerr << "Erreur : image introuvable pour analyse QR.\n";
      char c = 'n';
      ::send(sock, &c, 1, 0);
      ::close(sock);
      return;
    }

    // --- Conversion en niveaux de gris ---
    cv::Mat gray;
    cv::cvtColor(image, gray, cv::COLOR_BGR2GRAY);

    // --- Analyse via ZBar ---
    zbar::ImageScanner scanner;
    scanner.set_config(zbar::ZBAR_NONE, zbar::ZBAR_CFG_ENABLE, 1);
    zbar::Image zimg(gray.cols, gray.rows, "Y800", gray.data,
                     gray.cols * gray.rows);
    scanner.scan(zimg);

    // --- Vérifie s’il y a au moins un QR détecté ---
    char result = 'n'; // 'n' = aucun QR
    for (auto symbol = zimg.symbol_begin(); symbol != zimg.symbol_end();
         ++symbol) {
      std::string data = symbol->get_data(); // format user:password
      std::ifstream auth("auth.txt");
      std::string line;
      bool valid = false;
      while (std::getline(auth, line)) {
        if (line == data) {
          valid = true;
          break;
        }
      }
      result = valid ? 'v' : 'b';
      break; // un seul QR suffit
    }

    // --- Envoi du résultat au serveur enfant ---
    ::send(sock, &result, 1, 0);
    ::close(sock);

    if (result == 'v')
      std::cout << "QR valide trouvé : accès autorisé.\n";
    else if (result == 'b')
      std::cout << "QR invalide : accès refusé.\n";
    else
      std::cout << "Aucun QR détecté.\n";

  } catch (const std::exception &e) {
    std::cerr << "Erreur analyse QR : " << e.what() << std::endl;
  }
}

// -----------------------------------------------------------------------------
// Thread secondaire : sauvegarde et déclenche analyse QR
// -----------------------------------------------------------------------------
void saveImageThread(const cv::Mat frameCopy, int imgNum) {
  std::lock_guard<std::mutex> lock(saveMutex);
  const char *imgdir{"images/"};
  std::string filename =
      std::string(imgdir) + "image-" + std::to_string(imgNum) + ".png";

  bool ok = cv::imwrite(filename, frameCopy);
  if (!ok)
    std::cerr << "Erreur : impossible d’écrire " << filename << std::endl;
  else
    std::cout << "Image sauvegardée : " << filename << std::endl;

  // --- Nouvelle étape L4 : analyse QR dans un thread séparé ---
  if (!ok) {
    std::cerr << "Erreur : impossible d’écrire " << filename << std::endl;
    return;
  }

  std::cout << "Image sauvegardée : " << filename << std::endl;

  // --- Nouveau : démarrer un processus enfant pour l'analyse QR + connexion
  // 4098 ---
  pid_t pid = ::fork();
  if (pid == 0) {
    // Processus enfant : analyse QR et envoie le résultat à l'Odroid sur 4098
    analyseQRAndSend(filename);
    _exit(0);
  } else if (pid < 0) {
    perror("fork analyseQR");
  }
}

// -----------------------------------------------------------------------------
// Fonction principale
// -----------------------------------------------------------------------------
int main() {
  int status;
  while (waitpid(-1, &status, WNOHANG) > 0) {
    // optionnel : log
    std::cout << "[PARENT] Enfant terminé, status=" << status << "\n";
  }
  // Nettoyage du répertoire images
  try {
    std::system("rm -rf images");
    mkdir("images", 0755);
    std::cout << "Répertoire images/ vidé et recréé proprement.\n";
  } catch (const std::exception &e) {
    std::cerr << "Erreur gestion dossier images/: " << e.what() << std::endl;
  }

  // Connexion TCP principale
  int clientSocket = ::socket(AF_INET, SOCK_STREAM, 0);
  if (clientSocket < 0) {
    perror("Échec création socket");
    return EXIT_FAILURE;
  }

  sockaddr_in serverAddress{};
  serverAddress.sin_family = AF_INET;
  serverAddress.sin_port = htons(PORT_MAIN);
  if (inet_pton(AF_INET, SERVER_IP, &serverAddress.sin_addr) <= 0) {
    std::cerr << "Adresse IP invalide.\n";
    return EXIT_FAILURE;
  }

  if (::connect(clientSocket, (sockaddr *)&serverAddress,
                sizeof(serverAddress)) < 0) {
    perror("Connexion échouée");
    return EXIT_FAILURE;
  }

  std::cout << "Connexion établie sur " << SERVER_IP << ":" << PORT_MAIN
            << std::endl;

  cv::namedWindow("Surveillance vidéo", cv::WINDOW_AUTOSIZE);

  int height = 600, width = 800;
  char sendKey = 'r';
  ::send(clientSocket, &sendKey, 1, 0);
  ::send(clientSocket, &height, sizeof(int), 0);
  ::send(clientSocket, &width, sizeof(int), 0);

  // --- Boucle principale ---
  while (true) {
    int status;
    while (waitpid(-1, &status, WNOHANG) > 0) {
      // optionnel : log
      std::cout << "[PARENT] Enfant terminé, status=" << status << "\n";
    }

    auto start = std::chrono::steady_clock::now();
    int key = cv::waitKey(FRAME_DELAY_MS);
    sendKey = 'c';
    char keyReceived = '\0';

    // Entrées clavier
    if (!darkMode) {
      if (key == 'q') {
        std::cout << "Arrêt demandé par l’utilisateur.\n";
        sendKey = 'k';
      }
      if (key == 'r') {
        std::cout
            << "\n--- Choix de résolution ---\n"
            << "0 : 176 x 144\n1 : 432 x 240\n2 : 800 x 600\n3 : 960 x 720\n"
            << "Faites votre choix : ";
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

    // Envoi du message principal
    if (::send(clientSocket, &sendKey, 1, 0) <= 0)
      break;

    // Réception du code serveur
    if (::recv(clientSocket, &keyReceived, 1, 0) <= 0)
      break;

    // --- Gestion spéciale ---
    if (keyReceived == 'd') {
      darkMode = true;

      cv::Mat noir = cv::Mat::zeros(height, width, CV_8UC3);
      std::string txt = "Lumiere insuffisante";

      // 1) Calcul de la taille max du texte (ratio basé sur l'image)
      double maxWidthRatio =
          0.80; // le texte doit rentrer dans 80% de la largeur
      double maxHeightRatio = 0.20; // et 20% de la hauteur

      // 2) Essai de différentes tailles de police (décrément)
      double fontScale = 2.0; // on commence large et on réduit
      int thickness = 2;

      int baseline = 0;
      cv::Size textSize;

      while (fontScale > 0.1) {
        textSize = cv::getTextSize(txt, cv::FONT_HERSHEY_SIMPLEX, fontScale,
                                   thickness, &baseline);

        if (textSize.width <= width * maxWidthRatio &&
            textSize.height <= height * maxHeightRatio) {
          break; // taille correcte
        }
        fontScale *= 0.8; // réduire la taille progressivement
      }

      // 3) Centrer le texte
      cv::Point org((width - textSize.width) / 2,
                    (height + textSize.height) / 2);

      // 4) Dessiner
      cv::putText(noir, txt, org, cv::FONT_HERSHEY_SIMPLEX, fontScale,
                  cv::Scalar(255, 255, 255), thickness);

      cv::imshow("Surveillance vidéo", noir);
      continue;
    }
    if (keyReceived == 'p') {
      std::cout << "Fin urgence : arrêt du programme\n";
      ::close(clientSocket);
      return -1;
    }
    if (keyReceived == 'k')
      break;
    if (keyReceived == 'o')
      darkMode = false;

    // Réception de l’image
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

    // Affichage
    cv::imshow("Surveillance vidéo", frame);

    // --- Si bouton pressé ('b') : sauvegarde + analyse QR ---
    if (keyReceived == 'b')
      std::thread(saveImageThread, frame.clone(), imageCounter++).detach();

    // Chrono
    auto end = std::chrono::steady_clock::now();
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start)
                  .count();
    std::cout << "Durée du cycle : " << ms << " ms\n";

    if (sendKey == 'k')
      break;
  }

  std::cout << "Programme client terminé.\n";
  ::close(clientSocket);
  return EXIT_SUCCESS;
}
