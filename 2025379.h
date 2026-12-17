#pragma once
#include <iostream>
#include "2025568.h"
using namespace std;


struct SortItem {
    int device;
    double value;
};

// true if a should stay before b (ties keep the original order = stable)
bool inOrder(const SortItem& a, const SortItem& b, bool descending) {
    return descending ? (a.value >= b.value) : (a.value <= b.value);
}

// Bubble sort: O(n^2)
void bubbleSort(SortItem items[], int n, bool descending, long long& comparisons) {
    for (int i = 0; i < n - 1; i++) {
        bool swapped = false;
        for (int j = 0; j < n - i - 1; j++) {
            comparisons++;
            if (!inOrder(items[j], items[j + 1], descending)) {
                SortItem temp = items[j];
                items[j] = items[j + 1];
                items[j + 1] = temp;
                swapped = true;
            }
        }
        if (!swapped) break;   // already sorted
    }    
}
// Insertion sort: O(n^2)
void insertionSort(SortItem items[], int n, bool descending, long long& comparisons) {
    for (int i = 1; i < n; i++) {
        SortItem key = items[i];
        int j = i - 1;
        while (j >= 0) {
            comparisons++;
            if (!inOrder(items[j], key, descending)) {
                items[j + 1] = items[j];
                j--;
            } else {
                break;
            }
        }
        items[j + 1] = key;
    }
}

// Merge sort: O(n log n), recursive
void mergeSortRange(SortItem items[], SortItem temp[], int left, int right,
                    bool descending, long long& comparisons) {
    if (left >= right) return;
    int mid = (left + right) / 2;
    mergeSortRange(items, temp, left, mid, descending, comparisons);
    mergeSortRange(items, temp, mid + 1, right, descending, comparisons);

    // merge the two sorted halves
    int i = left, j = mid + 1, k = left;
    while (i <= mid && j <= right) {
        comparisons++;
        if (inOrder(items[i], items[j], descending)) temp[k++] = items[i++];
        else temp[k++] = items[j++];
    }
    while (i <= mid) temp[k++] = items[i++];
    while (j <= right) temp[k++] = items[j++];
    for (k = left; k <= right; k++) items[k] = temp[k];
}

void mergeSort(SortItem items[], int n, bool descending, long long& comparisons) {
    if (n <= 1) return;
    SortItem* temp = new SortItem[n];
    mergeSortRange(items, temp, 0, n - 1, descending, comparisons);
    delete[] temp;
}
// Recursive DFS: gives every connected device the same group number
void markGroup(const Graph& g, int node, int groupId[], int id) {
    groupId[node] = id;
    for (Edge* e = g.firstEdge(node); e != nullptr; e = e->next) {
        if (g.linkUsable(e) && groupId[e->to] == -1)
            markGroup(g, e->to, groupId, id);
    }
}

// Returns the number of groups; devices that are down get -1. O(V + E)
int findGroups(const Graph& g, int groupId[]) {
    for (int i = 0; i < MAX_DEVICES; i++) groupId[i] = -1;
    int groups = 0;
    for (int i = 0; i < g.slots(); i++) {
        if (g.deviceUsable(i) && groupId[i] == -1) {
            markGroup(g, i, groupId, groups);
            groups++;
        }
    }
    return groups;
}

void showNetworkGroups(const Graph& g) {
    int groupId[MAX_DEVICES];
    int groups = findGroups(g, groupId);

    cout << "\nNetwork groups (devices that can talk to each other): " << groups << "\n";
    for (int gr = 0; gr < groups; gr++) {
        cout << "  Group " << (gr + 1) << ": ";
        bool first = true;
        for (int i = 0; i < g.slots(); i++) {
            if (groupId[i] == gr) {
                if (!first) cout << ", ";
                cout << g.getDevice(i).name;
                first = false;
            }
        }
        cout << "\n";
    }

    bool firstDown = true;
    for (int i = 0; i < g.slots(); i++) {
        if (g.deviceExists(i) && !g.getDevice(i).isUp) {
            cout << (firstDown ? "  Devices that are DOWN: " : ", ") << g.getDevice(i).name;
            firstDown = false;
        }
    }
    if (!firstDown) cout << "\n";

    if (groups > 1) cout << "  WARNING: the network is split into " << groups << " separate parts!\n";
}
// Take a device down (up = false) or bring it back, then show the groups
bool changeDeviceStatus(Graph& g, const string& key, bool up) {
    if (!g.setDeviceStatus(key, up)) return false;
    cout << "\nDevice " << g.getDevice(g.findDevice(key)).name
         << " is now " << (up ? "UP (restored)." : "DOWN.") << "\n";
    showNetworkGroups(g);
    return true;
}

// Same thing for a link
bool changeLinkStatus(Graph& g, const string& a, const string& b, bool up) {
    if (!g.setLinkStatus(a, b, up)) return false;
    cout << "\nLink " << g.getDevice(g.findDevice(a)).name << " <-> "
         << g.getDevice(g.findDevice(b)).name
         << " is now " << (up ? "UP (restored)." : "DOWN.") << "\n";
    showNetworkGroups(g);
    return true;
}

// Critical = its failure splits the network into more groups. O(V * (V + E))
void findCriticalDevices(Graph& g) {
    int groupId[MAX_DEVICES];
    int baseline = findGroups(g, groupId);
    bool foundAny = false;

    cout << "\nCritical devices (their failure would split the network):\n";
    for (int i = 0; i < g.slots(); i++) {
        if (!g.deviceUsable(i)) continue;

        g.setDeviceUpByIndex(i, false);          // pretend it fails
        int after = findGroups(g, groupId);
        g.setDeviceUpByIndex(i, true);           // put it back

        if (after > baseline) {
            cout << "  - " << g.getDevice(i).name << " (network would split into "
                 << after << " groups)\n";
            foundAny = true;
        }
    }
    if (!foundAny) cout << "  None. No single device failure splits the network.\n";
}
// Average latency of a device's links (-1 if it has none)
double averageLatency(const Graph& g, int device) {
    int total = 0, count = 0;
    for (Edge* e = g.firstEdge(device); e != nullptr; e = e->next) {
        total += e->latency;
        count++;
    }
    return count == 0 ? -1.0 : (double)total / count;
}

void showReport(const Graph& g, bool byConnections) {
    SortItem items[MAX_DEVICES];
    int n = 0;
    for (int i = 0; i < g.slots(); i++) {
        if (!g.deviceExists(i)) continue;
        if (byConnections) {
            items[n].device = i;
            items[n].value = g.degree(i);
            n++;
        } else {
            double avg = averageLatency(g, i);
            if (avg >= 0) {                  // skip devices with no links
                items[n].device = i;
                items[n].value = avg;
                n++;
            }
        }
    }
    if (n == 0) {
        cout << "\nNothing to report yet.\n";
        return;
    }

    long long comparisons = 0;
    // most connections first / lowest latency first
    mergeSort(items, n, byConnections, comparisons);

    if (byConnections) cout << "\nDevices sorted by number of connections (most first):\n";
    else cout << "\nDevices sorted by average link latency (lowest first):\n";
    for (int i = 0; i < n; i++) {
        cout << "  " << (i + 1) << ". " << g.getDevice(items[i].device).name << "  -  ";
        if (byConnections) cout << (int)items[i].value << " link(s)\n";
        else cout << items[i].value << " ms\n";
    }
    cout << "  (sorted with Merge Sort)\n";
}
// Runs all 3 sorts on the same data and prints how many comparisons each needed
void compareSorts(const char* label, const SortItem source[], int n) {
    SortItem* a = new SortItem[n];
    SortItem* b = new SortItem[n];
    SortItem* c = new SortItem[n];
    for (int i = 0; i < n; i++) a[i] = b[i] = c[i] = source[i];

    long long bubbleComps = 0, insertionComps = 0, mergeComps = 0;
    bubbleSort(a, n, false, bubbleComps);
    insertionSort(b, n, false, insertionComps);
    mergeSort(c, n, false, mergeComps);

    cout << "\n" << label << " (n = " << n << "), number of comparisons:\n";
    cout << "  Bubble sort    : " << bubbleComps << "\n";
    cout << "  Insertion sort : " << insertionComps << "\n";
    cout << "  Merge sort     : " << mergeComps << "\n";

    delete[] a;
    delete[] b;
    delete[] c;
}

void showComplexity(const Graph& g) {
    cout << "\n---------- TIME COMPLEXITY (V = devices, E = links) ----------\n";
    cout << "  Hash map lookup (name / IP)      O(1) on average\n";
    cout << "  Reachability (BFS / DFS)         O(V + E)\n";
    cout << "  Shortest path (Dijkstra + heap)  O((V + E) log V)\n";
    cout << "  All routes (recursion)           exponential in the worst case\n";
    cout << "  Network groups (recursive DFS)   O(V + E)\n";
    cout << "  Critical devices                 O(V * (V + E))\n";
    cout << "  Bubble sort / Insertion sort     O(n^2)\n";
    cout << "  Merge sort                       O(n log n)\n";

    // real data: devices of the current network, by connections
    SortItem items[MAX_DEVICES];
    int n = 0;
    for (int i = 0; i < g.slots(); i++) {
        if (g.deviceExists(i)) {
            items[n].device = i;
            items[n].value = g.degree(i);
            n++;
        }
    }
    if (n >= 2) compareSorts("Your network", items, n);

    // bigger test: 1000 pseudo-random numbers
    const int BIG = 1000;
    SortItem* big = new SortItem[BIG];
    unsigned long long seed = 12345;
    for (int i = 0; i < BIG; i++) {
        seed = (seed * 1103515245ULL + 12345ULL) % 2147483648ULL;
        big[i].device = i;
        big[i].value = (double)(seed % 10000);
    }
    compareSorts("Benchmark with random data", big, BIG);
    delete[] big;
    cout << "\nMerge sort needs far fewer comparisons as the data gets bigger.\n";
}