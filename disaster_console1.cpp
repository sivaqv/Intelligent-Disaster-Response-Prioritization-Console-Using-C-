#include <iostream>
#include <string>
#include <vector>
#include <queue>
#include <iomanip>
#include <chrono>
#include <ctime>
#include <algorithm>
#include <map>

// ==========================================
// MAP & GEOGRAPHIC DATA STRUCTURES
// ==========================================

struct MapSector {
    std::string zoneCode;     // e.g., "A1", "C3"
    std::string sectorName;   // e.g., "Downtown Sector A"
    std::string riskProfile;  // e.g., "Chemical Depot", "Residential"
    int baseRisk;             // 1-10 default risk factor
};

struct Resources {
    int ambulances = 5;
    int fireTrucks = 3;
    int rescueTeams = 3;

    void reset() {
        ambulances = 5;
        fireTrucks = 3;
        rescueTeams = 3;
    }
};

struct Incident {
    int id;
    std::string disasterType;
    std::string location;     // Sector name + Zone code
    std::string zoneCode;
    int casualties;
    int damageLevel;          // 1 - 10
    int riskFactor;           // 1 - 10
    double priorityScore;
    std::string reportedTime;
    std::string status;       // "PENDING QUEUE", "PROCESSING", "RESOLVED"
    
    int allocatedAmbulances = 0;
    int allocatedFire = 0;
    int allocatedRescue = 0;

    bool operator<(const Incident& other) const {
        return priorityScore < other.priorityScore;
    }
};

std::string getCurrentTime() {
    auto now = std::chrono::system_clock::now();
    std::time_t now_c = std::chrono::system_clock::to_time_t(now);
    char buf[100];
    std::strftime(buf, sizeof(buf), "%H:%M:%S", std::localtime(&now_c));
    return std::string(buf);
}

// ==========================================
// MODULE 2: SEVERITY ASSESSMENT ENGINE
// ==========================================
class SeverityAssessmentEngine {
public:
    static double calculatePriority(const std::string& type, int casualties, int damage, int risk) {
        double typeMultiplier = 1.0;
        if (type == "Fire") typeMultiplier = 1.3;
        else if (type == "Earthquake") typeMultiplier = 1.5;
        else if (type == "Flood") typeMultiplier = 1.2;
        else if (type == "Industrial Hazard") typeMultiplier = 1.6;

        return ((casualties * 10.0) + (damage * 4.0) + (risk * 5.0)) * typeMultiplier;
    }
};

// ==========================================
// MODULE 3: DISPATCH DECISION ENGINE
// ==========================================
class DispatchDecisionEngine {
private:
    Resources availableResources;
    std::priority_queue<Incident> incidentQueue;
    std::vector<Incident> allOccurredIncidents;
    std::vector<Incident> processingIncidents;
    std::vector<std::string> dispatchLogs;
    std::map<std::string, MapSector> cityMap;
    int nextIncidentId = 1;

public:
    DispatchDecisionEngine() {
        dispatchLogs.push_back("[" + getCurrentTime() + "] System initialized.");
        initializeCityMap();
    }

    void initializeCityMap() {
        cityMap["A1"] = {"A1", "Port District", "High Hazard Fuel Terminal", 9};
        cityMap["A2"] = {"A2", "Old Town", "Dense Wooden Housing", 7};
        cityMap["A3"] = {"A3", "Metro Center", "Commercial High-Rise", 6};
        cityMap["B1"] = {"B1", "North Industrial", "Chemical Refining Zone", 10};
        cityMap["B2"] = {"B2", "Central Square", "Public Transit Hub", 8};
        cityMap["B3"] = {"B3", "Suburbs West", "Low-density Residential", 3};
        cityMap["C1"] = {"C1", "Tech Park", "Data & Energy Center", 5};
        cityMap["C2"] = {"C2", "East River Basin", "Flood Risk Zone", 8};
        cityMap["C3"] = {"C3", "Medical District", "Hospitals & Care Centers", 9};
    }

    const std::map<std::string, MapSector>& getCityMap() const {
        return cityMap;
    }

    bool isZoneActive(const std::string& zone) const {
        for (const auto& inc : allOccurredIncidents) {
            if (inc.zoneCode == zone && inc.status != "RESOLVED") return true;
        }
        return false;
    }

    void renderMap() const {
        std::cout << "\n================ [ CITY INCIDENT INTERACTIVE MAP ] ================\n";
        std::cout << "    [1] Port / Ind.       [2] Core / Transit      [3] Residential / Med\n";
        std::cout << "--------------------------------------------------------------------\n";
        
        std::vector<std::string> rows = {"A", "B", "C"};
        for (const auto& r : rows) {
            std::cout << " " << r << "  ";
            for (int c = 1; c <= 3; ++c) {
                std::string code = r + std::to_string(c);
                bool active = isZoneActive(code);
                if (active) {
                    std::cout << "[" << code << ": !!ALERT!!]  ";
                } else {
                    std::cout << "[" << code << ":  CLEAR  ]  ";
                }
            }
            std::cout << "\n";
        }
        std::cout << "====================================================================\n";
    }

    // Module 1: Add via Map Tap / Zone Detection
    void registerMapIncident(const std::string& zoneCode, const std::string& type, int casualties, int damage) {
        if (cityMap.find(zoneCode) == cityMap.end()) {
            std::cout << "\n[!] Error: Invalid Map Zone Code.\n";
            return;
        }

        MapSector sector = cityMap[zoneCode];
        int computedRisk = sector.baseRisk; // Auto-derived from zone profile
        double score = SeverityAssessmentEngine::calculatePriority(type, casualties, damage, computedRisk);

        Incident inc = {
            nextIncidentId++,
            type,
            sector.sectorName + " (" + sector.riskProfile + ")",
            zoneCode,
            casualties,
            damage,
            computedRisk,
            score,
            getCurrentTime(),
            "PENDING QUEUE",
            0, 0, 0
        };

        incidentQueue.push(inc);
        allOccurredIncidents.push_back(inc);

        dispatchLogs.push_back("[" + getCurrentTime() + "] Map Tap Alert registered at Zone " + zoneCode + 
                               " (" + sector.sectorName + ") | Score: " + std::to_string((int)inc.priorityScore));
    }

    void processNextDispatch() {
        if (incidentQueue.empty()) {
            std::cout << "\n[!] No active incidents pending in queue to dispatch.\n";
            return;
        }

        Incident top = incidentQueue.top();
        incidentQueue.pop();

        int reqAmbulances = std::max(1, (top.casualties + 1) / 2);
        int reqFireTrucks = (top.disasterType == "Fire" || top.disasterType == "Industrial Hazard") ? std::max(1, top.damageLevel / 3) : 0;
        int reqRescue = std::max(1, (top.damageLevel + top.riskFactor) / 4);

        int allocatedAmbulances = std::min(availableResources.ambulances, reqAmbulances);
        int allocatedFire = std::min(availableResources.fireTrucks, reqFireTrucks);
        int allocatedRescue = std::min(availableResources.rescueTeams, reqRescue);

        availableResources.ambulances -= allocatedAmbulances;
        availableResources.fireTrucks -= allocatedFire;
        availableResources.rescueTeams -= allocatedRescue;

        top.status = "PROCESSING";
        top.allocatedAmbulances = allocatedAmbulances;
        top.allocatedFire = allocatedFire;
        top.allocatedRescue = allocatedRescue;
        
        processingIncidents.push_back(top);

        for (auto& inc : allOccurredIncidents) {
            if (inc.id == top.id) {
                inc.status = "PROCESSING";
                inc.allocatedAmbulances = allocatedAmbulances;
                inc.allocatedFire = allocatedFire;
                inc.allocatedRescue = allocatedRescue;
                break;
            }
        }

        dispatchLogs.push_back("[" + getCurrentTime() + "] Dispatched to Zone " + top.zoneCode + " (" + top.location + ")");

        std::cout << "\n>>> DISPATCH SUCCESSFUL: UNIT EN ROUTE <<<\n";
        std::cout << "Target Zone: " << top.zoneCode << " - " << top.location << "\n";
        std::cout << "Priority Score: " << std::fixed << std::setprecision(1) << top.priorityScore << "\n";
        std::cout << "Resources Deployed: [" << allocatedAmbulances << " Amb, " 
                  << allocatedFire << " Fire, " << allocatedRescue << " Rescue]\n";
    }

    void viewProcessingIncidents() const {
        std::cout << "\n================ CURRENTLY PROCESSING / DISPATCHED INCIDENTS ================\n";
        if (processingIncidents.empty()) {
            std::cout << "  No active field operations in progress.\n";
        } else {
            std::cout << std::left << std::setw(5) << "ID"
                      << std::setw(8) << "Zone"
                      << std::setw(18) << "Disaster"
                      << std::setw(12) << "Status"
                      << "Deployed Resources\n";
            std::cout << "-----------------------------------------------------------------------------\n";
            for (const auto& inc : processingIncidents) {
                std::cout << std::left << std::setw(5) << inc.id
                          << std::setw(8) << inc.zoneCode
                          << std::setw(18) << inc.disasterType
                          << std::setw(12) << inc.status
                          << "[" << inc.allocatedAmbulances << " Amb, "
                          << inc.allocatedFire << " Fire, "
                          << inc.allocatedRescue << " Rescue]\n";
            }
        }
        std::cout << "=============================================================================\n";
    }

    void viewAllOccurredIncidents() const {
        std::cout << "\n================ ALL INCIDENTS THAT HAVE OCCURRED ================\n";
        if (allOccurredIncidents.empty()) {
            std::cout << "  No incident records found.\n";
        } else {
            std::cout << std::left << std::setw(5) << "ID"
                      << std::setw(10) << "Time"
                      << std::setw(8) << "Zone"
                      << std::setw(16) << "Disaster"
                      << std::setw(8) << "Cas."
                      << std::setw(10) << "Score"
                      << "Status\n";
            std::cout << "------------------------------------------------------------------\n";
            for (const auto& inc : allOccurredIncidents) {
                std::cout << std::left << std::setw(5) << inc.id
                          << std::setw(10) << inc.reportedTime
                          << std::setw(8) << inc.zoneCode
                          << std::setw(16) << inc.disasterType
                          << std::setw(8) << inc.casualties
                          << std::setw(10) << std::fixed << std::setprecision(1) << inc.priorityScore
                          << inc.status << "\n";
            }
        }
        std::cout << "==================================================================\n";
    }

    void setResources(int amb, int fire, int rescue) {
        availableResources.ambulances = amb;
        availableResources.fireTrucks = fire;
        availableResources.rescueTeams = rescue;
    }

    void resetResources() {
        availableResources.reset();
    }

    void renderDashboard() const {
        std::cout << "\n========================================================================================\n";
        std::cout << "                 INTELLIGENT DISASTER RESPONSE CONSOLE (MAP INTEGRATED)                  \n";
        std::cout << "========================================================================================\n";

        std::cout << "[RESOURCE STATUS]  | Ambulances: " << availableResources.ambulances
                  << " | Fire Trucks: " << availableResources.fireTrucks
                  << " | Rescue Teams: " << availableResources.rescueTeams << "\n";
        std::cout << "----------------------------------------------------------------------------------------\n";

        std::cout << "[PENDING DISPATCH QUEUE] Waiting: " << incidentQueue.size() 
                  << " | Processing: " << processingIncidents.size() 
                  << " | Total Logged: " << allOccurredIncidents.size() << "\n";

        if (!incidentQueue.empty()) {
            std::priority_queue<Incident> tempQueue = incidentQueue;
            std::cout << std::left << std::setw(5) << "ID"
                      << std::setw(8) << "Zone"
                      << std::setw(16) << "Disaster"
                      << std::setw(28) << "Location Profile"
                      << std::setw(8) << "Cas."
                      << std::setw(8) << "Score" << "\n";
            while (!tempQueue.empty()) {
                Incident inc = tempQueue.top();
                tempQueue.pop();
                std::cout << std::left << std::setw(5) << inc.id
                          << std::setw(8) << inc.zoneCode
                          << std::setw(16) << inc.disasterType
                          << std::setw(28) << inc.location.substr(0, 26)
                          << std::setw(8) << inc.casualties
                          << std::setw(8) << std::fixed << std::setprecision(1) << inc.priorityScore << "\n";
            }
        }
        std::cout << "----------------------------------------------------------------------------------------\n";

        std::cout << "[RECENT DISPATCH LOGS]\n";
        int start = std::max(0, (int)dispatchLogs.size() - 4);
        for (size_t i = start; i < dispatchLogs.size(); ++i) {
            std::cout << "  " << dispatchLogs[i] << "\n";
        }
        std::cout << "========================================================================================\n";
    }
};

// ==========================================
// MODULE 1: MAP-BASED INCIDENT INTAKE
// ==========================================
void handleMapTapIntake(DispatchDecisionEngine& engine) {
    engine.renderMap();
    std::cout << "\n--- [MAP TAP / ZONE INTAKE] ---\n";
    std::cout << "Available Zones: A1, A2, A3, B1, B2, B3, C1, C2, C3\n";
    std::cout << "Tap / Enter Zone Code on the Map: ";
    std::string zone;
    std::cin >> zone;

    // Convert to uppercase
    for (auto &c : zone) c = toupper(c);

    auto cityMap = engine.getCityMap();
    if (cityMap.find(zone) == cityMap.end()) {
        std::cout << "[!] Invalid Zone Code selected. Aborting.\n";
        return;
    }

    std::cout << "-> Detected Sector: " << cityMap[zone].sectorName << " (" << cityMap[zone].riskProfile << ")\n";
    std::cout << "-> Base Zone Risk Factor Auto-Assigned: " << cityMap[zone].baseRisk << "/10\n\n";

    std::cout << "Select Disaster Type:\n1. Fire\n2. Earthquake\n3. Flood\n4. Industrial Hazard\nChoice (1-4): ";
    int typeChoice;
    std::cin >> typeChoice;
    std::string disasterType = "Fire";
    if (typeChoice == 2) disasterType = "Earthquake";
    else if (typeChoice == 3) disasterType = "Flood";
    else if (typeChoice == 4) disasterType = "Industrial Hazard";

    std::cout << "Enter Estimated Casualties count: ";
    int casualties;
    std::cin >> casualties;

    std::cout << "Enter Estimated Damage Level (1-10): ";
    int damage;
    std::cin >> damage;
    damage = std::clamp(damage, 1, 10);

    engine.registerMapIncident(zone, disasterType, casualties, damage);
    std::cout << "\n[✓] Zone Incident reported automatically with map profile telemetry!\n";
}

// ==========================================
// MAIN DRIVER
// ==========================================
int main() {
    DispatchDecisionEngine engine;
    int option = 0;

    while (true) {
        engine.renderDashboard();

        std::cout << "\nSelect an Action:\n";
        std::cout << "1. Tap Map & Auto-Report Incident (Map-Based Module 1)\n";
        std::cout << "2. View Interactive City Map\n";
        std::cout << "3. Process Next Dispatch (Module 3 Engine)\n";
        std::cout << "4. View Currently Processing Incidents\n";
        std::cout << "5. View All Occurred Incidents History\n";
        std::cout << "6. Set / Reset Resources\n";
        std::cout << "7. Exit\n";
        std::cout << "Enter Choice (1-7): ";
        
        if (!(std::cin >> option)) {
            std::cin.clear();
            std::cin.ignore(10000, '\n');
            continue;
        }

        if (option == 1) {
            handleMapTapIntake(engine);
        } else if (option == 2) {
            engine.renderMap();
        } else if (option == 3) {
            engine.processNextDispatch();
        } else if (option == 4) {
            engine.viewProcessingIncidents();
        } else if (option == 5) {
            engine.viewAllOccurredIncidents();
        } else if (option == 6) {
            int subOpt;
            std::cout << "1. Set Manual Resources\n2. Reset Defaults\nChoice: ";
            std::cin >> subOpt;
            if (subOpt == 1) {
                int a, f, r;
                std::cout << "Ambulances: "; std::cin >> a;
                std::cout << "Fire Trucks: "; std::cin >> f;
                std::cout << "Rescue Teams: "; std::cin >> r;
                engine.setResources(a, f, r);
            } else {
                engine.resetResources();
            }
        } else if (option == 7) {
            std::cout << "\nTerminating Disaster Response Console. Goodbye!\n";
            break;
        }

        std::cout << "\nPress Enter to continue...";
        std::cin.ignore();
        std::cin.get();
    }

    return 0;
}