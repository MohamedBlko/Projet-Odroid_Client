#include <arpa/inet.h>
#include <chrono>
#include <iostream>
#include <opencv2/opencv.hpp>
#include <unistd.h>

// Constantes globales
constexpr int PORT = 4099;
constexpr const char *SERVER_IP = "192.168.7.2";
constexpr int DELAY_MS = 30;
constexpr int FRAME_WIDTH = 640;  // Largeur de l'image
constexpr int FRAME_HEIGHT = 840; // Hauteur dde l'image

int main() {
  // Création du socket TCP
  int clientSocket = socket(AF_INET, SOCK_STREAM, 0);
  if (clientSocket < 0) {
    perror("Échec de création du socket");
    return EXIT_FAILURE;
  }

  // Configuration de l’adresse du serveur
  sockaddr_in serverAddress{};
  serverAddress.sin_family = AF_INET;
  serverAddress.sin_port = htons(PORT);

  // Conversion de l’adresse IP texte en binaire
  if (inet_pton(AF_INET, SERVER_IP, &serverAddress.sin_addr) <= 0) {
    std::cerr << "Adresse IP invalide : " << SERVER_IP << std::endl;
    close(clientSocket);
    return EXIT_FAILURE;
  }

  // Connexion au serveur
  if (::connect(clientSocket, reinterpret_cast<sockaddr *>(&serverAddress),
                sizeof(serverAddress)) < 0) {
    perror("Échec de connexion au serveur");
    close(clientSocket);
    return EXIT_FAILURE;
  }

  std::cout << "Connexion établie avec le serveur " << SERVER_IP << ":" << PORT
            << std::endl;

  // Création de la fenêtre OpenCV
  cv::namedWindow("Surveillance vidéo", cv::WINDOW_AUTOSIZE);
  cv::Mat frame(FRAME_HEIGHT, FRAME_WIDTH, CV_8UC3, cv::Scalar(0, 0, 0));

  // Boucle principale
  while (true) {
    // Affichage de l’image
    cv::imshow("Surveillance vidéo", frame);

    // Capture de l’instant de départ
    auto start = std::chrono::steady_clock::now();

    // Lecture clavier (attente 30 ms)
    int key = cv::waitKey(DELAY_MS);

    char sendKey = 'c';      // par défaut, continuer
    char keyReceived = '\0'; // réponse serveur

    if (key == 'q') {
      std::cout << "Arrêt demandé !" << std::endl;
      sendKey = 'k';
    }

    // Envoi du caractère au serveur
    if (::send(clientSocket, &sendKey, sizeof(sendKey), 0) < 0) {
      perror("Erreur d’envoi de donnée");
      ;
    }

    // Réception du caractère du serveur
    if (::recv(clientSocket, &keyReceived, sizeof(keyReceived), 0) <= 0) {
      perror("Erreur de réception de donnée");
      break;
    }

    // Gestion de la réponse
    if (keyReceived == 'k') {
      break;
    } else if (keyReceived == 'o') {
      std::cout << "OK." << std::endl; // juste pour test
    }

    // Calcul du temps d’exécution de la boucle
    auto end = std::chrono::steady_clock::now();
    auto durationMs =
        std::chrono::duration_cast<std::chrono::milliseconds>(end - start)
            .count();
    std::cout << "Durée de la boucle: " << durationMs << " ms" << std::endl;
  }
  // Fin du programme
  std::cout << "Programme terminé." << std::endl;
  ::close(clientSocket);
  return 0;
}
