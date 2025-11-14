/// @file Client.h
/// @brief Déclaration de la classe Client responsable de la communication TCP
/// avec un serveur.
/// @details
<<<<<<< HEAD
/// Cette classe encapsule la création du socket, la connexion au serveur, ainsi
/// que l'envoi et la réception de caractères. Elle utilise le principe de RAII
/// pour libérer automatiquement les ressources système (socket) lors de la
/// destruction.
/// @author Equipe 4205_27
/// @date 2025-11-04
=======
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
>>>>>>> L2/Reception_Img
#ifndef CLIENT_H
#define CLIENT_H

#include <arpa/inet.h>
<<<<<<< HEAD
=======
#include <opencv2/opencv.hpp>
>>>>>>> L2/Reception_Img
#include <optional>
/// @brief Port TCP utilisé pour la communication avec le serveur Odroid-C2.
constexpr int PORT = 4099;

/// @brief Adresse IP du serveur Odroid-C2.
constexpr const char *SERVER_IP = "192.168.7.2";

/// @brief Délai d'attente entre deux itérations de la boucle d'affichage (ms).
constexpr int DELAY_MS = 30;

<<<<<<< HEAD
/// @brief Largeur de l'image OpenCV affichée.
constexpr int FRAME_WIDTH = 800;

/// @brief Hauteur de l'image OpenCV affichée.
constexpr int FRAME_HEIGHT = 600;

=======
>>>>>>> L2/Reception_Img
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
<<<<<<< HEAD
  /// @note Implémente le pattern RAII pour garantir la libération des
=======
  /// @note Implémente le pattern pour garantir la libération des
>>>>>>> L2/Reception_Img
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

<<<<<<< HEAD
=======
  /// @brief Fonction bloquante : reçoit exactement "length" octets.
  /// @param[out] buffer Zone mémoire réceptrice.
  /// @param[in] length Nombre d’octets attendus.
  /// @return true si tous les octets ont été reçus.
  bool RecvAll(void *buffer, size_t length) const;

  /// @brief Reçoit une image OpenCV complète envoyée par le serveur.
  /// @param[out] frame Matrice OpenCV contenant l’image reçue.
  /// @return true si l’image a été reçue avec succès.
  bool ReceiveImage(cv::Mat &frame) const;

>>>>>>> L2/Reception_Img
private:
  int _socketFd; ///< Descripteur de fichier pour le socket TCP.
};

<<<<<<< HEAD
#endif // CLIENT_H
=======
#endif // CLIENT_H
>>>>>>> L2/Reception_Img
