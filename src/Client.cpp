/// @file Client.cpp
/// @brief Implémentation des fonctions Client.
///        Gère la connexion TCP, l'envoi/réception de caractères
///        et la réception d'une image OpenCV complète.
///
/// - Gestion du QR via ZBar et processus enfant.
/// - Connexion double port.
/// - Dark mode.
/// - Sauvegarde + thread.
/// - Réception d’image OpenCV.
///
/// @author Équipe 4205_27
/// @date 2025-12-03
#include "Client.h"
#include <fstream>
#include <iostream>
#include <sys/wait.h>
#include <thread>
#include <unistd.h>
#include <zbar.h>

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
  const auto sent{::send(_socketFd, &ch, sizeof(ch), 0)}; // Envoie 1 octet
  if (sent != sizeof(ch)) {                               // Vérifie l'envoi
    std::perror("Erreur send");
    return false;
  }
  return true;
}

std::optional<char> Client::ReceiveChar() const {
  auto buffer{'\0'}; // Stocke le char
  const auto received{::recv(_socketFd, &buffer, sizeof(buffer), 0)};
  if (received == sizeof(buffer)) { // Reçu 1 octet ?
    return buffer;
  }
  return std::nullopt; // Rien reçu / erreur
}

bool Client::RecvAll(void *buffer, size_t length) const {
  auto total{0};

  while (total < length) {
    auto bytes{::recv(_socketFd, static_cast<char *>(buffer) + total,
                      length - total, 0)};
    if (bytes <= 0)
      return false;
    total += bytes;
  }
  return true;
}

bool Client::ReceiveImage(cv::Mat &frame) const {
  auto rows{0}, cols{0}, type{0};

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
  auto dataSize{frame.total() * frame.elemSize()};

  // Réception des pixels bruts
  return RecvAll(frame.data, dataSize);
}

void Client::SaveImageThread(const cv::Mat frameCopy, int imgNum) {
  std::lock_guard<std::mutex> lock(saveMutex);
  const char *imgDir{"images/"};
  // Génération du nom de fichier
  auto filename{std::string(imgDir) + "image-" + std::to_string(imgNum) +
                ".png"};

  // Sauvegarde et vérification
  auto ok{cv::imwrite(filename, frameCopy)};
  if (!ok)
    std::cerr << "Erreur : échec d’écrire " << filename << std::endl;
  else
    std::cout << "Image sauvegardée : " << filename << std::endl;

  // fork pour analyse QR
  pid_t pid = fork();
  if (pid == 0) {
    AnalyseQRAndSend(filename);
    _exit(0);
  } else if (pid < 0) {
    perror("fork analyseQR");
  }
}

bool Client::ChangeResolution(char ch, bool firstTime) {

  _height = 600;
  _width = 800; //   // ----------- cas spécial : première exécution -----------
  if (firstTime) {
    SendChar('r');
    ::send(_socketFd, &_height, sizeof(int), 0);
    ::send(_socketFd, &_width, sizeof(int), 0);
    std::cout << "Résolution initiale envoyée : 800 x 600\n";
    return true; // resolution deja
  } else {
    std::cout << "\n--- Choix de résolution ---" << std::endl;
    std::cout << "0 : 176 x 144" << std::endl;
    std::cout << "1 : 432 x 240" << std::endl;
    std::cout << "2 : 800 x 600" << std::endl;
    std::cout << "3 : 960 x 720" << std::endl;
    std::cout << "Faites votre choix : ";
    auto choix{0};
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
      _height = 144;
      _width = 176;
      break;
    case 1:
      _height = 240;
      _width = 432;
      break;
    case 2:
      _height = 600;
      _width = 800;
      break;
    case 3:
      _height = 720;
      _width = 960;
      break;
    }

    // Envoi du code 'r' suivi des dimensions
    if (!SendChar(ch)) {
      std::cerr << "Erreur d'envoi\n";
      return false;
    }
    ::send(_socketFd, &_height, sizeof(int), 0);
    ::send(_socketFd, &_width, sizeof(int), 0);
  }

  return true;
}

void Client::AnalyseQRAndSend(const std::string &filename) {
  try {
    auto sendKey{'\0'};
    auto sock{::socket(AF_INET, SOCK_STREAM, 0)};
    if (sock < 0) {
      perror("socket child");
      return;
    }

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(PORT_CHILD);
    inet_pton(AF_INET, SERVER_IP, &addr.sin_addr);

    if (::connect(sock, (sockaddr *)&addr, sizeof(addr)) < 0) {
      perror("connect 4098");
      ::close(sock);
      return;
    }

    cv::Mat image{cv::imread(filename)};
    if (image.empty()) {
      sendKey = 'n';
      ::send(sock, &sendKey, 1, 0);
      ::close(sock);
      return;
    }

    cv::Mat gray;
    cv::cvtColor(image, gray, cv::COLOR_BGR2GRAY);

    zbar::ImageScanner scanner;
    scanner.set_config(zbar::ZBAR_NONE, zbar::ZBAR_CFG_ENABLE, 1);

    zbar::Image zimg(gray.cols, gray.rows, "Y800", gray.data,
                     gray.cols * gray.rows);
    scanner.scan(zimg);

    for (auto sym{zimg.symbol_begin()}; sym != zimg.symbol_end(); ++sym) {
      auto content{sym->get_data()};

      std::ifstream auth("auth.txt");
      std::string line;
      auto valid{false};
      while (std::getline(auth, line)) {
        if (line == content) {
          valid = true;
          break;
        }
      }
      sendKey = valid ? 'v' : 'b';
      break;
    }

    ::send(sock, &sendKey, 1, 0);
    ::close(sock);

  } catch (...) {
    std::cerr << "Erreur QR\n";
  }
  std::cout << "[ENFANT 4098] Fin analyse.\n";
}
void Client::ShowCenteredMessage(const std::string &msg) const {
  cv::Mat noir = cv::Mat::zeros(_height, _width, CV_8UC3);

  // 1) Ratios max pour dimension du texte
  const auto maxWidthRatio{0.80};  // 80% de la largeur
  const auto maxHeightRatio{0.20}; // 20% de la hauteur

  // 2) Recherche automatique de la bonne taille de police
  auto fontScale{2.0};
  auto thickness{0.5};
  auto baseline{0};

  cv::Size textSize;

  while (fontScale > 0.1) {
    textSize = cv::getTextSize(msg, cv::FONT_HERSHEY_SIMPLEX, fontScale,
                               thickness, &baseline);

    if (textSize.width <= _width * maxWidthRatio &&
        textSize.height <= _height * maxHeightRatio) {
      break; // taille acceptable
    }
    fontScale *= 0.8; // réduction progressive
  }
  // 3) Position centrée
  cv::Point org((_width - textSize.width) / 2, (_height + textSize.height) / 2);

  // 4) Dessin du texte
  cv::putText(noir, msg, org, cv::FONT_HERSHEY_SIMPLEX, fontScale,
              cv::Scalar(255, 255, 255), thickness);
  // 5) Affichage final
  cv::imshow("Surveillance vidéo", noir);
}
