#include "pendulum.hpp"
#include "svg_writer.hpp"
#include "html_report.hpp"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace fs = std::filesystem;
using namespace bowditch;

static std::string fmt(double v, int prec = 2) {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(prec) << v;
    return oss.str();
}

static void save_csv(const std::string& path, const std::vector<Sample>& samples) {
    std::ofstream out(path);
    out << "t,x,y,z,theta,phi,speed,energy,dissipated_power,T2,TA,TB,mode,all_taut\n";
    out << std::fixed << std::setprecision(6);
    for (const auto& s : samples) {
        out << s.t << "," << s.x << "," << s.y << "," << s.z << ","
            << s.theta << "," << s.phi << "," << s.speed << ","
            << s.energy << "," << s.dissipated_power << ","
            << s.T2 << "," << s.TA << "," << s.TB << ","
            << static_cast<int>(s.mode) << "," << (s.all_taut ? 1 : 0) << "\n";
    }
}

static std::vector<Sample> linear_reference_xy(const PendulumParams& p,
                                               double x0,
                                               double y0,
                                               double phase_deg,
                                               double duration,
                                               double dt_sample) {
    std::vector<Sample> ref;
    double psi = phase_deg * kPi / 180.0;
    double wx = p.omega_x();
    double wy = p.omega_y();
    double xeq = p.x_eq();
    double ax = x0 - xeq;
    double ay = y0;

    int n = static_cast<int>(std::round(duration / dt_sample));
    ref.reserve(n + 1);
    for (int i = 0; i <= n; ++i) {
        double t = i * dt_sample;
        Sample s;
        s.t = t;
        s.x = xeq + ax * std::cos(wx * t + psi);
        s.y = ay * std::cos(wy * t);
        ref.push_back(s);
    }
    return ref;
}

static ExperimentRow record_experiment(const std::string& group,
                                       const std::string& name,
                                       const PendulumParams& p,
                                       double x0,
                                       double y0,
                                       double phase_deg,
                                       const std::vector<Sample>& samples) {
    double e0 = samples.front().energy;
    double max_de = 0.0;
    double min_T = 1e9;
    bool taut = true;
    size_t slack_count = 0;
    for (const auto& s : samples) {
        if (e0 > 1e-12) {
            max_de = std::max(max_de, std::abs(s.energy - e0) / e0);
        }
        min_T = std::min({min_T, s.T2, s.TA, s.TB});
        if (!s.all_taut) {
            taut = false;
            ++slack_count;
        }
    }

    ExperimentRow row;
    row.group = group;
    row.name = name;
    row.l1 = p.l1;
    row.d = p.d;
    row.zA = p.zA;
    row.zB = p.zB;
    row.l2 = p.l2;
    row.h_eff = p.h_eff();
    row.gamma = p.gamma;
    row.beta = p.beta;
    row.x0_cm = x0 * 100.0;
    row.y0_cm = y0 * 100.0;
    row.phase_deg = phase_deg;
    row.ratio_theory = p.freq_ratio();
    row.ratio_measured = estimate_frequency_ratio(samples);
    row.rel_energy_drift = max_de;
    row.min_tension = min_T;
    row.slack_pct = samples.empty() ? 0.0 : (100.0 * static_cast<double>(slack_count) / static_cast<double>(samples.size()));
    row.all_taut = taut;
    return row;
}

int main() {
    fs::create_directories("data");
    fs::create_directories("figures");

    std::vector<ExperimentRow> all_rows;

    // 0. Schematic showing retort stands, independent clamps zA != zB, and tabletop coordinate plane
    PendulumParams schem_p;
    schem_p.d = 0.30;
    schem_p.l2 = 0.32;
    schem_p.l1 = 0.50;
    schem_p.zA = 0.80;
    schem_p.zB = 0.94;
    write_pendulum_schematic_svg("figures/00_schematic.svg", schem_p);

    // Base symmetric 3:2 configuration
    PendulumParams base_p;
    base_p.d = 0.30;
    base_p.l2 = 0.32;
    base_p.zA = 0.85;
    base_p.zB = 0.85;
    base_p.l1 = PendulumParams::l1_for_ratio(1.5, base_p.l2, base_p.d); // 3:2 -> h=0.40, l1=0.50

    // 1. Series 1: Frequency ratio sweep (via h/l2), release from rest on coordinate plane (dPsi = 0 deg)
    struct RatioSpec { std::string label; double ratio; };
    std::vector<RatioSpec> ratio_specs = {
        {"2 : 1 (h/l2 = 3.00)",    2.0},
        {"3 : 2 (h/l2 = 1.25)",    1.5},
        {"4 : 3 (h/l2 = 0.78)",    4.0 / 3.0},
        {"5 : 4 (h/l2 = 0.56)",    1.25},
        {"5 : 3 (h/l2 = 1.78)",    5.0 / 3.0},
        {"sqrt(2) : 1 (незамкн.)", std::sqrt(2.0)}
    };
    std::vector<PlotPanel> ratio_panels;
    for (size_t i = 0; i < ratio_specs.size(); ++i) {
        PendulumParams p;
        p.d = 0.30;
        p.l2 = 0.32;
        p.zA = 1.40;
        p.zB = 1.40;
        p.l1 = PendulumParams::l1_for_ratio(ratio_specs[i].ratio, p.l2, p.d);
        double x0 = 0.04, y0 = 0.08;
        State init = make_state_from_xy(p, x0, y0, 0.0);
        auto smp = simulate(p, init, 18.0, 0.001, 10);
        save_csv("data/01_ratio_" + std::to_string(i) + ".csv", smp);
        auto row = record_experiment("1. Частоты", ratio_specs[i].label, p, x0, y0, 0.0, smp);
        all_rows.push_back(row);

        PlotPanel pnl;
        pnl.title = ratio_specs[i].label;
        pnl.subtitle = "l1=" + fmt(p.l1, 3) + " h=" + fmt(p.h(), 3) + " wx/wy=" + fmt(row.ratio_measured, 3);
        pnl.x_eq = p.x_eq();
        pnl.samples = std::move(smp);
        ratio_panels.push_back(std::move(pnl));
    }
    write_lissajous_grid_svg(
        "figures/01_frequency_ratios.svg",
        "1. Зависимость фигур Лиссажу от отношения частот wx / wy = sqrt((h + l2) / l2)",
        "Выпуск из покоя по координатной плоскости (x0=4 см, y0=8 см, dPsi=0°), zA=zB, d=0.30 м, l2=0.32 м",
        ratio_panels, 3);

    // 2. Series 2: Asymmetric clamp heights dz = zB - zA (base 3:2 geometry l1=0.50, d=0.30, l2=0.32)
    struct ClampSpec { std::string label; double dz; };
    std::vector<ClampSpec> clamp_specs = {
        {"dz = 0 см (zA=zB=85 см)",    0.00},
        {"dz = +20 см (zB=105 см)",    0.20},
        {"dz = +40 см (zB=125 см)",    0.40},
        {"dz = +65 см (zB=150 см)",    0.65}
    };
    std::vector<PlotPanel> clamp_panels;
    for (size_t i = 0; i < clamp_specs.size(); ++i) {
        PendulumParams p = base_p;
        p.zA = 0.85;
        p.zB = 0.85 + clamp_specs[i].dz;
        // Release from rest at consistent offset (+8 cm, +10 cm) from shifted equilibrium x_eq
        double x0 = p.x_eq() + 0.08;
        double y0 = 0.10;
        State init = make_state_from_xy(p, x0, y0, 0.0);
        auto smp = simulate(p, init, 18.0, 0.001, 10);
        save_csv("data/02_clamps_" + std::to_string(i) + ".csv", smp);
        auto row = record_experiment("2. Лапки zA!=zB", clamp_specs[i].label, p, x0, y0, 0.0, smp);
        all_rows.push_back(row);

        PlotPanel pnl;
        pnl.title = clamp_specs[i].label;
        pnl.subtitle = "a=" + fmt(p.alpha() * 180.0 / kPi, 1) + "° x_eq=" + fmt(p.x_eq() * 100.0, 1) +
                       "см r=" + fmt(row.ratio_measured, 3) + (row.all_taut ? "" : " [SLACK]");
        pnl.x_eq = p.x_eq();
        pnl.samples = std::move(smp);
        clamp_panels.push_back(std::move(pnl));
    }
    write_lissajous_grid_svg(
        "figures/02_clamp_heights.svg",
        "2. Влияние разности высот лапок подвеса dz = zB - zA (наклон оси AB на угол alpha)",
        "l1=0.50 м, d=0.30 м, l2=0.32 м; старт (x_eq+8 см, 10 см), dPsi=0°; золотая линия — сдвиг x_eq",
        clamp_panels, 2);

    // 3. Series 3: Initial position on coordinate plane (x0, y0) -> nonlinearity & precession (dPsi = 0 deg)
    struct XYSpec { std::string label; double x0; double y0; };
    std::vector<XYSpec> xy_specs = {
        {"(x0, y0) = (3, 6) см",    0.03, 0.06},
        {"(x0, y0) = (10, 22) см",  0.10, 0.22},
        {"(x0, y0) = (17, 36) см",  0.17, 0.36},
        {"(x0, y0) = (23, 44) см",  0.23, 0.44}
    };
    std::vector<PlotPanel> xy_panels;
    for (size_t i = 0; i < xy_specs.size(); ++i) {
        PendulumParams p;
        p.d = 0.45;
        p.l2 = 0.32;
        p.zA = 0.90;
        p.zB = 0.90;
        p.l1 = PendulumParams::l1_for_ratio(1.5, p.l2, p.d);
        State init = make_state_from_xy(p, xy_specs[i].x0, xy_specs[i].y0, 0.0);
        auto smp = simulate(p, init, 20.0, 0.001, 10);
        auto ref = linear_reference_xy(p, xy_specs[i].x0, xy_specs[i].y0, 0.0, 20.0, 0.01);
        save_csv("data/03_xy_" + std::to_string(i) + ".csv", smp);
        auto row = record_experiment("3. Коорд. (x0,y0)", xy_specs[i].label, p, xy_specs[i].x0, xy_specs[i].y0, 0.0, smp);
        all_rows.push_back(row);

        PlotPanel pnl;
        pnl.title = xy_specs[i].label;
        pnl.subtitle = "теор=" + fmt(row.ratio_theory, 3) + " изм=" + fmt(row.ratio_measured, 4) +
                       (row.all_taut ? " [taut]" : " [SLACK]");
        pnl.x_eq = p.x_eq();
        pnl.samples = std::move(smp);
        pnl.reference = std::move(ref);
        xy_panels.push_back(std::move(pnl));
    }
    write_lissajous_grid_svg(
        "figures/03_nonlinearity_xy.svg",
        "3. Нелинейное смещение частот и раскрытие фигуры при росте (x0, y0) (3:2, dPsi=0°)",
        "Сплошная — точная 3D-динамика RK4; пунктир — линейная модель; d=0.45 м, l2=0.32 м",
        xy_panels, 2);

    // 4. Series 4: Damping sweep: linear viscous (gamma) + quadratic aerodynamic drag (beta)
    struct DampSpec { std::string label; double gamma; double beta; };
    std::vector<DampSpec> damp_specs = {
        {"gamma=0, beta=0 (идеал)",    0.00, 0.00},
        {"gamma=0.04 1/s (вязкое)",    0.04, 0.00},
        {"beta=0.35 1/m (аэродинам.)", 0.00, 0.35},
        {"gamma=0.04, beta=0.35",      0.04, 0.35}
    };
    std::vector<PlotPanel> damp_panels;
    for (size_t i = 0; i < damp_specs.size(); ++i) {
        PendulumParams p = base_p;
        p.gamma = damp_specs[i].gamma;
        p.beta  = damp_specs[i].beta;
        double x0 = 0.09, y0 = 0.19;
        State init = make_state_from_xy(p, x0, y0, 0.0);
        auto smp = simulate(p, init, 20.0, 0.001, 10);
        save_csv("data/04_damping_" + std::to_string(i) + ".csv", smp);
        auto row = record_experiment("4. Затухание", damp_specs[i].label, p, x0, y0, 0.0, smp);
        all_rows.push_back(row);

        PlotPanel pnl;
        pnl.title = damp_specs[i].label;
        double e_ratio = (smp.front().energy > 1e-12) ? (smp.back().energy / smp.front().energy) : 0.0;
        pnl.subtitle = "E(T)/E(0) = " + fmt(e_ratio, 3) + " (T=20 s)";
        pnl.x_eq = p.x_eq();
        pnl.samples = std::move(smp);
        damp_panels.push_back(std::move(pnl));
    }
    write_lissajous_grid_svg(
        "figures/04_damping_effect.svg",
        "4. Влияние вязкого (gamma) и аэродинамического (beta) затухания",
        "F = -m*(gamma + beta*|v|)*v, старт (x0=9 см, y0=19 см), dPsi=0°, T=20 s",
        damp_panels, 2);

    // 5. Series 5: Suspension half-span d sweep (fixed l1=0.80, l2=0.32, zA=zB=1.25)
    std::vector<double> d_vals = {0.10, 0.35, 0.55, 0.72};
    std::vector<PlotPanel> span_panels;
    for (size_t i = 0; i < d_vals.size(); ++i) {
        double d_val = d_vals[i];
        PendulumParams p;
        p.l1 = 0.80;
        p.l2 = 0.32;
        p.zA = 1.25;
        p.zB = 1.25;
        p.d = d_val;
        double x0 = 0.06, y0 = 0.18;
        State init = make_state_from_xy(p, x0, y0, 0.0);
        auto smp = simulate(p, init, 18.0, 0.001, 10);
        save_csv("data/05_span_" + std::to_string(i) + ".csv", smp);
        auto row = record_experiment("5. Разнос d", "d = " + fmt(d_val, 2) + " m", p, x0, y0, 0.0, smp);
        all_rows.push_back(row);

        PlotPanel pnl;
        pnl.title = "Полуразнос d = " + fmt(d_val, 2) + " м";
        pnl.subtitle = "h=" + fmt(p.h(), 3) + " wx/wy=" + fmt(row.ratio_measured, 3) +
                       (row.all_taut ? " [taut]" : " [SLACK]");
        pnl.x_eq = p.x_eq();
        pnl.samples = std::move(smp);
        span_panels.push_back(std::move(pnl));
    }
    write_lissajous_grid_svg(
        "figures/05_suspension_span_d.svg",
        "5. Влияние разноса точек подвеса 2d при фиксированных нитях l1=0.80 м, l2=0.32 м",
        "Старт (x0=6 см, y0=18 см), dPsi=0°; при узком d=0.10 м возникает прослабление нити",
        span_panels, 2);

    write_html_report("report.html", all_rows);

    // Print summary table
    std::cout << "=== Bowditch Y-Pendulum C++ Simulation Summary (XY + zA/zB, dPsi=0) ===\n";
    std::cout << std::left << std::setw(18) << "Group"
              << std::setw(26) << "Experiment"
              << std::setw(9) << "r_theor"
              << std::setw(9) << "r_meas"
              << std::setw(12) << "dE/E0"
              << "Tension\n";
    std::cout << std::string(84, '-') << "\n";
    for (const auto& r : all_rows) {
        std::cout << std::left << std::setw(18) << r.group
                  << std::setw(26) << r.name
                  << std::fixed << std::setprecision(4)
                  << std::setw(9) << r.ratio_theory
                  << std::setw(9) << r.ratio_measured
                  << std::scientific << std::setprecision(2)
                  << std::setw(12) << r.rel_energy_drift
                  << std::fixed << std::setprecision(2)
                  << (r.all_taut ? "OK (T>=" : "SLACK (")
                  << (r.all_taut ? r.min_tension : r.slack_pct)
                  << (r.all_taut ? " N)\n" : "% time)\n");
    }
    std::cout << "\nGenerated figures/*.svg, data/*.csv, and report.html\n";
    return 0;
}
