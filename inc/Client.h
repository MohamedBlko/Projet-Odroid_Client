/// @file Client.h
/// @brief Déclaration de la classe Client responsable de la communication TCP
/// avec un serveur.
/// @details
/// Cette classe gère :
/// - la création et la fermeture du socket TCP,
/// - la connexion au serveur,
/// - l’envoi et la réception de caractères,
/// - la réception complète d’un bloc de données,
/// - la réception d’une image OpenCV envoyée par le serveur.
///
/// Elle est utilisée dans le cadre du Livrable 2, où le serveur transmet
/// des images brutes suivies de leurs métadonnées.
/// @author Equipe 4205_27
/// @date 2025-11-13
#ifndef CLIENT_H
#define CLIENT_H

#include <arpa/inet.h>
#include <opencv2/opencv.hpp>
#include <optional>
/// @brief Port TCP utilisé pour la communication avec le serveur Odroid-C2.
constexpr int PORT = 4099;

/// @brief Adresse IP du serveur Odroid-C2.
constexpr const char *SERVER_IP = "192.168.7.2";

/// @brief Délai d'attente entre deux itérations de la boucle d'affichage (ms).
constexpr int DELAY_MS = 30;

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

  /// @brief Fonction bloquante : reçoit exactement "length" octets.
  /// @param[out] buffer Zone mémoire réceptrice.
  /// @param[in] length Nombre d’octets attendus.
  /// @return true si tous les octets ont été reçus.
  bool RecvAll(void *buffer, size_t length) const;

  /// @brief Reçoit une image OpenCV complète envoyée par le serveur.
  /// @param[out] frame Matrice OpenCV contenant l’image reçue.
  /// @return true si l’image a été reçue avec succès.
  bool ReceiveImage(cv::Mat &frame) const;

private:
  int _socketFd; ///< Descripteur de fichier pour le socket TCP.
};

#endif // CLIENT_H