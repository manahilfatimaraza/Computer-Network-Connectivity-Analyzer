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