#include "trusted_authority.h"
#include "medical_device.h"
#include "emergency_unit.h"
#include "application_server.h"
#include "subscriber_server.h"
#include <thread>
#include <chrono>
#include <iostream>

int main()
{
    std::cout << "=== IoMT Platform Simulation Started ===\n"
              << std::endl;

    TrustedAuthority authority("TA_001", 8000);
    EmergencyUnit emergencyUnit("EU_001", 8001);
    ApplicationServer appServer("AS_001", 8002);
    SubscriberServer subServer("SS_001", 8003);

    MedicalDevice device1("MD_Z1_001", "Zone1", "heart_monitor", 9001);
    MedicalDevice device2("MD_Z2_001", "Zone2", "glucose_meter", 9002);
    MedicalDevice device3("MD_Z3_001", "Zone3", "blood_pressure", 9003);
    MedicalDevice device4("MD_Z1_002", "Zone1", "oxygen_sensor", 9004);

    std::cout << "\n--- Starting IoMT Services ---\n";
    authority.startAuthorityService();
    emergencyUnit.startEmergencyService();
    appServer.startApplicationService();
    subServer.startSubscriberService();

    std::this_thread::sleep_for(std::chrono::seconds(2));

    std::cout << "\n--- Device Registration ---\n";
    authority.registerMedicalDevice("MD_Z1_001", "Zone1", "heart_monitor");
    authority.registerMedicalDevice("MD_Z2_001", "Zone2", "glucose_meter");
    authority.registerMedicalDevice("MD_Z3_001", "Zone3", "blood_pressure");
    authority.registerMedicalDevice("MD_Z1_002", "Zone1", "oxygen_sensor");

    authority.assignZoneManager("Zone1", "ZM_001");
    authority.assignZoneManager("Zone2", "ZM_002");
    authority.assignZoneManager("Zone3", "ZM_003");

    std::cout << "\n--- Starting Medical Devices ---\n";
    device1.startDeviceService();
    device2.startDeviceService();
    device3.startDeviceService();
    device4.startDeviceService();

    std::this_thread::sleep_for(std::chrono::seconds(1));

    std::cout << "\n--- Subscriber Registration ---\n";
    subServer.registerSubscriber("DR_SMITH", "doctor", "high");
    subServer.registerSubscriber("NURSE_JONES", "nurse", "medium");
    subServer.registerSubscriber("RESEARCHER_WANG", "researcher", "low");

    subServer.addDeviceAuthorization("DR_SMITH", "MD_Z1_001");
    subServer.addDeviceAuthorization("DR_SMITH", "MD_Z2_001");
    subServer.addDeviceAuthorization("NURSE_JONES", "MD_Z1_001");
    subServer.addDeviceAuthorization("RESEARCHER_WANG", "MD_Z3_001");

    std::cout << "\n--- Emergency Monitoring Setup ---\n";
    emergencyUnit.addMonitoredDevice("MD_Z1_001");
    emergencyUnit.addMonitoredDevice("MD_Z2_001");
    emergencyUnit.addMonitoredDevice("MD_Z3_001");

    std::cout << "\n--- Initial System Status ---\n";
    authority.displayAuthorityStatus();
    emergencyUnit.displayEmergencyStatus();
    appServer.displayServerStatus();
    subServer.displaySubscriberInfo();

    std::cout << "\n--- Simulating Medical Data Transmission ---\n";
    for (int i = 0; i < 5; ++i)
    {
        std::cout << "\n--- Cycle " << (i + 1) << " ---\n";

        device1.sendMedicalData("127.0.0.1", 8002);
        device2.sendMedicalData("127.0.0.1", 8002);
        device3.sendMedicalData("127.0.0.1", 8002);
        device4.sendMedicalData("127.0.0.1", 8002);

        if (i == 2)
        {
            std::cout << "\n--- Emergency Alert Simulation ---\n";
            std::string alertData = device1.generateEmergencyAlert();
            emergencyUnit.processEmergencyAlert("MD_Z1_001", alertData);
        }

        std::this_thread::sleep_for(std::chrono::seconds(3));
    }

    std::cout << "\n--- Demonstrating Device Revocation ---\n";
    authority.revokeMedicalDevice("MD_Z1_002");

    std::cout << "\n--- Testing Revoked Device ---\n";
    device4.sendMedicalData("127.0.0.1", 8002);

    std::cout << "\n--- Final System Status ---\n";
    authority.displayAuthorityStatus();
    std::cout << "Total records in Application Server: " << appServer.getTotalRecords() << std::endl;
    std::cout << "Total subscribers: " << subServer.getTotalSubscribers() << std::endl;

    std::cout << "\n=== IoMT Platform Simulation Completed ===\n";

    std::cout << "Press Enter to exit...";
    std::cin.get();

    return 0;
}