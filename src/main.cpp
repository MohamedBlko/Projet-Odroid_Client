/// @file main.cpp
/// @brief Programme principal du client TCP pour le Livrable 3.
/// @details
/// - établit une connexion TCP avec l’Odroid-C2 ;
/// - envoie les commandes 'c', 'k' ou 'r' selon les touches appuyées ;
/// - reçoit d’abord un accusé ('o', 'k' ou 'b') ;
/// - reçoit ensuite une image complète OpenCV (métadonnées + pixels) ;
/// - si le serveur retourne 'b', l’image est sauvegardée dans un thread ;
/// - permet de changer la résolution de la caméra dynamiquement ;
/// - termine proprement lorsque 'k' est reçu.
///
/// @author Équipe 4205_27
/// @date 2025-11-28
#include "Client.h"
#include <chrono>
#include <filesystem>
#include <iostream>
#include <opencv2/opencv.hpp>
#include <sys/stat.h>
#include <thread>
#include <unistd.h>
/// @brief Point d’entrée du programme client TCP du Livrable 3.
/// @details
/// - établit une connexion TCP avec le serveur Odroid-C2 ;
/// - envoie les commandes 'c' (continuer), 'k' (arrêt) ou 'r' (changer la
///   résolution) selon les touches appuyées ;
/// - reçoit une réponse du serveur :
///      'o' → image normale,
///      'b' → image à sauvegarder (bouton pressé côté Odroid-C2),
///      'k' → arrêt ;
/// - reçoit ensuite une image OpenCV complète (dimensions + type + données) ;
/// - sauvegarde l’image dans un thread lorsque le serveur retourne 'b' ;
/// - affiche l’image en temps réel dans une fenêtre OpenCV ;
/// - termine proprement lorsque le serveur envoie 'k' ou lorsque l’utilisateur
///   appuie sur 'q'.
///
/// @return EXIT_SUCCESS en cas d’exécution normale, EXIT_FAILURE en cas
/// d’erreur.

int main() {
  // ---------------------------------------------------------------------------
  // Nettoyage et préparation du dossier images/
  // ---------------------------------------------------------------------------
  system("rm -rf images");
  mkdir("images", 0755);
  std::cout << "Répertoire images/ recréé.\n";

  // ---------------------------------------------------------------------------
  // Création du client TCP et connexion au serveur
  // ---------------------------------------------------------------------------
  Client client;

  if (!client.Connect(SERVER_IP, PORT)) {
    return EXIT_FAILURE;
  }
  bool startProg{true};
  while (startProg) {
    if (!client.ChangeResolution('r', startProg)) {
      std::cerr << "Erreur lors du changement de résolution.\n";
    } else {
      startProg = false;
    }
  }

  cv::namedWindow("Surveillance vidéo", cv::WINDOW_AUTOSIZE);

  bool running = true;

  // ---------------------------------------------------------------------------
  // Boucle principale
  // ---------------------------------------------------------------------------
  while (running) {
    auto start = std::chrono::steady_clock::now();

    int key = cv::waitKey(DELAY_MS);
    char sendKey = 'c';   // commande par défaut
    char received = '\0'; // réponse du serveur

    // ----------- arrêt (‘q’) -------------------------------------------------
    if (key == 'q') {
      std::cout << "Arrêt demandé.\n";
      sendKey = 'k';
    }

    // ----------- changement de résolution (‘r’) ------------------------------
    if (!client.darkMode && key == 'r') {
      if (!client.ChangeResolution(key, startProg)) {
        std::cerr << "Erreur lors du changement de résolution.\n";
      }
      continue;
    }

    // ----------- envoi de la commande ---------------------------------------
    if (!client.SendChar(sendKey)) {
      std::cerr << "Erreur d’envoi.\n";
      break;
    }

    // ----------- réception du code serveur ----------------------------------
    auto resp = client.ReceiveChar();
    if (!resp) {
      std::cerr << "Erreur réception.\n";
      break;
    }
    received = *resp;

    if (received == 'd') {
      client.darkMode = true;
      cv::Mat noir = cv::Mat::zeros(600, 800, CV_8UC3);
      cv::putText(noir, "Lumiere insuffisante", cv::Point(100, 240),
                  cv::FONT_HERSHEY_SIMPLEX, 1.2, cv::Scalar(255, 255, 255), 2);
      cv::imshow("Surveillance vidéo", noir);
      continue;
    }

    // ‘k’ → arrêt demandé par le serveur
    if (received == 'k') {
      running = false;
      break;
    }

    if (received == 'p') {
      std::cout << "Fin urgence\n";
      return -1;
    }

    if (received == 'o') {
      client.darkMode = false;
    }

    // ----------- réception de l’image ---------------------------------------
    cv::Mat frame;
    if (!client.ReceiveImage(frame)) {
      std::cerr << "Erreur réception image.\n";
      break;
    }

    cv::imshow("Surveillance vidéo", frame);

    // ----------- sauvegarde si bouton pressé (serveur → 'b') -----------------
    if (received == 'b') {
      std::thread(Client::SaveImageThread, frame.clone(),
                  Client::imageCounter++)
          .detach();
    }

    // -------------------------------------------------------------------------
    // durée d'exécution d'un cycle
    // -------------------------------------------------------------------------
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                  std::chrono::steady_clock::now() - start)
                  .count();

    std::cout << "Durée du cycle : " << ms << " ms\n";

    if (sendKey == 'k')
      break;
  }

  std::cout << "Programme client terminé.\n";
  return EXIT_SUCCESS;
}
