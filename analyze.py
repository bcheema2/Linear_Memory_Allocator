
import pandas as pd
import matplotlib.pyplot as plt

# Read benchmark results
df = pd.read_csv("results.csv")

# Convert nanoseconds to milliseconds

# df["time_ms"] = df["time_ns"] / 1_000_000

# Calculate average time for each allocator and allocation count
summary = (
    df.groupby(["allocator", "allocations"])["time_ns"]
    .agg(["mean", "median", "std"])
    .reset_index()
)

print("\nBenchmark Summary:")
print(summary.to_string(index=False))

# Calculate allocation throughput
summary["allocations_per_second"] = (
    summary["allocations"] / (summary["mean"] / 1000000000)
)

print("\nAllocation Throughput:")
print(
    summary[
        ["allocator", "allocations", "allocations_per_second"]
    ].to_string(index=False)
)

# Plot execution time
for allocator in df["allocator"].unique():

    subset = summary[summary["allocator"] == allocator]

    plt.plot(
        subset["allocations"],
        subset["mean"],
        marker="o",
        label=allocator
    )

plt.xlabel("Number of Allocations")
plt.ylabel("Average Execution Time (ns)")
plt.title("Linear Allocator vs malloc")
plt.legend()
plt.grid(True)

plt.savefig("allocation_comparison.png", dpi=150)
plt.show()
