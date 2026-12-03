import numpy as np

def db_to_lin(db: float) -> float:
    return float(10.0 ** (db / 10.0))

def lin_to_db(lin: float) -> float:
    return float(10.0 * np.log10(lin))

def main() -> None:
    # Referans Stand-Off Jamming senaryosu
    p_r = 250e3          # 250 kW
    g_r = db_to_lin(36.0)
    g_sl = db_to_lin(-4.0)
    sigma = 5.0          # 5 m^2
    b_r = 1e6            # 1 MHz

    p_j = 2e3            # 2 kW
    g_j = db_to_lin(18.0)
    r_j = 150e3          # 150 km
    b_j = 10e6           # 10 MHz
    l_bw = b_j / b_r
    l_pol = db_to_lin(3.0)

    target_ranges_km = np.array([20.0, 40.0, 60.0, 80.0, 100.0])
    target_ranges_m = target_ranges_km * 1e3

    js_lin = (p_j * g_j * g_sl * 4.0 * np.pi * (target_ranges_m ** 4)) / (
        p_r * (g_r ** 2) * sigma * (r_j ** 2) * l_bw * l_pol
    )
    js_db = 10.0 * np.log10(js_lin)

    js_req_lin = db_to_lin(0.0)
    r_bt_m = ((js_req_lin * p_r * (g_r ** 2) * sigma * (r_j ** 2) * l_bw * l_pol) / (
        4.0 * np.pi * p_j * g_j * g_sl
    )) ** 0.25

    print("=== NumPy Stand-Off Jamming (SOJ) Verification ===")
    for r_km, js_val in zip(target_ranges_km, js_db):
        print(f"Target Range R_T = {r_km:6.1f} km -> SOJ J/S = {js_val:8.4f} dB")
    print(f"SOJ Burn-Through Range (J/S = 0 dB): {r_bt_m / 1000.0:.4f} km")

if __name__ == "__main__":
    main()
