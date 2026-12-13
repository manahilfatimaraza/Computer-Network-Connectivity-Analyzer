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