#include <fstream>
#include <iomanip>
#include <iostream>
#include <string_view>
#include "ew101/ElectronicWarfare.hpp"
#include "ew101/Propagation.hpp"
#include "ew101/Radar.hpp"
#include "ew101/Units.hpp"

using namespace ew101::units;
using namespace ew101::units::literals;

int main(int argc, char* argv[]) {
    bool pause_on_exit = true;
    for (int i = 1; i < argc; ++i) {
        if (std::string_view(argv[i]) == "--no-pause") {
            pause_on_exit = false;
        }
    }

    // 1. Referans X-Band Monostatik Radar Parametreleri
    ew101::radar::MonostaticRadarParams radar{};
    radar.peak_tx_power = 250.0_kW;
    radar.antenna_gain = 36.0_dB;
    radar.carrier_frequency = 10.0_GHz;
    radar.receiver_bandwidth = 1.0_MHz;
    radar.noise_figure = 4.0_dB;
    radar.system_losses = 6.0_dB;

    const SquareMeter target_rcs = 5.0_m2;
    const dB required_snr = 13.0_dB;

    // 2. Hedef Uzerindeki Kendini Koruma (Self-Screening) Karistirici Parametreleri
    ew101::ew::SelfScreeningJammingParams ssj{};
    ssj.radar_tx_power = radar.peak_tx_power;
    ssj.radar_antenna_gain = radar.antenna_gain;
    ssj.target_rcs = target_rcs;
    ssj.radar_bandwidth = radar.receiver_bandwidth;
    ssj.jammer_tx_power = 500.0_W;
    ssj.jammer_antenna_gain = 10.0_dB;
    ssj.jammer_bandwidth = 20.0_MHz;
    ssj.polarization_loss = 3.0_dB;

    const dB js_burnthrough_threshold = 0.0_dB;

    const Meter r_max = ew101::radar::max_detection_range(radar, target_rcs, required_snr);
    const Meter r_bt = ew101::ew::self_screening_burn_through_range(ssj, js_burnthrough_threshold);

    std::cout << std::fixed << std::setprecision(2);
    std::cout << "=== EW 101 & Radar Engagement Summary ===\n";
    std::cout << "Radar Max Detection Range (SNR >= 13 dB) : " << (r_max.value() / 1000.0) << " km\n";
    std::cout << "Self-Screening Burn-Through Range (J/S=0): " << (r_bt.value() / 1000.0) << " km\n";

    // 3. Menzil Taramasi (5 km -> 150 km) CSV Ciktisi
    std::ofstream csv("engagement_sweep.csv");
    if (!csv.is_open()) {
        std::cerr << "Hata: engagement_sweep.csv dosyasi acilamadi.\n";
        if (pause_on_exit) {
            std::cout << "\nPencereyi kapatmak icin Enter tusuna basin...";
            std::cin.get();
        }
        return 1;
    }

    csv << "range_km,fspl_db,echo_power_dbm,snr_db,js_db,r_max_km,r_bt_km\n";
    csv << std::setprecision(8);

    for (int km = 5; km <= 150; ++km) {
        const Meter range = Meter{ static_cast<double>(km) * 1000.0 };
        const dB fspl = ew101::propagation::free_space_path_loss(range, radar.carrier_frequency);
        const Watt pr_w = ew101::radar::echo_power(radar, target_rcs, range);
        const dBm pr_dbm = to_dBm(pr_w);
        const dB snr = ew101::radar::single_pulse_snr(radar, target_rcs, range);
        const dB js = ew101::ew::self_screening_js(ssj, range);

        csv << static_cast<double>(km) << ","
            << fspl.value() << ","
            << pr_dbm.value() << ","
            << snr.value() << ","
            << js.value() << ","
            << (r_max.value() / 1000.0) << ","
            << (r_bt.value() / 1000.0) << "\n";
    }

    std::cout << "CSV ciktisi olusturuldu: engagement_sweep.csv\n";

    if (pause_on_exit) {
        std::cout << "\nPencereyi kapatmak icin Enter tusuna basin...";
        std::cin.get();
    }
    return 0;
}