#pragma once
#include <iostream>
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