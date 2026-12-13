/*
 * =====================================================================
 *  Smart Student Budget Shopping System
 *  A Comparative Study of Greedy, Dynamic Programming and Brute Force
 * =====================================================================
 *  Course      : CSE 232 (Algorithms), BUBT — Team Project, Fall 2026
 *  Language    : C++17
 *
 *  Problem:
 *      A student has a limited budget. Each product has a price and an
 *      importance value per unit. Divisible products (rice, oil ...) can
 *      be bought partly; whole products (notebook, calculator ...) are
 *      bought completely or not at all. Goal: maximise total value
 *      without exceeding the budget.
 *
 *  Algorithms compared:
 *      1. Brute Force  - tries every subset of whole items   O(2^k * n)
 *      2. Greedy       - best value/price ratio first        O(n log n)
 *                        (uses our own merge sort)
 *      3. Knapsack DP  - 0/1 knapsack + fractional fill      O(n * B)
 *
 *  How to run:
 *      g++ -std=c++17 -O2 main.cpp -o budget
 *      ./budget                  -> interactive menu
 *      ./budget --test           -> correctness tests
 *      ./budget --experiments    -> runtime experiments (CSV in results/)
 * =====================================================================
 */

#include <iostream>
#include <vector>
#include <string>
#include <iomanip>
#include <algorithm>
#include <cmath>
#include <cctype>
#include <climits>
#include <limits>
#include <numeric>
#include <random>
#include <chrono>
#include <fstream>
#include <filesystem>
#include <functional>
#include <map>

using namespace std;
struct Item {
    string name;
    string unit;       // kg, litre, piece, etc.
    int price;         // price for one unit
    int value;         // importance value for one unit
    bool divisible;    // true = can buy a fraction; false = whole item only
    double maxQty;     // maximum available quantity
};
struct Result {
    string algorithm;
    vector<double> quantity;
    double cost = 0.0;
    double value = 0.0;
};

struct Stats { double mean = 0, sd = 0, mn = 0, mx = 0; };

const double EPS = 1e-8;
const int MAX_BUDGET = 20000;
const int MAX_ITEMS = 100;        // limit for interactive input only
const int MAX_BRUTE_ITEMS = 25;   // brute force limit on whole items
const int EXP_REPS = 10;          // repetitions per experiment point
const char* FAMILY_NAME[3] = {"random", "correlated", "greedy-trap"};

int readInt(const string& prompt, int low, int high) {
    int x;
    while (true) {
        cout << prompt;
        if (cin >> x && x >= low && x <= high) return x;
        if (cin.eof()) { cout << "\nInput closed. Exiting.\n"; exit(0); }   // avoid infinite loop
        cout << "Invalid input. Please enter a number from " << low << " to " << high << ".\n";
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
    }
}

double readDouble(const string& prompt, double low, double high) {
    double x;
    while (true) {
        cout << prompt;
        if (cin >> x && isfinite(x) && x >= low && x <= high) return x;
        if (cin.eof()) { cout << "\nInput closed. Exiting.\n"; exit(0); }
        cout << "Invalid input. Please enter a valid number from " << low << " to " << high << ".\n";
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
    }
}

string readName(const string& prompt) { string s; cout << prompt; getline(cin >> ws, s); return s; }

string toLowerText(string s) { for (char& c : s) c = (char)tolower((unsigned char)c); return s; }

bool isDivisibleUnit(const string& unit) {
    string u = toLowerText(unit); return u == "kg" || u == "g" || u == "litre" || u == "liter" || u == "ml";
}

bool isWholeUnit(const string& unit) { string u = toLowerText(unit); return u == "piece" || u == "pcs"; }

Item makeItem(const string& name, const string& unit, int price, int value, double maxQty) {
    return {name, unit, price, value, isDivisibleUnit(unit), maxQty};
}

vector<Item> makeDefaultItems() {
    return {
        makeItem("Rice", "kg", 80, 20, 5.0),       makeItem("Lentil", "kg", 120, 30, 3.0),
        makeItem("Cooking Oil", "litre", 180, 35, 2.0), makeItem("Sugar", "kg", 140, 20, 3.0),
        makeItem("Flour", "kg", 65, 16, 4.0),      makeItem("Notebook", "piece", 100, 25, 1.0),
        makeItem("Calculator", "piece", 300, 50, 1.0), makeItem("USB Drive", "piece", 250, 35, 1.0),
        makeItem("Water Bottle", "piece", 150, 15, 1.0)
    };
}

void showItems(const vector<Item>& items) {
    cout << "\n---------------- PRODUCT LIST ----------------\n";
    cout << left << setw(5) << "No." << setw(20) << "Product" << setw(10) << "Unit"
         << setw(12) << "Price" << setw(10) << "Value" << setw(14) << "Type" << "Max Qty\n";
    cout << string(85, '-') << "\n";
    for (int i = 0; i < (int)items.size(); i++) {
        cout << left << setw(5) << i + 1 << setw(20) << items[i].name << setw(10) << items[i].unit
             << setw(12) << items[i].price << setw(10) << items[i].value
             << setw(14) << (items[i].divisible ? "Divisible" : "Whole") << items[i].maxQty << "\n";
    }
    cout << "----------------------------------------------\n";
}

void addProduct(vector<Item>& items) {
    if ((int)items.size() >= MAX_ITEMS) { cout << "Maximum product limit reached.\n"; return; }
    Item x;
    x.name = readName("Product name: ");
    while (true) {
        x.unit = toLowerText(readName("Unit (kg/g/litre/ml/piece/pcs): "));
        if (!cin) return;
        if (isDivisibleUnit(x.unit) || isWholeUnit(x.unit)) break;
        cout << "Unknown unit. Please use one of the listed units.\n";
    }
    x.price = readInt("Price per unit (Tk): ", 1, 1000000);
    x.value = readInt("Importance value per unit (0-100000): ", 0, 100000);
    x.divisible = isDivisibleUnit(x.unit);
    cout << "Detected type: " << (x.divisible ? "Divisible" : "Whole") << "\n";
    x.maxQty = x.divisible ? readDouble("Maximum available quantity: ", 0.01, 100000.0) : 1.0;
    items.push_back(x);
    cout << "Product added successfully.\n";
}

void updateProductPrice(vector<Item>& items) {
    if (items.empty()) { cout << "No products available.\n"; return; }
    showItems(items);
    int id = readInt("Enter product number to update: ", 1, (int)items.size());
    items[id - 1].price = readInt("Enter new price per unit (Tk): ", 1, 1000000);
    cout << "Price updated successfully.\n";
}

double ratioOf(const Item& x) { return x.price == 0 ? 0.0 : (double)x.value / x.price; }

// Merge sort (own implementation) on item indices, descending value/price ratio. O(n log n), stable.
void mergeIndices(vector<int>& ids, vector<int>& temp, int left, int mid, int right,
                  const vector<Item>& items) {
    int i = left, j = mid + 1, k = left;
    while (i <= mid && j <= right) {
        if (ratioOf(items[ids[i]]) >= ratioOf(items[ids[j]])) temp[k++] = ids[i++];
        else temp[k++] = ids[j++];
    }
    while (i <= mid) temp[k++] = ids[i++];
    while (j <= right) temp[k++] = ids[j++];
    for (int p = left; p <= right; p++) ids[p] = temp[p];
}

void mergeSortIndices(vector<int>& ids, vector<int>& temp, int left, int right,
                      const vector<Item>& items) {
    if (left >= right) return;
    int mid = left + (right - left) / 2;
    mergeSortIndices(ids, temp, left, mid, items);
    mergeSortIndices(ids, temp, mid + 1, right, items);
    mergeIndices(ids, temp, left, mid, right, items);
}

vector<int> sortedByRatio(const vector<Item>& items, const vector<int>& ids) {
    vector<int> result = ids, temp(ids.size());
    if (!result.empty()) mergeSortIndices(result, temp, 0, (int)result.size() - 1, items);
    return result;
}


void splitItems(const vector<Item>& items, vector<int>& wholeIds, vector<int>& divisibleIds) {
    wholeIds.clear(); divisibleIds.clear();
    for (int i = 0; i < (int)items.size(); i++)
        (items[i].divisible ? divisibleIds : wholeIds).push_back(i);
}

Result makeResult(const vector<Item>& items, const vector<double>& qty, const string& name) {
    Result r; r.algorithm = name; r.quantity = qty;
    for (int i = 0; i < (int)items.size(); i++) {
        r.cost += qty[i] * items[i].price;
        r.value += qty[i] * items[i].value;
    }
    return r;
}

// Spend `availableBudget` on divisible items in descending ratio order. Returns the gained value.
double fractionalFill(const vector<Item>& items, const vector<int>& sortedDivisibleIds,
                      double availableBudget, vector<double>* qtyOut) {
    double gainedValue = 0.0, remaining = availableBudget;
    for (int id : sortedDivisibleIds) {
        if (remaining <= EPS) break;
        const Item& x = items[id];
        double takeQty = min(x.maxQty, remaining / x.price);
        if (takeQty > EPS) {
            gainedValue += takeQty * x.value;
            remaining -= takeQty * x.price;
            if (qtyOut != nullptr) (*qtyOut)[id] += takeQty;
        }
    }
    return gainedValue;
}

// Take items by best value/price ratio; whole items are skipped when unaffordable.
Result greedyAlgorithm(const vector<Item>& items, int budget) {
    vector<int> allIds(items.size()); iota(allIds.begin(), allIds.end(), 0); allIds = sortedByRatio(items, allIds);
    vector<double> qty(items.size(), 0.0);
    double remaining = budget;
    for (int id : allIds) {
        if (remaining <= EPS) break;
        const Item& x = items[id];
        if (x.divisible) {
            double takeQty = min(x.maxQty, remaining / x.price);
            if (takeQty > EPS) { qty[id] = takeQty; remaining -= takeQty * x.price; }
        } else if (x.price <= remaining + EPS) {
            qty[id] = 1.0;
            remaining -= x.price;
        }
    }
    return makeResult(items, qty, "Greedy");
}

// LP relaxation: every item may be bought fractionally. No feasible solution can beat this value,
// so (algorithm value / bound) measures the quality of Greedy and DP without knowing the optimum.
double fractionalUpperBound(const vector<Item>& items, int budget) {
    vector<int> ids(items.size()); iota(ids.begin(), ids.end(), 0); ids = sortedByRatio(items, ids);
    double remaining = budget, bound = 0.0;
    for (int id : ids) {
        if (remaining <= EPS) break;
        double take = min(items[id].maxQty, remaining / items[id].price);
        bound += take * items[id].value;
        remaining -= take * items[id].price;
    }
    return bound;
}


// 0/1 knapsack over whole items (1-D table, exact-spend semantics) + fractional fill for the rest.
// take[i][b] records the decision so the chosen items can be rebuilt. Time O(nB), space O(kB) bytes.
Result knapsackDP(const vector<Item>& items, int budget) {
    vector<int> wholeIds, divIds; splitItems(items, wholeIds, divIds); divIds = sortedByRatio(items, divIds);
    int k = (int)wholeIds.size();
    const long long NEG = LLONG_MIN / 4;

    vector<long long> dp(budget + 1, NEG);          // dp[b] = best whole-item value costing exactly b
    dp[0] = 0;
    vector<vector<char>> take(k, vector<char>(budget + 1, 0));
    for (int i = 0; i < k; i++) {
        const Item& x = items[wholeIds[i]];
        for (int b = budget; b >= x.price; b--) {  // descending b: each item is used at most once
            long long prev = dp[b - x.price];
            if (prev != NEG && prev + x.value > dp[b]) { dp[b] = prev + x.value; take[i][b] = 1; }
        }
    }

    int bestSpend = 0;
    double bestTotal = -1.0;
    for (int b = 0; b <= budget; b++) {
        if (dp[b] == NEG) continue;
        double total = (double)dp[b] + fractionalFill(items, divIds, budget - b, nullptr);
        if (total > bestTotal + EPS) { bestTotal = total; bestSpend = b; }
    }

    vector<double> qty(items.size(), 0.0);
    int b = bestSpend;
    for (int i = k - 1; i >= 0; i--) {
        if (take[i][b]) { qty[wholeIds[i]] = 1.0; b -= items[wholeIds[i]].price; }
    }
    fractionalFill(items, divIds, budget - bestSpend, &qty);
    return makeResult(items, qty, "Knapsack DP");
}

// Input generator. family 0 = random, 1 = correlated (value ~ price, ratios nearly equal),
// 2 = greedy-trap (cheap decoys with ratio 2.0 block one big item of price B and ratio 1.5).
vector<Item> generateItems(int n, int family, int B, double wholeFrac, mt19937& rng) {
    vector<Item> items;
    uniform_real_distribution<double> U(0.0, 1.0);
    for (int i = 0; i < n; i++) {
        string nm = "Item" + to_string(i + 1);
        if (family == 2) {
            if (i % 2 == 0) { int p = 1 + (int)(rng() % 10); items.push_back({nm, "piece", p, 2 * p, false, 1.0}); }
            else items.push_back({nm, "piece", B, B * 3 / 2, false, 1.0});
            continue;
        }
        int p = 10 + (int)(rng() % 491);
        int v = family == 0 ? 1 + (int)(rng() % 1000) : max(1, (int)(p * (0.9 + 0.2 * U(rng))));
        if (U(rng) < wholeFrac) items.push_back({nm, "piece", p, v, false, 1.0});
        else items.push_back({nm, "kg", p, v, true, 0.5 * (1 + (int)(rng() % 10))});
    }
    return items;
}

double timeMs(const function<void()>& f) {
    auto t0 = chrono::steady_clock::now(); f();
    return chrono::duration<double, milli>(chrono::steady_clock::now() - t0).count();
}

Stats summarize(const vector<double>& v) {
    Stats s;
    if (v.empty()) return s;
    s.mn = *min_element(v.begin(), v.end());
    s.mx = *max_element(v.begin(), v.end());
    s.mean = accumulate(v.begin(), v.end(), 0.0) / v.size();
    double ss = 0.0;
    for (double x : v) ss += (x - s.mean) * (x - s.mean);
    s.sd = v.size() > 1 ? sqrt(ss / (v.size() - 1)) : 0.0;   // sample standard deviation
    return s;
}

// One CSV row. growth_exp = log2(mean / previous mean) of the same (family, algorithm) series:
// ~p when n (or B) doubles and time ~ n^p; ~4 for Brute Force when k grows by 4 (time ~ 2^k).
void emitRow(ofstream& f, const string& fam, int n, int B, const string& algo,
             const vector<double>& t, map<string, double>& prev) {
    Stats s = summarize(t);
    string key = fam + "|" + algo;
    f << fam << "," << n << "," << B << "," << algo << "," << t.size() << "," << fixed
      << setprecision(6) << s.mean << "," << s.sd << "," << s.mn << "," << s.mx << ",";
    if (prev.count(key) && prev[key] > 0 && s.mean > 0) f << log2(s.mean / prev[key]);
    f << "\n";
    prev[key] = s.mean;
}

Result bruteForce(const vector<Item>& items, int budget);   // defined in Member 3 part

void runExperiments() {
    filesystem::create_directories("results");
    ofstream fn("results/runtime_vs_n.csv"), fb("results/runtime_vs_budget.csv");
    ofstream fk("results/runtime_brute.csv"), fq("results/quality.csv");
    if (!fn || !fb || !fk || !fq) { cout << "Cannot write into results/ folder.\n"; return; }
    const string H = "family,n,budget,algorithm,reps,mean_ms,std_ms,min_ms,max_ms,growth_exp\n";
    fn << H; fb << H; fk << H;
    fq << "family,n,budget,reps,greedy_over_opt_mean,greedy_over_opt_std,greedy_over_opt_min,"
          "opt_over_ub_mean,greedy_over_ub_mean\n";
    map<string, double> prev;

    // Exp 1 (runtime vs n, n doubles) + Exp 2 (solution quality). Budget grows with n: B = min(20000, 40n).
    cout << "Experiment 1/3: runtime and quality vs n ...\n";
    for (int fam = 0; fam < 3; fam++) {
        for (int n : {10, 20, 40, 80, 160, 320, 640}) {
            int B = min(MAX_BUDGET, 40 * n);
            vector<double> tg, td, rg, ru, gu;
            for (int rep = 0; rep < EXP_REPS; rep++) {
                mt19937 rng(fam * 1000003u + n * 101u + rep);        // fixed seeds -> reproducible
                vector<Item> items = generateItems(n, fam, B, 0.5, rng);
                Result g, d;
                tg.push_back(timeMs([&] { g = greedyAlgorithm(items, B); }));
                td.push_back(timeMs([&] { d = knapsackDP(items, B); }));
                double ub = fractionalUpperBound(items, B);
                rg.push_back(d.value > 0 ? g.value / d.value : 1.0);
                ru.push_back(ub > 0 ? d.value / ub : 1.0);
                gu.push_back(ub > 0 ? g.value / ub : 1.0);
            }
            emitRow(fn, FAMILY_NAME[fam], n, B, "Greedy", tg, prev);
            emitRow(fn, FAMILY_NAME[fam], n, B, "Knapsack DP", td, prev);
            Stats a = summarize(rg);
            fq << FAMILY_NAME[fam] << "," << n << "," << B << "," << EXP_REPS << "," << fixed
               << setprecision(6) << a.mean << "," << a.sd << "," << a.mn << ","
               << summarize(ru).mean << "," << summarize(gu).mean << "\n";
        }
    }

    // Exp 3 (runtime vs budget B, n fixed): DP should grow linearly in B, Greedy should not depend on B.
    cout << "Experiment 2/3: runtime vs budget ...\n";
    prev.clear();                      // growth_exp must only compare points of the same experiment
    for (int B = 625; B <= MAX_BUDGET; B *= 2) {
        vector<double> tg, td;
        for (int rep = 0; rep < EXP_REPS; rep++) {
            mt19937 rng(7000u + rep);
            vector<Item> items = generateItems(200, 0, B, 0.5, rng);
            tg.push_back(timeMs([&] { greedyAlgorithm(items, B); }));
            td.push_back(timeMs([&] { knapsackDP(items, B); }));
        }
        emitRow(fb, "random", 200, B, "Greedy", tg, prev);
        emitRow(fb, "random", 200, B, "Knapsack DP", td, prev);
    }

    // Exp 4 (brute force growth, all-whole items, k grows by 4): expect Brute ~ 2^k.
    cout << "Experiment 3/3: brute force growth ...\n";
    prev.clear();
    for (int k : {4, 8, 12, 16, 20}) {
        int B = 40 * k;
        vector<double> tb, td, tg;
        for (int rep = 0; rep < EXP_REPS; rep++) {
            mt19937 rng(5000u + k * 31u + rep);
            vector<Item> items = generateItems(k, 0, B, 1.0, rng);
            tb.push_back(timeMs([&] { bruteForce(items, B); }));
            td.push_back(timeMs([&] { knapsackDP(items, B); }));
            tg.push_back(timeMs([&] { greedyAlgorithm(items, B); }));
        }
        emitRow(fk, "random", k, B, "Brute Force", tb, prev);
        emitRow(fk, "random", k, B, "Knapsack DP", td, prev);
        emitRow(fk, "random", k, B, "Greedy", tg, prev);
    }
    cout << "Done. CSV files are in results/ . Run: python3 plot.py\n";
}


// Tries every subset of whole items (2^k); the rest of the budget goes to divisible items.
Result bruteForce(const vector<Item>& items, int budget) {
    vector<int> wholeIds, divIds; splitItems(items, wholeIds, divIds); divIds = sortedByRatio(items, divIds);
    int k = (int)wholeIds.size();
    if (k > MAX_BRUTE_ITEMS) {
        cout << "Brute Force skipped: there are " << k << " indivisible products. Limit is "
             << MAX_BRUTE_ITEMS << ".\n";
        return Result();
    }
    unsigned long long bestMask = 0, totalMasks = 1ULL << k;
    double bestValue = -1.0;
    for (unsigned long long mask = 0; mask < totalMasks; mask++) {
        long long spent = 0, value = 0;
        for (int j = 0; j < k; j++) {
            if (mask & (1ULL << j)) { spent += items[wholeIds[j]].price; value += items[wholeIds[j]].value; }
        }
        if (spent > budget) continue;
        double total = value + fractionalFill(items, divIds, budget - spent, nullptr);
        if (total > bestValue + EPS) { bestValue = total; bestMask = mask; }
    }
    vector<double> qty(items.size(), 0.0);       // rebuild the best solution once
    long long spent = 0;
    for (int j = 0; j < k; j++) {
        if (bestMask & (1ULL << j)) { qty[wholeIds[j]] = 1.0; spent += items[wholeIds[j]].price; }
    }
    fractionalFill(items, divIds, budget - spent, &qty);
    return makeResult(items, qty, "Brute Force");
}

void showResult(const vector<Item>& items, const Result& r, int budget) {
    if (r.quantity.empty()) { cout << "No result available.\n"; return; }
    cout << "\n========== " << r.algorithm << " ==========\n";
    cout << left << setw(20) << "Product" << setw(12) << "Quantity" << setw(12) << "Cost" << "Value\n";
    cout << string(55, '-') << "\n";
    for (int i = 0; i < (int)items.size(); i++) {
        if (r.quantity[i] > EPS) {
            cout << left << setw(20) << items[i].name << setw(12) << fixed << setprecision(2)
                 << r.quantity[i] << setw(12) << r.quantity[i] * items[i].price
                 << r.quantity[i] * items[i].value << "\n";
        }
    }
    cout << string(55, '-') << "\n";
    cout << "Total cost       : Tk " << fixed << setprecision(2) << r.cost << "\n";
    cout << "Remaining budget : Tk " << max(0.0, budget - r.cost) << "\n";
    cout << "Total value      : " << r.value << "\n";
    cout << "Budget valid     : " << (r.cost <= budget + 1e-6 ? "Yes" : "NO") << "\n";
    cout << "============================================\n";
}

// Runs all algorithms on the current list: value, cost, time, quality vs upper bound and vs optimum.
void compareAlgorithms(const vector<Item>& items, int budget) {
    Result g, d, b; vector<int> w, dv; splitItems(items, w, dv);
    bool runBrute = (int)w.size() <= MAX_BRUTE_ITEMS;
    double tg = timeMs([&] { g = greedyAlgorithm(items, budget); });
    double td = timeMs([&] { d = knapsackDP(items, budget); });
    double tb = runBrute ? timeMs([&] { b = bruteForce(items, budget); }) : 0.0;
    double ub = fractionalUpperBound(items, budget);

    cout << "\n=========== ALGORITHM COMPARISON (Budget Tk " << budget << ") ===========\n";
    cout << left << setw(14) << "Algorithm" << setw(10) << "Value" << setw(10) << "Cost"
         << setw(14) << "Time (ms)" << setw(12) << "% of UB" << "% of DP(opt)\n";
    cout << string(72, '-') << "\n";
    auto row = [&](const Result& r, double t, bool ran) {
        if (!ran) { cout << left << setw(14) << "Brute Force" << "skipped (too many whole items)\n"; return; }
        cout << left << setw(14) << r.algorithm << fixed << setprecision(2) << setw(10) << r.value
             << setw(10) << r.cost << setprecision(4) << setw(14) << t << setprecision(2)
             << setw(12) << (ub > 0 ? 100.0 * r.value / ub : 100.0)
             << (d.value > 0 ? 100.0 * r.value / d.value : 100.0) << "\n";
    };
    row(b, tb, runBrute);
    row(g, tg, true);
    row(d, td, true);
    cout << "Fractional upper bound: " << fixed << setprecision(2) << ub
         << "   (no solution can exceed this)\n";
    cout << "Memory (theory, bytes)  : Greedy ~" << 8 * items.size() << ", DP ~" << w.size() * (budget + 1) + 8 * (budget + 1)
         << " (table O(kB)), Brute ~" << 8 * items.size() << "\n";
    cout << "Greedy gap vs optimum : " << (d.value > 0 ? 100.0 * (d.value - g.value) / d.value : 0.0) << " %\n";
}

// Fixed cases (incl. a Greedy counterexample) + 1000 random cases: Brute Force vs DP, bounds, feasibility.
void runCorrectnessTests() {
    cout << "\nRunning correctness tests...\n";
    vector<Item> testItems = {
        {"Rice", "kg", 80, 20, true, 2.0},      {"Lentil", "kg", 120, 30, true, 2.0},
        {"Notebook", "piece", 100, 25, false, 1.0}, {"Calculator", "piece", 300, 50, false, 1.0},
        {"USB", "piece", 250, 35, false, 1.0}
    };
    int passed = 0, total = 0;
    for (int budget : {0, 50, 100, 300, 500, 700, 1000}) {
        Result bf = bruteForce(testItems, budget), dp = knapsackDP(testItems, budget);
        bool ok = fabs(bf.value - dp.value) < 1e-6 && bf.cost <= budget + 1e-6 && dp.cost <= budget + 1e-6;
        cout << "Fixed test, budget Tk " << budget << ": " << (ok ? "PASSED" : "FAILED") << "\n";
        total++; passed += ok;
    }

    // Counterexample: Greedy takes the pen (ratio 2) and can no longer afford the book -> not optimal.
    vector<Item> trap = {{"Pen", "piece", 1, 2, false, 1.0}, {"Book", "piece", 10, 15, false, 1.0}};
    Result gt = greedyAlgorithm(trap, 10), dt = knapsackDP(trap, 10);
    bool trapOk = gt.value < dt.value - 1e-6 && fabs(dt.value - 15.0) < 1e-6;
    cout << "Greedy counterexample (Greedy " << gt.value << " < optimum " << dt.value << "): "
         << (trapOk ? "PASSED" : "FAILED") << "\n";
    total++; passed += trapOk;

    mt19937 rng(12345);
    int randomFail = 0;
    for (int t = 0; t < 1000; t++) {
        int n = 1 + (int)(rng() % 12), B = (int)(rng() % 1501);
        vector<Item> items = generateItems(n, (int)(rng() % 3), max(B, 1), 0.5, rng);
        Result bf = bruteForce(items, B), dp = knapsackDP(items, B), gr = greedyAlgorithm(items, B);
        double ub = fractionalUpperBound(items, B);
        bool ok = fabs(bf.value - dp.value) < 1e-6 && dp.cost <= B + 1e-6 && gr.cost <= B + 1e-6 &&
                  gr.value <= dp.value + 1e-6 && dp.value <= ub + 1e-6;
        for (int i = 0; i < n && ok; i++)
            if (!items[i].divisible && dp.quantity[i] != 0.0 && dp.quantity[i] != 1.0) ok = false;
        if (!ok && ++randomFail <= 5)
            cout << "  random test " << t << " FAILED: BF=" << bf.value << " DP=" << dp.value << "\n";
    }
    cout << "Random tests (DP == Brute Force, Greedy <= DP <= Upper bound): " << 1000 - randomFail
         << " / 1000 passed\n";
    total++; passed += (randomFail == 0);
    cout << passed << " out of " << total << " test groups passed.\n";
}

int main(int argc, char** argv) {
    if (argc > 1) {                    // non-interactive modes used by the README / experiment scripts
        string a = argv[1];
        if (a == "--test") { runCorrectnessTests(); return 0; }
        if (a == "--experiments") { runExperiments(); return 0; }
        cout << "Usage: " << argv[0] << " [--test | --experiments]\n";
        return 1;
    }
    vector<Item> items = makeDefaultItems();
    int budget = 500;
    cout << "============================================\n";
    cout << " SMART STUDENT BUDGET SHOPPING SYSTEM\n";
    cout << "============================================\n";
    cout << "Default product list loaded.\n";

    while (true) {
        cout << "\n--------------- MAIN MENU -----------------\n";
        cout << "1. Set student budget (Current: Tk " << budget << ")\n";
        cout << "2. Display product list\n";
        cout << "3. Add a custom product\n";
        cout << "4. Update product price\n";
        cout << "5. Run Brute Force\n";
        cout << "6. Run Greedy\n";
        cout << "7. Run Knapsack DP\n";
        cout << "8. Run correctness tests\n";
        cout << "9. Compare all algorithms\n";
        cout << "10. Run experiments\n";
        cout << "0. Exit\n";
        cout << "--------------------------------------------\n";
        int choice = readInt("Choose an option: ", 0, 10);

        if (choice == 0) { cout << "Thank you for using the system. Goodbye!\n"; break; }
        else if (choice == 1) { budget = readInt("Enter total budget (Tk): ", 0, MAX_BUDGET); cout << "Budget updated to Tk " << budget << ".\n"; }
        else if (choice == 2) showItems(items);
        else if (choice == 3) addProduct(items);
        else if (choice == 4) updateProductPrice(items);
        else if (choice == 5) { Result r = bruteForce(items, budget); if (!r.quantity.empty()) showResult(items, r, budget); }
        else if (choice == 6) showResult(items, greedyAlgorithm(items, budget), budget);
        else if (choice == 7) showResult(items, knapsackDP(items, budget), budget);
        else if (choice == 8) runCorrectnessTests();
        else if (choice == 9) compareAlgorithms(items, budget);
        else if (choice == 10) runExperiments();
    }
    return 0;
}
