#ifndef SUBSCRIBER_SERVER_H
#define SUBSCRIBER_SERVER_H

#include "iomt_platform.h"

struct Subscriber
{
    std::string subscriberId;
    std::string role; // "doctor", "nurse", "researcher", "family"
    std::vector<std::string> authorizedDevices;
    std::vector<std::string> subscribedAlerts;
    std::string accessLevel;
};

class SubscriberServer
{
private:
    std::string serverId;
    std::map<std::string, Subscriber> subscribers;
    std::map<std::string, std::vector<std::string>> deviceSubscriptions;
    std::mutex subscriberMutex;
    NetworkInterface network;
    int serverPort;

public:
    SubscriberServer(const std::string &id, int port)
        : serverId(id), serverPort(port), network(id, port) {}

    // Subscriber Management
    bool registerSubscriber(const std::string &subscriberId, const std::string &role,
                            const std::string &accessLevel)
    {
        std::lock_guard<std::mutex> lock(subscriberMutex);

        Subscriber sub;
        sub.subscriberId = subscriberId;
        sub.role = role;
        sub.accessLevel = accessLevel;

        subscribers[subscriberId] = sub;
        std::cout << "✓ Subscriber " << subscriberId << " (" << role << ") registered\n";
        return true;
    }

    bool addDeviceAuthorization(const std::string &subscriberId, const std::string &deviceId)
    {
        std::lock_guard<std::mutex> lock(subscriberMutex);

        if (subscribers.find(subscriberId) == subscribers.end())
        {
            std::cout << "✗ Subscriber " << subscriberId << " not found!\n";
            return false;
        }

        subscribers[subscriberId].authorizedDevices.push_back(deviceId);
        deviceSubscriptions[deviceId].push_back(subscriberId);
        std::cout << "✓ Device " << deviceId << " authorized for " << subscriberId << std::endl;
        return true;
    }

    // Subscription Services
    void notifySubscribers(const std::string &deviceId, const std::string &alertData)
    {
        std::lock_guard<std::mutex> lock(subscriberMutex);

        if (deviceSubscriptions.find(deviceId) != deviceSubscriptions.end())
        {
            for (const auto &subscriberId : deviceSubscriptions[deviceId])
            {
                std::cout << "   📧 Notifying " << subscriberId << ": " << alertData << std::endl;
            }
        }
    }

    // Network Communication
    void startSubscriberService()
    {
        network.setMessageHandler([this](const NetworkMessage &msg)
                                  { this->handleIncomingMessage(msg); });
        network.startServer();
        std::cout << "✓ Subscriber Server service started on port " << serverPort << std::endl;
    }

    void handleIncomingMessage(const NetworkMessage &msg)
    {
        std::cout << serverId << " received: " << msg.messageType << " from " << msg.source << std::endl;
    }

    // Utility
    void displaySubscriberInfo()
    {
        std::lock_guard<std::mutex> lock(subscriberMutex);
        std::cout << "\n=== Subscriber Server Status ===\n";
        std::cout << "Total Subscribers: " << subscribers.size() << "\n";

        for (const auto &sub : subscribers)
        {
            std::cout << "  - " << sub.first << " (" << sub.second.role << "): "
                      << sub.second.authorizedDevices.size() << " authorized devices\n";
        }
    }

    size_t getTotalSubscribers() const
    {
        return subscribers.size();
    }
};

#endif