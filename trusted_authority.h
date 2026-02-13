#ifndef TRUSTED_AUTHORITY_H
#define TRUSTED_AUTHORITY_H

#include "iomt_platform.h"

class TrustedAuthority
{
private:
    std::string authorityId;
    std::map<std::string, std::string> deviceCertificates;
    std::map<std::string, std::string> revokedDevices;
    std::map<std::string, std::string> zoneManagers;
    std::mutex databaseMutex;
    NetworkInterface network;
    int serverPort;

public:
    TrustedAuthority(const std::string &id, int port)
        : authorityId(id), network(id, port), serverPort(port) {}

    bool registerMedicalDevice(const std::string &deviceId, const std::string &zone,
                               const std::string &deviceType)
    {
        std::lock_guard<std::mutex> lock(databaseMutex);

        if (deviceCertificates.find(deviceId) != deviceCertificates.end())
        {
            std::cout << "Device " << deviceId << " is already registered!\n";
            return false;
        }

        std::string certificate = generateDeviceCertificate(deviceId);
        deviceCertificates[deviceId] = certificate;
        std::cout << "✓ Device " << deviceId << " registered in " << zone
                  << " as " << deviceType << std::endl;
        return true;
    }

    bool revokeMedicalDevice(const std::string &deviceId)
    {
        std::lock_guard<std::mutex> lock(databaseMutex);

        if (deviceCertificates.find(deviceId) == deviceCertificates.end())
        {
            std::cout << "Device " << deviceId << " not found!\n";
            return false;
        }

        revokedDevices[deviceId] = deviceCertificates[deviceId];
        deviceCertificates.erase(deviceId);
        std::cout << "✗ Device " << deviceId << " revoked!\n";
        return true;
    }

    std::string generateDeviceCertificate(const std::string &deviceId)
    {
        return "CERT_" + deviceId + "_" + std::to_string(std::chrono::system_clock::now().time_since_epoch().count());
    }

    bool assignZoneManager(const std::string &zone, const std::string &managerId)
    {
        zoneManagers[zone] = managerId;
        std::cout << "Zone " << zone << " assigned to manager " << managerId << std::endl;
        return true;
    }

    std::string generateHash(const std::string &data)
    {
        unsigned char hash[SHA256_DIGEST_LENGTH];
        SHA256_CTX sha256;
        SHA256_Init(&sha256);
        SHA256_Update(&sha256, data.c_str(), data.size());
        SHA256_Final(hash, &sha256);

        std::string output;
        char buf[3];
        for (int i = 0; i < SHA256_DIGEST_LENGTH; i++)
        {
            snprintf(buf, sizeof(buf), "%02x", hash[i]);
            output += buf;
        }
        return output;
    }

    void startAuthorityService()
    {
        network.setMessageHandler([this](const NetworkMessage &msg)
                                  { this->handleIncomingMessage(msg); });
        network.startServer();
    }

    void handleIncomingMessage(const NetworkMessage &msg)
    {
        std::cout << authorityId << " received message from " << msg.source
                  << ": " << msg.messageType << std::endl;
    }

    void displayAuthorityStatus()
    {
        std::lock_guard<std::mutex> lock(databaseMutex);
        std::cout << "\n=== Trusted Authority Status ===\n";
        std::cout << "Registered Devices: " << deviceCertificates.size() << "\n";
        std::cout << "Revoked Devices: " << revokedDevices.size() << "\n";
        std::cout << "Active Zones: " << zoneManagers.size() << "\n";

        for (const auto &device : deviceCertificates)
        {
            std::cout << "  - " << device.first << " [ACTIVE]\n";
        }
        for (const auto &device : revokedDevices)
        {
            std::cout << "  - " << device.first << " [REVOKED]\n";
        }
    }

    std::vector<std::string> getRegisteredDevices()
    {
        std::vector<std::string> devices;
        for (const auto &device : deviceCertificates)
        {
            devices.push_back(device.first);
        }
        return devices;
    }
};

#endif