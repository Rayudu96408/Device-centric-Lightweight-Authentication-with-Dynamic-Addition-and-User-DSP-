#ifndef EMERGENCY_UNIT_H
#define EMERGENCY_UNIT_H

#include "iomt_platform.h"

class EmergencyUnit
{
private:
    std::string unitId;
    NetworkInterface network;
    int serverPort;
    std::vector<std::string> monitoredDevices;
    std::map<std::string, std::chrono::system_clock::time_point> lastAlertTime;
    std::mutex alertMutex;

public:
    EmergencyUnit(const std::string &id, int port)
        : unitId(id), network(id, port), serverPort(port) {}

    void processEmergencyAlert(const std::string &deviceId, const std::string &alertData)
    {
        std::lock_guard<std::mutex> lock(alertMutex);

        auto now = std::chrono::system_clock::now();
        auto lastAlert = lastAlertTime.find(deviceId);

        if (lastAlert != lastAlertTime.end())
        {
            auto timeDiff = std::chrono::duration_cast<std::chrono::seconds>(
                now - lastAlert->second);
            if (timeDiff.count() < 10)
            {
                std::cout << "⚠️  Alert from " << deviceId << " ignored (too recent)\n";
                return;
            }
        }

        lastAlertTime[deviceId] = now;

        std::cout << "🚨 EMERGENCY ALERT from " << deviceId << "!\n";
        std::cout << "   Data: " << alertData << std::endl;
        std::cout << "   Dispatching emergency response team...\n";

        broadcastEmergency(alertData);
        notifyMedicalStaff(alertData);
    }

    void broadcastEmergency(const std::string &alertData)
    {
        NetworkMessage msg(unitId, "BROADCAST", "EMERGENCY_ALERT", alertData);
        std::cout << "   📢 Emergency broadcast sent\n";
    }

    void notifyMedicalStaff(const std::string &alertData)
    {
        NetworkMessage msg(unitId, "MEDICAL_STAFF", "EMERGENCY_NOTIFICATION", alertData);
        std::cout << "   👨‍⚕️ Medical staff notified\n";
    }

    void addMonitoredDevice(const std::string &deviceId)
    {
        std::lock_guard<std::mutex> lock(alertMutex);
        monitoredDevices.push_back(deviceId);
        std::cout << "✓ Added " << deviceId << " to emergency monitoring\n";
    }

    void removeMonitoredDevice(const std::string &deviceId)
    {
        std::lock_guard<std::mutex> lock(alertMutex);
        auto it = std::find(monitoredDevices.begin(), monitoredDevices.end(), deviceId);
        if (it != monitoredDevices.end())
        {
            monitoredDevices.erase(it);
            std::cout << "✗ Removed " << deviceId << " from emergency monitoring\n";
        }
    }

    void startEmergencyService()
    {
        network.setMessageHandler([this](const NetworkMessage &msg)
                                  { this->handleIncomingMessage(msg); });
        network.startServer();
        std::cout << "✓ Emergency Unit service started on port " << serverPort << std::endl;
    }

    void handleIncomingMessage(const NetworkMessage &msg)
    {
        if (msg.messageType == "EMERGENCY_ALERT")
        {
            processEmergencyAlert(msg.source, msg.payload);
        }
        else
        {
            std::cout << unitId << " received: " << msg.messageType << " from " << msg.source << std::endl;
        }
    }

    std::vector<std::string> getMonitoredDevices() const
    {
        return monitoredDevices;
    }

    void displayEmergencyStatus()
    {
        std::lock_guard<std::mutex> lock(alertMutex);
        std::cout << "\n=== Emergency Unit Status ===\n";
        std::cout << "Monitored Devices: " << monitoredDevices.size() << "\n";
        for (const auto &device : monitoredDevices)
        {
            std::cout << "  - " << device << "\n";
        }
    }
};

#endif