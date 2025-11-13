/// @file Client.h
/// @brief Déclaration de la classe Client responsable de la communication TCP
/// avec un serveur.
/// @details
/// Cette classe encapsule la création du socket, la connexion au serveur, ainsi
/// que l'envoi et la réception de caractères. Elle utilise le principe de RAII
/// pour libérer automatiquement les ressources système (socket) lors de la
/// destruction.
/// @author Equipe 4205_27
/// @date 2025-11-04
#ifndef CLIENT_H
#define CLIENT_H

#include <arpa/inet.h>
#include <optional>
/// @brief Port TCP utilisé pour la communication avec le serveur Odroid-C2.
constexpr int PORT = 4099;

/// @brief Adresse IP du serveur Odroid-C2.
constexpr const char *SERVER_IP = "192.168.7.2";

/// @brief Délai d'attente entre deux itérations de la boucle d'affichage (ms).
constexpr int DELAY_MS = 30;

/// @brief Largeur de l'image OpenCV affichée.
constexpr int FRAME_WIDTH = 800;

/// @brief Hauteur de l'image OpenCV affichée.
constexpr int FRAME_HEIGHT = 600;

/// @class Client
/// @brief Classe permettant de gérer une connexion TCP simple.
/// @details
/// La classe fournit des méthodes pour :
/// - établir une connexion à un serveur TCP,
/// - envoyer un caractère,
/// - recevoir un caractère (via std::optional),
/// - fermer automatiquement le socket lors de la destruction.
class Client {
public:
  /// @brief Constructeur : crée un socket TCP.
  /// @note Le socket n'est pas encore connecté après la construction.
  Client();

  /// @brief Destructeur : ferme automatiquement le socket TCP si valide.
  /// @note Implémente le pattern RAII pour garantir la libération des
  /// ressources.
  ~Client();

  /// @brief Connecte le client à un serveur TCP.
  /// @param[in] ip Adresse IPv4 du serveur (format texte, ex: "192.168.7.2").
  /// @param[in] port Numéro de port TCP.
  /// @return true si la connexion est réussie, false sinon.
  bool Connect(const char *ip, int port);

  /// @brief Envoie un caractère au serveur.
  /// @param[in] ch Caractère à transmettre.
  /// @return true si l'envoi a réussi, false sinon.
  bool SendChar(char ch) const;

  /// @brief Reçoit un caractère envoyé par le serveur.
  /// @return std::optional<char> contenant le caractère reçu ou std::nullopt en
  /// cas d'erreur.
  std::optional<char> ReceiveChar() const;

private:
  int _socketFd; ///< Descripteur de fichier pour le socket TCP.
};

#endif // CLIENT_H
