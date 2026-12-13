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
