import glob
import os
import re
import pandas as pd
import matplotlib.pyplot as plt


def parse_sca_files(pattern="results/CompareAll-*.sca"):
    files = sorted(glob.glob(pattern))
    if not files:
        raise FileNotFoundError(
            f"No .sca files found matching '{pattern}'. "
            "Verify your current working directory contains the 'results' folder."
        )

    rows = []
    # 1. Extract directly from filename: CompareAll-algo=FIXED,load=0.30-#0.sca
    fname_re = re.compile(r'algo=([^,]+),load=([0-9.]+)')
    # 2. Backup from .sca header attributes
    itervarsf_re = re.compile(r'^attr\s+iterationvarsf\s+"?([^"\r\n]+)"?')
    itervar_re = re.compile(r'^itervar\s+(\S+)\s+(.+)$')
    # 3. Extract Sink scalar metrics
    scalar_re = re.compile(r'^scalar\s+\S+\.sink\s+(\S+)\s+([-+0-9.eE]+|nan|-?inf)')

    for filepath in files:
        bname = os.path.basename(filepath)
        meta = {"file": bname}
        scalars = {}

        m_fn = fname_re.search(bname)
        if m_fn:
            meta["algo"] = m_fn.group(1).strip('"').replace('\\"', "")
            meta["load"] = float(m_fn.group(2))

        with open(filepath, "r", encoding="utf-8", errors="ignore") as f:
            for line in f:
                line = line.strip()

                if "algo" not in meta or "load" not in meta:
                    m_f = itervarsf_re.match(line)
                    if m_f:
                        for part in m_f.group(1).split(","):
                            if "=" in part:
                                k, v = part.split("=", 1)
                                k = k.strip().lstrip("$")
                                v = v.strip().strip('"').replace('\\"', "")
                                meta[k] = float(v) if k == "load" else v
                        continue

                    m_iter = itervar_re.match(line)
                    if m_iter:
                        k = m_iter.group(1).strip()
                        v = m_iter.group(2).strip().strip('"').replace('\\"', "")
                        meta[k] = float(v) if k == "load" else v
                        continue

                m_scal = scalar_re.match(line)
                if m_scal:
                    metric, val_str = m_scal.group(1), m_scal.group(2)
                    try:
                        scalars[metric] = float(val_str)
                    except ValueError:
                        scalars[metric] = float("nan")

        if "algo" in meta and "load" in meta and scalars:
            rows.append({**meta, **scalars})

    return pd.DataFrame(rows)


def main():
    df = parse_sca_files("results/CompareAll-*.sca")
    if df.empty:
        raise RuntimeError(
            "Parsed 0 runs from results/CompareAll-*.sca. "
            "Check that 'scalar RadioSch2.sink ...' lines exist inside the .sca files."
        )

    df["algo"] = df["algo"].astype(str).str.replace('"', '', regex=False).str.replace('\\', '', regex=False).str.strip()
    df["load"] = pd.to_numeric(df["load"], errors="coerce")

    print(f"Loaded {len(df)} runs across algorithms: {sorted(df['algo'].unique())}")

    # Convert delay metrics from seconds to milliseconds
    delay_cols = [c for c in df.columns if c.endswith("_delay")]
    for col in delay_cols:
        df[col] = df[col] * 1000.0

    # Average across repetitions (repeat = 3)
    agg = df.groupby(["algo", "load"], as_index=False).mean(numeric_only=True)

    print("\n=== Mean System Delay (ms) ===")
    print(agg.pivot(index="load", columns="algo", values="system_mean_delay").round(4))

    agg.to_csv("results/summary_metrics.csv", index=False)
    print("\nSaved results/summary_metrics.csv")

    # ---------------------------------------------------------
    # Plot 1: System Mean Delay vs. Network Load (All vs. Work-Conserving)
    # ---------------------------------------------------------
    algo_order = ["FIXED", "RR", "WRR", "LQ", "OS", "PF"]
    markers = {"FIXED": "s", "RR": "o", "WRR": "^", "LQ": "D", "OS": "v", "PF": "P"}

    fig, (ax1, ax2) = plt.subplots(1, 2, figsize=(13, 5))

    for algo in algo_order:
        sub = agg[agg["algo"] == algo].sort_values("load")
        if sub.empty:
            continue
        ax1.plot(
            sub["load"] * 100.0,
            sub["system_mean_delay"],
            marker=markers[algo],
            linewidth=2,
            markersize=7,
            label=algo,
        )
        if algo != "FIXED":
            ax2.plot(
                sub["load"] * 100.0,
                sub["system_mean_delay"],
                marker=markers[algo],
                linewidth=2,
                markersize=7,
                label=algo,
            )

    ax1.set_yscale("log")
    ax1.set_title("All Algorithms (Log Scale)", fontsize=12, fontweight="bold")
    ax1.set_xlabel("Network Load ρ (%)", fontsize=11)
    ax1.set_ylabel("Mean Packet Delay (ms)", fontsize=11)
    ax1.set_xticks([30, 50, 70, 90])
    ax1.grid(True, which="both", linestyle="--", alpha=0.5)
    ax1.legend(title="Scheduler", fontsize=9)

    ax2.set_title("Work-Conserving Algorithms (Zoomed Linear)", fontsize=12, fontweight="bold")
    ax2.set_xlabel("Network Load ρ (%)", fontsize=11)
    ax2.set_ylabel("Mean Packet Delay (ms)", fontsize=11)
    ax2.set_xticks([30, 50, 70, 90])
    ax2.grid(True, linestyle="--", alpha=0.5)
    ax2.legend(title="Scheduler", fontsize=9)

    fig.suptitle("LTE MAC Downlink: Mean Packet Delay vs. Network Load", fontsize=13, fontweight="bold")
    plt.tight_layout()
    plt.savefig("results/delay_vs_load_algorithms.png", dpi=200)
    print("Saved results/delay_vs_load_algorithms.png")

    # ---------------------------------------------------------
    # Plot 2: Priority Class Mean Delay (HP vs. MP vs. LP)
    # ---------------------------------------------------------
    priority_algos = ["WRR", "LQ", "PF"]
    fig, axes = plt.subplots(1, len(priority_algos), figsize=(14, 4.5), sharey=True)

    for ax, algo in zip(axes, priority_algos):
        sub = agg[agg["algo"] == algo].sort_values("load")
        if sub.empty:
            continue
        loads_pct = sub["load"] * 100.0
        ax.plot(loads_pct, sub["HP_mean_delay"], marker="^", linewidth=2, label="HP (W=6)")
        ax.plot(loads_pct, sub["MP_mean_delay"], marker="o", linewidth=2, label="MP (W=2)")
        ax.plot(loads_pct, sub["LP_mean_delay"], marker="s", linewidth=2, label="LP (W=1)")

        ax.set_title(f"{algo} Scheduler", fontsize=12, fontweight="bold")
        ax.set_xlabel("Network Load ρ (%)", fontsize=10)
        ax.set_xticks([30, 50, 70, 90])
        ax.grid(True, linestyle="--", alpha=0.5)
        ax.legend(fontsize=9)

    axes[0].set_ylabel("Mean Packet Delay (ms)", fontsize=11)
    fig.suptitle("Priority Class Delay Differentiation (HP vs. MP vs. LP)", fontsize=13, fontweight="bold")
    plt.tight_layout()
    plt.savefig("results/delay_vs_load_priorities.png", dpi=200)
    print("Saved results/delay_vs_load_priorities.png")
    plt.show()


if __name__ == "__main__":
    main()