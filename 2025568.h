// PART 1 - CORE NETWORK STRUCTURE (part1_graph.h)
// Project: Computer Network Connectivity Analyzer (CS-222 DSA)

#pragma once
#define _CRT_SECURE_NO_WARNINGS
#include <iostream>
#include <string>
using namespace std;

const int MAX_DEVICES = 100;        // maximum number of devices in the network
const int HASH_SIZE   = 101;        // number of buckets in the hash map
const int INF         = 1000000000; // "infinite" distance for Dijkstra

// HashMap: maps a string (device name or IP) to a device index.
// Uses separate chaining. Average time for put / get / remove: O(1)
class HashNode {
public:
    string key;
    int value;
    HashNode* next;
};

class HashMap {
private:
    HashNode* buckets[HASH_SIZE];

    // djb2 hash function
    int hashFunction(const string& key) const {
        unsigned long long h = 5381;
        for (size_t i = 0; i < key.size(); i++)
            h = h * 33 + (unsigned char)key[i];
        return (int)(h % HASH_SIZE);
    }

public:
    HashMap() {
        for (int i = 0; i < HASH_SIZE; i++) buckets[i] = nullptr;
    }
    ~HashMap() { clear(); }
    HashMap(const HashMap&) = delete;
    HashMap& operator=(const HashMap&) = delete;

    void put(const string& key, int value) {
        int b = hashFunction(key);
        HashNode* node = new HashNode;
        node->key = key;
        node->value = value;
        node->next = buckets[b];
        buckets[b] = node;
    }

    // Return the stored value, or -1 if the key does not exist
    int get(const string& key) const {
        for (HashNode* n = buckets[hashFunction(key)]; n != nullptr; n = n->next)
            if (n->key == key) return n->value;
        return -1;
    }

    void remove(const string& key) {
        int b = hashFunction(key);
        HashNode* prev = nullptr;
        HashNode* cur = buckets[b];
        while (cur != nullptr) {
            if (cur->key == key) {
                if (prev == nullptr) buckets[b] = cur->next;
                else prev->next = cur->next;
                delete cur;
                return;
            }
            prev = cur;
            cur = cur->next;
        }
    }

    void clear() {
        for (int i = 0; i < HASH_SIZE; i++) {
            HashNode* cur = buckets[i];
            while (cur != nullptr) {
                HashNode* nextNode = cur->next;
                delete cur;
                cur = nextNode;
            }
            buckets[i] = nullptr;
        }
    }
};
// Device: one computer, router, switch, server, printer, etc.
class Device {
public:
    string name;
    string ip;
    string type;
    bool exists;   // false = this slot is empty (device was deleted)
    bool isUp;     // false = device is down (failure simulation)
};

// Edge: one link to a neighbour (adjacency list node)
class Edge {
public:
    int to;        // index of the neighbour device
    int latency;   // time cost of the link in ms
    bool isUp;     // false = link is down (failure simulation)
    Edge* next;
};

// Graph: the whole network. Links are undirected, stored twice (A->B and B->A).
class Graph {
private:
    Device devices[MAX_DEVICES];
    Edge* adj[MAX_DEVICES];
    int slotCount;
    HashMap nameMap;
    HashMap ipMap;

    Edge* findEdge(int from, int to) const {
        for (Edge* e = adj[from]; e != nullptr; e = e->next)
            if (e->to == to) return e;
        return nullptr;
    }

    void addEdgeOneWay(int from, int to, int latency) {
        Edge* e = new Edge;
        e->to = to;
        e->latency = latency;
        e->isUp = true;
        e->next = adj[from];
        adj[from] = e;
    }

    void removeEdgeOneWay(int from, int to) {
        Edge* prev = nullptr;
        Edge* cur = adj[from];
        while (cur != nullptr) {
            if (cur->to == to) {
                if (prev == nullptr) adj[from] = cur->next;
                else prev->next = cur->next;
                delete cur;
                return;
            }
            prev = cur;
            cur = cur->next;
        }
    }

public:
    Graph() {
        slotCount = 0;
        for (int i = 0; i < MAX_DEVICES; i++) {
            adj[i] = nullptr;
            devices[i].exists = false;
            devices[i].isUp = true;
        }
    }
    ~Graph() { clear(); }
    Graph(const Graph&) = delete;
    Graph& operator=(const Graph&) = delete;

    void clear() {
        for (int i = 0; i < slotCount; i++) {
            Edge* cur = adj[i];
            while (cur != nullptr) {
                Edge* nextEdge = cur->next;
                delete cur;
                cur = nextEdge;
            }
            adj[i] = nullptr;
            devices[i].exists = false;
            devices[i].isUp = true;
        }
        slotCount = 0;
        nameMap.clear();
        ipMap.clear();
    }

    // ----- simple getters -----
    int slots() const { return slotCount; }
    bool deviceExists(int i) const { return devices[i].exists; }
    bool deviceUsable(int i) const { return devices[i].exists && devices[i].isUp; }
    const Device& getDevice(int i) const { return devices[i]; }
    Edge* firstEdge(int i) const { return adj[i]; }

    bool linkUsable(const Edge* e) const {
        return e->isUp && deviceUsable(e->to);
    }

    int countDevices() const {
        int n = 0;
        for (int i = 0; i < slotCount; i++)
            if (devices[i].exists) n++;
        return n;
    }

    int degree(int i) const {
        int n = 0;
        for (Edge* e = adj[i]; e != nullptr; e = e->next) n++;
        return n;
    }

    // Find a device by NAME or IP. Returns its index, or -1 if not found.
    int findDevice(const string& key) const {
        int idx = nameMap.get(key);
        if (idx == -1) idx = ipMap.get(key);
        return idx;
    }

    // ----- add / remove / update devices -----
    bool addDevice(const string& name, const string& ip, const string& type) {
        if (nameMap.get(name) != -1) {
            cout << "Error: a device named " << name << " already exists.\n";
            return false;
        }
        if (ipMap.get(ip) != -1) {
            cout << "Error: the IP " << ip << " is already used by another device.\n";
            return false;
        }
        int slot = -1;
        for (int i = 0; i < slotCount; i++) {
            if (!devices[i].exists) { slot = i; break; }
        }
        if (slot == -1) {
            if (slotCount >= MAX_DEVICES) {
                cout << "Error: the network is full (max " << MAX_DEVICES << " devices).\n";
                return false;
            }
            slot = slotCount++;
        }
        devices[slot].name = name;
        devices[slot].ip = ip;
        devices[slot].type = type;
        devices[slot].exists = true;
        devices[slot].isUp = true;
        adj[slot] = nullptr;
        nameMap.put(name, slot);
        ipMap.put(ip, slot);
        return true;
    }

    bool removeDevice(const string& key) {
        int idx = findDevice(key);
        if (idx == -1) {
            cout << "Error: device not found.\n";
            return false;
        }
        Edge* cur = adj[idx];
        while (cur != nullptr) {
            Edge* nextEdge = cur->next;
            removeEdgeOneWay(cur->to, idx);
            delete cur;
            cur = nextEdge;
        }
        adj[idx] = nullptr;
        nameMap.remove(devices[idx].name);
        ipMap.remove(devices[idx].ip);
        devices[idx].exists = false;
        return true;
    }

    bool updateDevice(const string& key, const string& newIp, const string& newType) {
        int idx = findDevice(key);
        if (idx == -1) {
            cout << "Error: device not found.\n";
            return false;
        }
        if (newIp != devices[idx].ip) {
            if (ipMap.get(newIp) != -1) {
                cout << "Error: the IP " << newIp << " is already used by another device.\n";
                return false;
            }
            ipMap.remove(devices[idx].ip);
            ipMap.put(newIp, idx);
            devices[idx].ip = newIp;
        }
        devices[idx].type = newType;
        return true;
    }

    // ----- add / remove / update links -----
    bool addLink(const string& a, const string& b, int latency) {
        int x = findDevice(a);
        int y = findDevice(b);
        if (x == -1 || y == -1) {
            cout << "Error: one of the devices was not found.\n";
            return false;
        }
        if (x == y) {
            cout << "Error: a device cannot be linked to itself.\n";
            return false;
        }
        if (latency <= 0) {
            cout << "Error: latency must be greater than 0.\n";
            return false;
        }
        if (findEdge(x, y) != nullptr) {
            cout << "Error: these two devices are already linked.\n";
            return false;
        }
        addEdgeOneWay(x, y, latency);
        addEdgeOneWay(y, x, latency);
        return true;
    }

    bool removeLink(const string& a, const string& b) {
        int x = findDevice(a);
        int y = findDevice(b);
        if (x == -1 || y == -1 || findEdge(x, y) == nullptr) {
            cout << "Error: that link does not exist.\n";
            return false;
        }
        removeEdgeOneWay(x, y);
        removeEdgeOneWay(y, x);
        return true;
    }

    bool updateLink(const string& a, const string& b, int latency) {
        int x = findDevice(a);
        int y = findDevice(b);
        if (x == -1 || y == -1 || findEdge(x, y) == nullptr) {
            cout << "Error: that link does not exist.\n";
            return false;
        }
        if (latency <= 0) {
            cout << "Error: latency must be greater than 0.\n";
            return false;
        }
        findEdge(x, y)->latency = latency;
        findEdge(y, x)->latency = latency;
        return true;
    }
    // ----- device / link up and down (failure simulation) -----
    void setDeviceUpByIndex(int idx, bool up) { devices[idx].isUp = up; }

    bool setDeviceStatus(const string& key, bool up) {
        int idx = findDevice(key);
        if (idx == -1) {
            cout << "Error: device not found.\n";
            return false;
        }
        devices[idx].isUp = up;
        return true;
    }

    bool setLinkStatus(const string& a, const string& b, bool up) {
        int x = findDevice(a);
        int y = findDevice(b);
        if (x == -1 || y == -1 || findEdge(x, y) == nullptr) {
            cout << "Error: that link does not exist.\n";
            return false;
        }
        findEdge(x, y)->isUp = up;
        findEdge(y, x)->isUp = up;
        return true;
    }

    // ----- print the whole network -----
    void display() const {
        int n = countDevices();
        if (n == 0) {
            cout << "\nThe network is empty.\n";
            return;
        }
        cout << "\nDevices (" << n << "):\n";
        for (int i = 0; i < slotCount; i++) {
            if (!devices[i].exists) continue;
            cout << "  " << devices[i].name << "   IP " << devices[i].ip
                 << "   type " << devices[i].type
                 << "   [" << (devices[i].isUp ? "UP" : "DOWN") << "]\n";
        }
        cout << "\nLinks:\n";
        int linkCount = 0;
        for (int i = 0; i < slotCount; i++) {
            if (!devices[i].exists) continue;
            for (Edge* e = adj[i]; e != nullptr; e = e->next) {
                if (i < e->to) {
                    cout << "  " << devices[i].name << " <-> " << devices[e->to].name
                         << "   latency " << e->latency << " ms"
                         << "   [" << (e->isUp ? "UP" : "DOWN") << "]\n";
                    linkCount++;
                }
            }
        }
        if (linkCount == 0) cout << "  (no links yet)\n";
    }
};
