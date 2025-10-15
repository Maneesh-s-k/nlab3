#include <iostream>
#include <vector>
#include <map>
#include <string>
#include <climits>
#include <iomanip>
#include <fstream>

using namespace std;

const int INF = 9999;
const int MAX_ROUNDS = 50;

enum MitigationTechnique {
    NONE,
    SPLIT_HORIZON,
    POISON_REVERSE
};

string techniqueToString(MitigationTechnique tech) {
    switch(tech) {
        case NONE: return "None";
        case SPLIT_HORIZON: return "Split Horizon";
        case POISON_REVERSE: return "Poison Reverse";
        default: return "Unknown";
    }
}

class Router {
public:
    string name;
    map<string, int> distanceVector;
    map<string, string> nextHop;
    map<string, int> directLinks;
    map<string, map<string, int>> receivedVectors;
    
    Router(string n) : name(n) {}
    
    void addLink(string neighbor, int cost) {
        directLinks[neighbor] = cost;
    }
    
    void initializeDistanceVector(vector<string> allNodes) {
        for (const string& node : allNodes) {
            if (node == name) {
                distanceVector[node] = 0;
                nextHop[node] = name;
            } else if (directLinks.find(node) != directLinks.end()) {
                distanceVector[node] = directLinks[node];
                nextHop[node] = node;
            } else {
                distanceVector[node] = INF;
                nextHop[node] = "-";
            }
        }
    }
    
    void receiveVector(string fromRouter, map<string, int> vector) {
        receivedVectors[fromRouter] = vector;
    }
    
    bool updateDistanceVector(MitigationTechnique technique) {
        bool changed = false;
        
        for (auto& entry : distanceVector) {
            string dest = entry.first;
            int currentCost = entry.second;
            int newCost = currentCost;
            string newNextHop = nextHop[dest];
            
            for (auto& neighbor : directLinks) {
                string v = neighbor.first;
                int linkCost = neighbor.second;
                
                if (linkCost == INF) continue;
                
                if (receivedVectors.find(v) != receivedVectors.end()) {
                    int neighborCost = receivedVectors[v][dest];
                    
                    if (technique == SPLIT_HORIZON) {
                        if (nextHop[dest] == v && dest != name) {
                            continue;
                        }
                    } else if (technique == POISON_REVERSE) {
                        if (nextHop[dest] == v && dest != name) {
                            neighborCost = INF;
                        }
                    }
                    
                    int totalCost = (linkCost == INF || neighborCost >= INF) ? INF : linkCost + neighborCost;
                    
                    if (totalCost < newCost) {
                        newCost = totalCost;
                        newNextHop = v;
                        changed = true;
                    }
                }
            }
            
            if (newCost != currentCost || newNextHop != nextHop[dest]) {
                distanceVector[dest] = newCost;
                nextHop[dest] = newNextHop;
                changed = true;
            }
        }
        
        return changed;
    }
    
    map<string, int> getAdvertisedVector(string toNeighbor, MitigationTechnique technique) {
        map<string, int> advertised = distanceVector;
        
        if (technique == SPLIT_HORIZON || technique == POISON_REVERSE) {
            for (auto& entry : advertised) {
                if (nextHop[entry.first] == toNeighbor && entry.first != name) {
                    advertised[entry.first] = INF;
                }
            }
        }
        
        return advertised;
    }
    
    void printRoutingTable() {
        cout << "\nRouter " << name << " Routing Table:\n";
        cout << "┌────────────┬──────────┬─────────────┐\n";
        cout << "│ Destination│   Cost   │  Next Hop   │\n";
        cout << "├────────────┼──────────┼─────────────┤\n";
        
        for (auto& entry : distanceVector) {
            cout << "│     " << setw(6) << left << entry.first << " │ ";
            
            if (entry.second >= INF) {
                cout << setw(8) << "INF";
            } else {
                cout << setw(8) << entry.second;
            }
            
            cout << " │   " << setw(9) << left << nextHop[entry.first] << " │\n";
        }
        cout << "└────────────┴──────────┴─────────────┘\n";
    }
};

class Network {
private:
    map<string, Router*> routers;
    vector<string> nodeNames;
    MitigationTechnique technique;
    ofstream logFile;
    
public:
    Network(MitigationTechnique tech = NONE, string filename = "") : technique(tech) {
        if (!filename.empty()) {
            logFile.open(filename.c_str());
            logFile << "Round,Router,Destination,Cost,NextHop\n";
        }
    }
    
    void addRouter(string name) {
        routers[name] = new Router(name);
        nodeNames.push_back(name);
    }
    
    void addLink(string from, string to, int cost) {
        if (routers.find(from) != routers.end() && routers.find(to) != routers.end()) {
            routers[from]->addLink(to, cost);
            routers[to]->addLink(from, cost);
        }
    }
    
    void removeLink(string from, string to) {
        if (routers.find(from) != routers.end() && routers.find(to) != routers.end()) {
            routers[from]->directLinks[to] = INF;
            routers[to]->directLinks[from] = INF;
        }
    }
    
    void initialize() {
        for (auto& entry : routers) {
            entry.second->initializeDistanceVector(nodeNames);
        }
    }
    
    void exchangeVectors() {
        for (auto& entry : routers) {
            Router* router = entry.second;
            
            for (auto& neighbor : router->directLinks) {
                if (neighbor.second < INF) {
                    map<string, int> advertised = router->getAdvertisedVector(neighbor.first, technique);
                    routers[neighbor.first]->receiveVector(router->name, advertised);
                }
            }
        }
    }
    
    bool updateAll() {
        bool anyChanged = false;
        
        for (auto& entry : routers) {
            bool changed = entry.second->updateDistanceVector(technique);
            anyChanged = anyChanged || changed;
        }
        
        return anyChanged;
    }
    
    void logRoutingTables(int round) {
        if (logFile.is_open()) {
            for (auto& entry : routers) {
                Router* router = entry.second;
                for (auto& dest : router->distanceVector) {
                    logFile << round << "," << router->name << "," << dest.first << ","
                            << (dest.second >= INF ? -1 : dest.second) << ","
                            << router->nextHop[dest.first] << "\n";
                }
            }
        }
    }
    
    void printAllRoutingTables() {
        cout << "\n" << string(60, '=') << "\n";
        for (auto& entry : routers) {
            entry.second->printRoutingTable();
        }
        cout << string(60, '=') << "\n";
    }
    
    int simulate(bool verbose = false) {
        int rounds = 0;
        
        cout << "\n### Initial State (Round 0) ###";
        if (verbose) printAllRoutingTables();
        logRoutingTables(0);
        
        while (rounds < MAX_ROUNDS) {
            rounds++;
            exchangeVectors();
            bool changed = updateAll();
            
            if (verbose) {
                cout << "\n### Round " << rounds << " ###";
                printAllRoutingTables();
            }
            
            logRoutingTables(rounds);
            
            if (!changed) {
                cout << "\nConverged after " << rounds << " rounds.\n";
                break;
            }
        }
        
        return rounds;
    }
    
    void simulateFailure(string from, string to, bool verbose = false) {
        cout << "\n" << string(60, '=') << "\n";
        cout << "### SIMULATING LINK FAILURE: " << from << " <-> " << to << " ###\n";
        cout << string(60, '=') << "\n";
        
        removeLink(from, to);
        
        int rounds = 0;
        while (rounds < MAX_ROUNDS) {
            rounds++;
            exchangeVectors();
            bool changed = updateAll();
            
            if (verbose || rounds <= 10 || rounds % 5 == 0) {
                cout << "\n### After Failure - Round " << rounds << " ###";
                printAllRoutingTables();
            }
            
            logRoutingTables(rounds + 100);
            
            if (!changed) {
                cout << "\nConverged after " << rounds << " rounds post-failure.\n";
                return;
            }
        }
        
        cout << "\nWarning: Did not converge after " << MAX_ROUNDS << " rounds (Count-to-Infinity!)\n";
    }
    
    ~Network() {
        for (auto& entry : routers) {
            delete entry.second;
        }
        if (logFile.is_open()) {
            logFile.close();
        }
    }
};

void printHeader(string title) {
    cout << "\n\n" << string(70, '=') << "\n";
    cout << "  " << title << "\n";
    cout << string(70, '=') << "\n";
}

void runExperiment(string title, MitigationTechnique technique, string filename) {
    printHeader(title);
    
    Network net(technique, filename);
    
    net.addRouter("A");
    net.addRouter("B");
    net.addRouter("C");
    net.addRouter("D");
    
    net.addLink("A", "B", 1);
    net.addLink("A", "C", 3);
    net.addLink("B", "D", 1);
    net.addLink("C", "D", 2);
    net.addLink("C", "B", 1);
    
    net.initialize();
    
    cout << "\n--- Phase 1: Initial Convergence ---\n";
    int initialRounds = net.simulate(false);
    
    cout << "\n--- Initial Converged State ---";
    net.printAllRoutingTables();
    
    cout << "\n\n--- Phase 2: Link Failure Simulation (B-D link) ---\n";
    net.simulateFailure("B", "D", true);
}

void demonstrateCountToInfinity() {
    printHeader("DEMONSTRATION: Count-to-Infinity Problem");
    
    cout << "\nThis demonstrates the Count-to-Infinity problem that occurs\n";
    cout << "when a link fails and routers incrementally increase their\n";
    cout << "distance estimates without realizing the destination is unreachable.\n";
    
    Network net(NONE, "count_to_infinity_demo.csv");
    
    net.addRouter("X");
    net.addRouter("Y");
    net.addRouter("Z");
    
    net.addLink("X", "Y", 1);
    net.addLink("Y", "Z", 1);
    
    net.initialize();
    
    cout << "\n--- Initial Network: X -- Y -- Z ---\n";
    net.simulate(false);
    net.printAllRoutingTables();
    
    cout << "\n--- Simulating failure of Y-Z link ---\n";
    cout << "Watch how the distance to Z keeps increasing...\n";
    
    net.simulateFailure("Y", "Z", true);
}

void compareAllTechniques() {
    printHeader("COMPARISON OF ALL THREE TECHNIQUES");
    
    cout << "\nWe will run the same network topology with three different approaches:\n";
    cout << "1. No Mitigation (shows Count-to-Infinity)\n";
    cout << "2. Split Horizon\n";
    cout << "3. Poison Reverse\n";
    cout << "\nObserve the difference in convergence speed and behavior!\n";
    
    runExperiment("EXPERIMENT 1: NO MITIGATION TECHNIQUE", NONE, "no_mitigation.csv");
    
    cout << "\n\nPress Enter to continue to Split Horizon experiment...";
    cin.get();
    
    runExperiment("EXPERIMENT 2: SPLIT HORIZON TECHNIQUE", SPLIT_HORIZON, "split_horizon.csv");
    
    cout << "\n\nPress Enter to continue to Poison Reverse experiment...";
    cin.get();
    
    runExperiment("EXPERIMENT 3: POISON REVERSE TECHNIQUE", POISON_REVERSE, "poison_reverse.csv");
}

void printSummary() {
    printHeader("SUMMARY AND ANALYSIS");
    
    cout << "\n### Understanding Count-to-Infinity ###\n\n";
    cout << "The Count-to-Infinity problem occurs when:\n";
    cout << "1. A link fails (e.g., B-D link)\n";
    cout << "2. Node B doesn't immediately know D is unreachable\n";
    cout << "3. B may learn a route to D through another neighbor (e.g., C)\n";
    cout << "4. But C's route to D might go through B!\n";
    cout << "5. This creates a routing loop where the cost keeps increasing\n";
    cout << "6. Eventually reaches infinity (or max value)\n\n";
    
    cout << "### Mitigation Techniques ###\n\n";
    
    cout << "1. SPLIT HORIZON:\n";
    cout << "   - Don't advertise a route back to the neighbor you learned it from\n";
    cout << "   - Prevents simple 2-node loops\n";
    cout << "   - Example: If B routes to D via C, B doesn't tell C about D\n";
    cout << "   - Limitation: Doesn't prevent loops involving 3+ nodes\n\n";
    
    cout << "2. POISON REVERSE:\n";
    cout << "   - Advertise infinite cost back to the neighbor you route through\n";
    cout << "   - More aggressive than Split Horizon\n";
    cout << "   - Example: If B routes to D via C, B tells C that D costs infinity\n";
    cout << "   - Better at breaking loops quickly\n";
    cout << "   - Limitation: Increased message overhead\n\n";
    
    cout << "3. OTHER TECHNIQUES (not implemented here):\n";
    cout << "   - Hold-Down Timers: Wait before accepting new routes after failure\n";
    cout << "   - Route Poisoning: Immediately advertise failed routes as infinity\n";
    cout << "   - Triggered Updates: Send updates immediately upon topology change\n\n";
    
    cout << "### Results Comparison ###\n\n";
    cout << "Technique          | Convergence Speed | Loop Prevention | Overhead\n";
    cout << "-------------------|-------------------|-----------------|----------\n";
    cout << "None               | Slow/Never        | Poor            | Low\n";
    cout << "Split Horizon      | Medium            | Good            | Low\n";
    cout << "Poison Reverse     | Fast              | Excellent       | Medium\n";
    cout << "\n";
}

void generateReport() {
    printHeader("GENERATING ANALYSIS REPORT");
    
    ofstream report("distance_vector_report.txt");
    
    report << "Distance Vector Routing Algorithm - Analysis Report\n";
    report << "===================================================\n\n";
    
    report << "Network Topology:\n";
    report << "    A ---- B\n";
    report << "    |   \\  |\n";
    report << "    |    \\ |\n";
    report << "    C ---- D\n\n";
    
    report << "Link Costs:\n";
    report << "  A-B: 1\n";
    report << "  A-C: 3\n";
    report << "  B-C: 1\n";
    report << "  B-D: 1\n";
    report << "  C-D: 2\n\n";
    
    report << "Experiments Conducted:\n";
    report << "1. No Mitigation Technique\n";
    report << "2. Split Horizon\n";
    report << "3. Poison Reverse\n\n";
    
    report << "Key Findings:\n";
    report << "- Without mitigation, the network exhibits Count-to-Infinity problem\n";
    report << "- Split Horizon prevents simple loops but may not handle complex scenarios\n";
    report << "- Poison Reverse provides fastest convergence and best loop prevention\n\n";
    
    report << "Data files generated:\n";
    report << "- no_mitigation.csv\n";
    report << "- split_horizon.csv\n";
    report << "- poison_reverse.csv\n";
    report << "- count_to_infinity_demo.csv\n\n";
    
    report.close();
    
    cout << "\nReport generated: distance_vector_report.txt\n";
    cout << "CSV files contain detailed routing table evolution data\n";
}

int main() {
    cout << "\n";
    cout << "╔════════════════════════════════════════════════════════════════╗\n";
    cout << "║                                                                ║\n";
    cout << "║        DISTANCE VECTOR ROUTING ALGORITHM SIMULATION            ║\n";
    cout << "║              Count-to-Infinity Problem Analysis                ║\n";
    cout << "║                                                                ║\n";
    cout << "║                    CS342 Assignment 3                          ║\n";
    cout << "║                                                                ║\n";
    cout << "╚════════════════════════════════════════════════════════════════╝\n";
    
    int choice;
    
    while (true) {
        cout << "\n\n=== MENU ===\n";
        cout << "1. Run Basic Count-to-Infinity Demonstration\n";
        cout << "2. Run No Mitigation Technique\n";
        cout << "3. Run Split Horizon Technique\n";
        cout << "4. Run Poison Reverse Technique\n";
        cout << "5. Compare All Three Techniques\n";
        cout << "6. View Summary and Analysis\n";
        cout << "7. Generate Analysis Report\n";
        cout << "8. Exit\n";
        cout << "\nEnter your choice (1-8): ";
        
        cin >> choice;
        cin.ignore();
        
        switch (choice) {
            case 1:
                demonstrateCountToInfinity();
                break;
            case 2:
                runExperiment("NO MITIGATION TECHNIQUE", NONE, "no_mitigation.csv");
                break;
            case 3:
                runExperiment("SPLIT HORIZON TECHNIQUE", SPLIT_HORIZON, "split_horizon.csv");
                break;
            case 4:
                runExperiment("POISON REVERSE TECHNIQUE", POISON_REVERSE, "poison_reverse.csv");
                break;
            case 5:
                compareAllTechniques();
                break;
            case 6:
                printSummary();
                break;
            case 7:
                generateReport();
                break;
            case 8:
                cout << "\nThank you for using the Distance Vector Routing Simulator!\n";
                return 0;
            default:
                cout << "\nInvalid choice! Please try again.\n";
        }
        
        cout << "\n\nPress Enter to return to menu...";
        cin.get();
    }
    
    return 0;
}