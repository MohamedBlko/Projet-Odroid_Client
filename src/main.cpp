#include <iostream>
#include <unistd.h>
#include <netinet/in.h>
#include <opencv2/opencv.hpp>

int main() {
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in serv_addr{};
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(4099);
    serv_addr.sin_addr.s_addr = INADDR_ANY; // Remplace par IP Odroid si nécessaire

    connect(sock, (sockaddr*)&serv_addr, sizeof(serv_addr));

    cv::namedWindow("Surveillance vidéo");
    while (true) {
        int key = cv::waitKey(30);
        if (key == 'q') {
            write(sock, "k", 1);
            char response;
            read(sock, &response, 1);
            if (response == 'k') {
                std::cout << "Arrêt demandé\n";
                break;
            }
        } else {
            write(sock, "c", 1);
            char response;
            read(sock, &response, 1);
        }
    }

    close(sock);
    return 0;
}


