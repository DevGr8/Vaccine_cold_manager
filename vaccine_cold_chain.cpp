#include <iostream>
#include <vector>
#include <queue>
#include <string>
#include <algorithm>
#include <climits>
#include <iomanip>
#include <sstream>
#include <ctime>
#include <functional>
#include <fstream>
#include <sys/stat.h>
#include <cerrno>

using namespace std;

inline bool fileExists(const string& path) {
    struct stat buffer;
    return (stat(path.c_str(), &buffer) == 0);
}

inline bool ensureDirectory(const string& path) {
    if (fileExists(path)) return true;
    if (mkdir(path.c_str(), 0755) == 0) return true;

    return (errno == EEXIST);
}

inline string trim(const string& s) {
    size_t start = s.find_first_not_of(" \t\r\n");
    if (start == string::npos) return "";
    size_t end = s.find_last_not_of(" \t\r\n");
    return s.substr(start, end - start + 1);
}

inline vector<string> splitCsv(const string& line) {
    vector<string> fields;
    string field;
    istringstream ss(line);
    while (getline(ss, field, ',')) {
        fields.push_back(trim(field));
    }
    return fields;
}

const double MIN_TEMP = 2.0;
const double MAX_TEMP = 8.0;

struct TemperatureReading {
    int sensorId;
    int facilityId;
    double temperature;
    string timestamp;

    TemperatureReading() : sensorId(0), facilityId(0), temperature(0.0) {}
    TemperatureReading(int sid, int fid, double temp, string ts)
        : sensorId(sid), facilityId(fid), temperature(temp), timestamp(ts) {}
};

struct Facility {
    int facilityId;
    string name;
    double temperatureDeviation;
    int vaccineQuantity;
    double exposureDuration;
    int importanceLevel;
    double riskScore;

    Facility() : facilityId(0), temperatureDeviation(0.0), vaccineQuantity(0),
                 exposureDuration(0.0), importanceLevel(1), riskScore(0.0) {}

    Facility(int id, string n, double dev, int qty, double dur, int imp)
        : facilityId(id), name(n), temperatureDeviation(dev),
          vaccineQuantity(qty), exposureDuration(dur), importanceLevel(imp) {
        calculateRiskScore();
    }

    void calculateRiskScore() {
        riskScore = (temperatureDeviation * 25.0) +
                    (vaccineQuantity / 100.0) +
                    (exposureDuration * 10.0) +
                    (importanceLevel * 20.0);
    }
};

struct VaccineBatch {
    string batchId;
    string vaccineName;
    int facilityId;
    double storageTemp;
    string expirationDate;
    string shipmentDate;
    int quantity;

    VaccineBatch() : facilityId(0), storageTemp(0.0), quantity(0) {}
    VaccineBatch(string bid, string vname, int fid, double temp,
                 string expDate, string shipDate, int qty)
        : batchId(bid), vaccineName(vname), facilityId(fid),
          storageTemp(temp), expirationDate(expDate),
          shipmentDate(shipDate), quantity(qty) {}
};

struct Edge {
    int destination;
    double travelTime;

    Edge(int dest, double time) : destination(dest), travelTime(time) {}
};

struct Alert {
    int alertId;
    int facilityId;
    string facilityName;
    string severity;
    string message;
    string timestamp;

    Alert() : alertId(0), facilityId(0) {}
    Alert(int aid, int fid, string fname, string sev, string msg, string ts)
        : alertId(aid), facilityId(fid), facilityName(fname),
          severity(sev), message(msg), timestamp(ts) {}
};

class SensorQueue {
private:
    static const int MAX_SIZE = 10000;
    TemperatureReading data[MAX_SIZE];
    int frontIdx;
    int rearIdx;
    int count;

public:
    SensorQueue() : frontIdx(0), rearIdx(-1), count(0) {}

    void enqueue(const TemperatureReading& reading) {
        if (count >= MAX_SIZE) {
            cout << "  [WARNING] Sensor queue is full. Oldest reading discarded.\n";
            dequeue();
        }
        rearIdx = (rearIdx + 1) % MAX_SIZE;
        data[rearIdx] = reading;
        count++;
    }

    TemperatureReading dequeue() {
        if (isEmpty()) {
            cerr << "  [ERROR] Queue underflow - no readings to process.\n";
            return TemperatureReading();
        }
        TemperatureReading reading = data[frontIdx];
        frontIdx = (frontIdx + 1) % MAX_SIZE;
        count--;
        return reading;
    }

    TemperatureReading peek() const {
        if (isEmpty()) {
            cerr << "  [ERROR] Queue is empty.\n";
            return TemperatureReading();
        }
        return data[frontIdx];
    }

    bool isEmpty() const { return count == 0; }
    int size() const { return count; }

    vector<Alert> processReadings(const vector<Facility>& facilities) {
        vector<Alert> alerts;
        int alertIdCounter = 1;
        cout << "\n  Processing " << count << " sensor readings from queue...\n";

        while (!isEmpty()) {
            TemperatureReading reading = dequeue();

            if (reading.temperature < MIN_TEMP || reading.temperature > MAX_TEMP) {
                string severity;
                double deviation = 0.0;

                if (reading.temperature < MIN_TEMP) {
                    deviation = MIN_TEMP - reading.temperature;
                } else {
                    deviation = reading.temperature - MAX_TEMP;
                }

                if (deviation >= 5.0) {
                    severity = "CRITICAL";
                } else if (deviation >= 3.0) {
                    severity = "HIGH";
                } else if (deviation >= 1.5) {
                    severity = "MEDIUM";
                } else {
                    severity = "LOW";
                }

                string facilityName = "Unknown";
                for (const auto& f : facilities) {
                    if (f.facilityId == reading.facilityId) {
                        facilityName = f.name;
                        break;
                    }
                }

                ostringstream msg;
                msg << "Temperature violation at Facility " << reading.facilityId
                    << ": " << fixed << setprecision(1) << reading.temperature
                    << " C (deviation: " << deviation << " C)";

                alerts.emplace_back(alertIdCounter++, reading.facilityId,
                                    facilityName, severity, msg.str(),
                                    reading.timestamp);
            }
        }

        if (alerts.empty()) {
            cout << "  All readings within safe temperature range. No alerts generated.\n";
        } else {
            cout << "  Generated " << alerts.size() << " alert(s) from sensor data.\n";
        }

        return alerts;
    }

    void display(int maxShow = 10) const {
        if (isEmpty()) {
            cout << "  Sensor queue is empty.\n";
            return;
        }
        int shown = 0;
        int idx = frontIdx;
        cout << "  Sensor Queue (showing up to " << maxShow << " of " << count << " readings):\n";
        cout << "  " << left << setw(10) << "SensorID" << setw(12) << "FacilityID"
             << setw(14) << "Temp (C)" << "Timestamp\n";
        cout << "  " << string(56, '-') << "\n";
        while (shown < count && shown < maxShow) {
            const auto& r = data[idx];
            cout << "  " << left << setw(10) << r.sensorId
                 << setw(12) << r.facilityId
                 << setw(14) << fixed << setprecision(2) << r.temperature
                 << r.timestamp << "\n";
            idx = (idx + 1) % MAX_SIZE;
            shown++;
        }
        if (count > maxShow) {
            cout << "  ... and " << (count - maxShow) << " more readings in queue.\n";
        }
    }
};

class RiskPrioritizer {
public:

    static void mergeSort(vector<Facility>& facilities, int left, int right) {
        if (left >= right) return;

        int mid = left + (right - left) / 2;
        mergeSort(facilities, left, mid);
        mergeSort(facilities, mid + 1, right);
        merge(facilities, left, mid, right);
    }

    static void merge(vector<Facility>& facilities, int left, int mid, int right) {
        int n1 = mid - left + 1;
        int n2 = right - mid;

        vector<Facility> leftArr(n1);
        vector<Facility> rightArr(n2);

        for (int i = 0; i < n1; i++)
            leftArr[i] = facilities[left + i];
        for (int j = 0; j < n2; j++)
            rightArr[j] = facilities[mid + 1 + j];

        int i = 0, j = 0, k = left;

        while (i < n1 && j < n2) {
            if (leftArr[i].riskScore >= rightArr[j].riskScore) {
                facilities[k] = leftArr[i];
                i++;
            } else {
                facilities[k] = rightArr[j];
                j++;
            }
            k++;
        }

        while (i < n1) {
            facilities[k] = leftArr[i];
            i++; k++;
        }
        while (j < n2) {
            facilities[k] = rightArr[j];
            j++; k++;
        }
    }

    static void sortByRisk(vector<Facility>& facilities) {
        if (facilities.empty()) return;
        mergeSort(facilities, 0, facilities.size() - 1);
    }

    static void displayRiskRanking(const vector<Facility>& facilities) {
        cout << "\n  +=====================================================================================================+\n";
        cout << "  | " << left << setw(5) << "Rank" << setw(6) << "ID" << setw(22) << "Facility Name"
             << setw(12) << "Dev(C)" << setw(10) << "Qty" << setw(12) << "Dur(hrs)"
             << setw(10) << "Imp" << setw(12) << "Risk Score" << "Severity\n";
        cout << "  +=====================================================================================================+\n";

        for (size_t i = 0; i < facilities.size(); i++) {
            const auto& f = facilities[i];
            string severity;
            if (f.riskScore >= 300) severity = "CRITICAL";
            else if (f.riskScore >= 200) severity = "HIGH";
            else if (f.riskScore >= 100) severity = "MEDIUM";
            else severity = "LOW";

            cout << "  | " << left << setw(5) << (i + 1)
                 << setw(6) << f.facilityId
                 << setw(22) << f.name.substr(0, 20)
                 << setw(12) << fixed << setprecision(1) << f.temperatureDeviation
                 << setw(10) << f.vaccineQuantity
                 << setw(12) << setprecision(1) << f.exposureDuration
                 << setw(10) << f.importanceLevel
                 << setw(12) << setprecision(1) << f.riskScore
                 << severity << "\n";
        }
        cout << "  +=====================================================================================================+\n";
    }
};

class VaccineBatchSearch {
public:

    static int binarySearch(const vector<VaccineBatch>& batches,
                            const string& targetBatchId) {
        int left = 0;
        int right = batches.size() - 1;

        while (left <= right) {
            int mid = left + (right - left) / 2;

            if (batches[mid].batchId == targetBatchId) {
                return mid;
            } else if (batches[mid].batchId < targetBatchId) {
                left = mid + 1;
            } else {
                right = mid - 1;
            }
        }

        return -1;
    }

    static vector<int> searchByVaccineName(const vector<VaccineBatch>& batches,
                                           const string& vaccineName) {
        vector<int> results;
        int left = 0;
        int right = batches.size() - 1;

        int foundIdx = -1;
        while (left <= right) {
            int mid = left + (right - left) / 2;
            if (batches[mid].vaccineName == vaccineName) {
                foundIdx = mid;
                break;
            } else if (batches[mid].vaccineName < vaccineName) {
                left = mid + 1;
            } else {
                right = mid - 1;
            }
        }

        if (foundIdx == -1) return results;

        results.push_back(foundIdx);
        int i = foundIdx - 1;
        while (i >= 0 && batches[i].vaccineName == vaccineName) {
            results.push_back(i);
            i--;
        }
        i = foundIdx + 1;
        while (i < (int)batches.size() && batches[i].vaccineName == vaccineName) {
            results.push_back(i);
            i++;
        }

        sort(results.begin(), results.end());
        return results;
    }

    static void displayBatch(const VaccineBatch& batch) {
        cout << "\n  +----------------------------------------------------------+\n";
        cout << "  |  Vaccine Batch Record\n";
        cout << "  +----------------------------------------------------------+\n";
        cout << "  |  Batch ID       : " << batch.batchId << "\n";
        cout << "  |  Vaccine Name   : " << batch.vaccineName << "\n";
        cout << "  |  Facility ID    : " << batch.facilityId << "\n";
        cout << "  |  Storage Temp   : " << fixed << setprecision(1)
             << batch.storageTemp << " C\n";
        cout << "  |  Expiration Date: " << batch.expirationDate << "\n";
        cout << "  |  Shipment Date  : " << batch.shipmentDate << "\n";
        cout << "  |  Quantity       : " << batch.quantity << " doses\n";
        cout << "  +----------------------------------------------------------+\n";
    }

    static void displayAllBatches(const vector<VaccineBatch>& batches) {
        cout << "\n  +=========================================================================+\n";
        cout << "  | " << left << setw(12) << "BatchID" << setw(16) << "Vaccine"
             << setw(8) << "FacID" << setw(10) << "Temp(C)" << setw(14) << "Expires"
             << setw(14) << "Shipped" << "Qty\n";
        cout << "  +=========================================================================+\n";

        for (const auto& b : batches) {
            cout << "  | " << left << setw(12) << b.batchId
                 << setw(16) << b.vaccineName.substr(0, 14)
                 << setw(8) << b.facilityId
                 << setw(10) << fixed << setprecision(1) << b.storageTemp
                 << setw(14) << b.expirationDate
                 << setw(14) << b.shipmentDate
                 << b.quantity << "\n";
        }
        cout << "  +=========================================================================+\n";
    }
};

class RouteOptimizer {
private:
    int numNodes;
    vector<vector<Edge>> adjList;
    vector<string> nodeNames;

public:
    RouteOptimizer(int nodes) : numNodes(nodes) {
        adjList.resize(nodes);
        nodeNames.resize(nodes, "Node");
    }

    void setNodeName(int node, const string& name) {
        if (node >= 0 && node < numNodes)
            nodeNames[node] = name;
    }

    void addEdge(int source, int dest, double travelTime) {
        adjList[source].emplace_back(dest, travelTime);
        adjList[dest].emplace_back(source, travelTime);
    }

    pair<vector<double>, vector<int>> dijkstra(int source) {
        vector<double> dist(numNodes, INT_MAX);
        vector<int> predecessor(numNodes, -1);
        vector<bool> visited(numNodes, false);

        priority_queue<pair<double, int>,
                       vector<pair<double, int>>,
                       greater<pair<double, int>>> minHeap;

        dist[source] = 0.0;
        minHeap.push({0.0, source});

        while (!minHeap.empty()) {
            int u = minHeap.top().second;
            minHeap.pop();

            if (visited[u]) continue;
            visited[u] = true;

            for (const Edge& edge : adjList[u]) {
                int v = edge.destination;
                double weight = edge.travelTime;

                if (!visited[v] && dist[u] + weight < dist[v]) {
                    dist[v] = dist[u] + weight;
                    predecessor[v] = u;
                    minHeap.push({dist[v], v});
                }
            }
        }

        return {dist, predecessor};
    }

    vector<int> getPath(int source, int dest, const vector<int>& predecessor) {
        vector<int> path;
        int current = dest;

        while (current != -1) {
            path.push_back(current);
            if (current == source) break;
            current = predecessor[current];
        }

        reverse(path.begin(), path.end());

        if (path.empty() || path[0] != source) {
            return {};
        }

        return path;
    }

    void findOptimalRoute(int failedFacility, const vector<int>& candidateFacilities) {
        cout << "\n  ============================================================================\n";
        cout << "  ROUTE OPTIMIZATION: Redistributing vaccines from "
             << nodeNames[failedFacility] << " (ID:" << failedFacility << ")\n";
        cout << "  ============================================================================\n";

        auto [distances, predecessors] = dijkstra(failedFacility);

        double minDist = INT_MAX;
        int bestDest = -1;

        for (int candidate : candidateFacilities) {
            if (candidate != failedFacility && distances[candidate] < minDist) {
                minDist = distances[candidate];
                bestDest = candidate;
            }
        }

        if (bestDest == -1 || minDist == INT_MAX) {
            cout << "  [CRITICAL] No reachable facility found for redistribution!\n";
            return;
        }

        cout << "\n  Shortest Routes from " << nodeNames[failedFacility] << ":\n";
        cout << "  " << left << setw(25) << "Destination" << setw(15) << "Travel (hrs)"
             << "Path\n";
        cout << "  " << string(70, '-') << "\n";

        for (int candidate : candidateFacilities) {
            if (candidate == failedFacility) continue;
            if (distances[candidate] == INT_MAX) {
                cout << "  " << left << setw(25) << nodeNames[candidate]
                     << setw(15) << "UNREACHABLE" << "-\n";
                continue;
            }

            vector<int> path = getPath(failedFacility, candidate, predecessors);
            string pathStr;
            for (size_t i = 0; i < path.size(); i++) {
                pathStr += nodeNames[path[i]];
                if (i < path.size() - 1) pathStr += " -> ";
            }

            string marker = (candidate == bestDest) ? " <-- BEST" : "";
            cout << "  " << left << setw(25) << nodeNames[candidate]
                 << setw(15) << fixed << setprecision(2) << distances[candidate]
                 << pathStr << marker << "\n";
        }

        cout << "\n  >> RECOMMENDATION: Transfer vaccines to "
             << nodeNames[bestDest] << " (Travel time: "
             << fixed << setprecision(2) << minDist << " hours)\n";

        vector<int> bestPath = getPath(failedFacility, bestDest, predecessors);
        cout << "  >> OPTIMAL ROUTE: ";
        for (size_t i = 0; i < bestPath.size(); i++) {
            cout << nodeNames[bestPath[i]];
            if (i < bestPath.size() - 1) cout << " -> ";
        }
        cout << "\n";
    }

    void displayNetwork() {
        cout << "\n  Distribution Network Graph:\n";
        cout << "  " << string(60, '=') << "\n";
        for (int i = 0; i < numNodes; i++) {
            cout << "  [" << i << "] " << nodeNames[i] << " connects to:\n";
            for (const Edge& e : adjList[i]) {
                cout << "       -> [" << e.destination << "] "
                     << nodeNames[e.destination]
                     << " (travel time: " << fixed << setprecision(1)
                     << e.travelTime << " hrs)\n";
            }
        }
    }
};

class NetworkConnectivity {
private:
    int numNodes;
    vector<vector<int>> adjList;
    vector<string> nodeNames;

public:
    NetworkConnectivity(int nodes) : numNodes(nodes) {
        adjList.resize(nodes);
        nodeNames.resize(nodes, "Node");
    }

    void setNodeName(int node, const string& name) {
        if (node >= 0 && node < numNodes)
            nodeNames[node] = name;
    }

    void addEdge(int u, int v) {
        adjList[u].push_back(v);
        adjList[v].push_back(u);
    }

    vector<int> bfs(int source, vector<bool>& visited) {
        vector<int> reachable;
        queue<int> bfsQueue;

        visited[source] = true;
        bfsQueue.push(source);

        while (!bfsQueue.empty()) {
            int current = bfsQueue.front();
            bfsQueue.pop();
            reachable.push_back(current);

            for (int neighbor : adjList[current]) {
                if (!visited[neighbor]) {
                    visited[neighbor] = true;
                    bfsQueue.push(neighbor);
                }
            }
        }

        return reachable;
    }

    void checkConnectivity() {
        cout << "\n  ============================================================================\n";
        cout << "  NETWORK CONNECTIVITY ANALYSIS (BFS)\n";
        cout << "  ============================================================================\n";

        vector<bool> visited(numNodes, false);
        vector<vector<int>> components;
        int disconnectedCount = 0;

        for (int i = 0; i < numNodes; i++) {
            if (!visited[i]) {
                vector<int> component = bfs(i, visited);
                components.push_back(component);
            }
        }

        if (components.size() == 1) {
            cout << "\n  [OK] Network is FULLY CONNECTED. All "
                 << numNodes << " facilities are reachable.\n";
            cout << "  BFS Traversal Order from " << nodeNames[0] << ":\n  ";
            for (size_t i = 0; i < components[0].size(); i++) {
                cout << nodeNames[components[0][i]];
                if (i < components[0].size() - 1) cout << " -> ";
            }
            cout << "\n";
        } else {
            cout << "\n  [ALERT] Network is DISCONNECTED! Found "
                 << components.size() << " separate components:\n";

            for (size_t c = 0; c < components.size(); c++) {
                cout << "\n  Component " << (c + 1) << " (" << components[c].size()
                     << " facilities):\n";
                for (int node : components[c]) {
                    cout << "       - [" << node << "] " << nodeNames[node] << "\n";
                }

                if (c > 0) {
                    cout << "  [WARNING] Facilities in Component " << (c + 1)
                         << " are DISCONNECTED from the main network!\n";
                    disconnectedCount += components[c].size();
                }
            }

            if (disconnectedCount > 0) {
                cout << "\n  [ACTION REQUIRED] " << disconnectedCount
                     << " facilities are not reachable from the central warehouse.\n";
                cout << "  Recommend establishing backup routes or additional connections.\n";
            }
        }

        cout << "\n  BFS Level-by-Level from Central Warehouse:\n";
        vector<bool> visitedLevels(numNodes, false);
        vector<int> currentLevel = {0};
        visitedLevels[0] = true;
        int level = 0;

        while (!currentLevel.empty()) {
            cout << "  Level " << level << ": ";
            for (int node : currentLevel) {
                cout << nodeNames[node] << " ";
            }
            cout << "\n";

            vector<int> nextLevel;
            for (int node : currentLevel) {
                for (int neighbor : adjList[node]) {
                    if (!visitedLevels[neighbor]) {
                        visitedLevels[neighbor] = true;
                        nextLevel.push_back(neighbor);
                    }
                }
            }
            currentLevel = nextLevel;
            level++;
        }
    }

    void displayNetwork() {
        cout << "\n  Distribution Network (Connectivity):\n";
        cout << "  " << string(50, '=') << "\n";
        for (int i = 0; i < numNodes; i++) {
            cout << "  [" << i << "] " << left << setw(25) << nodeNames[i] << " -> ";
            for (size_t j = 0; j < adjList[i].size(); j++) {
                cout << nodeNames[adjList[i][j]];
                if (j < adjList[i].size() - 1) cout << ", ";
            }
            cout << "\n";
        }
    }
};

class EmergencyDashboard {
public:
    static void displayAlerts(const vector<Alert>& alerts) {
        if (alerts.empty()) {
            cout << "\n  No active alerts. All systems normal.\n";
            return;
        }

        cout << "\n  +==================================================================================================+\n";
        cout << "  |                                      EMERGENCY ALERT DASHBOARD                                    |\n";
        cout << "  +==================================================================================================+\n";
        cout << "  | " << left << setw(6) << "ID" << setw(8) << "FacID" << setw(22) << "Facility"
             << setw(12) << "Severity" << "Message\n";
        cout << "  +==================================================================================================+\n";

        for (const auto& a : alerts) {
            string sevMarker;
            if (a.severity == "CRITICAL") sevMarker = " ***";
            else if (a.severity == "HIGH") sevMarker = " **";
            else if (a.severity == "MEDIUM") sevMarker = " *";
            else sevMarker = "";

            cout << "  | " << left << setw(6) << a.alertId
                 << setw(8) << a.facilityId
                 << setw(22) << a.facilityName.substr(0, 20)
                 << setw(12) << (a.severity + sevMarker)
                 << a.message.substr(0, 50) << "\n";
        }
        cout << "  +==================================================================================================+\n";

        int critical = 0, high = 0, medium = 0, low = 0;
        for (const auto& a : alerts) {
            if (a.severity == "CRITICAL") critical++;
            else if (a.severity == "HIGH") high++;
            else if (a.severity == "MEDIUM") medium++;
            else low++;
        }

        cout << "\n  Alert Summary: CRITICAL: " << critical << " | HIGH: " << high
             << " | MEDIUM: " << medium << " | LOW: " << low << "\n";
    }

    static void displaySystemOverview(int totalFacilities, int totalSensors,
                                       int totalBatches, int totalAlerts) {
        cout << "\n  +==================================================================+\n";
        cout << "  |              GLOBAL VACCINE COLD CHAIN MONITORING SYSTEM         |\n";
        cout << "  |                      SYSTEM STATUS OVERVIEW                     |\n";
        cout << "  +==================================================================+\n";
        cout << "  |  Total Facilities Monitored : " << totalFacilities << "\n";
        cout << "  |  Active Temperature Sensors : " << totalSensors << "\n";
        cout << "  |  Vaccine Batches Tracked    : " << totalBatches << "\n";
        cout << "  |  Active Alerts              : " << totalAlerts << "\n";
        cout << "  |  Safe Temperature Range     : " << MIN_TEMP << " C - " << MAX_TEMP << " C\n";
        cout << "  +==================================================================+\n";
    }
};

class DataStore {
public:
    static constexpr const char* DATA_DIR        = "data";
    static constexpr const char* FACILITIES_FILE = "data/facilities.csv";
    static constexpr const char* BATCHES_FILE    = "data/batches.csv";
    static constexpr const char* SENSORS_FILE    = "data/sensors.csv";
    static constexpr const char* NODES_FILE      = "data/network_nodes.csv";
    static constexpr const char* EDGES_FILE      = "data/network_edges.csv";
    static constexpr const char* ALERTS_FILE     = "data/alerts.csv";

    static void initialize() {
        ensureDirectory(DATA_DIR);

        const char* required[] = {
            FACILITIES_FILE, BATCHES_FILE, SENSORS_FILE,
            NODES_FILE, EDGES_FILE
        };
        bool anyMissing = false;
        for (const char* f : required) {
            if (!fileExists(f)) {
                if (!anyMissing) {
                    cout << "\n  [DATA] WARNING: Some required data files are missing.\n";
                    anyMissing = true;
                }
                cout << "           - missing: " << f << "\n";
            }
        }
        if (anyMissing) {
            cout << "\n  To obtain sample data, extract the bundled sample_data.zip\n"
                 << "  into the ./data directory (it should already exist).\n"
                 << "  Alternatively, supply your own CSV files using the schema\n"
                 << "  documented at the top of vaccine_cold_chain.cpp.\n"
                 << "\n  Continuing with empty data sets — most modules will\n"
                 << "  simply report no records.\n";
        }
    }

    static vector<Facility> loadFacilities() {
        vector<Facility> out;
        ifstream in(FACILITIES_FILE);
        if (!in.is_open()) {
            cerr << "  [DATA] WARNING: Could not open " << FACILITIES_FILE
                 << " — returning empty facility list.\n";
            return out;
        }
        string line;
        bool first = true;
        while (getline(in, line)) {
            if (line.empty()) continue;
            if (first) { first = false; continue; }
            vector<string> f = splitCsv(line);
            if (f.size() < 6) continue;
            try {
                int id          = stoi(f[0]);
                string name     = f[1];
                double dev      = stod(f[2]);
                int qty         = stoi(f[3]);
                double dur      = stod(f[4]);
                int imp         = stoi(f[5]);
                out.emplace_back(id, name, dev, qty, dur, imp);
            } catch (...) {
                cerr << "  [DATA] Skipped malformed facility line: " << line << "\n";
            }
        }
        return out;
    }

    static bool saveFacilities(const vector<Facility>& facilities) {
        ofstream out(FACILITIES_FILE);
        if (!out.is_open()) return false;
        out << "facilityId,name,temperatureDeviation,vaccineQuantity,"
               "exposureDuration,importanceLevel\n";
        for (const auto& f : facilities) {
            out << f.facilityId << ","
                << f.name << ","
                << fixed << setprecision(2) << f.temperatureDeviation << ","
                << f.vaccineQuantity << ","
                << setprecision(2) << f.exposureDuration << ","
                << f.importanceLevel << "\n";
        }
        return true;
    }

    static vector<VaccineBatch> loadBatches() {
        vector<VaccineBatch> out;
        ifstream in(BATCHES_FILE);
        if (!in.is_open()) {
            cerr << "  [DATA] WARNING: Could not open " << BATCHES_FILE
                 << " — returning empty batch list.\n";
            return out;
        }
        string line;
        bool first = true;
        while (getline(in, line)) {
            if (line.empty()) continue;
            if (first) { first = false; continue; }
            vector<string> f = splitCsv(line);
            if (f.size() < 7) continue;
            try {
                out.emplace_back(f[0], f[1], stoi(f[2]), stod(f[3]),
                                 f[4], f[5], stoi(f[6]));
            } catch (...) {
                cerr << "  [DATA] Skipped malformed batch line: " << line << "\n";
            }
        }
        return out;
    }

    static bool saveBatches(const vector<VaccineBatch>& batches) {
        ofstream out(BATCHES_FILE);
        if (!out.is_open()) return false;
        out << "batchId,vaccineName,facilityId,storageTemp,"
               "expirationDate,shipmentDate,quantity\n";
        for (const auto& b : batches) {
            out << b.batchId << ","
                << b.vaccineName << ","
                << b.facilityId << ","
                << fixed << setprecision(2) << b.storageTemp << ","
                << b.expirationDate << ","
                << b.shipmentDate << ","
                << b.quantity << "\n";
        }
        return true;
    }

    static vector<TemperatureReading> loadSensorReadings() {
        vector<TemperatureReading> out;
        ifstream in(SENSORS_FILE);
        if (!in.is_open()) {
            cerr << "  [DATA] WARNING: Could not open " << SENSORS_FILE
                 << " — returning empty sensor list.\n";
            return out;
        }
        string line;
        bool first = true;
        while (getline(in, line)) {
            if (line.empty()) continue;
            if (first) { first = false; continue; }
            vector<string> f = splitCsv(line);
            if (f.size() < 4) continue;
            try {
                out.emplace_back(stoi(f[0]), stoi(f[1]),
                                 stod(f[2]), f[3]);
            } catch (...) {
                cerr << "  [DATA] Skipped malformed sensor line: " << line << "\n";
            }
        }
        return out;
    }

    static bool saveSensorReadings(const vector<TemperatureReading>& readings) {
        ofstream out(SENSORS_FILE);
        if (!out.is_open()) return false;
        out << "sensorId,facilityId,temperature,timestamp\n";
        for (const auto& r : readings) {
            out << r.sensorId << ","
                << r.facilityId << ","
                << fixed << setprecision(2) << r.temperature << ","
                << r.timestamp << "\n";
        }
        return true;
    }

    static vector<pair<int, string>> loadNetworkNodes() {
        vector<pair<int, string>> out;
        ifstream in(NODES_FILE);
        if (!in.is_open()) return out;
        string line;
        bool first = true;
        while (getline(in, line)) {
            if (line.empty()) continue;
            if (first) { first = false; continue; }
            vector<string> f = splitCsv(line);
            if (f.size() < 2) continue;
            try {
                out.emplace_back(stoi(f[0]), f[1]);
            } catch (...) {}
        }
        return out;
    }

    static vector<tuple<int, int, double>> loadNetworkEdges() {
        vector<tuple<int, int, double>> out;
        ifstream in(EDGES_FILE);
        if (!in.is_open()) return out;
        string line;
        bool first = true;
        while (getline(in, line)) {
            if (line.empty()) continue;
            if (first) { first = false; continue; }
            vector<string> f = splitCsv(line);
            if (f.size() < 3) continue;
            try {
                out.emplace_back(stoi(f[0]), stoi(f[1]), stod(f[2]));
            } catch (...) {}
        }
        return out;
    }

    static bool saveNetwork(const vector<pair<int, string>>& nodes,
                            const vector<tuple<int, int, double>>& edges) {
        ofstream nout(NODES_FILE);
        if (!nout.is_open()) return false;
        nout << "nodeId,name\n";
        for (const auto& n : nodes) {
            nout << n.first << "," << n.second << "\n";
        }
        ofstream eout(EDGES_FILE);
        if (!eout.is_open()) return false;
        eout << "source,destination,travelTime\n";
        for (const auto& e : edges) {
            eout << get<0>(e) << "," << get<1>(e) << ","
                 << fixed << setprecision(2) << get<2>(e) << "\n";
        }
        return true;
    }

    static vector<Alert> loadAlerts() {
        vector<Alert> out;
        ifstream in(ALERTS_FILE);
        if (!in.is_open()) return out;
        string line;
        bool first = true;
        while (getline(in, line)) {
            if (line.empty()) continue;
            if (first) { first = false; continue; }
            vector<string> f = splitCsv(line);
            if (f.size() < 6) continue;
            try {
                out.emplace_back(stoi(f[0]), stoi(f[1]), f[2],
                                 f[3], f[4], f[5]);
            } catch (...) {}
        }
        return out;
    }

    static bool saveAlerts(const vector<Alert>& alerts) {
        ofstream out(ALERTS_FILE);
        if (!out.is_open()) return false;
        out << "alertId,facilityId,facilityName,severity,message,timestamp\n";
        for (const auto& a : alerts) {
            out << a.alertId << ","
                << a.facilityId << ","
                << a.facilityName << ","
                << a.severity << ","
                << a.message << ","
                << a.timestamp << "\n";
        }
        return true;
    }

    static void clearAlerts() {
        ofstream clr(ALERTS_FILE, ios::trunc);
        clr << "alertId,facilityId,facilityName,severity,message,timestamp\n";
        clr.close();
        cout << "  [DATA] Persisted alerts cleared.\n";
    }

    static void printFileLocations() {
        cout << "\n  Data file locations (relative to working directory):\n";
        cout << "  -----------------------------------------------\n";
        cout << "  Facilities : " << FACILITIES_FILE << "\n";
        cout << "  Batches    : " << BATCHES_FILE    << "\n";
        cout << "  Sensors    : " << SENSORS_FILE    << "\n";
        cout << "  Net nodes  : " << NODES_FILE      << "\n";
        cout << "  Net edges  : " << EDGES_FILE      << "\n";
        cout << "  Alerts log : " << ALERTS_FILE     << "\n";

        auto printCount = [](const char* path) {
            ifstream in(path);
            if (!in.is_open()) { cout << "(missing)"; return; }
            int n = 0; string line; bool first = true;
            while (getline(in, line)) {
                if (line.empty()) continue;
                if (first) { first = false; continue; }
                ++n;
            }
            cout << n << " record(s)";
        };
        cout << "\n  Current record counts:\n";
        cout << "    Facilities: "; printCount(FACILITIES_FILE); cout << "\n";
        cout << "    Batches   : "; printCount(BATCHES_FILE);    cout << "\n";
        cout << "    Sensors   : "; printCount(SENSORS_FILE);    cout << "\n";
        cout << "    Net nodes : "; printCount(NODES_FILE);      cout << "\n";
        cout << "    Net edges : "; printCount(EDGES_FILE);      cout << "\n";
        cout << "    Alerts    : "; printCount(ALERTS_FILE);     cout << "\n";
    }
};

void displayMainMenu() {
    cout << "\n  +==================================================================+\n";
    cout << "  |      GLOBAL VACCINE COLD CHAIN MONITORING SYSTEM                |\n";
    cout << "  |      DSA Case Study - C++ Implementation                        |\n";
    cout << "  +==================================================================+\n";
    cout << "  |                                                                  |\n";
    cout << "  |  1. Sensor Data Processing (Queue)                               |\n";
    cout << "  |  2. Facility Risk Prioritization (Merge Sort)                    |\n";
    cout << "  |  3. Vaccine Batch Retrieval (Binary Search)                      |\n";
    cout << "  |  4. Route Optimization (Dijkstra's Algorithm)                   |\n";
    cout << "  |  5. Network Connectivity Check (BFS)                             |\n";
    cout << "  |  6. Emergency Alert Dashboard                                    |\n";
    cout << "  |  7. System Overview                                              |\n";
    cout << "  |  8. Run Complete End-to-End Workflow                             |\n";
    cout << "  |  9. Data Management (Load / Save / Reset)                        |\n";
    cout << "  |  0. Exit (auto-saves all data)                                   |\n";
    cout << "  |                                                                  |\n";
    cout << "  +==================================================================+\n";
    cout << "  Enter your choice: ";
}

void runSensorQueueDemo(SensorQueue& sensorQueue, vector<Facility>& facilities, vector<Alert>& allAlerts) {
    cout << "\n  ============================================================================\n";
    cout << "  MODULE 1: REAL-TIME SENSOR DATA PROCESSING (Queue - FIFO)\n";
    cout << "  ============================================================================\n";

    vector<TemperatureReading> readings = DataStore::loadSensorReadings();
    if (readings.empty()) {
        cout << "\n  [DATA] No sensor readings found in ./data/sensors.csv.\n"
             << "        Extract sample_data.zip into ./data/ or supply your\n"
             << "        own CSV file. Skipping module 1 demo.\n";
        return;
    }
    cout << "\n  Loading " << readings.size() << " sensor readings from disk into queue...\n";

    for (const auto& r : readings) {
        sensorQueue.enqueue(r);
    }
    cout << "  Enqueued " << readings.size() << " readings. Queue size: "
         << sensorQueue.size() << "\n";

    sensorQueue.display();

    vector<Alert> newAlerts = sensorQueue.processReadings(facilities);

    for (auto& alert : newAlerts) {
        alert.alertId = allAlerts.size() + 1;
        allAlerts.push_back(alert);
    }
    DataStore::saveAlerts(allAlerts);

    EmergencyDashboard::displayAlerts(newAlerts);

    cout << "\n  Time Complexity Analysis:\n";
    cout << "  - Enqueue: O(1) - Constant time insertion at rear\n";
    cout << "  - Dequeue: O(1) - Constant time removal from front\n";
    cout << "  - Processing n readings: O(n) - Each reading processed exactly once\n";
}

void runRiskPrioritizationDemo(vector<Facility>& facilities) {
    cout << "\n  ============================================================================\n";
    cout << "  MODULE 2: FACILITY RISK PRIORITIZATION (Merge Sort)\n";
    cout << "  ============================================================================\n";

    cout << "\n  Before sorting (Facilities in original order):\n";
    RiskPrioritizer::displayRiskRanking(facilities);

    cout << "\n  Applying Merge Sort to rank facilities by risk score (descending)...\n";
    RiskPrioritizer::sortByRisk(facilities);

    cout << "\n  After Merge Sort (Facilities ranked by risk severity):\n";
    RiskPrioritizer::displayRiskRanking(facilities);

    cout << "\n  Time Complexity Analysis:\n";
    cout << "  - Best Case:    O(n log n)\n";
    cout << "  - Average Case: O(n log n)\n";
    cout << "  - Worst Case:   O(n log n)\n";
    cout << "  - Space:        O(n) for temporary arrays\n";
    cout << "  - Stability:    Yes (equal risk scores maintain original order)\n";
}

void runBinarySearchDemo(vector<VaccineBatch>& batches) {
    cout << "\n  ============================================================================\n";
    cout << "  MODULE 3: VACCINE BATCH RETRIEVAL (Binary Search)\n";
    cout << "  ============================================================================\n";

    sort(batches.begin(), batches.end(),
         [](const VaccineBatch& a, const VaccineBatch& b) {
             return a.batchId < b.batchId;
         });

    cout << "\n  Vaccine Batch Database (sorted by Batch ID):\n";
    VaccineBatchSearch::displayAllBatches(batches);

    vector<string> searchTargets = {"BAC-005", "BAC-009", "BAC-015"};

    for (const string& target : searchTargets) {
        cout << "\n  Searching for Batch ID: " << target << "...\n";
        int result = VaccineBatchSearch::binarySearch(batches, target);

        if (result != -1) {
            cout << "  [FOUND] Batch located at index " << result << ".\n";
            VaccineBatchSearch::displayBatch(batches[result]);
        } else {
            cout << "  [NOT FOUND] Batch " << target << " does not exist in the database.\n";
        }
    }

    cout << "\n  Searching for all batches of 'Covishield'...\n";

    sort(batches.begin(), batches.end(),
         [](const VaccineBatch& a, const VaccineBatch& b) {
             return a.vaccineName < b.vaccineName;
         });

    vector<int> results = VaccineBatchSearch::searchByVaccineName(batches, "Covishield");
    if (!results.empty()) {
        cout << "  Found " << results.size() << " batch(es):\n";
        for (int idx : results) {
            VaccineBatchSearch::displayBatch(batches[idx]);
        }
    } else {
        cout << "  No batches found for 'Covishield'.\n";
    }

    sort(batches.begin(), batches.end(),
         [](const VaccineBatch& a, const VaccineBatch& b) {
             return a.batchId < b.batchId;
         });

    cout << "\n  Time Complexity Analysis:\n";
    cout << "  - Best Case:    O(1) - Target found at middle on first try\n";
    cout << "  - Average Case: O(log n)\n";
    cout << "  - Worst Case:   O(log n) - Target not in database\n";
    cout << "  - Prerequisite: Data must be sorted\n";
}

void runDijkstraDemo(RouteOptimizer& optimizer) {
    cout << "\n  ============================================================================\n";
    cout << "  MODULE 4: ROUTE OPTIMIZATION (Dijkstra's Algorithm)\n";
    cout << "  ============================================================================\n";

    optimizer.displayNetwork();

    cout << "\n  *** SIMULATION: Equipment failure at Jaipur Storage (ID: 8) ***\n";
    cout << "  Vaccines need to be redistributed to the nearest operational facility.\n";

    vector<int> candidates = {0, 1, 2, 3, 4, 5, 6, 7, 9};
    optimizer.findOptimalRoute(8, candidates);

    cout << "\n  *** SIMULATION: Equipment failure at Kolkata Center (ID: 3) ***\n";
    optimizer.findOptimalRoute(3, {0, 1, 2, 4, 5, 6, 7, 8, 9});

    cout << "\n  Time Complexity Analysis:\n";
    cout << "  - With adjacency list + min-heap: O(E log V)\n";
    cout << "  - V = number of facilities (vertices)\n";
    cout << "  - E = number of transportation routes (edges)\n";
    cout << "  - Space: O(V) for distance and predecessor arrays\n";
}

void runBFSDemo(NetworkConnectivity& network) {
    cout << "\n  ============================================================================\n";
    cout << "  MODULE 5: DISTRIBUTION NETWORK CONNECTIVITY (BFS)\n";
    cout << "  ============================================================================\n";

    network.displayNetwork();
    network.checkConnectivity();

    cout << "\n  Time Complexity Analysis:\n";
    cout << "  - Time:  O(V + E) - Each vertex and edge visited exactly once\n";
    cout << "  - Space: O(V) - For visited array and queue\n";
    cout << "  - V = number of facilities, E = number of connections\n";
}

void runEndToEndWorkflow(SensorQueue& sensorQueue, vector<Facility>& facilities,
                         vector<VaccineBatch>& batches, vector<Alert>& allAlerts,
                         RouteOptimizer& optimizer, NetworkConnectivity& network) {
    cout << "\n  ============================================================================\n";
    cout << "  COMPLETE END-TO-END WORKFLOW\n";
    cout << "  ============================================================================\n";

    cout << "\n  STEP 1: Receiving temperature readings from distributed sensors...\n";
    vector<TemperatureReading> readings = DataStore::loadSensorReadings();
    if (readings.empty()) {
        cout << "  [DATA] ./data/sensors.csv is empty or missing.\n"
             << "        Extract sample_data.zip into ./data/ or supply your\n"
             << "        own CSV file. Aborting end-to-end workflow.\n";
        return;
    }
    for (const auto& r : readings) {
        sensorQueue.enqueue(r);
    }
    cout << "  -> " << readings.size() << " readings loaded into queue.\n";

    cout << "\n  STEP 2: Processing readings through monitoring queue (FIFO)...\n";
    vector<Alert> newAlerts = sensorQueue.processReadings(facilities);
    for (auto& alert : newAlerts) {
        alert.alertId = allAlerts.size() + 1;
        allAlerts.push_back(alert);
    }
    DataStore::saveAlerts(allAlerts);
    cout << "  -> " << newAlerts.size() << " alerts generated.\n";

    cout << "\n  STEP 3: Calculating risk scores and ranking facilities (Merge Sort)...\n";
    RiskPrioritizer::sortByRisk(facilities);
    cout << "  -> Facilities ranked by risk severity.\n";
    RiskPrioritizer::displayRiskRanking(facilities);

    cout << "\n  STEP 4: Retrieving vaccine batch records (Binary Search)...\n";
    sort(batches.begin(), batches.end(),
         [](const VaccineBatch& a, const VaccineBatch& b) {
             return a.batchId < b.batchId;
         });
    int idx = VaccineBatchSearch::binarySearch(batches, "BAC-009");
    if (idx != -1) {
        cout << "  -> Critical batch BAC-009 found:\n";
        VaccineBatchSearch::displayBatch(batches[idx]);
    }

    cout << "\n  STEP 5: Optimizing redistribution routes (Dijkstra's Algorithm)...\n";

    if (!facilities.empty()) {
        int failedFacility = facilities[0].facilityId - 1;
        cout << "  -> Highest risk facility: " << facilities[0].name
             << " (Risk: " << facilities[0].riskScore << ")\n";
        vector<int> candidates;
        for (int i = 0; i < 10; i++) {
            if (i != failedFacility) candidates.push_back(i);
        }
        optimizer.findOptimalRoute(failedFacility, candidates);
    }

    cout << "\n  STEP 6: Verifying network connectivity (BFS)...\n";
    network.checkConnectivity();

    cout << "\n  STEP 7: Displaying Emergency Response Dashboard...\n";
    EmergencyDashboard::displayAlerts(allAlerts);
    EmergencyDashboard::displaySystemOverview(10, 100, batches.size(), allAlerts.size());
}

void runDataManagementMenu(vector<Facility>& facilities,
                           vector<VaccineBatch>& batches,
                           vector<Alert>& allAlerts,
                           RouteOptimizer& optimizer,
                           NetworkConnectivity& network) {
    int subChoice = 0;
    while (true) {
        cout << "\n  +==================================================================+\n";
        cout << "  |      DATA MANAGEMENT SUBMENU                                    |\n";
        cout << "  +==================================================================+\n";
        cout << "  |  1. Reload all data from disk                                    |\n";
        cout << "  |  2. Save facilities + batches + alerts to disk                   |\n";
        cout << "  |  3. Clear all persisted alerts                                       |\n";
        cout << "  |  4. Show data file locations + record counts                     |\n";
        cout << "  |  0. Back to main menu                                            |\n";
        cout << "  +==================================================================+\n";
        cout << "  Enter your choice: ";
        cin >> subChoice;

        if (subChoice == 1) {

            facilities = DataStore::loadFacilities();
            batches    = DataStore::loadBatches();
            allAlerts  = DataStore::loadAlerts();

            auto nodes = DataStore::loadNetworkNodes();
            auto edges = DataStore::loadNetworkEdges();
            if (!nodes.empty()) {
                int maxId = 0;
                for (auto& n : nodes) maxId = max(maxId, n.first);
                optimizer = RouteOptimizer(maxId + 1);
                for (auto& n : nodes) optimizer.setNodeName(n.first, n.second);
                for (auto& e : edges) optimizer.addEdge(get<0>(e), get<1>(e), get<2>(e));

                network = NetworkConnectivity(maxId + 1);
                for (auto& n : nodes) network.setNodeName(n.first, n.second);
                for (auto& e : edges) network.addEdge(get<0>(e), get<1>(e));
            }
            cout << "\n  [DATA] Reloaded " << facilities.size() << " facilities, "
                 << batches.size() << " batches, " << allAlerts.size()
                 << " alerts from disk.\n";
        } else if (subChoice == 2) {
            bool okF = DataStore::saveFacilities(facilities);
            bool okB = DataStore::saveBatches(batches);
            bool okA = DataStore::saveAlerts(allAlerts);
            cout << "\n  [DATA] Save status -> facilities: " << (okF ? "OK" : "FAIL")
                 << " | batches: " << (okB ? "OK" : "FAIL")
                 << " | alerts: "  << (okA ? "OK" : "FAIL") << "\n";
        } else if (subChoice == 3) {
            cout << "\n  This will clear ALL persisted alerts from ./data/alerts.csv.\n";
            cout << "  Facilities, batches, sensors, and network files are NOT touched\n";
            cout << "  (those now come exclusively from your CSV files).\n";
            cout << "  Continue? (y/n): ";
            char confirm; cin >> confirm;
            if (confirm == 'y' || confirm == 'Y') {
                DataStore::clearAlerts();
                allAlerts.clear();
            } else {
                cout << "  Clear cancelled.\n";
            }
        } else if (subChoice == 4) {
            DataStore::printFileLocations();
        } else if (subChoice == 0) {
            break;
        } else {
            cout << "\n  [ERROR] Invalid choice. Please enter 0-4.\n";
        }
    }
}

int main() {

    cout << "\n  ============================================================\n";
    cout << "  Initializing persistent data store...\n";
    cout << "  ============================================================\n";
    DataStore::initialize();

    vector<Facility> facilities = DataStore::loadFacilities();
    vector<VaccineBatch> batches = DataStore::loadBatches();
    vector<Alert> allAlerts = DataStore::loadAlerts();

    auto nodes = DataStore::loadNetworkNodes();
    auto edges = DataStore::loadNetworkEdges();
    RouteOptimizer optimizer(10);
    NetworkConnectivity network(10);
    if (!nodes.empty()) {
        int maxId = 0;
        for (auto& n : nodes) maxId = max(maxId, n.first);
        optimizer = RouteOptimizer(maxId + 1);
        network   = NetworkConnectivity(maxId + 1);
        for (auto& n : nodes) {
            optimizer.setNodeName(n.first, n.second);
            network.setNodeName(n.first, n.second);
        }
        for (auto& e : edges) {
            optimizer.addEdge(get<0>(e), get<1>(e), get<2>(e));
            network.addEdge(get<0>(e), get<1>(e));
        }
    } else {

        cout << "  [DATA] WARNING: no network topology files found in ./data/.\n"
             << "         Extract sample_data.zip or supply network_nodes.csv and\n"
             << "         network_edges.csv to use modules 4 and 5.\n";
    }

    cout << "\n  Loaded " << facilities.size() << " facilities, "
         << batches.size() << " batches, " << allAlerts.size()
         << " persisted alerts from disk.\n";

    SensorQueue sensorQueue;

    int choice;
    bool running = true;

    while (running) {
        displayMainMenu();
        cin >> choice;

        switch (choice) {
            case 1:
                runSensorQueueDemo(sensorQueue, facilities, allAlerts);
                break;

            case 2:
                runRiskPrioritizationDemo(facilities);
                break;

            case 3:
                runBinarySearchDemo(batches);
                break;

            case 4:
                runDijkstraDemo(optimizer);
                break;

            case 5:
                runBFSDemo(network);
                break;

            case 6:
                EmergencyDashboard::displayAlerts(allAlerts);
                break;

            case 7:
                EmergencyDashboard::displaySystemOverview(
                    10, 100, batches.size(), allAlerts.size());
                break;

            case 8:
                runEndToEndWorkflow(sensorQueue, facilities, batches,
                                    allAlerts, optimizer, network);
                break;

            case 9:
                runDataManagementMenu(facilities, batches, allAlerts,
                                      optimizer, network);
                break;

            case 0:

                cout << "\n  Saving current state to disk...\n";
                DataStore::saveFacilities(facilities);
                DataStore::saveBatches(batches);
                DataStore::saveAlerts(allAlerts);
                cout << "  Shutting down Global Vaccine Cold Chain Monitoring System.\n";
                cout << "  Goodbye!\n";
                running = false;
                break;

            default:
                cout << "\n  [ERROR] Invalid choice. Please enter 0-9.\n";
                break;
        }

        if (running && choice != 0) {
            cout << "\n  Press Enter to continue...";
            cin.ignore();
            cin.get();
        }
    }

    return 0;
}