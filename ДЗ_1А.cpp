#include <random>
#include <utility>
#include <algorithm>
#include <iomanip>
#include <iostream>
#include <vector>
#include <numeric>
#include <set>
using namespace std;

const int N = 10000;
using Edges = set<pair<int, int>>;

Edges model(int groups, const vector<int>& jumps) {
    Edges edges;
    int size = N / groups;
    for (int g = 0; g < groups; ++g) {
        int h = g * size;
        for (int j = 1; j < size; ++j) {
            edges.insert({h, h + j});
            for (int d = 1; d <= 4; ++d) {
                int v = h + 1 + (j - 1 + d) % (size - 1);
                edges.insert({h + j, v});
            }
        }
        for (int d : jumps)
            edges.insert({h, (g + d) % groups * size});
    }
    return edges;
}

Edges randomGraph(size_t m) {
    mt19937 gen(42);
    uniform_int_distribution<int> vertex(0, N - 1);
    Edges edges;
    while (edges.size() < m) {
        int u = vertex(gen);
        int v = vertex(gen);
        if (u != v) edges.insert({u, v});
    }
    return edges;
}

void measure(const Edges& edges, int removed = 0) {
    vector<vector<int>> adj(N);
    for (auto [u, v] : edges) {
        adj[u].push_back(v);
        adj[v].push_back(u);
    }

    vector<int> order(N);
    iota(order.begin(), order.end(), 0);
    sort(order.begin(), order.end(), [&](int a, int b) {
        if (adj[a].size() != adj[b].size())
            return adj[a].size() > adj[b].size();
        return a < b;
    });
    vector<bool> gone(N), seen(N);
    for (int i = 0; i < removed; ++i) gone[order[i]] = true;

    int components = 0, largest = 0, diameter = -1;
    int first = -1, last = -1;
    long long good = 0;
    vector<int> dist(N), q(N);
    for (int start = 0; start < N; ++start) {
        if (gone[start]) continue;
        fill(dist.begin(), dist.end(), -1);
        dist[start] = 0;
        q[0] = start;
        int tail = 1;
        for (int head = 0; head < tail; ++head) {
            int u = q[head];
            for (int v : adj[u]) {
                if (gone[v] || dist[v] != -1) continue;
                dist[v] = dist[u] + 1;
                q[tail++] = v;
                if (dist[v] <= 6) ++good;
            }
        }

        if (!seen[start]) {
            ++components;
            largest = max(largest, tail);
            for (int i = 0; i < tail; ++i) seen[q[i]] = true;
        }
        int end = q[tail - 1];
        if (dist[end] > diameter) {
            diameter = dist[end];
            first = start;
            last = end;
        }
    }

    long long left = N - removed;
    long long total = left * (left - 1) / 2;
    good /= 2;
    cout << "Дуг до удаления: " << edges.size()
         << ", компонент: " << components << '\n'
         << "Крупнейшая: " << largest << " из " << left
         << ", диаметр: " << diameter << '\n'
         << "Пара: " << first << " и " << last << '\n'
         << "До 6 шагов: " << good << " из " << total
         << " (" << fixed << setprecision(5)
         << 100.0 * good / total << "%)\n" << endl;
}

int main() {
    Edges base = model(100, {1});
    measure(base);
    measure(base, 5);
    measure(randomGraph(base.size()));
    measure(model(50, {1}));
    measure(model(100, {1, 10}));
}
