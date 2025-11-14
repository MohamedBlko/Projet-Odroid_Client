/// @file main.cpp
<<<<<<< HEAD
/// @brief Programme principal du client TCP pour la communication avec
/// l'Odroid-C2.
/// @author Equipe 4205_27
/// @date 2025-11-04
=======
/// @brief Programme principal du client TCP (Livrable 2).
///        Reçoit des images OpenCV envoyées par le serveur Odroid-C2.
/// @date 2025-11-14
/// @author
/// Équipe 4205_27
>>>>>>> L2/Reception_Img
#include "Client.h"
#include <chrono>
#include <iostream>
#include <opencv2/opencv.hpp>
<<<<<<< HEAD

/// @brief Point d'entrée du programme client TCP.
/// @details
/// - Initialise un client TCP.
/// - Envoie 'c' ou 'k' selon la touche appuyée.
/// - Affiche une image OpenCV.
/// - Quitte proprement lorsque le serveur retourne 'k'.
/// @return 0 si succès, un code d'erreur sinon.
=======
/// @brief Point d'entrée du programme client TCP du Livrable 2.
/// @details
/// Ce programme :
/// - établit une connexion TCP avec le serveur Odroid-C2 ;
/// - envoie les commandes 'c' (continuer) ou 'k' (arrêt) selon la touche
/// appuyée ;
/// - reçoit du serveur un accusé de réception ('o') avant la transmission de
/// l'image ;
/// - reçoit ensuite une image OpenCV complète (dimensions + type + données
/// brutes) ;
/// - affiche l'image dans une fenêtre OpenCV en temps réel ;
/// - termine son exécution proprement lorsque le serveur envoie 'k' en réponse.
/// @return EXIT_SUCCESS en cas de succès, EXIT_FAILURE en cas d'erreur.
>>>>>>> L2/Reception_Img
int main() {
  Client client;

  // Connexion au serveur
  if (!client.Connect(SERVER_IP, PORT)) {
    return EXIT_FAILURE;
  }

  std::cout << "Connexion établie avec " << SERVER_IP << ":" << PORT << "\n";

<<<<<<< HEAD
  // Image vide pour OpenCV
  cv::Mat frame{FRAME_HEIGHT, FRAME_WIDTH, CV_8UC3, cv::Scalar(0, 0, 0)};
=======
>>>>>>> L2/Reception_Img
  cv::namedWindow("Surveillance vidéo", cv::WINDOW_AUTOSIZE);

  bool running = true;

  while (running) {
    auto start = std::chrono::steady_clock::now();

<<<<<<< HEAD
    cv::imshow("Surveillance vidéo", frame);
    int key = cv::waitKey(DELAY_MS);

=======
    // Lecture clavier
    auto key = cv::waitKey(DELAY_MS);
>>>>>>> L2/Reception_Img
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
<<<<<<< HEAD
    }

    // Réception depuis le serveur
    auto received = client.ReceiveChar();
    if (!received) { // Vérifie si une valeur a été reçue
      std::cerr << "Erreur de réception\n";
=======
    }

    // Réception depuis le serveur
    auto received = client.ReceiveChar();
    if (!received) { // Vérifie si une valeur a été reçue
      std::cerr << "Erreur de réception\n";
      break;
    }

    // Si le serveur envoie 'k' → on quitte
    if (*received == 'k') {
>>>>>>> L2/Reception_Img
      break;
    }
    if (*received != 'o')
      continue;

<<<<<<< HEAD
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
=======
    // Réception de l’image
    cv::Mat frame;
    if (!client.ReceiveImage(frame)) {
      std::cerr << "Erreur réception image\n";
      break;
    }

    cv::imshow("Surveillance vidéo", frame);

    // Durée du cycle
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                  std::chrono::steady_clock::now() - start)
                  .count();

    std::cout << "Durée cycle : " << ms << " ms\n";
  }

  std::cout << "Programme client terminé.\n";
>>>>>>> L2/Reception_Img
  return EXIT_SUCCESS;
}
