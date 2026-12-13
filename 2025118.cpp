// =====================================================================
//  PART 4 - USERS, FILES, MENU AND MAIN (part4_main.cpp)
//  Project: Computer Network Connectivity Analyzer (CS-222 DSA)
//  Needs:   part1_graph.h, part2_paths.h, part3_analysis.h
//  Gives:   login, roles, save/load, log, menu, main()
//  Compile the whole project with:  g++ -std=c++11 -o analyzer part4_main.cpp
//  (part4_main.cpp includes the other files, so keep all 4 in one folder)
// =====================================================================

#define _CRT_SECURE_NO_WARNINGS
#include <iostream>
#include <fstream>
#include <string>
#include <ctime>
#include <cstdlib>
#include <limits>
#include "2025568.h"
#include "2025818.h"
#include "2025379.h"
using namespace std;

// =====================================================================
// =====================================================================
//  PART 4 - USERS, FILES, MENU AND MAIN
//    - Role-based login (Admin / Network Engineer / Viewer)
//    - Save / load the network and keep an activity log (file handling)
//    - Console menu that connects everything together
// =====================================================================
// =====================================================================

const string NETWORK_FILE = "network.txt";
const string USER_FILE    = "users.txt";
const string LOG_FILE     = "network_log.txt";

// ---------------------------------------------------------------------
//  Users and roles. A higher role number means more permissions.
// ---------------------------------------------------------------------
enum Role { VIEWER = 1, ENGINEER = 2, ADMIN = 3 };

string roleName(int role) {
    if (role == ADMIN) return "Admin";
    if (role == ENGINEER) return "Network Engineer";
    return "Viewer";
}

// Simple djb2 password hash (so passwords are not stored as plain text).
// This is for learning only - it is NOT real security.
unsigned long long hashPassword(const string& password) {
    unsigned long long h = 5381;
    for (size_t i = 0; i < password.size(); i++)
        h = h * 33 + (unsigned char)password[i];
    return h;
}

struct User {
    string username;
    unsigned long long passHash;
    int role;
};

const int MAX_USERS = 20;

class UserManager {
private:
    User users[MAX_USERS];
    int count;

    int findUser(const string& username) const {
        for (int i = 0; i < count; i++)
            if (users[i].username == username) return i;
        return -1;
    }

public:
    UserManager() : count(0) {}

    // Save all users to users.txt
    void save() const {
        ofstream out(USER_FILE);
        for (int i = 0; i < count; i++)
            out << users[i].username << " " << users[i].passHash << " " << users[i].role << "\n";
    }

    // Load users from users.txt (creates the 3 default users if the file is missing)
    void load() {
        count = 0;
        ifstream in(USER_FILE);
        if (in) {
            string name;
            unsigned long long hash;
            int role;
            while (count < MAX_USERS && (in >> name >> hash >> role)) {
                users[count].username = name;
                users[count].passHash = hash;
                users[count].role = role;
                count++;
            }
        }
        if (count == 0) {
            addUser("admin", "admin123", ADMIN);
            addUser("engineer", "eng123", ENGINEER);
            addUser("viewer", "view123", VIEWER);
        }
    }

    // Returns the user's role if the login is correct, otherwise 0
    int login(const string& username, const string& password) const {
        int i = findUser(username);
        if (i != -1 && users[i].passHash == hashPassword(password)) return users[i].role;
        return 0;
    }

    bool addUser(const string& username, const string& password, int role) {
        if (findUser(username) != -1) {
            cout << "Error: that username already exists.\n";
            return false;
        }
        if (count >= MAX_USERS) {
            cout << "Error: user limit reached.\n";
            return false;
        }
        if (role < VIEWER || role > ADMIN) {
            cout << "Error: invalid role.\n";
            return false;
        }
        users[count].username = username;
        users[count].passHash = hashPassword(password);
        users[count].role = role;
        count++;
        save();
        return true;
    }

    bool removeUser(const string& username, const string& currentUser) {
        int i = findUser(username);
        if (i == -1) {
            cout << "Error: user not found.\n";
            return false;
        }
        if (username == currentUser) {
            cout << "Error: you cannot remove the account you are logged in with.\n";
            return false;
        }
        for (int j = i; j < count - 1; j++) users[j] = users[j + 1];   // shift left
        count--;
        save();
        return true;
    }

    void list() const {
        cout << "\nUsers:\n";
        for (int i = 0; i < count; i++)
            cout << "  " << users[i].username << "  -  " << roleName(users[i].role) << "\n";
    }
};

// ---------------------------------------------------------------------
//  File handling: save / load the network
//  File format:
//      <number of devices>
//      name ip type up(1/0)           (one line per device)
//      <number of links>
//      device A device B latency up(1/0) (one line per link)
// ---------------------------------------------------------------------
bool saveNetwork(const Graph& g, const string& filename) {
    ofstream out(filename);
    if (!out) return false;

    out << g.countDevices() << "\n";
    for (int i = 0; i < g.slots(); i++) {
        if (!g.deviceExists(i)) continue;
        const Device& d = g.getDevice(i);
        out << d.name << " " << d.ip << " " << d.type << " " << (d.isUp ? 1 : 0) << "\n";
    }

    int linkCount = 0;
    for (int i = 0; i < g.slots(); i++) {
        if (!g.deviceExists(i)) continue;
        for (Edge* e = g.firstEdge(i); e != nullptr; e = e->next)
            if (i < e->to) linkCount++;
    }
    out << linkCount << "\n";
    for (int i = 0; i < g.slots(); i++) {
        if (!g.deviceExists(i)) continue;
        for (Edge* e = g.firstEdge(i); e != nullptr; e = e->next) {
            if (i < e->to) {
                out << g.getDevice(i).name << " " << g.getDevice(e->to).name << " "
                    << e->latency << " " << (e->isUp ? 1 : 0) << "\n";
            }
        }
    }
    return true;
}

bool loadNetwork(Graph& g, const string& filename) {
    ifstream in(filename);
    if (!in) return false;          // file does not exist: keep current network

    g.clear();
    int deviceCount;
    if (!(in >> deviceCount)) return false;
    for (int k = 0; k < deviceCount; k++) {
        string name, ip, type;
        int up;
        if (!(in >> name >> ip >> type >> up)) return false;
        g.addDevice(name, ip, type);
        g.setDeviceStatus(name, up == 1);
    }

    int linkCount;
    if (!(in >> linkCount)) return false;
    for (int k = 0; k < linkCount; k++) {
        string a, b;
        int latency, up;
        if (!(in >> a >> b >> latency >> up)) return false;
        g.addLink(a, b, latency);
        g.setLinkStatus(a, b, up == 1);
    }
    return true;
}

// A small ready-made network for demos and testing
void loadSampleNetwork(Graph& g) {
    g.clear();
    g.addDevice("Router1", "192.168.1.1", "router");
    g.addDevice("Switch1", "192.168.1.2", "switch");
    g.addDevice("PC-A", "192.168.1.10", "pc");
    g.addDevice("PC-B", "192.168.1.11", "pc");
    g.addDevice("Server", "192.168.1.50", "server");
    g.addDevice("Printer", "192.168.1.60", "printer");

    g.addLink("Router1", "Switch1", 2);
    g.addLink("Router1", "Server", 5);
    g.addLink("Switch1", "Server", 4);
    g.addLink("Switch1", "PC-A", 1);
    g.addLink("Switch1", "PC-B", 1);
    g.addLink("PC-A", "PC-B", 3);
    g.addLink("Switch1", "Printer", 3);
}

// ---------------------------------------------------------------------
//  Activity log (appends one line per action with date and time)
// ---------------------------------------------------------------------
void logAction(const string& username, const string& action) {
    ofstream out(LOG_FILE, ios::app);
    if (!out) return;
    time_t now = time(nullptr);
    string timeText = ctime(&now);
    if (!timeText.empty() && timeText[timeText.size() - 1] == '\n')
        timeText.erase(timeText.size() - 1);
    out << "[" << timeText << "] " << username << ": " << action << "\n";
}

void showLog() {
    ifstream in(LOG_FILE);
    if (!in) {
        cout << "\nThe log is empty.\n";
        return;
    }
    cout << "\n----- Activity log -----\n";
    string line;
    while (getline(in, line)) cout << line << "\n";
}

// ---------------------------------------------------------------------
//  Input helpers (safe reading from the keyboard)
// ---------------------------------------------------------------------
int readInt(const string& prompt) {
    int value;
    while (true) {
        cout << prompt;
        if (cin >> value) return value;
        if (cin.eof()) exit(0);
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "Please enter a number.\n";
    }
}

string readWord(const string& prompt) {
    string word;
    cout << prompt;
    if (!(cin >> word)) exit(0);
    return word;
}

bool askYesNo(const string& prompt) {
    string answer = readWord(prompt + " (y/n): ");
    return answer == "y" || answer == "Y";
}

// Asks for a device name or IP, returns its index or -1 if not found
int askDevice(const Graph& g, const string& prompt) {
    int idx = g.findDevice(readWord(prompt));
    if (idx == -1) cout << "Error: device not found.\n";
    return idx;
}

// ---------------------------------------------------------------------
//  Menu: every item has a minimum role needed to see it
// ---------------------------------------------------------------------
enum Action {
    ACT_VIEW = 1, ACT_REPORT_CONN, ACT_REPORT_LAT,
    ACT_REACH, ACT_SHORTEST, ACT_ALL_ROUTES,
    ACT_FAIL_DEVICE, ACT_FAIL_LINK, ACT_RESTORE_DEVICE, ACT_RESTORE_LINK,
    ACT_GROUPS, ACT_CRITICAL, ACT_COMPLEXITY,
    ACT_ADD_DEVICE, ACT_REMOVE_DEVICE, ACT_UPDATE_DEVICE,
    ACT_ADD_LINK, ACT_REMOVE_LINK, ACT_UPDATE_LINK,
    ACT_ADD_USER, ACT_REMOVE_USER, ACT_LIST_USERS,
    ACT_SAVE, ACT_LOAD, ACT_SAMPLE, ACT_VIEW_LOG
};

struct MenuItem {
    int id;
    const char* text;
    int minRole;
};

const MenuItem MENU[] = {
    // Viewer and above
    { ACT_VIEW,           "View network topology",                    VIEWER },
    { ACT_REPORT_CONN,    "Report: devices sorted by connections",    VIEWER },
    { ACT_REPORT_LAT,     "Report: devices sorted by latency",        VIEWER },
    // Network Engineer and above
    { ACT_REACH,          "Check if two devices can reach each other", ENGINEER },
    { ACT_SHORTEST,       "Shortest path between two devices",        ENGINEER },
    { ACT_ALL_ROUTES,     "Show all routes between two devices",      ENGINEER },
    { ACT_FAIL_DEVICE,    "Simulate device failure",                  ENGINEER },
    { ACT_FAIL_LINK,      "Simulate link failure",                    ENGINEER },
    { ACT_RESTORE_DEVICE, "Restore a device",                         ENGINEER },
    { ACT_RESTORE_LINK,   "Restore a link",                           ENGINEER },
    { ACT_GROUPS,         "Show network groups",                      ENGINEER },
    { ACT_CRITICAL,       "Find critical devices",                    ENGINEER },
    { ACT_COMPLEXITY,     "Time complexity comparison",               ENGINEER },
    // Admin only
    { ACT_ADD_DEVICE,     "Add device",                               ADMIN },
    { ACT_REMOVE_DEVICE,  "Remove device",                            ADMIN },
    { ACT_UPDATE_DEVICE,  "Update device",                            ADMIN },
    { ACT_ADD_LINK,       "Add link",                                 ADMIN },
    { ACT_REMOVE_LINK,    "Remove link",                              ADMIN },
    { ACT_UPDATE_LINK,    "Update link latency",                      ADMIN },
    { ACT_ADD_USER,       "Add user",                                 ADMIN },
    { ACT_REMOVE_USER,    "Remove user",                              ADMIN },
    { ACT_LIST_USERS,     "List users",                               ADMIN },
    { ACT_SAVE,           "Save network to file",                     ADMIN },
    { ACT_LOAD,           "Load network from file",                   ADMIN },
    { ACT_SAMPLE,         "Load sample network",                      ADMIN },
    { ACT_VIEW_LOG,       "View activity log",                        ADMIN }
};
const int MENU_SIZE = sizeof(MENU) / sizeof(MENU[0]);

// Runs the chosen menu action.
// Returns true if the network was changed (so we can warn about unsaved changes).
bool handleAction(int action, Graph& g, UserManager& users, const string& username) {
    switch (action) {

    // ----- Viewer actions -----
    case ACT_VIEW:
        g.display();
        break;
    case ACT_REPORT_CONN:
        showReport(g, true);
        break;
    case ACT_REPORT_LAT:
        showReport(g, false);
        break;

    // ----- Network Engineer actions -----
    case ACT_REACH: {
        int a = askDevice(g, "From device (name or IP): ");
        if (a == -1) break;
        int b = askDevice(g, "To device (name or IP): ");
        if (b == -1) break;
        showReachability(g, a, b);
        break;
    }
    case ACT_SHORTEST: {
        int a = askDevice(g, "From device (name or IP): ");
        if (a == -1) break;
        int b = askDevice(g, "To device (name or IP): ");
        if (b == -1) break;
        showShortestPath(g, a, b);
        break;
    }
    case ACT_ALL_ROUTES: {
        int a = askDevice(g, "From device (name or IP): ");
        if (a == -1) break;
        int b = askDevice(g, "To device (name or IP): ");
        if (b == -1) break;
        showAllRoutes(g, a, b);
        break;
    }
    case ACT_FAIL_DEVICE: {
        string name = readWord("Device to bring DOWN: ");
        if (changeDeviceStatus(g, name, false))
            logAction(username, "Simulated failure of device " + name);
        break;
    }
    case ACT_FAIL_LINK: {
        string a = readWord("First device of the link: ");
        string b = readWord("Second device of the link: ");
        if (changeLinkStatus(g, a, b, false))
            logAction(username, "Simulated failure of link " + a + " <-> " + b);
        break;
    }
    case ACT_RESTORE_DEVICE: {
        string name = readWord("Device to bring UP: ");
        if (changeDeviceStatus(g, name, true))
            logAction(username, "Restored device " + name);
        break;
    }
    case ACT_RESTORE_LINK: {
        string a = readWord("First device of the link: ");
        string b = readWord("Second device of the link: ");
        if (changeLinkStatus(g, a, b, true))
            logAction(username, "Restored link " + a + " <-> " + b);
        break;
    }
    case ACT_GROUPS:
        showNetworkGroups(g);
        break;
    case ACT_CRITICAL:
        findCriticalDevices(g);
        break;
    case ACT_COMPLEXITY:
        showComplexity(g);
        break;

    // ----- Admin actions -----
    case ACT_ADD_DEVICE: {
        string name = readWord("Device name (no spaces): ");
        string ip = readWord("IP address: ");
        string type = readWord("Type (router/switch/pc/server/...): ");
        if (g.addDevice(name, ip, type)) {
            cout << "Device added.\n";
            logAction(username, "Added device " + name);
            return true;
        }
        break;
    }
    case ACT_REMOVE_DEVICE: {
        string name = readWord("Device to remove (name or IP): ");
        if (g.removeDevice(name)) {
            cout << "Device removed (and all its links).\n";
            logAction(username, "Removed device " + name);
            return true;
        }
        break;
    }
    case ACT_UPDATE_DEVICE: {
        string name = readWord("Device to update (name or IP): ");
        string ip = readWord("New IP address: ");
        string type = readWord("New type: ");
        if (g.updateDevice(name, ip, type)) {
            cout << "Device updated.\n";
            logAction(username, "Updated device " + name);
            return true;
        }
        break;
    }
    case ACT_ADD_LINK: {
        string a = readWord("First device: ");
        string b = readWord("Second device: ");
        int latency = readInt("Latency in ms: ");
        if (g.addLink(a, b, latency)) {
            cout << "Link added.\n";
            logAction(username, "Added link " + a + " <-> " + b);
            return true;
        }
        break;
    }
    case ACT_REMOVE_LINK: {
        string a = readWord("First device: ");
        string b = readWord("Second device: ");
        if (g.removeLink(a, b)) {
            cout << "Link removed.\n";
            logAction(username, "Removed link " + a + " <-> " + b);
            return true;
        }
        break;
    }
    case ACT_UPDATE_LINK: {
        string a = readWord("First device: ");
        string b = readWord("Second device: ");
        int latency = readInt("New latency in ms: ");
        if (g.updateLink(a, b, latency)) {
            cout << "Link updated.\n";
            logAction(username, "Updated latency of link " + a + " <-> " + b);
            return true;
        }
        break;
    }
    case ACT_ADD_USER: {
        string name = readWord("New username: ");
        string password = readWord("Password: ");
        int role = readInt("Role (1 = Viewer, 2 = Network Engineer, 3 = Admin): ");
        if (users.addUser(name, password, role)) {
            cout << "User added.\n";
            logAction(username, "Added user " + name);
        }
        break;
    }
    case ACT_REMOVE_USER: {
        string name = readWord("Username to remove: ");
        if (users.removeUser(name, username)) {
            cout << "User removed.\n";
            logAction(username, "Removed user " + name);
        }
        break;
    }
    case ACT_LIST_USERS:
        users.list();
        break;
    case ACT_SAVE:
        if (saveNetwork(g, NETWORK_FILE)) {
            cout << "Network saved to " << NETWORK_FILE << ".\n";
            logAction(username, "Saved the network");
        } else {
            cout << "Error: could not write the file.\n";
        }
        break;
    case ACT_LOAD:
        if (askYesNo("This replaces the current network. Continue?")) {
            if (loadNetwork(g, NETWORK_FILE)) {
                cout << "Network loaded from " << NETWORK_FILE << ".\n";
                logAction(username, "Loaded the network from file");
            } else {
                cout << "Error: could not read " << NETWORK_FILE << " correctly.\n";
            }
        }
        break;
    case ACT_SAMPLE:
        if (askYesNo("This replaces the current network. Continue?")) {
            loadSampleNetwork(g);
            cout << "Sample network loaded.\n";
            logAction(username, "Loaded the sample network");
            return true;
        }
        break;
    case ACT_VIEW_LOG:
        showLog();
        break;
    }
    return false;
}

// One logged-in session: shows the menu for this role until logout
void runSession(Graph& g, UserManager& users, const string& username, int role) {
    bool unsaved = false;
    logAction(username, "Logged in");

    while (true) {
        int visible[MENU_SIZE];     // menu items this role is allowed to see
        int n = 0;

        cout << "\n===== MENU - " << username << " (" << roleName(role) << ") =====\n";
        for (int i = 0; i < MENU_SIZE; i++) {
            if (role >= MENU[i].minRole) {
                visible[n++] = i;
                cout << " " << n << ". " << MENU[i].text << "\n";
            }
        }
        cout << " 0. Logout\n";

        int choice = readInt("Choose: ");
        if (choice == 0) {
            if (role == ADMIN && unsaved && askYesNo("You have unsaved changes. Save now?")) {
                if (saveNetwork(g, NETWORK_FILE)) {
                    cout << "Network saved.\n";
                    logAction(username, "Saved the network");
                }
            }
            logAction(username, "Logged out");
            return;
        }
        if (choice < 1 || choice > n) {
            cout << "Invalid choice.\n";
            continue;
        }

        int action = MENU[visible[choice - 1]].id;
        if (handleAction(action, g, users, username)) unsaved = true;
        if (action == ACT_SAVE) unsaved = false;
    }
}

// ---------------------------------------------------------------------
//  main: login screen
// ---------------------------------------------------------------------
int main() {
    Graph network;
    UserManager users;
    users.load();

    cout << "==============================================\n";
    cout << "   COMPUTER NETWORK CONNECTIVITY ANALYZER\n";
    cout << "==============================================\n";
    if (loadNetwork(network, NETWORK_FILE))
        cout << "Loaded the saved network from " << NETWORK_FILE << ".\n";

    while (true) {
        cout << "\n1. Login\n0. Exit\n";
        int choice = readInt("Choose: ");
        if (choice == 0) break;
        if (choice != 1) {
            cout << "Invalid choice.\n";
            continue;
        }

        // up to 3 login attempts
        bool loggedIn = false;
        for (int attempt = 1; attempt <= 3 && !loggedIn; attempt++) {
            string username = readWord("Username: ");
            string password = readWord("Password: ");
            int role = users.login(username, password);
            if (role != 0) {
                loggedIn = true;
                cout << "\nWelcome, " << username << "!\n";
                runSession(network, users, username, role);
            } else {
                cout << "Wrong username or password (" << attempt << "/3).\n";
            }
        }
    }

    cout << "Goodbye!\n";
    return 0;
}