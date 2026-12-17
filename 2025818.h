// =====================================================================
//  PART 2 - PATH ALGORITHMS (2025818.h)
//  Project: Computer Network Connectivity Analyzer (CS-222 DSA)
//  Needs:   2025568.h(Graph)
//  Gives:   Stack, Queue, MinHeap, BFS, DFS, Dijkstra, all routes
//  Compile the whole project with:  g++ -std=c++11 -o analyzer part4_main.cpp
//  (part4_main.cpp includes the other files, so keep all 4 in one folder)
// =====================================================================

#pragma once
#include "2025568.h"

// =====================================================================
// =====================================================================
//  PART 2 - PATH ALGORITHMS
//  Stack, Queue, MinHeap (our own implementations), then:
//    - Reachability check with BFS (queue) and DFS (stack)
//    - Shortest path with Dijkstra's algorithm (min-heap)
//    - All possible routes with recursion (backtracking DFS)
//  Only devices/links that are UP are used by these algorithms.
// =====================================================================
// =====================================================================

// ---------------------------------------------------------------------
//  Stack (array based, LIFO). push / pop / isEmpty are all O(1).
// ---------------------------------------------------------------------
class Stack {
private:
    int data[MAX_DEVICES];
    int topIndex;

public:
    Stack() : topIndex(-1) {}
    bool isEmpty() const { return topIndex == -1; }
    void push(int value) {
        if (topIndex < MAX_DEVICES - 1) data[++topIndex] = value;
    }
    int pop() { return data[topIndex--]; }
};

// ---------------------------------------------------------------------
//  Queue (circular array based, FIFO). enqueue / dequeue are O(1).
// ---------------------------------------------------------------------
class Queue {
private:
    int data[MAX_DEVICES];
    int head;
    int count;

public:
    Queue() : head(0), count(0) {}
    bool isEmpty() const { return count == 0; }
    void enqueue(int value) {
        if (count < MAX_DEVICES) {
            data[(head + count) % MAX_DEVICES] = value;
            count++;
        }
    }
    int dequeue() {
        int value = data[head];
        head = (head + 1) % MAX_DEVICES;
        count--;
        return value;
    }
};

// ---------------------------------------------------------------------
//  MinHeap: always gives the item with the smallest distance first.
//  push / pop are O(log n). Used by Dijkstra.
// ---------------------------------------------------------------------
struct HeapItem {
    int node;
    int dist;
};

const int MAX_HEAP = MAX_DEVICES * MAX_DEVICES + MAX_DEVICES;

class MinHeap {
private:
    HeapItem data[MAX_HEAP];
    int size;

    void swapItems(int a, int b) {
        HeapItem temp = data[a];
        data[a] = data[b];
        data[b] = temp;
    }

public:
    MinHeap() : size(0) {}
    bool isEmpty() const { return size == 0; }

    void push(int node, int dist) {
        if (size >= MAX_HEAP) return;
        data[size].node = node;
        data[size].dist = dist;
        int i = size++;
        // move the new item up while it is smaller than its parent
        while (i > 0 && data[(i - 1) / 2].dist > data[i].dist) {
            swapItems(i, (i - 1) / 2);
            i = (i - 1) / 2;
        }
    }

    HeapItem pop() {
        HeapItem smallest = data[0];
        data[0] = data[--size];
        int i = 0;
        // move the item down while a child is smaller
        while (true) {
            int left = 2 * i + 1;
            int right = 2 * i + 2;
            int smallestIndex = i;
            if (left < size && data[left].dist < data[smallestIndex].dist) smallestIndex = left;
            if (right < size && data[right].dist < data[smallestIndex].dist) smallestIndex = right;
            if (smallestIndex == i) break;
            swapItems(i, smallestIndex);
            i = smallestIndex;
        }
        return smallest;
    }
};

// ---------------------------------------------------------------------
//  Reachability with BFS (uses a Queue). Time: O(V + E)
// ---------------------------------------------------------------------
bool reachableBFS(const Graph& g, int src, int dst) {
    if (!g.deviceUsable(src) || !g.deviceUsable(dst)) return false;

    bool visited[MAX_DEVICES] = { false };
    Queue q;
    q.enqueue(src);
    visited[src] = true;

    while (!q.isEmpty()) {
        int current = q.dequeue();
        if (current == dst) return true;
        for (Edge* e = g.firstEdge(current); e != nullptr; e = e->next) {
            if (g.linkUsable(e) && !visited[e->to]) {
                visited[e->to] = true;
                q.enqueue(e->to);
            }
        }
    }
    return false;
}

// ---------------------------------------------------------------------
//  Reachability with DFS (uses a Stack). Time: O(V + E)
// ---------------------------------------------------------------------
bool reachableDFS(const Graph& g, int src, int dst) {
    if (!g.deviceUsable(src) || !g.deviceUsable(dst)) return false;

    bool visited[MAX_DEVICES] = { false };
    Stack s;
    s.push(src);
    visited[src] = true;

    while (!s.isEmpty()) {
        int current = s.pop();
        if (current == dst) return true;
        for (Edge* e = g.firstEdge(current); e != nullptr; e = e->next) {
            if (g.linkUsable(e) && !visited[e->to]) {
                visited[e->to] = true;
                s.push(e->to);
            }
        }
    }
    return false;
}

// Prints the result of both searches
void showReachability(const Graph& g, int a, int b) {
    cout << "\nChecking connection: " << g.getDevice(a).name
         << " -> " << g.getDevice(b).name << "\n";
    if (!g.deviceUsable(a) || !g.deviceUsable(b))
        cout << "  Note: one of these devices is down.\n";
    cout << "  BFS (queue): " << (reachableBFS(g, a, b) ? "REACHABLE" : "NOT reachable") << "\n";
    cout << "  DFS (stack): " << (reachableDFS(g, a, b) ? "REACHABLE" : "NOT reachable") << "\n";
}

// ---------------------------------------------------------------------
//  Shortest path with Dijkstra's algorithm (uses a MinHeap).
//  Time: O((V + E) log V)
// ---------------------------------------------------------------------
void showShortestPath(const Graph& g, int src, int dst) {
    if (!g.deviceUsable(src) || !g.deviceUsable(dst)) {
        cout << "\nOne of these devices is down, so there is no path.\n";
        return;
    }

    int dist[MAX_DEVICES];     // best known latency from src
    int prev[MAX_DEVICES];     // previous device on the best path
    bool done[MAX_DEVICES];    // true when the best distance is final
    for (int i = 0; i < MAX_DEVICES; i++) {
        dist[i] = INF;
        prev[i] = -1;
        done[i] = false;
    }

    MinHeap heap;
    dist[src] = 0;
    heap.push(src, 0);

    while (!heap.isEmpty()) {
        HeapItem top = heap.pop();
        int u = top.node;
        if (done[u]) continue;          // skip outdated heap entries
        done[u] = true;

        for (Edge* e = g.firstEdge(u); e != nullptr; e = e->next) {
            if (!g.linkUsable(e)) continue;
            int v = e->to;
            if (dist[u] + e->latency < dist[v]) {
                dist[v] = dist[u] + e->latency;
                prev[v] = u;
                heap.push(v, dist[v]);
            }
        }
    }

    if (dist[dst] == INF) {
        cout << "\nNo path exists between " << g.getDevice(src).name
             << " and " << g.getDevice(dst).name << ".\n";
        return;
    }

    // The path was stored backwards (dst -> src). A Stack reverses it.
    Stack reversePath;
    for (int node = dst; node != -1; node = prev[node]) reversePath.push(node);

    cout << "\nShortest path: ";
    bool first = true;
    while (!reversePath.isEmpty()) {
        if (!first) cout << " -> ";
        cout << g.getDevice(reversePath.pop()).name;
        first = false;
    }
    cout << "\nTotal latency: " << dist[dst] << " ms\n";
}
// ---------------------------------------------------------------------
//  All possible routes (recursion + backtracking).
//  Worst case time is exponential, so we stop after MAX_ROUTES routes.
// ---------------------------------------------------------------------
const int MAX_ROUTES = 50;

void findAllRoutes(const Graph& g, int current, int target, bool visited[],
                   int path[], int pathLen, int latency, int& count) {
    if (count >= MAX_ROUTES) return;

    // base case: we reached the target, print this route
    if (current == target) {
        count++;
        cout << "  Route " << count << ": ";
        for (int i = 0; i < pathLen; i++) {
            if (i > 0) cout << " -> ";
            cout << g.getDevice(path[i]).name;
        }
        cout << "   (latency " << latency << " ms)\n";
        return;
    }

    // recursive case: try every usable neighbour we have not visited yet
    for (Edge* e = g.firstEdge(current); e != nullptr; e = e->next) {
        if (g.linkUsable(e) && !visited[e->to]) {
            visited[e->to] = true;           // choose
            path[pathLen] = e->to;
            findAllRoutes(g, e->to, target, visited, path, pathLen + 1,
                          latency + e->latency, count);
            visited[e->to] = false;          // un-choose (backtrack)
        }
    }
}

void showAllRoutes(const Graph& g, int src, int dst) {
    if (src == dst) {
        cout << "\nChoose two different devices.\n";
        return;
    }
    if (!g.deviceUsable(src) || !g.deviceUsable(dst)) {
        cout << "\nOne of these devices is down, so there are no routes.\n";
        return;
    }

    bool visited[MAX_DEVICES] = { false };
    int path[MAX_DEVICES];
    int count = 0;

    visited[src] = true;
    path[0] = src;

    cout << "\nAll routes from " << g.getDevice(src).name
         << " to " << g.getDevice(dst).name << ":\n";
    findAllRoutes(g, src, dst, visited, path, 1, 0, count);

    if (count == 0) cout << "  No route exists.\n";
    else if (count >= MAX_ROUTES) cout << "  (stopped after " << MAX_ROUTES << " routes)\n";
    else cout << "  Total routes found: " << count << "\n";
}
