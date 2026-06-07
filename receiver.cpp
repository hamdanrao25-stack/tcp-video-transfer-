#include <iostream>
#include <fstream>
#include <winsock2.h>
#include <windows.h>

#pragma comment(lib, "ws2_32.lib")

// Receives a binary file over TCP and saves it to outputFilePath.
// The sender signals end-of-file with a single 0x04 byte.
void receiveFile(SOCKET sock, const std::string& outputFilePath) {
    std::ofstream outputFile(outputFilePath, std::ios::binary);
    if (!outputFile.is_open()) {
        std::cerr << "Error opening output file: " << outputFilePath << "\n";
        return;
    }

    char buffer[1024 * 1024];  // 1 MB receive buffer
    int bytesReceived;
    bool eofReceived = false;

    while (!eofReceived) {
        bytesReceived = recv(sock, buffer, sizeof(buffer), 0);
        if (bytesReceived > 0) {
            // Check for EOF signal (single 0x04 byte)
            if (bytesReceived == 1 && buffer[0] == 0x04) {
                eofReceived = true;
            } else {
                outputFile.write(buffer, bytesReceived);
            }
        } else if (bytesReceived == 0) {
            // Connection closed gracefully
            std::cout << "Sender disconnected.\n";
            break;
        } else {
            std::cerr << "Error during reception: " << WSAGetLastError() << "\n";
            break;
        }
    }

    outputFile.close();
    std::cout << "File received and saved to: " << outputFilePath << "\n";
}

int main() {
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        std::cerr << "WSAStartup failed.\n";
        return 1;
    }

    SOCKET listenSock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (listenSock == INVALID_SOCKET) {
        std::cerr << "Socket creation failed.\n";
        WSACleanup();
        return 1;
    }

    sockaddr_in serverAddr = {};
    serverAddr.sin_family      = AF_INET;
    serverAddr.sin_port        = htons(50000);
    serverAddr.sin_addr.s_addr = INADDR_ANY;

    if (bind(listenSock, (sockaddr*)&serverAddr, sizeof(serverAddr)) == SOCKET_ERROR) {
        std::cerr << "Bind failed: " << WSAGetLastError() << "\n";
        closesocket(listenSock);
        WSACleanup();
        return 1;
    }

    if (listen(listenSock, 1) == SOCKET_ERROR) {
        std::cerr << "Listen failed: " << WSAGetLastError() << "\n";
        closesocket(listenSock);
        WSACleanup();
        return 1;
    }

    std::cout << "Waiting for connection on port 50000...\n";
    SOCKET clientSocket = accept(listenSock, nullptr, nullptr);
    if (clientSocket == INVALID_SOCKET) {
        std::cerr << "Accept failed: " << WSAGetLastError() << "\n";
        closesocket(listenSock);
        WSACleanup();
        return 1;
    }

    std::cout << "Connection established.\n";

    // Update this path to your desired output location
    std::string outputPath = "C:\\Users\\Administrator\\Desktop\\received\\received_video.mp4";
    receiveFile(clientSocket, outputPath);

    closesocket(clientSocket);
    closesocket(listenSock);
    WSACleanup();
    return 0;
}
