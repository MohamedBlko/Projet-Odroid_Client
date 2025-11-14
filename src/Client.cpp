/// @file Client.cpp
<<<<<<< HEAD
/// @brief Implémentation de la classe Client pour la communication TCP.
/// @author Equipe 4205_27
/// @date 2025-11-04
=======
/// @brief Implémentation des fonctions Client pour le Livrable 2.
///        Gère la connexion TCP, l'envoi/réception de caractères
///        et la réception d'une image OpenCV complète.
/// @author Équipe 4205_27
/// @date 2025-11-13
>>>>>>> L2/Reception_Img
#include "Client.h"
#include <iostream>
#include <unistd.h>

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
<<<<<<< HEAD

=======
>>>>>>> L2/Reception_Img
std::optional<char> Client::ReceiveChar() const {
  char buffer{}; // Stocke le char
  const auto received = ::recv(_socketFd, &buffer, sizeof(buffer), 0);

  if (received == sizeof(buffer)) { // Reçu 1 octet ?
    return buffer;
  }

  return std::nullopt; // Rien reçu / erreur
}
<<<<<<< HEAD
=======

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
>>>>>>> L2/Reception_Img
