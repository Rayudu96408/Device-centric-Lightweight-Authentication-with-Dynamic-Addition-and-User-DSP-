#ifndef MEDICAL_DEVICE_H
#define MEDICAL_DEVICE_H

#include "iomt_platform.h"

class MedicalDevice
{
private:
    std::string deviceId;
    std::string zone;
    std::string deviceType;
    std::string publicKey;
    std::string secretKey;
    bool isActive;
    bool isRegistered;
    NetworkInterface network;
    int serverPort;
    std::vector<std::string> supportedMetrics;

public:
    MedicalDevice(const std::string &id, const std::string &z,
                  const std::string &type, int port)
        : deviceId(id), zone(z), deviceType(type), isActive(true),
          isRegistered(true), network(id, port), serverPort(port)
    { // CHANGED: Set isRegistered to true

        if (type == "heart_monitor")
        {
            supportedMetrics = {"heart_rate", "ecg", "blood_pressure"};
        }
        else if (type == "glucose_meter")
        {
            supportedMetrics = {"glucose_level", "insulin_level"};
        }
        else if (type == "blood_pressure")
        {
            supportedMetrics = {"systolic", "diastolic", "pulse"};
        }
        else if (type == "oxygen_sensor")
        {
            supportedMetrics = {"oxygen_saturation", "respiratory_rate"};
        }

        generateKeys();
    }

    bool registerWithAuthority(const std::string &authorityIP, int authorityPort)
    {
        NetworkMessage msg(deviceId, "TA_001", "REGISTRATION",
                           deviceId + "|" + zone + "|" + deviceType);
        bool success = network.sendMessage(authorityIP, authorityPort, msg);
        if (success)
        {
            isRegistered = true;
            std::cout << "✓ " << deviceId << " registration request sent to authority\n";
        }
        return success;
    }

    bool sendMedicalData(const std::string &serverIP, int serverPort)
    {
        // CHANGED: Removed the registration check for simulation
        if (!isActive)
        {
            std::cout << "✗ " << deviceId << " cannot send data - device inactive\n";
            return false;
        }

        std::string medicalData = collectMedicalData();
        NetworkMessage msg(deviceId, "AS_001", "MEDICAL_DATA", medicalData);
        bool success = network.sendMessage(serverIP, serverPort, msg);

        if (success)
        {
            std::cout << "✓ " << deviceId << " sent medical data: " << medicalData << std::endl;
        }
        else
        {
            std::cout << "✗ " << deviceId << " failed to send medical data\n";
        }
        return success;
    }

    void startDeviceService()
    {
        network.setMessageHandler([this](const NetworkMessage &msg)
                                  { this->handleIncomingMessage(msg); });
        network.startServer();
        std::cout << "✓ " << deviceId << " service started on port " << serverPort << std::endl;
    }

    std::string collectMedicalData()
    {
        if (!isActive)
            return "";

        std::random_device rd;
        std::mt19937 gen(rd());
        std::uniform_int_distribution<> metricDis(0, supportedMetrics.size() - 1);

        std::string metric = supportedMetrics[metricDis(gen)];
        double value = simulateMedicalReading(metric);

        std::stringstream data;
        data << "{" << deviceId << "," << zone << "," << metric << "," << value << ","
             << std::to_string(std::chrono::duration_cast<std::chrono::milliseconds>(
                                   std::chrono::system_clock::now().time_since_epoch())
                                   .count())
             << "}";

        return data.str();
    }

    std::string generateEmergencyAlert()
    {
        std::string alert = "EMERGENCY_ALERT|" + deviceId + "|CRITICAL_VALUE|" +
                            std::to_string(std::chrono::system_clock::now().time_since_epoch().count());
        std::cout << "🚨 " << deviceId << " generated emergency alert!\n";
        return alert;
    }

    void generateKeys()
    {
        std::random_device rd;
        std::mt19937 gen(rd());
        std::uniform_int_distribution<> dis(0, 15);

        const char *hex_chars = "0123456789abcdef";
        for (int i = 0; i < 32; i++)
        {
            secretKey += hex_chars[dis(gen)];
            publicKey += hex_chars[dis(gen)];
        }
    }

    void handleIncomingMessage(const NetworkMessage &msg)
    {
        std::cout << deviceId << " received: " << msg.messageType << " from " << msg.source << std::endl;
    }

    std::string getDeviceInfo() const
    {
        return "DeviceID: " + deviceId + ", Zone: " + zone + ", Type: " + deviceType +
               ", Status: " + (isActive ? "Active" : "Inactive");
    }
    std::string getDeviceId() const { return deviceId; }
    std::string getZone() const { return zone; }
    bool getIsActive() const { return isActive; }
    void setActive(bool active) { isActive = active; }

private:
    double simulateMedicalReading(const std::string &metric)
    {
        std::random_device rd;
        std::mt19937 gen(rd());

        if (metric == "heart_rate" || metric == "pulse")
        {
            std::uniform_int_distribution<> dis(60, 120);
            return dis(gen);
        }
        else if (metric == "glucose_level")
        {
            std::uniform_real_distribution<> dis(70.0, 180.0);
            return dis(gen);
        }
        else if (metric == "oxygen_saturation")
        {
            std::uniform_int_distribution<> dis(92, 100);
            return dis(gen);
        }
        else if (metric == "systolic")
        {
            std::uniform_int_distribution<> dis(110, 140);
            return dis(gen);
        }
        else if (metric == "diastolic")
        {
            std::uniform_int_distribution<> dis(70, 90);
            return dis(gen);
        }
        else
        {
            std::uniform_int_distribution<> dis(1, 100);
            return dis(gen);
        }
    }
};

#endif