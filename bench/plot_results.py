# Makes the M2 and M3 plots from results/results.csv.
import csv

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt

rows = [r for r in csv.DictReader(open("results/results.csv")) if r["operation"] == "replay"]
workloads = ["W1", "W2", "W3"]
colors = {"W1": "tab:blue", "W2": "tab:orange", "W3": "tab:green"}


def series(workload, impl, value):
    pts = sorted((int(r["n"]), value(r)) for r in rows if r["workload"] == workload and r["impl"] == impl)
    return [p[0] for p in pts], [p[1] for p in pts]


# M2: time per operation and work per operation against N, log-log.
fig, (ax1, ax2) = plt.subplots(1, 2, figsize=(12, 5))
for w in workloads:
    for impl, style in [("main", "-o"), ("alt", "--s")]:
        x, y = series(w, impl, lambda r: float(r["ns_per_op"]))
        ax1.plot(x, y, style, color=colors[w], label=f"{w} {impl}")
    x, y = series(w, "main", lambda r: (int(r["comparisons"]) + int(r["visits"])) / int(r["n"]))
    ax2.plot(x, y, "-o", color=colors[w], label=f"{w} main")
ax1.set_title("M2: time per command vs N")
ax1.set_ylabel("time per command (ns)")
ax2.set_title("M2: comparisons + visits per command vs N (main)")
ax2.set_ylabel("comparisons + visits per command")
for ax in (ax1, ax2):
    ax.set_xscale("log")
    ax.set_yscale("log")
    ax.set_xlabel("N (commands in the workload)")
    ax.grid(True, which="both", alpha=0.3)
    ax.legend(fontsize="small", ncol=2)
fig.tight_layout()
fig.savefig("results/plots/m2_scaling.png", dpi=150)

# M3: main (hand-built) vs alt (STL) on the same workloads at the largest N.
n_max = max(int(r["n"]) for r in rows)
fig, ax = plt.subplots(figsize=(8, 5))
width = 0.35
for i, impl in enumerate(["main", "alt"]):
    values = [float(r["ns_per_op"]) for w in workloads for r in rows
              if r["workload"] == w and r["impl"] == impl and int(r["n"]) == n_max]
    xs = [k + (i - 0.5) * width for k in range(len(workloads))]
    label = "main (AVL tree + Vector)" if impl == "main" else "alt (std::map + std::vector)"
    bars = ax.bar(xs, values, width, label=label)
    ax.bar_label(bars, fmt="%.0f")
ax.set_xticks(range(len(workloads)))
ax.set_xticklabels(workloads)
ax.set_title(f"M3: main vs alt, N = {n_max:,} commands (median of 5 runs)")
ax.set_xlabel("workload")
ax.set_ylabel("time per command (ns)")
ax.legend()
fig.tight_layout()
fig.savefig("results/plots/m3_main_vs_alt.png", dpi=150)
print("wrote results/plots/m2_scaling.png and results/plots/m3_main_vs_alt.png")
