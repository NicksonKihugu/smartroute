
# The Compute Score Algorithm: Hybrid Intelligence

The `compute_score()` function is the decision-making core of **SmartRoute** — it’s what turns raw delivery data into a smart, ranked choice of which package should go out next.

Rather than relying on a single factor like distance or deadline, the score formula blends **urgency**, **proximity**, **priority**, and **flexibility** into one unified metric of delivery value.

---

## ⚙️ Formula Overview

```c
base = urgency * 2.0 + proximity + priority_bonus;
score = base + flexibility * 25.0;

