# 💰 Smart Student Budget Shopping System

**A Comparative Study of Greedy, Dynamic Programming and Brute Force Algorithms**

A C++ program that helps a student get the most value from a limited budget. It solves the problem with three different algorithms and compares their results, running time and solution quality.

> Team project for **CSE 232 (Algorithms)**, Bangladesh University of Business & Technology (BUBT), Fall 2026.

## 📌 Problem
- A student has a fixed budget (Tk).
- Every product has a **price** and an **importance value** per unit.
- **Divisible** products (rice, lentil, oil …) can be bought partly.
- **Whole** products (notebook, calculator, USB drive …) are bought completely or not at all.
- **Goal:** maximise the total importance value without exceeding the budget.

## ⚙️ Algorithms Compared
| Algorithm | Idea | Time complexity | Always optimal? |
|---|---|---|---|
| **Brute Force** | Tries every subset of whole items, fills the rest with divisible items | O(2ᵏ · n) | ✅ Yes |
| **Greedy** | Picks items with the best value/price ratio first (own merge sort) | O(n log n) | ❌ No |
| **Knapsack DP** | 0/1 knapsack table for whole items + fractional fill | O(n · B) | ✅ Yes |

*n = number of products, k = number of whole products, B = budget*

**Why Greedy can fail:** with a budget of Tk 10, a pen (Tk 1, value 2) has a better ratio than a book (Tk 10, value 15). Greedy takes the pen first and can no longer afford the book, so it gets value 2 instead of the optimal 15.

## ✨ Features
- Menu-driven program with a default product list
- Set budget, add products, update prices
- Run each algorithm separately or **compare all three** side by side
- Correctness tests: fixed cases, a Greedy counterexample and **1000 random tests**
- Runtime experiments that save results as CSV files

## ▶️ How to Run
```bash
g++ -std=c++17 -O2 main.cpp -o budget
./budget                  # interactive menu
./budget --test           # correctness tests
./budget --experiments    # runtime experiments (CSV files in results/)
```

## 🧪 Sample Test Output
```
Greedy counterexample (Greedy 2 < optimum 15): PASSED
Random tests (DP == Brute Force, Greedy <= DP <= Upper bound): 1000 / 1000 passed
9 out of 9 test groups passed.
```

## 👥 Team
- Afia Tasnim — [LinkedIn](https://www.linkedin.com/in/afia-tasnim01)
- *(add teammates here)*
