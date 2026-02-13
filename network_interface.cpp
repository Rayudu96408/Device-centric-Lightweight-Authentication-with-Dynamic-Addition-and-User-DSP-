#include "iomt_platform.h"
#include <cstring>
#include <thread>

bool NetworkInterface::startServer()
{
    socketfd = socket(AF_INET, SOCK_STREAM, 0);
    if (socketfd < 0)
    {
        std::cerr << "Error creating socket for " << entityId << std::endl;
        return false;
    }

    int opt = 1;
    setsockopt(socketfd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    sockaddr_in serverAddr;
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_addr.s_addr = INADDR_ANY;
    serverAddr.sin_port = htons(port);

    if (bind(socketfd, (sockaddr *)&serverAddr, sizeof(serverAddr)) < 0)
    {
        std::cerr << "Error binding socket for " << entityId << " on port " << port << std::endl;
        close(socketfd);
        return false;
    }

    if (listen(socketfd, 5) < 0)
    {
        std::cerr << "Error listening on socket for " << entityId << std::endl;
        close(socketfd);
        return false;
    }

    running = true;

    std::thread([this]()
                {
        while(running) {
            sockaddr_in clientAddr;
            socklen_t clientLen = sizeof(clientAddr);
            int clientSocket = accept(socketfd, (sockaddr*)&clientAddr, &clientLen);
            
            if (clientSocket >= 0) {
                char buffer[4096];
                ssize_t bytesRead = recv(clientSocket, buffer, sizeof(buffer), 0);
                if (bytesRead > 0) {
                    buffer[bytesRead] = '\0';
                    NetworkMessage msg = NetworkMessage::deserialize(std::string(buffer));
                    if (messageHandler) {
                        messageHandler(msg);
                    }
                }
                close(clientSocket);
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        } })
        .detach();

    std::cout << "✓ " << entityId << " server started on port " << port << std::endl;
    return true;
}

bool NetworkInterface::sendMessage(const std::string &destination, int destPort, const NetworkMessage &msg)
{
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0)
    {
        return false;
    }

    sockaddr_in destAddr;
    destAddr.sin_family = AF_INET;
    destAddr.sin_port = htons(destPort);
    destAddr.sin_addr.s_addr = inet_addr(destination.c_str());

    if (connect(sock, (sockaddr *)&destAddr, sizeof(destAddr)) < 0)
    {
        close(sock);
        std::cout << "  ⚠️ " << entityId << " failed to send message to " << destination << ":" << destPort << std::endl;
        return false;
    }

    std::string serializedMsg = msg.serialize();
    send(sock, serializedMsg.c_str(), serializedMsg.length(), 0);
    close(sock);

    std::cout << "  📤 " << entityId << " sent message to " << destination << ":" << destPort
              << " [" << msg.messageType << "]" << std::endl;
    return true;
}

void NetworkInterface::setMessageHandler(std::function<void(const NetworkMessage &)> handler)
{
    messageHandler = handler;
}

void NetworkInterface::stopServer()
{
    running = false;
    if (socketfd >= 0)
    {
        close(socketfd);
    }
}