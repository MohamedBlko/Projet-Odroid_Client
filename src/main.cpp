/// @file main.cpp
/// @brief Programme principal du client TCP (Livrable 2).
///        Reçoit des images OpenCV envoyées par le serveur Odroid-C2.
/// @date 2025-11-14
/// @author
/// Équipe 4205_27
#include "Client.h"
#include <chrono>
#include <iostream>
#include <opencv2/opencv.hpp>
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

int main() {
  Client client;

  // Connexion au serveur
  if (!client.Connect(SERVER_IP, PORT)) {
    return EXIT_FAILURE;
  }

  std::cout << "Connexion établie avec " << SERVER_IP << ":" << PORT << "\n";

  cv::namedWindow("Surveillance vidéo", cv::WINDOW_AUTOSIZE);

  bool running = true;

  while (running) {
    auto start = std::chrono::steady_clock::now();

    // Lecture clavier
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
      break;
    }
    if (*received != 'o')
      continue;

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

    if (sendKey == 'k')
      break;
  }

  std::cout << "Programme client terminé.\n";
  return EXIT_SUCCESS;
}
