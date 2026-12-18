import pandas as pd
import matplotlib.pyplot as plt


RESULTS_FILE = "results.csv"

df = pd.read_csv(RESULTS_FILE)
required_columns = {
    "allocator",
    "allocations",
    "allocation_size_bytes",
    "total_memory_bytes",
    "trial",
    "time_ns",
}
missing = required_columns.difference(df.columns)
if missing:
    raise ValueError(f"{RESULTS_FILE} is missing columns: {', '.join(sorted(missing))}")

group_columns = ["allocation_size_bytes", "allocations", "allocator"]
summary = (
    df.groupby(group_columns)["time_ns"]
    .agg(mean_ns="mean", median_ns="median", std_ns="std")
    .reset_index()
)
summary["mean_ns_per_allocation"] = summary["mean_ns"] / summary["allocations"]

wide_means = summary.pivot(
    index=["allocation_size_bytes", "allocations"],
    columns="allocator",
    values="mean_ns",
)
if not {"linear", "malloc"}.issubset(wide_means.columns):
    raise ValueError("Each size and allocation count needs both linear and malloc results")
wide_means["linear_speedup"] = wide_means["malloc"] / wide_means["linear"]
speedups = wide_means["linear_speedup"].rename("linear_speedup").reset_index()
summary = summary.merge(speedups, on=["allocation_size_bytes", "allocations"])

print("\nTiming summary (mean, median, and standard deviation across trials):")
print(
    summary[
        [
            "allocation_size_bytes",
            "allocations",
            "allocator",
            "mean_ns",
            "median_ns",
            "std_ns",
            "mean_ns_per_allocation",
            "linear_speedup",
        ]
    ].to_string(index=False, float_format=lambda value: f"{value:,.2f}")
)

# One panel per object size keeps the allocator comparison readable.
sizes = sorted(df["allocation_size_bytes"].unique())
fig, axes = plt.subplots(3, 2, figsize=(13, 12), sharex=True, sharey=True)
for axis, object_size in zip(axes.flat, sizes):
    size_summary = summary[summary["allocation_size_bytes"] == object_size]
    for allocator, color in [("linear", "#2878B5"), ("malloc", "#D9534F")]:
        subset = size_summary[size_summary["allocator"] == allocator].sort_values("allocations")
        axis.errorbar(
            subset["allocations"],
            subset["mean_ns"],
            yerr=subset["std_ns"],
            marker="o",
            capsize=3,
            linewidth=1.8,
            color=color,
            label=allocator,
        )
    axis.set_title(f"{object_size} byte objects")
    axis.set_xscale("log", base=2)
    axis.set_yscale("log")
    allocation_ticks = sorted(size_summary["allocations"].unique())
    axis.set_xticks(allocation_ticks, labels=[f"{count:,}" for count in allocation_ticks])
    axis.grid(True, which="both", alpha=0.25)
    axis.set_xlabel("Allocations per trial")
    axis.set_ylabel("Mean allocation time (ns, log scale)")
    axis.legend()

fig.suptitle("Allocation timing by object size (error bars show trial standard deviation)")
fig.tight_layout()
fig.savefig("allocation_comparison.png", dpi=180, bbox_inches="tight")
plt.close(fig)

# The ratio makes it easy to see where the linear allocator is ahead or behind.
speedup_table = wide_means["linear_speedup"].unstack("allocations").sort_index()
fig, axis = plt.subplots(figsize=(11, 6))
image = axis.imshow(speedup_table.to_numpy(), aspect="auto", cmap="viridis")
axis.set_xticks(range(len(speedup_table.columns)), labels=speedup_table.columns)
axis.set_yticks(range(len(speedup_table.index)), labels=[f"{size} B" for size in speedup_table.index])
axis.set_xlabel("Allocations per trial")
axis.set_ylabel("Object size")
axis.set_title("Linear allocator speedup over malloc (mean time ratio)")
for row in range(speedup_table.shape[0]):
    for column in range(speedup_table.shape[1]):
        axis.text(
            column,
            row,
            f"{speedup_table.iloc[row, column]:.2f}×",
            ha="center",
            va="center",
            color="white" if speedup_table.iloc[row, column] < speedup_table.to_numpy().max() * 0.55 else "black",
        )
fig.colorbar(image, ax=axis, label="malloc mean time / linear mean time (above 1 favors linear)")
fig.tight_layout()
fig.savefig("allocation_speedup.png", dpi=180, bbox_inches="tight")
plt.close(fig)

print("\nSaved allocation_comparison.png and allocation_speedup.png")
