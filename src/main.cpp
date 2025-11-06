#include <arpa/inet.h>
#include <chrono>
#include <cstring>
#include <ctime>
#include <iostream>
#include <opencv2/opencv.hpp>
#include <unistd.h>

constexpr int PORT{4099};
constexpr const char *SERVER_IP{"192.168.7.2"};

int main() {

  auto clientSocket = socket(AF_INET, SOCK_STREAM, 0);

  if (clientSocket < 0) {
    perror("Socket creation failed");
    return 1;
  }

  sockaddr_in serverAddress{};
  serverAddress.sin_family = AF_INET;
  serverAddress.sin_port = htons(PORT);
  serverAddress.sin_addr.s_addr = INADDR_ANY;

  if (inet_pton(AF_INET, SERVER_IP, &serverAddress.sin_addr) <= 0) {
    std::cerr << "Invalid address\n";
    return 1;
  }

  if (connect(clientSocket, (struct sockaddr *)&serverAddress,
              sizeof(serverAddress)) < 0) {
    perror("Connection failed");
    return 1;
  }

  cv::namedWindow("Surveillance vidéo", cv::WINDOW_AUTOSIZE);
  cv::Mat frame(888, 888, CV_8UC3, cv::Scalar(0, 0, 0));

  while (true) {
    cv::imshow("Surveillance vidéo", frame);
    auto ctime = std::chrono::steady_clock::now();

    auto key = cv::waitKey(30);
    std::cout << "Appuyez sur une touche" << std::endl;

    auto sendKey{'c'};
    auto keyReceveid{' '};

    if (key == 'q') {
      std::cout << "Arrêt demandé" << std::endl;
      sendKey = 'k';
    }

    send(clientSocket, &sendKey, 1, 0);
    recv(clientSocket, &keyReceveid, 1, 0);

    if (keyReceveid == 'k') {
      break;
    } else if (keyReceveid == 'o') {
      std::cout << "o" << std::endl;
    }
    auto end = std::chrono::steady_clock::now();
    std::cout << std::chrono::duration_cast<std::chrono::milliseconds>(end -
                                                                       ctime)
                     .count()
              << std::endl;
  }

  std::cout << "Programme termine" << std::endl;
  close(clientSocket);

  return 0;
}
