/// @file main.cpp
/// @brief Programme principal du client TCP pour le Livrable 5.
/// @details
/// Ce programme :
/// - établit une connexion TCP avec l’Odroid-C2 ;
/// - envoie les commandes :
////   'c' → continuer la capture,
////   'k' → demander l’arrêt du serveur,
////   'r' → changer la résolution de la caméra ;
/// - reçoit une réponse du serveur :
////   'o' → image normale,
////   'b' → image à sauvegarder (bouton pressé côté Odroid-C2),
////   'd' → lumière insuffisante, affichage d’un écran noir avec message,
////   'p' → arrêt d’urgence (fin immédiate du programme),
////   'k' → arrêt normal ;
/// - reçoit ensuite, lorsque c’est approprié, une image OpenCV complète
///   (dimensions + type + données brutes) ;
/// - sauvegarde l’image dans un thread lorsque le serveur retourne 'b' ;
/// - affiche l’image en temps réel dans une fenêtre OpenCV ;
/// - gère un mode sombre (darkMode) lorsque la lumière est insuffisante.
///
/// @author Équipe 4205_27
/// @date 2025-11-28

#include "Client.h"
#include <chrono>
#include <filesystem>
#include <iostream>
#include <opencv2/opencv.hpp>
#include <sys/stat.h>
#include <sys/wait.h>
#include <thread>
#include <unistd.h>

/// @brief Point d’entrée du programme client TCP du Livrable 5.
/// @details
/// - Nettoie et recrée le dossier `images/`.
/// - Crée un objet Client et se connecte au serveur Odroid-C2.
/// - Envoie une première commande 'r' pour fixer la résolution initiale,
///   via Client::ChangeResolution().
/// - Boucle tant que la communication est active :
////   * lit les touches clavier ('q', 'r', autre),
////   * envoie 'c', 'k' ou 'r' au serveur,
////   * reçoit un code de statut ('o','b','d','p','k'),
////   * reçoit éventuellement une image OpenCV,
////   * affiche l’image dans une fenêtre,
////   * sauvegarde l’image dans un thread si 'b' est reçu,
////   * gère le mode sombre si 'd' est reçu.
/// - Termine proprement en cas d’erreur, de 'k' reçu ou si l’utilisateur
///   appuie sur 'q'.
///
/// @return EXIT_SUCCESS en cas d’exécution normale,
///         EXIT_FAILURE en cas d’erreur de connexion ou de communication.
int main() {
  // ---------------------------------------------------------------------------
  // Création du client TCP et connexion au serveur
  // ---------------------------------------------------------------------------
  Client client;
  if (!client.Connect(SERVER_IP, PORT)) {
    return EXIT_FAILURE;
  }

  // ---------------------------------------------------------------------------
  // Choix / envoi de la résolution initiale
  // ---------------------------------------------------------------------------
  auto startProg{true};
  while (startProg) {
    if (!client.ChangeResolution('r', startProg)) {
      std::cerr << "Erreur lors du changement de résolution.\n";
    } else {
      startProg = false;
    }
  }

  cv::namedWindow("Surveillance vidéo", cv::WINDOW_AUTOSIZE);

  auto running{true};

  // ---------------------------------------------------------------------------
  // Boucle principale
  // ---------------------------------------------------------------------------
  while (running) {
    auto status{0};
    while (waitpid(-1, &status, WNOHANG) > 0) {
    }
    auto start{std::chrono::steady_clock::now()};
    auto key{cv::waitKey(DELAY_MS)};
    auto sendKey{'c'};   // commande par défaut
    auto received{'\0'}; // réponse du serveur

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
      continue; // on ne demande pas d’image dans cette itération
    }

    // ----------- envoi de la commande ---------------------------------------
    if (!client.SendChar(sendKey)) {
      std::cerr << "Erreur d’envoi.\n";
      break;
    }

    // ----------- réception du code serveur ----------------------------------
    auto resp{client.ReceiveChar()};
    if (!resp) {
      std::cerr << "Erreur réception.\n";
      break;
    }
    received = *resp;

    // Mode sombre : lumière insuffisante ('d')
    if (received == 'd') {
      client.darkMode = true;
      client.ShowCenteredMessage("Lumiere insuffisante");
      continue; // pas d’image à recevoir dans ce cas
    }

    // ‘k’ → arrêt demandé par le serveur
    if (received == 'k') {
      running = false;
      break;
    }

    // ‘p’ → arrêt d’urgence
    if (received == 'p') {
      std::cout << "Fin urgence\n";
      return -1;
    }

    // ‘o’ → retour en mode normal (lumière rétablie)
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
    std::cout << "[GPIO] Bouton relâché.\n";

    // -------------------------------------------------------------------------
    // durée d'exécution d'un cycle
    // -------------------------------------------------------------------------
    auto ms{std::chrono::duration_cast<std::chrono::milliseconds>(
                std::chrono::steady_clock::now() - start)
                .count()};

    std::cout << "Durée du cycle : " << ms << " ms\n";
    if (sendKey == 'k')
      break;
  }

  std::cout << "Programme client terminé.\n";
  return EXIT_SUCCESS;
}
