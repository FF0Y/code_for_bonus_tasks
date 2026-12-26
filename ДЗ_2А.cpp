#include <iostream>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>
using namespace std;

using Names = vector<string>;
using Book = vector<Names>;
using Mask = unsigned long long;

bool holds(const string& clause, const set<string>& chosen) {
    istringstream input(clause);
    string x;
    while (input >> x) {
        if (x[0] == '-') {
            if (!chosen.count(x.substr(1))) return true;
        } else if (chosen.count(x)) {
            return true;
        }
    }
    return false;
}

bool allowed(const set<string>& chosen, const Names& required,
             const Names& banned) {
    for (const string& x : required)
        if (!chosen.count(x)) return false;
    for (const string& x : banned)
        if (chosen.count(x)) return false;

    set<string> used;
    for (const string& x : chosen) {
        string name = x.substr(0, x.find_first_of("0123456789"));
        if (!used.insert(name).second) return false;
    }
    return true;
}

void resolve(const Names& items, const Book& rules,
             const Names& required, const Names& banned = {}) {
    if (items.size() >= 64 || rules.size() >= 64)
        throw invalid_argument("Слишком много вариантов для перебора");
    vector<Mask> failures, answers;
    size_t best = items.size() + 1;
    for (Mask m = 0; m < (1ULL << items.size()); ++m) {
        set<string> chosen;
        for (size_t j = 0; j < items.size(); ++j)
            if ((m >> j) & 1) chosen.insert(items[j]);
        if (!allowed(chosen, required, banned)) continue;

        Mask bad = 0;
        for (size_t j = 0; j < rules.size(); ++j)
            for (const string& clause : rules[j])
                if (!holds(clause, chosen)) bad |= 1ULL << j;
        failures.push_back(bad);
        if (bad != 0) continue;
        if (chosen.size() < best) {
            best = chosen.size();
            answers.clear();
        }
        if (chosen.size() == best) answers.push_back(m);
    }

    if (!answers.empty()) {
        for (Mask m : answers) {
            cout << "SAT:";
            for (size_t j = 0; j < items.size(); ++j)
                if ((m >> j) & 1) cout << " " << items[j];
            cout << '\n';
        }
        return;
    }

    vector<Mask> cores;
    for (Mask group = 0; group < (1ULL << rules.size()); ++group) {
        bool minimal = true;
        for (Mask core : cores)
            if ((group & core) == core) minimal = false;
        if (!minimal) continue;

        bool conflict = true;
        for (Mask bad : failures)
            if ((group & bad) == 0) conflict = false;
        if (!conflict) continue;

        cores.push_back(group);
        cout << "UNSAT:";
        for (size_t j = 0; j < rules.size(); ++j)
            if ((group >> j) & 1) cout << " " << j + 1;
        cout << '\n';
    }
}

int main() {
    // s = smelter, t = station, b = belt, i = inserter, p = power
    Names items = {"s1", "t1", "b1", "b2", "i1", "i2", "p1", "p2"};
    Book book = {
        {"-s1 b1 b2", "-s1 i1 i2"},
        {"-b1 i1", "-b1 p2"},
        {"-b2 i2", "-b2 p1"},
        {"-i2 -p2"},
        {"-t1 b2", "-t1 p2"}
    };
    resolve(items, book, {"s1"});
    resolve(items, book, {"s1", "t1"});
    resolve(items, book, {"s1"}, {"i1"});
}
