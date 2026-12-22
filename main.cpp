// Project 09: Banking Transaction Search System
#include <algorithm>
#include <chrono>
#include <cmath>
#include <fstream>
#include <iostream>
#include <random>
#include <string>
#include <unordered_set>
#include <vector>
using namespace std;

struct Txn { long long id; double amount; };
static long long ops = 0;   // ID comparisons made

// A: unsorted array + linear search
struct Linear {
    vector<Txn> v;
    void insert(const Txn& t) { v.push_back(t); }   // IDs are unique by assumption
    const Txn* find(long long id) const {
        for (const Txn& t : v) { ++ops; if (t.id == id) return &t; }
        return nullptr;
    }
    size_t memory() const { return v.capacity() * sizeof(Txn); }
};

// B: sorted array + binary search
struct Sorted {
    vector<Txn> v;
    size_t lower(long long id) const {
        size_t lo = 0, hi = v.size();
        while (lo < hi) {
            size_t m = lo + (hi - lo) / 2; ++ops;
            if (v[m].id < id) lo = m + 1; else hi = m;
        }
        return lo;
    }
    void insert(const Txn& t) { v.insert(v.begin() + lower(t.id), t); }
    const Txn* find(long long id) const {
        size_t i = lower(id);
        return i < v.size() && v[i].id == id ? &v[i] : nullptr;
    }
    size_t memory() const { return v.capacity() * sizeof(Txn); }
};

// C: hash table, separate chaining, h(id) = id mod capacity, max load 0.75
struct Hash {
    struct Node { Txn t; int next; };
    vector<Node> nodes;
    vector<int> head = vector<int>(16, -1);
    size_t slot(long long id) const { return (unsigned long long)id % head.size(); }
    void link(int i) { size_t s = slot(nodes[i].t.id); nodes[i].next = head[s]; head[s] = i; }
    void insert(const Txn& t) {
        if ((nodes.size() + 1) * 4 > head.size() * 3) {      // rehash
            head.assign(head.size() * 2, -1);
            for (int i = 0; i < (int)nodes.size(); ++i) link(i);
        }
        nodes.push_back({t, -1});
        link((int)nodes.size() - 1);
    }
    const Txn* find(long long id) const {
        for (int i = head[slot(id)]; i != -1; i = nodes[i].next) {
            ++ops; if (nodes[i].t.id == id) return &nodes[i].t;
        }
        return nullptr;
    }
    size_t memory() const { return nodes.capacity() * sizeof(Node) + head.capacity() * sizeof(int); }
};

// Reproducible data generator (fixed seed)
vector<Txn> generate(int n, const string& pattern) {
    mt19937_64 rng(42);
    unordered_set<long long> used;
    vector<Txn> d;
    while ((int)d.size() < n) {
        long long id = pattern == "collision" ? (long long)d.size() * (1LL << 20)
                                              : (long long)(rng() % 1000000000ULL);
        if (used.insert(id).second) d.push_back({id, (double)(rng() % 100000) / 100});
    }
    auto less = [](const Txn& a, const Txn& b) { return a.id < b.id; };
    if (pattern == "sorted") sort(d.begin(), d.end(), less);
    if (pattern == "reverse") sort(d.rbegin(), d.rend(), less);
    if (pattern == "collision") shuffle(d.begin(), d.end(), rng);
    return d;
}

double ms(chrono::steady_clock::time_point a) {
    return chrono::duration<double, milli>(chrono::steady_clock::now() - a).count();
}

template <class S>
void bench(const string& name, const vector<Txn>& d, const vector<long long>& q,
           long long expected, const string& pattern, ofstream& out) {
    for (int run = 1; run <= 5; ++run) {
        S s;
        auto t = chrono::steady_clock::now();
        for (const Txn& x : d) s.insert(x);
        double ins = ms(t);
        ops = 0;
        long long hits = 0;
        t = chrono::steady_clock::now();
        for (long long id : q) hits += s.find(id) != nullptr;
        double look = ms(t);
        if (hits != expected) { cerr << "FAILED: " << name << '\n'; exit(1); }
        out << name << ',' << pattern << ',' << d.size() << ',' << run << ',' << ins << ','
            << look << ',' << (double)ops / q.size() << ',' << s.memory() << '\n';
    }
}


// Interactive demonstration using sample banking transactions
void interactiveSearch() {
    vector<Txn> sample = {
        {101, 500.00},
        {205, 1000.00},
        {310, 750.00},
        {420, 2000.00},
        {525, 300.00}
    };

    Linear linear;
    Sorted binary;
    Hash hashTable;

    for (const Txn& t : sample) {
        linear.insert(t);
        binary.insert(t);
        hashTable.insert(t);
    }

    cout << "\n========== SAMPLE BANK TRANSACTIONS ==========\n";
    cout << "ID       Amount\n";
    for (const Txn& t : sample)
        cout << t.id << "     Rs. " << t.amount << '\n';

    while (true) {
        cout << "\n========== SEARCH MENU ==========\n";
        cout << "1. Linear Search\n";
        cout << "2. Binary Search\n";
        cout << "3. Hash Search\n";
        cout << "4. Back to Main Menu\n";
        cout << "Enter your choice: ";

        int choice;
        if (!(cin >> choice)) {
            cin.clear();
            cin.ignore(10000, '\n');
            cout << "Please enter a valid number.\n";
            continue;
        }

        if (choice == 4) return;
        if (choice < 1 || choice > 3) {
            cout << "Invalid choice. Select 1, 2, 3, or 4.\n";
            continue;
        }

        long long id;
        cout << "Enter Transaction ID to search: ";
        if (!(cin >> id)) {
            cin.clear();
            cin.ignore(10000, '\n');
            cout << "Invalid ID. Please enter a numeric transaction ID.\n";
            continue;
        }

        ops = 0;
        const Txn* result = nullptr;

        if (choice == 1) {
            result = linear.find(id);
            cout << "\nAlgorithm used: Linear Search\n";
        } else if (choice == 2) {
            result = binary.find(id);
            cout << "\nAlgorithm used: Binary Search\n";
        } else {
            result = hashTable.find(id);
            cout << "\nAlgorithm used: Hash Search\n";
        }

        if (result != nullptr) {
            cout << "Transaction Found!\n";
            cout << "Transaction ID: " << result->id << '\n';
            cout << "Amount: Rs. " << result->amount << '\n';
        } else {
            cout << "Transaction not found.\n";
        }
        cout << "ID comparisons: " << ops << '\n';
    }
}

void runBenchmark() {
    ofstream out("results.csv");
    if (!out) {
        cerr << "Could not create results.csv\n";
        return;
    }
    out << "approach,pattern,n,run,insert_ms,lookup_ms,comparisons_per_lookup,memory_bytes\n";
    for (string p : {"random", "sorted", "reverse", "collision"})
        for (int n : {100, 1000, 10000, 100000}) {
            if (p == "collision" && n > 10000) continue;
            auto d = generate(n, p);
            mt19937 rng(7);
            unordered_set<long long> ids;
            for (auto& x : d) ids.insert(x.id);
            vector<long long> q;
            long long expected = 0;
            for (int i = 0; i < 10000; ++i) {
                long long id = d[rng() % n].id;
                if (i % 2) id += 1;
                expected += ids.count(id);
                q.push_back(id);
            }
            bench<Linear>("Linear", d, q, expected, p, out);
            bench<Sorted>("BinarySearch", d, q, expected, p, out);
            bench<Hash>("HashTable", d, q, expected, p, out);
            cout << "OK " << p << " n=" << n << '\n';
        }
    out.close();
    cout << "\nBenchmark completed. Results saved in results.csv\n";
}

int main() {
    while (true) {
        cout << "\n========================================\n";
        cout << "   BANKING TRANSACTION SEARCH SYSTEM\n";
        cout << "========================================\n";
        cout << "1. Search a transaction manually\n";
        cout << "2. Run automatic algorithm benchmark\n";
        cout << "3. Exit\n";
        cout << "Enter your choice: ";

        int choice;
        if (!(cin >> choice)) {
            cin.clear();
            cin.ignore(10000, '\n');
            cout << "Please enter a valid number.\n";
            continue;
        }

        if (choice == 1) {
            interactiveSearch();
        } else if (choice == 2) {
            runBenchmark();
        } else if (choice == 3) {
            cout << "Thank you for using the Banking Transaction Search System!\n";
            break;
        } else {
            cout << "Invalid choice. Please select 1, 2, or 3.\n";
        }
    }
    return 0;
}
