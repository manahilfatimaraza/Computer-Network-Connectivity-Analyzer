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
