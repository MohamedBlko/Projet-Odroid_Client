/// @file main.cpp
/// @brief Programme principal du client TCP pour la communication avec
/// l'Odroid-C2.
/// @author Equipe 4205_27
/// @date 2025-11-04
#include "Client.h"
#include <chrono>
#include <iostream>
#include <opencv2/opencv.hpp>

/// @brief Point d'entrée du programme client TCP.
/// @details
/// - Initialise un client TCP.
/// - Envoie 'c' ou 'k' selon la touche appuyée.
/// - Affiche une image OpenCV.
/// - Quitte proprement lorsque le serveur retourne 'k'.
/// @return 0 si succès, un code d'erreur sinon.
int main() {
  Client client;

  // Connexion au serveur
  if (!client.Connect(SERVER_IP, PORT)) {
    return EXIT_FAILURE;
  }

  std::cout << "Connexion établie avec " << SERVER_IP << ":" << PORT << "\n";

  // Image vide pour OpenCV
  cv::Mat frame{FRAME_HEIGHT, FRAME_WIDTH, CV_8UC3, cv::Scalar(0, 0, 0)};
  cv::namedWindow("Surveillance vidéo", cv::WINDOW_AUTOSIZE);

  bool running = true;

  while (running) {
    auto start = std::chrono::steady_clock::now();

    cv::imshow("Surveillance vidéo", frame);
    int key = cv::waitKey(DELAY_MS);

    // Touche par défaut
    char sendKey = 'c';

    // Si 'q' → arrêt
    if (key == 'q') {
      std::cout << "Arrêt demandé !" << std::endl;
      sendKey = 'k';
      break;
    }

    // Envoi au serveur
    if (!client.SendChar(sendKey)) {
      std::cerr << "Erreur d'envoi\n";
      break;
    }

    // Réception depuis le serveur
    auto received = client.ReceiveChar();
    if (!received) { // Vérifie si une valeur a été reçue
      std::cerr << "Erreur de réception\n";
      break;
    }

    // Si le serveur envoie 'k' → on quitte
    if (*received == 'k') {
      running = false;
    }

    // Durée de la boucle
    auto end = std::chrono::steady_clock::now();
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start)
                  .count();

    std::cout << "Durée de la boucle : " << ms << " ms\n";
  }

  std::cout << "Programme terminé.\n";
  return EXIT_SUCCESS;
}
