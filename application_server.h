#ifndef APPLICATION_SERVER_H
#define APPLICATION_SERVER_H

#include "iomt_platform.h"
#include <sstream>

struct PatientData
{
    std::string patientId;
    std::string deviceId;
    std::string metricType;
    double value;
    std::string timestamp;
    std::string zone;
};

class ApplicationServer
{
private:
    std::string serverId;
    std::map<std::string, std::vector<PatientData>> patientDatabase;
    std::map<std::string, std::string> deviceToPatientMap;
    std::mutex databaseMutex;
    NetworkInterface network;
    int serverPort;

public:
    ApplicationServer(const std::string &id, int port)
        : serverId(id), serverPort(port), network(id, port)
    {
        // Initialize some device-to-patient mappings
        deviceToPatientMap["MD_Z1_001"] = "PATIENT_001";
        deviceToPatientMap["MD_Z2_001"] = "PATIENT_002";
        deviceToPatientMap["MD_Z3_001"] = "PATIENT_003";
        deviceToPatientMap["MD_Z1_002"] = "PATIENT_004";
    }

    // Data Management
    bool storeMedicalData(const std::string &deviceId, const std::string &metricType,
                          double value, const std::string &zone)
    {
        std::lock_guard<std::mutex> lock(databaseMutex);

        std::string patientId = deviceToPatientMap[deviceId];
        if (patientId.empty())
        {
            patientId = "UNKNOWN_PATIENT";
        }

        PatientData data;
        data.patientId = patientId;
        data.deviceId = deviceId;
        data.metricType = metricType;
        data.value = value;
        data.timestamp = std::to_string(std::chrono::system_clock::now().time_since_epoch().count());
        data.zone = zone;

        patientDatabase[patientId].push_back(data);
        return true;
    }

    std::vector<PatientData> getPatientData(const std::string &patientId)
    {
        std::lock_guard<std::mutex> lock(databaseMutex);
        return patientDatabase[patientId];
    }

    // Network Communication
    void startApplicationService()
    {
        network.setMessageHandler([this](const NetworkMessage &msg)
                                  { this->handleIncomingMessage(msg); });
        network.startServer();
        std::cout << "✓ Application Server service started on port " << serverPort << std::endl;
    }

    void handleIncomingMessage(const NetworkMessage &msg)
    {
        if (msg.messageType == "MEDICAL_DATA")
        {
            // Parse and store medical data
            std::string data = msg.payload;
            // Simple parsing - in real implementation, use JSON parser
            if (data.find('{') != std::string::npos && data.find('}') != std::string::npos)
            {
                // Extract device ID, zone, metric, value from the data
                // This is a simplified parsing
                std::cout << "✓ Application Server stored data from " << msg.source << std::endl;

                // Simulate storing the data
                std::random_device rd;
                std::mt19937 gen(rd());
                std::uniform_real_distribution<> dis(60.0, 180.0);

                storeMedicalData(msg.source, "heart_rate", dis(gen), "Zone1");
            }
        }
        else
        {
            std::cout << serverId << " received: " << msg.messageType << " from " << msg.source << std::endl;
        }
    }

    // Utility
    void displayServerStatus()
    {
        std::lock_guard<std::mutex> lock(databaseMutex);
        std::cout << "\n=== Application Server Status ===\n";
        std::cout << "Total Patients: " << patientDatabase.size() << "\n";
        std::cout << "Total Records: " << getTotalRecords() << "\n";

        for (const auto &patient : patientDatabase)
        {
            std::cout << "  - " << patient.first << ": " << patient.second.size() << " records\n";
        }
    }

    size_t getTotalRecords() const
    {
        size_t total = 0;
        for (const auto &patient : patientDatabase)
        {
            total += patient.second.size();
        }
        return total;
    }
};

#endif