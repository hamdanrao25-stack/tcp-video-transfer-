#include <SFML/Graphics.hpp>
#include <SFML/Network.hpp>
#include <iostream>
#include <fstream>
#include <string>
#include <filesystem>
#include <windows.h>
#include <thread>

#pragma comment(lib, "ws2_32.lib")

// Moves a file from source to destination after a short delay
void moveFile(const std::string& source, const std::string& destination) {
    std::this_thread::sleep_for(std::chrono::seconds(2));
    std::filesystem::rename(source, destination);
}

// Sends a binary file over TCP in 1MB chunks, then signals EOF with 0x04
void sendFile(SOCKET sock, const std::string& filePath) {
    std::ifstream file(filePath, std::ios::binary);
    if (!file.is_open()) {
        std::cerr << "Error opening file: " << filePath << "\n";
        return;
    }

    file.seekg(0, std::ios::end);
    size_t fileSize = file.tellg();
    file.seekg(0, std::ios::beg);

    const size_t bufferSize = 1024 * 1024;  // 1 MB chunks
    char* buffer = new char[bufferSize];
    size_t bytesSent = 0;

    while (file.read(buffer, bufferSize)) {
        send(sock, buffer, static_cast<int>(bufferSize), 0);
        bytesSent += bufferSize;
    }

    // Send any remaining bytes
    if (file.gcount() > 0) {
        send(sock, buffer, static_cast<int>(file.gcount()), 0);
        bytesSent += static_cast<int>(file.gcount());
    }

    // Send EOF signal
    const char eofSignal = 0x04;
    send(sock, &eofSignal, 1, 0);

    std::cout << "Sent " << bytesSent << " bytes total.\n";

    delete[] buffer;
    file.close();
    closesocket(sock);
}

// SFML GUI: file selector dropdown, animated progress bar, completion message
void createGUI(SOCKET sock) {
    sf::RenderWindow window(sf::VideoMode(800, 600), "Video File Sender");

    sf::Font font;
    if (!font.loadFromFile("sansation.ttf")) {
        std::cerr << "Failed to load font. Place sansation.ttf in the working directory.\n";
        return;
    }

    // Scan video_files directory for .mp4 files
    std::vector<std::string> videoFiles;
    std::string directory = "video_files";  // relative path — place mp4s here
    for (const auto& entry : std::filesystem::directory_iterator(directory)) {
        if (entry.is_regular_file() && entry.path().extension() == ".mp4") {
            videoFiles.push_back(entry.path().string());
        }
    }

    // UI elements
    sf::RectangleShape dropdownBox(sf::Vector2f(300, 40));
    dropdownBox.setPosition(250, 100);
    dropdownBox.setFillColor(sf::Color(50, 50, 200));

    sf::Text label("Select Video File", font, 20);
    label.setPosition(250, 70);
    label.setFillColor(sf::Color::Black);

    sf::Text selectedFile("No file selected", font, 20);
    selectedFile.setPosition(250, 150);
    selectedFile.setFillColor(sf::Color::Black);

    std::vector<sf::Text> fileOptions;
    fileOptions.push_back(sf::Text("Option 1", font, 20));
    fileOptions.push_back(sf::Text("Option 2", font, 20));
    for (size_t i = 0; i < fileOptions.size(); ++i) {
        fileOptions[i].setFillColor(sf::Color::Black);
        fileOptions[i].setPosition(250, 100 + 40 * (int)i);
    }

    sf::RectangleShape progressBar(sf::Vector2f(0, 30));
    progressBar.setPosition(100, 300);
    progressBar.setFillColor(sf::Color(200, 200, 50));

    sf::Text completedText("Completed!", font, 30);
    completedText.setPosition(350, 350);
    completedText.setFillColor(sf::Color::Green);
    completedText.setOutlineColor(sf::Color::Black);
    completedText.setOutlineThickness(2);

    sf::RectangleShape exitButton(sf::Vector2f(200, 50));
    exitButton.setPosition(300, 450);
    exitButton.setFillColor(sf::Color(100, 100, 255));

    sf::Text exitButtonText("Exit", font, 25);
    exitButtonText.setPosition(350, 460);
    exitButtonText.setFillColor(sf::Color::White);

    bool dropdownOpen   = false;
    bool fileSelected   = false;
    bool loadingComplete = false;
    std::string selectedFilePath;
    window.setFramerateLimit(60);

    while (window.isOpen()) {
        sf::Event event;
        while (window.pollEvent(event)) {
            if (event.type == sf::Event::Closed)
                window.close();

            if (event.type == sf::Event::MouseButtonPressed) {
                if (dropdownBox.getGlobalBounds().contains(
                        (float)event.mouseButton.x, (float)event.mouseButton.y)) {
                    dropdownOpen = !dropdownOpen;
                }

                if (dropdownOpen) {
                    for (size_t i = 0; i < fileOptions.size(); ++i) {
                        if (fileOptions[i].getGlobalBounds().contains(
                                (float)event.mouseButton.x, (float)event.mouseButton.y)) {
                            selectedFilePath = (i < videoFiles.size()) ? videoFiles[i] : "";
                            selectedFile.setString("Selected: " + selectedFilePath);
                            dropdownOpen = false;
                            fileSelected = !selectedFilePath.empty();
                            break;
                        }
                    }
                }

                if (exitButton.getGlobalBounds().contains(
                        (float)event.mouseButton.x, (float)event.mouseButton.y)) {
                    window.close();
                }
            }
        }

        window.clear(sf::Color::White);
        window.draw(dropdownBox);
        window.draw(label);

        if (dropdownOpen) {
            for (auto& option : fileOptions)
                window.draw(option);
        }

        window.draw(selectedFile);

        // Animate progress bar then send file
        if (fileSelected && !loadingComplete) {
            for (int i = 0; i <= 100; ++i) {
                progressBar.setSize(sf::Vector2f((float)(i * 6), 30));
                window.clear(sf::Color::White);
                window.draw(progressBar);
                window.display();
                std::this_thread::sleep_for(std::chrono::milliseconds(20));
            }
            loadingComplete = true;
            sendFile(sock, selectedFilePath);
        }

        if (loadingComplete) {
            window.draw(completedText);
            window.draw(exitButton);
            window.draw(exitButtonText);
        }

        window.display();
    }
}

int main() {
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        std::cerr << "WSAStartup failed.\n";
        return 1;
    }

    SOCKET sock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (sock == INVALID_SOCKET) {
        std::cerr << "Socket creation failed.\n";
        WSACleanup();
        return 1;
    }

    sockaddr_in serverAddr = {};
    serverAddr.sin_family      = AF_INET;
    serverAddr.sin_port        = htons(50000);
    serverAddr.sin_addr.s_addr = inet_addr("127.0.0.1");  // change to receiver's IP for LAN use

    if (connect(sock, (sockaddr*)&serverAddr, sizeof(serverAddr)) == SOCKET_ERROR) {
        std::cerr << "Connection failed: " << WSAGetLastError() << "\n";
        WSACleanup();
        return 1;
    }

    createGUI(sock);

    WSACleanup();
    return 0;
}
