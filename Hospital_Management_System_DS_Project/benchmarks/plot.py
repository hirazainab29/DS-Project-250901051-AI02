"""Reads results.csv, checks fairness, and draws one graph per measurement."""
import csv, os
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt

rows = list(csv.DictReader(open("benchmarks/results.csv")))
names = ["Array+Stack", "Queue+LinkedList", "HashTable"]
os.makedirs("benchmarks/plots", exist_ok=True)

# All structures must produce the same answers for each N.
for n in {r["n"] for r in rows}:
    assert len({r["checksum"] for r in rows if r["n"] == n}) == 1, f"Results differ at N={n}"

def draw(file, title, column, operation, ylabel, log=True):
    plt.figure(figsize=(5, 3.2))
    for name, mark in zip(names, "os^"):
        pts = [(int(r["n"]), float(r[column])) for r in rows
               if r["structure"] == name and r["operation"] == operation]
        plt.plot(*zip(*pts), marker=mark, label=name)
    if log:
        plt.yscale("log")
    plt.title(title); plt.xlabel("Records (N)"); plt.ylabel(ylabel)
    plt.grid(alpha=.3); plt.legend(fontsize=8); plt.tight_layout()
    plt.savefig(f"benchmarks/plots/{file}.png", dpi=170); plt.close()

for op in ["build", "search", "insert", "update", "delete", "schedule", "mixed", "undo"]:
    draw(op, f"{op.title()} time (log scale)", "median_ms", op, "milliseconds")
draw("memory", "Memory used after loading", "memory_mb", "build", "MB", log=False)
draw("peak_memory", "Peak memory while loading", "peak_mb", "build", "MB", log=False)
print("All answers match. Graphs saved in benchmarks/plots/")
