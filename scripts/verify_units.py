import numpy as np

def main() -> None:
    watts = np.array([1e-12, 1e-3, 1.0, 2.0, 100.0, 1e5], dtype=np.float64)
    dbw = 10.0 * np.log10(watts)
    dbm = dbw + 30.0

    print("=== Power Conversions (Watt -> dBW / dBm) ===")
    for w, pw, pm in zip(watts, dbw, dbm):
        print(f"Watt={w:10.3e} | dBW={pw:18.12f} | dBm={pm:18.12f}")

    ratios = np.array([0.25, 0.5, 2.0, 10.0, 1000.0], dtype=np.float64)
    dbs = 10.0 * np.log10(ratios)
    print("\n=== Linear Ratio -> dB ===")
    for r, g in zip(ratios, dbs):
        print(f"Ratio={r:8.2f} | dB={g:18.12f}")

if __name__ == "__main__":
    main()
