import numpy as np
import pandas as pd
import matplotlib.pyplot as plt

np.random.seed(42)
depth_mm = np.linspace(0, 300, 300)

force_N = np.piecewise(
    depth_mm,
    [depth_mm < 100, (depth_mm >= 100) & (depth_mm < 200), depth_mm >= 200],
    [
        lambda d: 15 + 0.15 * d + np.random.normal(0, 1.5, len(d)),
        lambda d: 85 + 0.25 * (d - 100) + np.random.normal(0, 3.0, len(d)),
        lambda d: 35 + 0.05 * (d - 200) + np.random.normal(0, 1.2, len(d)),
    ],
)

df = pd.DataFrame({"depth_mm": depth_mm, "force_N": np.maximum(force_N, 0)})
df.to_csv("data/sample_cpt.csv", index=False)

cone_diameter_mm = 10.0
cone_area_m2 = np.pi * ((cone_diameter_mm / 1000.0) / 2.0) ** 2

df["qc_kPa"] = (df["force_N"] / cone_area_m2) / 1000.0
df["qc_smooth_kPa"] = df["qc_kPa"].rolling(window=7, center=True, min_periods=1).mean()

fig, ax = plt.subplots(figsize=(6, 8))
ax.plot(df["qc_kPa"], df["depth_mm"], color="lightgray", linewidth=1, label="Raw Sensor Signal")
ax.plot(df["qc_smooth_kPa"], df["depth_mm"], color="#1f77b4", linewidth=2.5, label="Filtered Tip Resistance (qc)")

ax.axvline(500, color="orange", linestyle="--", alpha=0.7, label="Loose / Medium Boundary")
ax.axvline(1200, color="red", linestyle="--", alpha=0.7, label="Medium / Dense Boundary")

ax.invert_yaxis()
ax.set_xlabel("Cone Tip Resistance, qc (kPa)", fontsize=11, fontweight="bold")
ax.set_ylabel("Penetration Depth (mm)", fontsize=11, fontweight="bold")
ax.set_title("Mini-CPT Stratified Soil Profile", fontsize=13, fontweight="bold")
ax.grid(True, linestyle=":", alpha=0.6)
ax.legend(loc="lower right")

plt.tight_layout()
plt.savefig("results/sample_cpt_log.png", dpi=300)
plt.show()
print("SUCCESS: Saved chart to results/sample_cpt_log.png")
