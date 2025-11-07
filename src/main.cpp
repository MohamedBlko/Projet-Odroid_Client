#include <arpa/inet.h>
#include <chrono>
#include <cstring>
#include <iostream>
#include <opencv2/opencv.hpp>
#include <unistd.h>

// -----------------------------------------------------------------------------
// Constantes globales
// -----------------------------------------------------------------------------
constexpr int PORT = 4099;
constexpr const char *SERVER_IP = "192.168.7.2";
constexpr int FRAME_DELAY_MS = 30;

// -----------------------------------------------------------------------------
// Fonctions utilitaires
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
// Fonction principale
// -----------------------------------------------------------------------------
int main() {
  // Création du socket TCP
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
    std::cerr << "Adresse IP invalide" << std::endl;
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

  // Fenêtre OpenCV
  cv::namedWindow("Surveillance vidéo", cv::WINDOW_AUTOSIZE);

  // Boucle principale
  while (true) {
    auto start = std::chrono::steady_clock::now();

    int key = cv::waitKey(FRAME_DELAY_MS);
    char sendKey = 'c';      // par défaut : continuer]
    char keyReceived = '\0'; // réponse du serveur

    if (key == 'q') {
      std::cout << "Arrêt demandé !" << std::endl;
      sendKey = 'k';
    }

    // Envoi du caractère au serveur
    if (::send(clientSocket, &sendKey, 1, 0) <= 0)
      break;

    // Réception du caractère de réponse
    if (::recv(clientSocket, &keyReceived, 1, 0) <= 0)
      break;

    if (keyReceived == 'k')
      break;
    if (keyReceived != 'o')
      continue; // on attend seulement 'o' avant image

    // Réception des métadonnées
    int rows = 0, cols = 0, type = 0;
    if (!recvAll(clientSocket, &rows, sizeof(int)))
      break;
    if (!recvAll(clientSocket, &cols, sizeof(int)))
      break;
    if (!recvAll(clientSocket, &type, sizeof(int)))
      break;

    // Allocation de l'image
    cv::Mat frame(rows, cols, type);
    size_t dataSize = frame.total() * frame.elemSize();

    // Réception des pixels
    if (!recvAll(clientSocket, frame.data, dataSize))
      break;

    // Affichage
    cv::imshow("Surveillance vidéo", frame);

    // Chronométrage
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
