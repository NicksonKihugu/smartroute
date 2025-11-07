#Smartroute  
An intelligent command-line logistics optimizer written in C. 

SmartRoute helps couriers or delivery systems decide **which package to deliver next** based on distance, deadlines, traffic conditions, and delivery priorities. It uses the Haversine formula for distance calculation, traffic multipliers for real-world time estimation, and a custom scoring algorithm to choose the most efficient and feasible route.

---

## Features
- Calculates great-circle distance using the **Haversine formula**.
- Adjusts travel time dynamically with **traffic multipliers**.
- Evaluates **feasibility** based on weight, deadlines, and shift time.
- Computes a **delivery priority score** balancing urgency, proximity, and VIP flexibility.
- Explains *why* a particular package was chosen using natural-language reasoning.

---

## Core Idea
In a fleet environment where multiple packages are pending delivery, SmartRoute identifies the next best delivery candidate by assigning each package a numerical **score**. 
The higher the score, the better the delivery candidate.
You can read about the scoring logic in [`COMPUTE_SCORE.md`](COMPUTE_SCORE.md).

---

## 🛠️ Build Instructions
You’ll need a C compiler (e.g. `gcc`) installed.

```bash
gcc smartroute.c -o smartroute -lm

