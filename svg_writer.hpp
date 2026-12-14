#pragma once

#include "pendulum.hpp"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <string>
#include <vector>

namespace bowditch {

struct PlotPanel {
    std::string title;
    std::string subtitle;
    std::vector<Sample> samples;
    std::vector<Sample> reference; // Optional linear approximation overlay
    double x_eq = 0.0;             // Equilibrium X on table coordinate plane
};

// Monochrome gray-to-white luminance gradient over time (dark gray -> crisp white)
inline std::string gray_lerp(double t) {
    t = std::max(0.0, std::min(1.0, t));
    int v = static_cast<int>(82 + t * (242 - 82));
    std::ostringstream oss;
    oss << "rgb(" << v << "," << v << "," << v << ")";
    return oss.str();
}

inline void write_lissajous_grid_svg(const std::string& path,
                                     const std::string& main_title,
                                     const std::string& main_subtitle,
                                     const std::vector<PlotPanel>& panels,
                                     int cols) {
    const int rows = static_cast<int>((panels.size() + cols - 1) / cols);
    const int pad_outer = 24;
    const int header_h = 68;
    const int cell_w = 340;
    const int cell_h = 360;
    const int gap = 18;

    const int width = pad_outer * 2 + cols * cell_w + (cols - 1) * gap;
    const int height = pad_outer * 2 + header_h + rows * cell_h + (rows - 1) * gap;

    std::ofstream out(path);
    out << std::fixed << std::setprecision(2);
    out << "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"" << width
        << "\" height=\"" << height << "\" viewBox=\"0 0 " << width << " " << height << "\">\n";
    out << "<rect width=\"100%\" height=\"100%\" fill=\"#050505\"/>\n";
    out << "<text x=\"" << pad_outer << "\" y=\"" << (pad_outer + 24)
        << "\" fill=\"#f5f5f5\" font-family=\"Inter, Segoe UI, system-ui, sans-serif\" font-size=\"20\" font-weight=\"600\">"
        << main_title << "</text>\n";
    out << "<text x=\"" << pad_outer << "\" y=\"" << (pad_outer + 48)
        << "\" fill=\"#787878\" font-family=\"Inter, Segoe UI, system-ui, sans-serif\" font-size=\"12.5\">"
        << main_subtitle << "</text>\n";

    for (size_t idx = 0; idx < panels.size(); ++idx) {
        const auto& pnl = panels[idx];
        int r = static_cast<int>(idx) / cols;
        int c = static_cast<int>(idx) % cols;
        double x0 = pad_outer + c * (cell_w + gap);
        double y0 = pad_outer + header_h + r * (cell_h + gap);

        out << "<rect x=\"" << x0 << "\" y=\"" << y0 << "\" width=\"" << cell_w
            << "\" height=\"" << cell_h << "\" rx=\"8\" fill=\"#0b0b0b\" stroke=\"#1f1f1f\" stroke-width=\"1\"/>\n";
        out << "<text x=\"" << (x0 + 14) << "\" y=\"" << (y0 + 24)
            << "\" fill=\"#ececec\" font-family=\"Inter, Segoe UI, system-ui, sans-serif\" font-size=\"13.5\" font-weight=\"600\">"
            << pnl.title << "</text>\n";
        out << "<text x=\"" << (x0 + 14) << "\" y=\"" << (y0 + 42)
            << "\" fill=\"#7a7a7a\" font-family=\"JetBrains Mono, Consolas, monospace\" font-size=\"10.8\">"
            << pnl.subtitle << "</text>\n";

        double plot_size = 276.0;
        double px = x0 + (cell_w - plot_size) * 0.5;
        double py = y0 + 58.0;
        double cx = px + plot_size * 0.5;
        double cy = py + plot_size * 0.5;

        double max_abs = 0.01;
        for (const auto& s : pnl.samples) {
            max_abs = std::max(max_abs, std::max(std::abs(s.x), std::abs(s.y)));
        }
        for (const auto& s : pnl.reference) {
            max_abs = std::max(max_abs, std::max(std::abs(s.x), std::abs(s.y)));
        }
        max_abs = std::max(max_abs, std::abs(pnl.x_eq));
        max_abs *= 1.14;
        double scale = (plot_size * 0.5) / max_abs;

        // Plot box and world coordinate axes (table X-Y plane)
        out << "<rect x=\"" << px << "\" y=\"" << py << "\" width=\"" << plot_size
            << "\" height=\"" << plot_size << "\" fill=\"#060606\" stroke=\"#1a1a1a\" stroke-width=\"1\"/>\n";
        out << "<line x1=\"" << px << "\" y1=\"" << cy << "\" x2=\"" << (px + plot_size) << "\" y2=\"" << cy
            << "\" stroke=\"#1e1e1e\" stroke-dasharray=\"3,3\"/>\n";
        out << "<line x1=\"" << cx << "\" y1=\"" << py << "\" x2=\"" << cx << "\" y2=\"" << (py + plot_size)
            << "\" stroke=\"#1e1e1e\" stroke-dasharray=\"3,3\"/>\n";

        // Shifted equilibrium marker when zA != zB
        if (std::abs(pnl.x_eq) > 1e-4) {
            double ex = cx + pnl.x_eq * scale;
            out << "<line x1=\"" << ex << "\" y1=\"" << py << "\" x2=\"" << ex << "\" y2=\"" << (py + plot_size)
                << "\" stroke=\"#5a4822\" stroke-dasharray=\"2,3\" stroke-width=\"1\"/>\n";
            out << "<circle cx=\"" << ex << "\" cy=\"" << cy << "\" r=\"2.8\" fill=\"#d4a64a\"/>\n";
        }

        // Optional linear reference overlay (dashed mid-gray)
        if (pnl.reference.size() > 1) {
            out << "<polyline fill=\"none\" stroke=\"#666666\" stroke-width=\"1.1\" stroke-dasharray=\"4,3\" stroke-opacity=\"0.75\" points=\"";
            for (size_t i = 0; i < pnl.reference.size(); i += 2) {
                double sx = cx + pnl.reference[i].x * scale;
                double sy = cy - pnl.reference[i].y * scale;
                out << sx << "," << sy << " ";
            }
            out << "\"/>\n";
        }

        // Monochrome luminance-graded trajectory
        if (pnl.samples.size() > 1) {
            const size_t n = pnl.samples.size();
            const size_t segments = 24;
            const size_t chunk = std::max<size_t>(1, n / segments);
            for (size_t start = 0; start + 1 < n; start += chunk) {
                size_t end = std::min(n - 1, start + chunk);
                double t_frac = static_cast<double>(start) / static_cast<double>(n - 1);
                out << "<polyline fill=\"none\" stroke=\"" << gray_lerp(t_frac)
                    << "\" stroke-width=\"1.55\" stroke-linecap=\"round\" stroke-linejoin=\"round\" points=\"";
                for (size_t k = start; k <= end; ++k) {
                    double sx = cx + pnl.samples[k].x * scale;
                    double sy = cy - pnl.samples[k].y * scale;
                    out << sx << "," << sy << " ";
                }
                out << "\"/>\n";
            }

            // Start marker (x0, y0) on coordinate plane (hollow white ring)
            double sx0 = cx + pnl.samples.front().x * scale;
            double sy0 = cy - pnl.samples.front().y * scale;
            out << "<circle cx=\"" << sx0 << "\" cy=\"" << sy0 << "\" r=\"3.8\" fill=\"#0e0e0e\" stroke=\"#ffffff\" stroke-width=\"1.6\"/>\n";
        }

        out << "<text x=\"" << (px + plot_size - 4) << "\" y=\"" << (py + plot_size - 6)
            << "\" text-anchor=\"end\" fill=\"#707070\" font-family=\"Consolas, monospace\" font-size=\"10\">±"
            << std::setprecision(1) << (max_abs * 100.0) << " см" << std::setprecision(2) << "</text>\n";
    }

    out << "<text x=\"" << (width - pad_outer) << "\" y=\"" << (height - 8)
        << "\" text-anchor=\"end\" fill=\"#5a5a5a\" font-family=\"JetBrains Mono, Consolas, monospace\" font-size=\"10\">"
        << "by Arseny · github.com/arsennnnny</text>\n";
    out << "</svg>\n";
}

inline void write_pendulum_schematic_svg(const std::string& path, const PendulumParams& p) {
    const int width = 760;
    const int height = 400;
    const double h = p.h();
    const double al = p.alpha();
    const double z_top = std::max(p.zA, p.zB) + 0.12;

    std::ofstream out(path);
    out << std::fixed << std::setprecision(2);
    out << "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"" << width
        << "\" height=\"" << height << "\" viewBox=\"0 0 " << width << " " << height << "\">\n";
    out << "<rect width=\"100%\" height=\"100%\" fill=\"#050505\"/>\n";
    out << "<text x=\"24\" y=\"34\" fill=\"#f5f5f5\" font-family=\"Inter, Segoe UI, system-ui, sans-serif\" font-size=\"18\" font-weight=\"600\">"
        << "Схема установки Y-маятника со штативными лапками и координатным столом</text>\n";
    out << "<text x=\"24\" y=\"54\" fill=\"#787878\" font-family=\"JetBrains Mono, Consolas, monospace\" font-size=\"11.8\">"
        << "l1=" << p.l1 << " м, d=" << p.d << " м, zA=" << p.zA << " м, zB=" << p.zB
        << " м, l2=" << p.l2 << " м, wx/wy=" << p.freq_ratio() << "</text>\n";

    // Mapping: table z=0 at table_y, height z_top at top_y
    double table_y = 334.0;
    double top_y = 104.0;
    double scale = (table_y - top_y) / z_top;

    auto z_to_py = [&](double z) { return table_y - z * scale; };

    // Left panel: Front view (X-Z plane, showing two retort stands, clamps A & B, coordinate plane)
    double cx1 = 195.0;
    double ax = cx1 - p.d * scale;
    double bx = cx1 + p.d * scale;
    double ay = z_to_py(p.zA);
    double by = z_to_py(p.zB);

    // Equilibrium knot K_eq and deflected bob P
    double kx_w = h * std::sin(al);
    double kz_w = p.z_mid() - h * std::cos(al);
    double kx1 = cx1 + kx_w * scale;
    double ky1 = z_to_py(kz_w);

    double phi_demo = -al + 0.28;
    double bx_w = p.l2 * std::sin(phi_demo) * std::cos(al) + (h + p.l2 * std::cos(phi_demo)) * std::sin(al);
    double bz_w = p.z_mid() + p.l2 * std::sin(phi_demo) * std::sin(al) - (h + p.l2 * std::cos(phi_demo)) * std::cos(al);
    double bob_x = cx1 + bx_w * scale;
    double bob_y = z_to_py(bz_w);

    out << "<rect x=\"24\" y=\"72\" width=\"342\" height=\"304\" rx=\"8\" fill=\"#0b0b0b\" stroke=\"#1f1f1f\"/>\n";
    out << "<text x=\"40\" y=\"92\" fill=\"#ececec\" font-family=\"Inter, Segoe UI, system-ui, sans-serif\" font-size=\"12.5\" font-weight=\"600\">Вид спереди (X–Z): лапки A, B на штативах</text>\n";
    // Table with coordinate plane
    out << "<line x1=\"46\" y1=\"" << table_y << "\" x2=\"344\" y2=\"" << table_y << "\" stroke=\"#525252\" stroke-width=\"2.5\"/>\n";
    out << "<text x=\"195\" y=\"" << (table_y + 18) << "\" text-anchor=\"middle\" fill=\"#8a8a8a\" font-family=\"Inter, sans-serif\" font-size=\"10.5\">Координатная плоскость (x, y) на столе, z = 0</text>\n";
    // Two vertical stand rods at -d and +d (slightly outboard)
    double standL = ax - 24.0;
    double standR = bx + 24.0;
    out << "<line x1=\"" << standL << "\" y1=\"" << table_y << "\" x2=\"" << standL << "\" y2=\"" << (top_y + 4) << "\" stroke=\"#4a4a4a\" stroke-width=\"3\"/>\n";
    out << "<line x1=\"" << standR << "\" y1=\"" << table_y << "\" x2=\"" << standR << "\" y2=\"" << (top_y + 4) << "\" stroke=\"#4a4a4a\" stroke-width=\"3\"/>\n";
    // Clamps (лапки) from stands to A and B
    out << "<line x1=\"" << standL << "\" y1=\"" << ay << "\" x2=\"" << ax << "\" y2=\"" << ay << "\" stroke=\"#b8b8b8\" stroke-width=\"2.6\"/>\n";
    out << "<line x1=\"" << standR << "\" y1=\"" << by << "\" x2=\"" << bx << "\" y2=\"" << by << "\" stroke=\"#b8b8b8\" stroke-width=\"2.6\"/>\n";
    // Tilted axis AB (dashed)
    out << "<line x1=\"" << ax << "\" y1=\"" << ay << "\" x2=\"" << bx << "\" y2=\"" << by << "\" stroke=\"#383838\" stroke-dasharray=\"3,3\" stroke-width=\"1.1\"/>\n";
    // Vertical plumb line down to table from bob
    out << "<line x1=\"" << bob_x << "\" y1=\"" << bob_y << "\" x2=\"" << bob_x << "\" y2=\"" << table_y << "\" stroke=\"#444444\" stroke-dasharray=\"2,3\"/>\n";
    // Strings AK, BK, KP
    out << "<line x1=\"" << ax << "\" y1=\"" << ay << "\" x2=\"" << kx1 << "\" y2=\"" << ky1 << "\" stroke=\"#9c9c9c\" stroke-width=\"2\"/>\n";
    out << "<line x1=\"" << bx << "\" y1=\"" << by << "\" x2=\"" << kx1 << "\" y2=\"" << ky1 << "\" stroke=\"#9c9c9c\" stroke-width=\"2\"/>\n";
    out << "<line x1=\"" << kx1 << "\" y1=\"" << ky1 << "\" x2=\"" << bob_x << "\" y2=\"" << bob_y << "\" stroke=\"#f0f0f0\" stroke-width=\"2.2\"/>\n";
    out << "<circle cx=\"" << ax << "\" cy=\"" << ay << "\" r=\"3.8\" fill=\"#e5e5e5\"/>\n";
    out << "<circle cx=\"" << bx << "\" cy=\"" << by << "\" r=\"3.8\" fill=\"#e5e5e5\"/>\n";
    out << "<circle cx=\"" << kx1 << "\" cy=\"" << ky1 << "\" r=\"4.0\" fill=\"#b8b8b8\" stroke=\"#050505\" stroke-width=\"1\"/>\n";
    out << "<circle cx=\"" << bob_x << "\" cy=\"" << bob_y << "\" r=\"8.5\" fill=\"#e5e5e5\" stroke=\"#ffffff\" stroke-width=\"1.2\"/>\n";
    out << "<circle cx=\"" << bob_x << "\" cy=\"" << table_y << "\" r=\"3.0\" fill=\"#ffffff\"/>\n";
    out << "<text x=\"" << (ax - 8) << "\" y=\"" << (ay - 9) << "\" fill=\"#cccccc\" font-family=\"Consolas, monospace\" font-size=\"10\">A(zA)</text>\n";
    out << "<text x=\"" << (bx - 24) << "\" y=\"" << (by - 9) << "\" fill=\"#cccccc\" font-family=\"Consolas, monospace\" font-size=\"10\">B(zB)</text>\n";
    out << "<text x=\"" << (kx1 + 8) << "\" y=\"" << (ky1 + 4) << "\" fill=\"#cccccc\" font-family=\"Inter, sans-serif\" font-size=\"10.5\">Узел K</text>\n";
    out << "<text x=\"" << (bob_x + 11) << "\" y=\"" << (bob_y + 4) << "\" fill=\"#e5e5e5\" font-family=\"Inter, sans-serif\" font-size=\"10.5\">Шар (l2)</text>\n";
    out << "<text x=\"" << (bob_x + 5) << "\" y=\"" << (table_y - 6) << "\" fill=\"#bbbbbb\" font-family=\"Consolas, monospace\" font-size=\"10\">x0</text>\n";

    // Right panel: Side view (Y-Z plane, showing effective length h_eff + l2 and y0 on table)
    double cx2 = 565.0;
    double theta_demo = 0.24;
    double h_eff = p.h_eff();
    double z_axis = p.z_mid();
    double pivot_y = z_to_py(z_axis);
    double kx2 = cx2 + h * std::sin(theta_demo) * scale;
    double ky2 = z_to_py(z_axis - h * std::cos(al) * std::cos(theta_demo));
    double bx2 = cx2 + (h + p.l2) * std::sin(theta_demo) * scale;
    double by2 = z_to_py(z_axis - (h + p.l2) * std::cos(al) * std::cos(theta_demo));

    out << "<rect x=\"394\" y=\"72\" width=\"342\" height=\"304\" rx=\"8\" fill=\"#0b0b0b\" stroke=\"#1f1f1f\"/>\n";
    out << "<text x=\"410\" y=\"92\" fill=\"#ececec\" font-family=\"Inter, Segoe UI, system-ui, sans-serif\" font-size=\"12.5\" font-weight=\"600\">Вид сбоку (Y–Z): качание вокруг оси AB</text>\n";
    out << "<line x1=\"416\" y1=\"" << table_y << "\" x2=\"714\" y2=\"" << table_y << "\" stroke=\"#525252\" stroke-width=\"2.5\"/>\n";
    out << "<text x=\"565\" y=\"" << (table_y + 18) << "\" text-anchor=\"middle\" fill=\"#8a8a8a\" font-family=\"Inter, sans-serif\" font-size=\"10.5\">Задание старта на координатной плоскости (x0, y0)</text>\n";
    out << "<line x1=\"" << cx2 << "\" y1=\"" << pivot_y << "\" x2=\"" << cx2 << "\" y2=\"" << table_y << "\" stroke=\"#242424\" stroke-dasharray=\"4,4\"/>\n";
    out << "<line x1=\"" << bx2 << "\" y1=\"" << by2 << "\" x2=\"" << bx2 << "\" y2=\"" << table_y << "\" stroke=\"#444444\" stroke-dasharray=\"2,3\"/>\n";
    out << "<line x1=\"" << cx2 << "\" y1=\"" << pivot_y << "\" x2=\"" << kx2 << "\" y2=\"" << ky2 << "\" stroke=\"#9c9c9c\" stroke-width=\"2.2\"/>\n";
    out << "<line x1=\"" << kx2 << "\" y1=\"" << ky2 << "\" x2=\"" << bx2 << "\" y2=\"" << by2 << "\" stroke=\"#f0f0f0\" stroke-width=\"2.2\"/>\n";
    out << "<circle cx=\"" << cx2 << "\" cy=\"" << pivot_y << "\" r=\"3.8\" fill=\"#e5e5e5\"/>\n";
    out << "<circle cx=\"" << kx2 << "\" cy=\"" << ky2 << "\" r=\"4.0\" fill=\"#b8b8b8\" stroke=\"#050505\" stroke-width=\"1\"/>\n";
    out << "<circle cx=\"" << bx2 << "\" cy=\"" << by2 << "\" r=\"8.5\" fill=\"#e5e5e5\" stroke=\"#ffffff\" stroke-width=\"1.2\"/>\n";
    out << "<circle cx=\"" << bx2 << "\" cy=\"" << table_y << "\" r=\"3.0\" fill=\"#ffffff\"/>\n";
    out << "<text x=\"" << (cx2 + 8) << "\" y=\"" << (pivot_y + 42) << "\" fill=\"#8a8a8a\" font-family=\"Inter, sans-serif\" font-size=\"10.5\">угол θ</text>\n";
    out << "<text x=\"" << (kx2 + 10) << "\" y=\"" << (ky2 + 4) << "\" fill=\"#cccccc\" font-family=\"Consolas, monospace\" font-size=\"10.5\">h_eff=" << h_eff << " м</text>\n";
    out << "<text x=\"" << (bx2 + 11) << "\" y=\"" << (by2 + 4) << "\" fill=\"#e5e5e5\" font-family=\"Consolas, monospace\" font-size=\"10.5\">L_y=h_eff+l2</text>\n";
    out << "<text x=\"" << (bx2 + 5) << "\" y=\"" << (table_y - 6) << "\" fill=\"#bbbbbb\" font-family=\"Consolas, monospace\" font-size=\"10\">y0</text>\n";

    out << "<text x=\"" << (width - 24) << "\" y=\"" << (height - 8)
        << "\" text-anchor=\"end\" fill=\"#5a5a5a\" font-family=\"JetBrains Mono, Consolas, monospace\" font-size=\"10\">"
        << "by Arseny · github.com/arsennnnny</text>\n";
    out << "</svg>\n";
}

} // namespace bowditch
