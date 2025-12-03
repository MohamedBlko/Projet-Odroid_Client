/// @file Client.h
/// @brief Implémentation de la classe Client utilisée dans le projet
///
/// @details
/// Ce livrable étend les fonctionnalités introduites dans les livrables
/// précédents. Le client assure désormais :
///
/// - **Gestion complète du flux vidéo :**
///   - envoi des commandes 'c', 'r', 'k' au serveur ;
///   - réception structurée d'une image OpenCV (dimensions) ;
///   - affichage en temps réel.
///
/// - **Mode sombre (dark mode) :**
///   - réception du code 'd' envoyé par le serveur lors d’une luminosité
///     insuffisante ;
///   - affichage d’un écran noir.
///
/// - **Sauvegarde locale d'images :**
///   - création d’un répertoire images/ ;
///   - sauvegarde automatique des images lors de la réception du code 'b' ;
///   - utilisation d’un thread détaché protégé par un mutex.
///
/// - **Analyse de QR-code (ZBar) :**
///   - déclenchement d’un processus enfant lors de la sauvegarde ;
///   - analyse de l’image enregistrée pour détecter un QR ;
///   - extraction de données texte ;
///   - comparaison avec un fichier d’authentification local.
///
/// - **Connexion double-port :**
///   - port 4099 : flux vidéo + commandes principales ;
///   - port 4098 : envoi du résultat QR ('v', 'b' ou 'n') vers le serveur
///     enfant de l’Odroid.
///
/// - **Synchronisation et robustesse :**/// Ajouts par rapport au Livrable 2 :
/// - lecture du bouton-poussoir via un thread interne ;
/// - détection d’un front 0→1 pour signaler une pression ;
/// - gestion d’une commande supplémentaire 'r' pour modifier la résolution ;
/// - réponse 'b' lorsque le bouton est pressé.
///   - protection par mutex de l’accès au compteur d’images ;
///   - gestion robuste des fermetures de socket et erreurs de lecture.
///
/// Ce module constitue la partie cliente de la chaîne complète :
/**
 *   Capture → Transmission → Affichage → Sauvegarde → Analyse QR → Validation
 */
///
/// @date 2025-12-03
/// @author
/// Équipe 4205_27
#ifndef CLIENT_H
#define CLIENT_H

#include <arpa/inet.h>
#include <mutex>
#include <opencv2/opencv.hpp>
#include <optional>

/// @brief Port TCP utilisé pour la communication avec le serveur Odroid-C2.
constexpr auto PORT{4099};

/// @brief Port secondaire (validation QR).
constexpr auto PORT_CHILD{4098};

/// @brief Adresse IP du serveur Odroid-C2.
constexpr const auto *SERVER_IP{"192.168.7.2"};

/// @brief Délai d'attente entre deux itérations de la boucle d'affichage (ms).
constexpr auto DELAY_MS{30};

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
  /// @note Implémente le pattern pour garantir la libération des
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

  /// @brief Thread de sauvegarde d'image (ajout L3)
  /// @details
  /// Fonction exécutée dans un thread détaché.
  /// Elle enregistre une copie d'image OpenCV dans le répertoire images/
  /// sous la forme "image-X.png", où X est le numéro fourni.
  /// L'accès au compteur et à l'écriture est protégé par un mutex.
  ///
  /// @param[in] frameCopy Copie locale de l'image OpenCV à sauvegarder.
  /// @param[in] imgNum Numéro utilisé pour générer le nom du fichier de sortie.
  static void SaveImageThread(const cv::Mat frameCopy, int imgNum);

  /// @brief Envoie une nouvelle résolution au serveur (ajout L3)
  /// @details
  /// La fonction affiche un menu local permettant de choisir l’une des
  /// résolutions prédéfinies (176×144, 432×240, 800×600, 960×720).
  /// Une fois la résolution choisie, elle envoie au serveur le caractère
  /// 'r' suivi de deux entiers : la hauteur puis la largeur d'image.
  /// Le serveur ajuste ensuite la capture vidéo en conséquence.
  ///
  /// @param[in] ch Caractère de commande ('r') envoyé au serveur.
  /// @param[in] firstTime firstTime true si la fonction est appelée au
  /// démarrage du programme .
  ///
  /// @return true si la commande et les dimensions ont été envoyées
  ///         correctement, false en cas d’erreur d’envoi.
  bool ChangeResolution(char ch, bool firstTime);

  /// @brief Analyse un code QR présent dans une image et envoie le résultat.
  /// @details Cette fonction statique ouvre le fichier image indiqué par le
  /// chemin, tente de détecter et décoder un code QR, puis transmet
  /// l’information extraite via le canal de communication prévu (par exemple
  /// socket ou autre mécanisme).
  /// @param[in] path Chemin du fichier image à analyser.
  static void AnalyseQRAndSend(const std::string &path);

  /// @brief Affiche un écran noir avec un message centré.
  /// @param[in] msg    Texte à afficher.
  void ShowCenteredMessage(const std::string &msg) const;

  /// @brief Mutex protégeant les accès à imageCounter.
  static std::mutex saveMutex;

  /// @brief Compteur global d’images sauvegardées.
  static int imageCounter;

  /// @brief Indique si le mode sombre est actif.
  bool darkMode = false;

private:
  ///@brief Descripteur de fichier pour le socket TCP.
  int _socketFd;
  /// @brief Hauteur de l’image ou de la fenêtre.
  int _height;

  /// @brief Largeur de l’image ou de la fenêtre .
  int _width;
};

#endif // CLIENT_H
