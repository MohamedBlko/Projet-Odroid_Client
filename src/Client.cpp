/// @file Client.cpp
/// @brief Implémentation de la classe Client pour la communication TCP.
/// @author Equipe 4205_27
/// @date 2025-11-04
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

std::optional<char> Client::ReceiveChar() const {
  char buffer{}; // Stocke le char
  const auto received = ::recv(_socketFd, &buffer, sizeof(buffer), 0);

  if (received == sizeof(buffer)) { // Reçu 1 octet ?
    return buffer;
  }

  return std::nullopt; // Rien reçu / erreur
}
