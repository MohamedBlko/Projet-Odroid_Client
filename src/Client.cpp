/// @file Client.cpp
/// @brief Implémentation des fonctions Client.
///        Gère la connexion TCP, l'envoi/réception de caractères
///        et la réception d'une image OpenCV complète.
/// @author Équipe 4205_27
/// @date 2025-11-27
#include "Client.h"
#include <iostream>
#include <thread>
#include <unistd.h>

std::mutex Client::saveMutex;
int Client::imageCounter = 0;

Client::Client()
    : _socketFd{::socket(AF_INET, SOCK_STREAM, 0)} { // Crée le socket

  if (_socketFd < 0) {
    std::perror("Socket non créé");
  }
}

Client::~Client() {
  if (_socketFd >= 0) {
    ::close(_socketFd); // Ferme le socket
  }
}

bool Client::Connect(const char *ip, int port) {
  sockaddr_in serverAddr{};          // Structure adresse
  serverAddr.sin_family = AF_INET;   // IPv4
  serverAddr.sin_port = htons(port); // Port réseau

  // Convertit l'IP texte → format binaire
  if (::inet_pton(AF_INET, ip, &serverAddr.sin_addr) <= 0) {
    std::cerr << "IP invalide : " << ip << "\n";
    return false;
  }

  // Connexion au serveur
  if (::connect(_socketFd, reinterpret_cast<sockaddr *>(&serverAddr),
                sizeof(serverAddr)) < 0) {
    std::perror("Connexion impossible");
    return false;
  }

  return true;
}

bool Client::SendChar(char ch) const {
  const auto sent = ::send(_socketFd, &ch, sizeof(ch), 0); // Envoie 1 octet

  if (sent != sizeof(ch)) { // Vérifie l'envoi
    std::perror("Erreur send");
    return false;
  }

  return true;
}
std::optional<char> Client::ReceiveChar() const {
  char buffer{}; // Stocke le char
  const auto received = ::recv(_socketFd, &buffer, sizeof(buffer), 0);

  if (received == sizeof(buffer)) { // Reçu 1 octet ?
    return buffer;
  }

  return std::nullopt; // Rien reçu / erreur
}

bool Client::RecvAll(void *buffer, size_t length) const {
  size_t total = 0;

  while (total < length) {
    ssize_t bytes = ::recv(_socketFd, static_cast<char *>(buffer) + total,
                           length - total, 0);

    // Interruption ou fin de connexion
    if (bytes <= 0)
      return false;

    total += bytes;
  }

  return true;
}

bool Client::ReceiveImage(cv::Mat &frame) const {
  auto rows = 0, cols = 0, type = 0;

  // Métadonnées : nombre de lignes, colonnes et type OpenCV
  if (!RecvAll(&rows, sizeof(int)))
    return false;
  if (!RecvAll(&cols, sizeof(int)))
    return false;
  if (!RecvAll(&type, sizeof(int)))
    return false;

  // Création de l'image avec les dimensions reçues
  frame = cv::Mat(rows, cols, type);

  // Taille totale du buffer en octets
  size_t dataSize = frame.total() * frame.elemSize();

  // Réception des pixels bruts
  return RecvAll(frame.data, dataSize);
}

void Client::SaveImageThread(const cv::Mat frameCopy, int imgNum) {
  std::lock_guard<std::mutex> lock(saveMutex);
  const char *imgDir{"images/"};
  // Génération du nom de fichier
  std::string filename =
      std::string(imgDir) + "image-" + std::to_string(imgNum) + ".png";

  // Sauvegarde et vérification
  bool ok = cv::imwrite(filename, frameCopy);
  if (!ok)
    std::cerr << "Erreur : échec d’écrire " << filename << std::endl;
  else
    std::cout << "Image sauvegardée : " << filename << std::endl;
}

bool Client::ChangeResolution(char ch, bool firstTime) const {

  // ----------- cas spécial : première exécution -----------
  auto height{600}, width{800}; // Valeurs par défaut
  if (firstTime) {
    SendChar('r');
    ::send(_socketFd, &height, sizeof(int), 0);
    ::send(_socketFd, &width, sizeof(int), 0);
    std::cout << "Résolution initiale envoyée : 800 x 600\n";
  } else {
    std::cout << "\n--- Choix de résolution ---" << std::endl;
    std::cout << "0 : 176 x 144" << std::endl;
    std::cout << "1 : 432 x 240" << std::endl;
    std::cout << "2 : 800 x 600" << std::endl;
    std::cout << "3 : 960 x 720" << std::endl;
    std::cout << "Faites votre choix : ";
    int choix;
    // Boucle de lecture robuste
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
    if (!SendChar(ch)) {
      std::cerr << "Erreur d'envoi\n";
      return false;
    }
    ::send(_socketFd, &height, sizeof(int), 0);
    ::send(_socketFd, &width, sizeof(int), 0);
  }

  return true;
}
