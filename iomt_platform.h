#ifndef IOMT_PLATFORM_H
#define IOMT_PLATFORM_H

#include <iostream>
#include <string>
#include <vector>
#include <map>
#include <memory>
#include <chrono>
#include <random>
#include <thread>
#include <mutex>
#include <functional>
#include <algorithm>
#include <openssl/sha.h>
#include <openssl/hmac.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <fcntl.h>
#include <sstream>

class NetworkMessage
{
public:
    std::string source;
    std::string destination;
    std::string messageType;
    std::string payload;
    std::string timestamp;

    NetworkMessage(const std::string &src, const std::string &dest,
                   const std::string &type, const std::string &data)
        : source(src), destination(dest), messageType(type), payload(data)
    {
        timestamp = std::to_string(std::chrono::duration_cast<std::chrono::milliseconds>(
                                       std::chrono::system_clock::now().time_since_epoch())
                                       .count());
    }

    std::string serialize() const
    {
        return source + "|" + destination + "|" + messageType + "|" +
               payload + "|" + timestamp;
    }

    static NetworkMessage deserialize(const std::string &data)
    {
        size_t pos1 = data.find('|');
        size_t pos2 = data.find('|', pos1 + 1);
        size_t pos3 = data.find('|', pos2 + 1);
        size_t pos4 = data.find('|', pos3 + 1);

        if (pos1 == std::string::npos)
            return NetworkMessage("", "", "", "");

        std::string src = data.substr(0, pos1);
        std::string dest = data.substr(pos1 + 1, pos2 - pos1 - 1);
        std::string type = data.substr(pos2 + 1, pos3 - pos2 - 1);
        std::string payload = data.substr(pos3 + 1, pos4 - pos3 - 1);

        return NetworkMessage(src, dest, type, payload);
    }
};

class NetworkInterface
{
private:
    std::string entityId;
    int port;
    int socketfd;
    std::function<void(const NetworkMessage &)> messageHandler;
    bool running;

public:
    NetworkInterface(const std::string &id, int p)
        : entityId(id), port(p), socketfd(-1), running(false) {}

    bool startServer();
    bool sendMessage(const std::string &destination, int destPort, const NetworkMessage &msg);
    void setMessageHandler(std::function<void(const NetworkMessage &)> handler);
    void stopServer();
};

#endif