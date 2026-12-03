import csv
import numpy as np
import matplotlib.pyplot as plt

def main():
    ranges_km = []
    snr_db = []
    js_db = []
    r_max_km = 0.0
    r_bt_km = 0.0

    with open("engagement_sweep.csv", "r", encoding="utf-8") as f:
        reader = csv.DictReader(f)
        for row in reader:
            ranges_km.append(float(row["range_km"]))
            snr_db.append(float(row["snr_db"]))
            js_db.append(float(row["js_db"]))
            r_max_km = float(row["r_max_km"])
            r_bt_km = float(row["r_bt_km"])

    ranges_km = np.array(ranges_km)
    snr_db = np.array(snr_db)
    js_db = np.array(js_db)

    fig, (ax1, ax2) = plt.subplots(2, 1, figsize=(10, 8), sharex=True)
    fig.suptitle("EW 101 & Monostatic Radar Engagement Analysis (X-Band, 10 GHz)", fontsize=13, fontweight="bold")

    # Ust Panel: Radar SNR vs Menzil (1/R^4)
    ax1.plot(ranges_km, snr_db, color="#1f77b4", linewidth=2.2, label="Single-Pulse SNR [dB]")
    ax1.axhline(13.0, color="#d62728", linestyle="--", linewidth=1.4, label="Detection Threshold (SNR_min = 13 dB)")
    ax1.axvline(r_max_km, color="#2ca02c", linestyle="-.", linewidth=1.6, label=f"Max Detection Range R_max = {r_max_km:.2f} km")
    ax1.fill_between(ranges_km, snr_db, 13.0, where=(snr_db >= 13.0), color="#2ca02c", alpha=0.12, label="Clear-Sky Detection Zone")
    ax1.set_ylabel("SNR [dB]", fontsize=11)
    ax1.grid(True, linestyle=":", alpha=0.7)
    ax1.legend(loc="upper right", fontsize=9)

    # Alt Panel: Self-Screening J/S vs Menzil (1/R^2)
    ax2.plot(ranges_km, js_db, color="#ff7f0e", linewidth=2.2, label="Self-Screening J/S [dB]")
    ax2.axhline(0.0, color="#d62728", linestyle="--", linewidth=1.4, label="Burn-Through Threshold (J/S = 0 dB)")
    ax2.axvline(r_bt_km, color="#9467bd", linestyle="-.", linewidth=1.6, label=f"Burn-Through Range R_BT = {r_bt_km:.2f} km")
    ax2.fill_between(ranges_km, js_db, 0.0, where=(js_db >= 0.0), color="#ff7f0e", alpha=0.15, label="Radar Screened (Jammed) Zone")
    ax2.set_xlabel("Target Range [km]", fontsize=11)
    ax2.set_ylabel("Jamming-to-Signal Ratio (J/S) [dB]", fontsize=11)
    ax2.grid(True, linestyle=":", alpha=0.7)
    ax2.legend(loc="lower right", fontsize=9)

    plt.tight_layout()
    plt.savefig("engagement_analysis.png", dpi=200)
    print("Grafik olusturuldu: engagement_analysis.png")
    plt.show()

if __name__ == "__main__":
    main()
