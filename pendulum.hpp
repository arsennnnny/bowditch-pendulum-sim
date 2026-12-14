#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <stdexcept>
#include <vector>

namespace bowditch {

constexpr double kPi = 3.14159265358979323846;

enum class StringMode : int {
    SlackA = -1, // Left upper string AK is slack (TA = 0); pivoted at B = (+d, 0, zB), L = l1 + l2
    Taut   =  0, // All three strings AK, BK, KP are taut (TA > 0, TB > 0, T2 > 0)
    SlackB =  1  // Right upper string BK is slack (TB = 0); pivoted at A = (-d, 0, zA), L = l1 + l2
};

struct PendulumParams {
    double l1 = 0.50;     // Upper V-string length AK = BK = l1 (m), must satisfy l1 > D
    double d  = 0.30;     // Horizontal half-distance between clamps A=(-d,0,zA), B=(+d,0,zB) (m)
    double zA = 0.85;     // Height of left clamp A above the coordinate-plane table z=0 (m)
    double zB = 0.85;     // Height of right clamp B above the coordinate-plane table z=0 (m)
    double l2 = 0.32;     // Lower string length from knot K to bob (m)
    double m  = 0.25;     // Bob mass (kg)
    double g  = 9.81;     // Gravitational acceleration (m/s^2)
    double gamma = 0.0;   // Linear viscous damping coefficient c/m (1/s)
    double beta  = 0.0;   // Quadratic aerodynamic drag coefficient (rho*Cd*A)/(2*m) (1/m)

    // Height difference between right clamp B and left clamp A
    double dz() const { return zB - zA; }

    // Midpoint elevation of the tilted suspension axis AB
    double z_mid() const { return 0.5 * (zA + zB); }

    // 3D half-distance between upper clamps A and B: D = sqrt(d^2 + (dz/2)^2)
    double D() const { return std::hypot(d, 0.5 * dz()); }

    // Tilt angle of axis AB in the X-Z plane: tan(alpha) = (zB - zA) / (2*d)
    double alpha() const { return std::atan2(0.5 * dz(), d); }

    // Perpendicular radius of knot circle around tilted axis AB: h = sqrt(l1^2 - D^2)
    double h() const {
        if (d <= 0.0 || l2 <= 0.0 || m <= 0.0 || g <= 0.0) {
            throw std::invalid_argument("Invalid physical parameters: d, l2, m, g must be positive.");
        }
        double D_val = D();
        double diff = l1 * l1 - D_val * D_val;
        if (diff <= 0.0) {
            throw std::invalid_argument("Invalid geometry: l1 must be strictly greater than half-span D.");
        }
        return std::sqrt(diff);
    }

    // Effective vertical drop from line AB directly above equilibrium knot K_eq: h_eff = h / cos(alpha)
    double h_eff() const {
        return h() / std::cos(alpha());
    }

    // Critical phi angle (in tilted AB frame) where one of the upper strings loses tension: tan|phi| = D/h
    double max_phi_taut() const { return std::atan2(D(), h()); }

    // Whether both upper strings are taut at static equilibrium (|alpha| < phi_crit)
    bool eq_is_taut() const { return std::abs(alpha()) < max_phi_taut(); }

    // Equilibrium phi angle in tilted frame (when taut): phi_eq = -alpha (lower string vertical)
    double phi_eq() const { return -alpha(); }

    // Static equilibrium X coordinate of the bob on the table plane
    double x_eq() const {
        if (eq_is_taut()) {
            return h() * std::sin(alpha());
        }
        return (alpha() > 0.0) ? d : -d;
    }

    // Static equilibrium Z height of the bob above the table z=0
    double z_eq() const {
        if (eq_is_taut()) {
            return z_mid() - h() * std::cos(alpha()) - l2;
        }
        return std::max(zA, zB) - (l1 + l2);
    }

    // Small-angle natural angular frequency along X (lower pendulum of length l2 when taut)
    double omega_x() const {
        return eq_is_taut() ? std::sqrt(g / l2) : std::sqrt(g / (l1 + l2));
    }

    // Small-angle natural angular frequency along Y (effective length h/cos(alpha) + l2 when taut)
    double omega_y() const {
        return eq_is_taut() ? std::sqrt(g / (h_eff() + l2)) : std::sqrt(g / (l1 + l2));
    }

    // Damped small-angle frequencies (underdamped regime)
    double omega_dx() const {
        double w0 = omega_x();
        double w2 = w0 * w0 - 0.25 * gamma * gamma;
        return w2 > 0.0 ? std::sqrt(w2) : 0.0;
    }

    double omega_dy() const {
        double w0 = omega_y();
        double w2 = w0 * w0 - 0.25 * gamma * gamma;
        return w2 > 0.0 ? std::sqrt(w2) : 0.0;
    }

    // Theoretical small-angle frequency ratio wx / wy = sqrt((h/cos(alpha) + l2) / l2)
    double freq_ratio() const {
        if (!eq_is_taut()) return 1.0;
        return std::sqrt((h_eff() + l2) / l2);
    }

    // Compute l1 needed for a target small-angle frequency ratio r = wx/wy > 1, given l2, d, and optional dz
    static double l1_for_ratio(double target_ratio, double l2_val, double d_val, double dz_val = 0.0) {
        if (target_ratio <= 1.0) {
            throw std::invalid_argument("Target frequency ratio wx/wy must be > 1 for a Y-pendulum.");
        }
        double D_val = std::hypot(d_val, 0.5 * dz_val);
        double cos_a = d_val / D_val;
        double h_target = l2_val * (target_ratio * target_ratio - 1.0) * cos_a;
        return std::sqrt(h_target * h_target + D_val * D_val);
    }
};

struct State {
    // Generalized coordinates for Taut mode (all 3 strings taut): y = [theta, dtheta, phi, dphi]
    // Defined in the tilted orthonormal frame (e1 along AB, e2 = Y, e3 = e1 x e2)
    double theta  = 0.0;  // Angle of upper V-plane about tilted axis AB (rad) -> Y motion
    double dtheta = 0.0;  // Angular velocity d(theta)/dt (rad/s)
    double phi    = 0.0;  // Angle of lower string in tilted V-plane from -e3 (rad) -> X motion
    double dphi   = 0.0;  // Angular velocity d(phi)/dt (rad/s)

    // 3D world unit-vector state for single-anchor spherical pendulum mode (SlackA / SlackB):
    // y_slack = [ux, uy, uz, dux, duy, duz]; P = P_anchor + (l1 + l2)*u, K = P_anchor + l1*u
    double ux = 0.0, uy = 0.0, uz = -1.0;
    double dux = 0.0, duy = 0.0, duz = 0.0;

    StringMode mode = StringMode::Taut;
    double t = 0.0;       // Time (s)
};

struct Sample {
    double t = 0.0;
    double x = 0.0, y = 0.0, z = 0.0;
    double kx = 0.0, ky = 0.0, kz = 0.0;
    double theta = 0.0, phi = 0.0;
    double speed = 0.0;
    double energy = 0.0;
    double dissipated_power = 0.0; // Instantaneous drag power dE/dt = F_drag . v (<= 0 damping, > 0 anti-damping)
    double T2 = 0.0, TA = 0.0, TB = 0.0;
    StringMode mode = StringMode::Taut;
    bool all_taut = true;
};

/*
 * Classical 4th-order Runge-Kutta (RK4) integrator for an arbitrary N-dimensional ODE system:
 *   dy/dt = f(y, t)
 * Local truncation error: O(dt^5); global error: O(dt^4).
 */
template <size_t N, typename RhsFunc>
inline std::array<double, N> rk4_step_vec(const std::array<double, N>& y,
                                          double t,
                                          double dt,
                                          RhsFunc&& rhs) {
    const auto k1 = rhs(y, t);

    std::array<double, N> y2;
    for (size_t i = 0; i < N; ++i) y2[i] = y[i] + 0.5 * dt * k1[i];
    const auto k2 = rhs(y2, t + 0.5 * dt);

    std::array<double, N> y3;
    for (size_t i = 0; i < N; ++i) y3[i] = y[i] + 0.5 * dt * k2[i];
    const auto k3 = rhs(y3, t + 0.5 * dt);

    std::array<double, N> y4;
    for (size_t i = 0; i < N; ++i) y4[i] = y[i] + dt * k3[i];
    const auto k4 = rhs(y4, t + dt);

    std::array<double, N> y_next;
    for (size_t i = 0; i < N; ++i) {
        y_next[i] = y[i] + (dt / 6.0) * (k1[i] + 2.0 * k2[i] + 2.0 * k3[i] + k4[i]);
    }
    return y_next;
}

/*
 * Exact 3D Euler-Lagrange ODE right-hand side for the taut massless-knot Y-pendulum
 * with independent clamp heights zA, zB (axis AB tilted by angle alpha in X-Z plane):
 *   State vector y = [theta, dtheta, phi, dphi]
 *   Tilted basis: e1=(cos a, 0, sin a), e2=(0, 1, 0), e3=(-sin a, 0, cos a)
 *   r(theta, phi) = M + l2*sin(phi)*e1 + R(phi)*(sin(theta)*e2 - cos(theta)*e3), R = h + l2*cos(phi)
 *   T = 1/2 * m * ( l2^2 * dphi^2 + R^2 * dtheta^2 )
 *   V = m * g * ( z_mid + l2*sin(phi)*sin(a) - R*cos(a)*cos(theta) )
 *   Combined viscous + aerodynamic drag: F_drag = -m*(gamma + beta*|v|)*v
 */
inline std::array<double, 4> rhs_taut(const PendulumParams& p,
                                      const std::array<double, 4>& y,
                                      double /*t*/) {
    const double h = p.h();
    const double al = p.alpha();
    const double sin_a = std::sin(al);
    const double cos_a = std::cos(al);

    const double theta  = y[0];
    const double dtheta = y[1];
    const double phi    = y[2];
    const double dphi   = y[3];

    const double sin_t = std::sin(theta);
    const double cos_t = std::cos(theta);
    const double sin_p = std::sin(phi);
    const double cos_p = std::cos(phi);
    const double R = h + p.l2 * cos_p;
    const double R_safe = (std::abs(R) < 1e-9) ? (R >= 0.0 ? 1e-9 : -1e-9) : R;

    const double v_mag = std::hypot(p.l2 * dphi, R * dtheta);
    const double drag_rate = p.gamma + p.beta * v_mag;

    const double ddtheta = (2.0 * p.l2 * sin_p * dphi * dtheta - p.g * cos_a * sin_t) / R_safe
                         - drag_rate * dtheta;
    const double ddphi   = -(R * sin_p * dtheta * dtheta) / p.l2
                         - (p.g / p.l2) * (cos_p * sin_a + sin_p * cos_a * cos_t)
                         - drag_rate * dphi;
    return {dtheta, ddtheta, dphi, ddphi};
}

/*
 * Exact 3D spherical pendulum ODE right-hand side for SlackA / SlackB mode:
 *   State vector y = [ux, uy, uz, dux, duy, duz] in world coordinates on unit sphere |u| = 1, u . du = 0
 *   Length L = l1 + l2, g_vec = (0, 0, -g):
 *   ddu = (g_vec - (g_vec . u) u)/L - |du|^2 u - (gamma + beta * L * |du|) * du
 */
inline std::array<double, 6> rhs_slack(const PendulumParams& p,
                                       const std::array<double, 6>& y,
                                       double /*t*/) {
    const double L = p.l1 + p.l2;
    const double ux = y[0], uy = y[1], uz = y[2];
    const double dux = y[3], duy = y[4], duz = y[5];

    const double du2 = dux * dux + duy * duy + duz * duz;
    const double v_mag = L * std::sqrt(du2);
    const double drag_rate = p.gamma + p.beta * v_mag;
    const double radial = (p.g * uz) / L - du2;

    return {
        dux,
        duy,
        duz,
        radial * ux - drag_rate * dux,
        radial * uy - drag_rate * duy,
        -p.g / L + radial * uz - drag_rate * duz
    };
}

namespace detail {

inline void normalize_unit_state(State& s) {
    double norm = std::sqrt(s.ux * s.ux + s.uy * s.uy + s.uz * s.uz);
    if (norm > 1e-12) {
        s.ux /= norm;
        s.uy /= norm;
        s.uz /= norm;
    }
    double dot = s.ux * s.dux + s.uy * s.duy + s.uz * s.duz;
    s.dux -= dot * s.ux;
    s.duy -= dot * s.uy;
    s.duz -= dot * s.uz;
}

// Smooth C1 conversion from Taut manifold M_Y to spherical pendulum manifold M_A (sgn=+1) or M_B (sgn=-1)
inline State taut_to_slack(const PendulumParams& p, const State& s, int sgn) {
    const double h = p.h();
    const double L = p.l1 + p.l2;
    const double al = p.alpha();
    const double ca = std::cos(al), sa = std::sin(al);

    const double sin_t = std::sin(s.theta);
    const double cos_t = std::cos(s.theta);
    const double sin_p = std::sin(s.phi);
    const double cos_p = std::cos(s.phi);
    const double R = h + p.l2 * cos_p;

    // Unit direction u in tilted frame (e1, e2, e3)
    const double u1 = sin_p;
    const double u2 = cos_p * sin_t;
    const double u3 = -cos_p * cos_t;

    // Velocity v in tilted frame (e1, e2, e3)
    const double v1 = p.l2 * s.dphi * cos_p;
    const double v2 = -p.l2 * s.dphi * sin_p * sin_t + R * s.dtheta * cos_t;
    const double v3 =  p.l2 * s.dphi * sin_p * cos_t + R * s.dtheta * sin_t;

    // Rotate tilted -> world
    State out = s;
    out.mode = (sgn > 0) ? StringMode::SlackB : StringMode::SlackA;
    out.ux  = u1 * ca - u3 * sa;
    out.uy  = u2;
    out.uz  = u1 * sa + u3 * ca;
    out.dux = (v1 * ca - v3 * sa) / L;
    out.duy = v2 / L;
    out.duz = (v1 * sa + v3 * ca) / L;
    normalize_unit_state(out);
    return out;
}

// Smooth C1 conversion from spherical pendulum manifold back to Taut manifold M_Y at sgn*(u . e1) == D/l1
inline State slack_to_taut(const PendulumParams& p, const State& s) {
    const double h = p.h();
    const double L = p.l1 + p.l2;
    const double al = p.alpha();
    const double ca = std::cos(al), sa = std::sin(al);
    const int sgn = (s.mode == StringMode::SlackB) ? 1 : -1;
    const double phi_c = sgn * p.max_phi_taut();

    // Rotate world -> tilted
    const double u2 = s.uy;
    const double u3 = -s.ux * sa + s.uz * ca;
    const double theta_c = std::atan2(u2, -u3);

    const double sin_t = std::sin(theta_c);
    const double cos_t = std::cos(theta_c);
    const double sin_p = std::sin(phi_c);
    const double cos_p = std::cos(phi_c);
    const double R = h + p.l2 * cos_p;

    const double vx = L * s.dux;
    const double vy = L * s.duy;
    const double vz = L * s.duz;
    const double v1 =  vx * ca + vz * sa;
    const double v2 =  vy;
    const double v3 = -vx * sa + vz * ca;

    const double v_phi   = v1 * cos_p - v2 * sin_p * sin_t + v3 * sin_p * cos_t;
    const double v_theta = v2 * cos_t + v3 * sin_t;

    State out = s;
    out.mode = StringMode::Taut;
    out.theta = theta_c;
    out.phi = phi_c;
    out.dphi = v_phi / p.l2;
    out.dtheta = v_theta / R;
    return out;
}

inline State step_rk4_slack_raw(const PendulumParams& p, const State& s, double dt) {
    const std::array<double, 6> y0 = {s.ux, s.uy, s.uz, s.dux, s.duy, s.duz};
    const auto y1 = rk4_step_vec<6>(y0, s.t, dt, [&](const std::array<double, 6>& y, double t) {
        return rhs_slack(p, y, t);
    });

    State next = s;
    next.ux  = y1[0]; next.uy  = y1[1]; next.uz  = y1[2];
    next.dux = y1[3]; next.duy = y1[4]; next.duz = y1[5];
    next.t  += dt;
    normalize_unit_state(next);
    return next;
}

inline double u1_proj(const PendulumParams& p, const State& s) {
    const double al = p.alpha();
    return s.ux * std::cos(al) + s.uz * std::sin(al);
}

} // namespace detail

inline State step_rk4_taut_raw(const PendulumParams& p, const State& s, double dt) {
    const std::array<double, 4> y0 = {s.theta, s.dtheta, s.phi, s.dphi};
    const auto y1 = rk4_step_vec<4>(y0, s.t, dt, [&](const std::array<double, 4>& y, double t) {
        return rhs_taut(p, y, t);
    });

    State next = s;
    next.theta  = y1[0];
    next.dtheta = y1[1];
    next.phi    = y1[2];
    next.dphi   = y1[3];
    next.t     += dt;
    return next;
}

// Initialize a physically consistent state from tilted generalized coordinates
inline State make_consistent_state(const PendulumParams& p,
                                   double theta0,
                                   double dtheta0,
                                   double phi0,
                                   double dphi0,
                                   double t0 = 0.0) {
    State s;
    s.theta = theta0;
    s.dtheta = dtheta0;
    s.phi = phi0;
    s.dphi = dphi0;
    s.t = t0;
    s.mode = StringMode::Taut;

    const double phi_crit = p.max_phi_taut();
    if (std::abs(phi0) > phi_crit) {
        const int sgn = (phi0 > 0.0) ? 1 : -1;
        const double L = p.l1 + p.l2;
        const double al = p.alpha();
        const double ca = std::cos(al), sa = std::sin(al);
        const double sin_t = std::sin(theta0);
        const double cos_t = std::cos(theta0);
        const double sin_p = std::sin(phi0);
        const double cos_p = std::cos(phi0);

        const double u1 = sin_p;
        const double u2 = cos_p * sin_t;
        const double u3 = -cos_p * cos_t;

        const double v1 = p.l2 * dphi0 * cos_p;
        const double v2 = -p.l2 * dphi0 * sin_p * sin_t + (L * cos_p) * dtheta0 * cos_t;
        const double v3 =  p.l2 * dphi0 * sin_p * cos_t + (L * cos_p) * dtheta0 * sin_t;

        s.mode = (sgn > 0) ? StringMode::SlackB : StringMode::SlackA;
        s.ux  = u1 * ca - u3 * sa;
        s.uy  = u2;
        s.uz  = u1 * sa + u3 * ca;
        s.dux = (v1 * ca - v3 * sa) / L;
        s.duy = v2 / L;
        s.duz = (v1 * sa + v3 * ca) / L;
        detail::normalize_unit_state(s);
    }
    return s;
}

/*
 * Exact inverse kinematics from table coordinate-plane position (x0, y0)
 * and optional phase shift phase_deg (default 0 deg = release from rest at (x0, y0)).
 * Automatically resolves Taut, SlackA, or SlackB geometry for arbitrary clamp heights zA, zB,
 * and smoothly clamps unreachable (x0, y0) onto the reachable boundary.
 */
inline State make_state_from_xy(const PendulumParams& p,
                                double x0,
                                double y0,
                                double phase_deg = 0.0,
                                double t0 = 0.0) {
    const double h = p.h();
    const double D_val = p.D();
    const double L = p.l1 + p.l2;
    const double al = p.alpha();
    const double ca = std::cos(al), sa = std::sin(al);
    const double phi_c = p.max_phi_taut();
    const double u1_crit = D_val / p.l1;

    auto eval_taut_x = [&](double phi, double ty) -> double {
        double R = h + p.l2 * std::cos(phi);
        double rad = std::max(0.0, R * R - ty * ty);
        return p.l2 * std::sin(phi) * ca + sa * std::sqrt(rad);
    };

    auto eval_taut_z = [&](double phi, double ty) -> double {
        double R = h + p.l2 * std::cos(phi);
        double rad = std::max(0.0, R * R - ty * ty);
        return p.z_mid() + p.l2 * std::sin(phi) * sa - ca * std::sqrt(rad);
    };

    auto try_solve_static = [&](double tx, double ty, State& out) -> bool {
        // 1. Try Taut regime (|phi| <= phi_c, |ty| <= R(phi))
        if (std::abs(ty) <= h + p.l2 - 1e-9) {
            double phi_lim = phi_c;
            double R_at_c = h + p.l2 * std::cos(phi_c);
            if (std::abs(ty) > R_at_c) {
                double cos_lim = std::max(-1.0, std::min(1.0, (std::abs(ty) - h) / p.l2));
                phi_lim = std::min(phi_c, std::acos(cos_lim));
            }
            if (phi_lim >= 0.0) {
                const int Nscan = 64;
                double best_phi = 0.0;
                double best_z = 1e18;
                bool found = false;

                double prev_phi = -phi_lim;
                double prev_f = eval_taut_x(prev_phi, ty) - tx;
                for (int i = 1; i <= Nscan; ++i) {
                    double cur_phi = -phi_lim + (2.0 * phi_lim) * (static_cast<double>(i) / Nscan);
                    double cur_f = eval_taut_x(cur_phi, ty) - tx;
                    if (prev_f == 0.0 || (prev_f * cur_f <= 0.0)) {
                        double lo = prev_phi, hi = cur_phi;
                        double flo = prev_f;
                        for (int b = 0; b < 52; ++b) {
                            double mid = 0.5 * (lo + hi);
                            double fmid = eval_taut_x(mid, ty) - tx;
                            if (flo * fmid <= 0.0) { hi = mid; }
                            else { lo = mid; flo = fmid; }
                        }
                        double root_phi = 0.5 * (lo + hi);
                        if (std::abs(eval_taut_x(root_phi, ty) - tx) < 1e-7) {
                            double z_cand = eval_taut_z(root_phi, ty);
                            if (!found || z_cand < best_z) {
                                found = true;
                                best_z = z_cand;
                                best_phi = root_phi;
                            }
                        }
                    }
                    prev_phi = cur_phi;
                    prev_f = cur_f;
                }

                if (found) {
                    double R = h + p.l2 * std::cos(best_phi);
                    double sin_t = std::max(-1.0, std::min(1.0, ty / R));
                    out = State{};
                    out.mode = StringMode::Taut;
                    out.theta = std::asin(sin_t);
                    out.dtheta = 0.0;
                    out.phi = best_phi;
                    out.dphi = 0.0;
                    out.t = t0;
                    return true;
                }
            }
        }

        // 2. Try SlackB (pivoted at A = (-d, 0, zA), requires u . e1 >= D/l1)
        {
            double dx = tx + p.d;
            double r2 = dx * dx + ty * ty;
            if (r2 <= (0.999 * L) * (0.999 * L)) {
                double ux = dx / L;
                double uy = ty / L;
                double uz = -std::sqrt(std::max(0.0, 1.0 - ux * ux - uy * uy));
                double u1 = ux * ca + uz * sa;
                if (u1 >= u1_crit - 1e-9) {
                    out = State{};
                    out.mode = StringMode::SlackB;
                    out.ux = ux; out.uy = uy; out.uz = uz;
                    out.dux = 0.0; out.duy = 0.0; out.duz = 0.0;
                    out.t = t0;
                    detail::normalize_unit_state(out);
                    return true;
                }
            }
        }

        // 3. Try SlackA (pivoted at B = (+d, 0, zB), requires u . e1 <= -D/l1)
        {
            double dx = tx - p.d;
            double r2 = dx * dx + ty * ty;
            if (r2 <= (0.999 * L) * (0.999 * L)) {
                double ux = dx / L;
                double uy = ty / L;
                double uz = -std::sqrt(std::max(0.0, 1.0 - ux * ux - uy * uy));
                double u1 = ux * ca + uz * sa;
                if (u1 <= -u1_crit + 1e-9) {
                    out = State{};
                    out.mode = StringMode::SlackA;
                    out.ux = ux; out.uy = uy; out.uz = uz;
                    out.dux = 0.0; out.duy = 0.0; out.duz = 0.0;
                    out.t = t0;
                    detail::normalize_unit_state(out);
                    return true;
                }
            }
        }

        return false;
    };

    State st;
    if (!try_solve_static(x0, y0, st)) {
        // Clamp radially toward equilibrium (x_eq, 0) onto the reachable domain
        double xeq = p.x_eq();
        double lo = 0.0, hi = 1.0;
        State best;
        try_solve_static(xeq, 0.0, best);
        for (int b = 0; b < 36; ++b) {
            double mid = 0.5 * (lo + hi);
            double tx = xeq + mid * (x0 - xeq);
            double ty = mid * y0;
            State cand;
            if (try_solve_static(tx, ty, cand)) {
                best = cand;
                lo = mid;
            } else {
                hi = mid;
            }
        }
        st = best;
    }

    // Default case: phase_deg == 0 -> exact release from rest at (x0, y0)
    if (std::abs(phase_deg) < 1e-12) {
        return st;
    }

    // Optional nonzero phase shift (for interactive exploration)
    double th0 = st.theta;
    double ph0 = st.phi;
    if (st.mode != StringMode::Taut) {
        double u1 =  st.ux * ca + st.uz * sa;
        double u2 =  st.uy;
        double u3 = -st.ux * sa + st.uz * ca;
        ph0 = std::asin(std::max(-1.0, std::min(1.0, u1)));
        th0 = std::atan2(u2, -u3);
    }
    double phi_eq = p.phi_eq();
    double phi_amp = ph0 - phi_eq;
    double psi = phase_deg * kPi / 180.0;
    double wx_eff = (p.omega_dx() > 0.0) ? p.omega_dx() : p.omega_x();
    double phi_init = phi_eq + phi_amp * std::cos(psi);
    double dphi_init = -phi_amp * wx_eff * std::sin(psi);
    return make_consistent_state(p, th0, 0.0, phi_init, dphi_init, t0);
}

/*
 * Hybrid RK4 integrator with exact C1 event-located transitions between:
 *  - Mode Taut   (|phi| <= atan(D/h)):       2-DOF Y-pendulum on tilted torus M_Y
 *  - Mode SlackB (u . e1 > +D/l1):           2-DOF spherical pendulum pivoted at A=(-d,0,zA), L=l1+l2
 *  - Mode SlackA (u . e1 < -D/l1):           2-DOF spherical pendulum pivoted at B=(+d,0,zB), L=l1+l2
 */
inline State step_rk4(const PendulumParams& p, const State& initial, double dt, bool allow_slack = true) {
    if (!allow_slack) {
        return step_rk4_taut_raw(p, initial, dt);
    }

    const double phi_crit = p.max_phi_taut();
    const double u1_crit = p.D() / p.l1;

    State cur = initial;
    double rem = dt;

    for (int iter = 0; iter < 4 && rem > 1e-15; ++iter) {
        if (cur.mode == StringMode::Taut) {
            State next = step_rk4_taut_raw(p, cur, rem);
            if (std::abs(next.phi) <= phi_crit) {
                return next;
            }
            const int sgn = (next.phi > 0.0) ? 1 : -1;
            const double target = sgn * phi_crit;
            if (sgn * cur.phi >= phi_crit) {
                cur.phi = target;
                cur = detail::taut_to_slack(p, cur, sgn);
                continue;
            }
            double lo = 0.0, hi = 1.0;
            for (int b = 0; b < 40; ++b) {
                double mid = 0.5 * (lo + hi);
                State sm = step_rk4_taut_raw(p, cur, mid * rem);
                if (sgn * sm.phi > phi_crit) hi = mid;
                else lo = mid;
            }
            double alpha = 0.5 * (lo + hi);
            State boundary = step_rk4_taut_raw(p, cur, alpha * rem);
            boundary.phi = target;
            cur = detail::taut_to_slack(p, boundary, sgn);
            rem *= (1.0 - alpha);
        } else {
            const int sgn = (cur.mode == StringMode::SlackB) ? 1 : -1;
            State next = detail::step_rk4_slack_raw(p, cur, rem);
            if (sgn * detail::u1_proj(p, next) >= u1_crit) {
                return next;
            }
            if (sgn * detail::u1_proj(p, cur) <= u1_crit) {
                cur = detail::slack_to_taut(p, cur);
                continue;
            }
            double lo = 0.0, hi = 1.0;
            for (int b = 0; b < 40; ++b) {
                double mid = 0.5 * (lo + hi);
                State sm = detail::step_rk4_slack_raw(p, cur, mid * rem);
                if (sgn * detail::u1_proj(p, sm) < u1_crit) hi = mid;
                else lo = mid;
            }
            double alpha = 0.5 * (lo + hi);
            State boundary = detail::step_rk4_slack_raw(p, cur, alpha * rem);
            cur = detail::slack_to_taut(p, boundary);
            rem *= (1.0 - alpha);
        }
    }
    return cur;
}

inline double total_energy(const PendulumParams& p, const State& s) {
    const double h = p.h();
    const double V0 = p.m * p.g * p.z_eq();
    if (s.mode == StringMode::Taut) {
        const double al = p.alpha();
        const double ca = std::cos(al), sa = std::sin(al);
        const double sin_p = std::sin(s.phi), cos_p = std::cos(s.phi);
        const double cos_t = std::cos(s.theta);
        const double R = h + p.l2 * cos_p;
        const double z = p.z_mid() + p.l2 * sin_p * sa - R * ca * cos_t;
        const double T = 0.5 * p.m * (p.l2 * p.l2 * s.dphi * s.dphi + R * R * s.dtheta * s.dtheta);
        const double V = p.m * p.g * z;
        return T + (V - V0);
    } else {
        const double L = p.l1 + p.l2;
        const double az = (s.mode == StringMode::SlackB) ? p.zA : p.zB;
        const double z = az + L * s.uz;
        const double du2 = s.dux * s.dux + s.duy * s.duy + s.duz * s.duz;
        const double T = 0.5 * p.m * L * L * du2;
        const double V = p.m * p.g * z;
        return T + (V - V0);
    }
}

inline Sample make_sample(const PendulumParams& p, const State& s) {
    const double h = p.h();
    const double D_val = p.D();
    const double al = p.alpha();
    const double ca = std::cos(al), sa = std::sin(al);
    Sample smp;
    smp.t = s.t;
    smp.mode = s.mode;

    if (s.mode == StringMode::Taut) {
        const double sin_t = std::sin(s.theta);
        const double cos_t = std::cos(s.theta);
        const double sin_p = std::sin(s.phi);
        const double cos_p = std::cos(s.phi);
        const double R = h + p.l2 * cos_p;

        smp.theta = s.theta;
        smp.phi = s.phi;
        smp.kx = h * sa * cos_t;
        smp.ky = h * sin_t;
        smp.kz = p.z_mid() - h * ca * cos_t;
        smp.x  = p.l2 * sin_p * ca + R * sa * cos_t;
        smp.y  = R * sin_t;
        smp.z  = p.z_mid() + p.l2 * sin_p * sa - R * ca * cos_t;
        smp.speed = std::hypot(p.l2 * s.dphi, R * s.dtheta);
        smp.energy = total_energy(p, s);
        smp.dissipated_power = -p.m * (p.gamma + p.beta * smp.speed) * smp.speed * smp.speed;

        const double g_radial = p.g * (cos_p * ca * cos_t - sin_p * sa);
        smp.T2 = p.m * (g_radial + p.l2 * s.dphi * s.dphi + R * cos_p * s.dtheta * s.dtheta);
        smp.TA = 0.5 * p.l1 * (cos_p / h + sin_p / D_val) * smp.T2;
        smp.TB = 0.5 * p.l1 * (cos_p / h - sin_p / D_val) * smp.T2;
        smp.all_taut = (smp.T2 > 0.0 && smp.TA >= -1e-9 && smp.TB >= -1e-9);
    } else {
        const int sgn = (s.mode == StringMode::SlackB) ? 1 : -1;
        const double ax = -sgn * p.d;
        const double az = (s.mode == StringMode::SlackB) ? p.zA : p.zB;
        const double L = p.l1 + p.l2;
        const double du2 = s.dux * s.dux + s.duy * s.duy + s.duz * s.duz;

        smp.kx = ax + p.l1 * s.ux;
        smp.ky = p.l1 * s.uy;
        smp.kz = az + p.l1 * s.uz;
        smp.x  = ax + L * s.ux;
        smp.y  = L * s.uy;
        smp.z  = az + L * s.uz;

        const double u1 =  s.ux * ca + s.uz * sa;
        const double u2 =  s.uy;
        const double u3 = -s.ux * sa + s.uz * ca;
        smp.theta = std::atan2(u2, -u3);
        smp.phi   = std::asin(std::max(-1.0, std::min(1.0, u1)));
        smp.speed = L * std::sqrt(du2);
        smp.energy = total_energy(p, s);
        smp.dissipated_power = -p.m * (p.gamma + p.beta * smp.speed) * smp.speed * smp.speed;

        smp.T2 = p.m * (-p.g * s.uz + L * du2);
        smp.TA = (s.mode == StringMode::SlackB) ? smp.T2 : 0.0;
        smp.TB = (s.mode == StringMode::SlackA) ? smp.T2 : 0.0;
        smp.all_taut = false;
    }
    return smp;
}

inline std::vector<Sample> simulate(const PendulumParams& p,
                                    const State& initial,
                                    double duration,
                                    double dt = 0.001,
                                    int sample_stride = 10,
                                    bool allow_slack = true) {
    const int total_steps = static_cast<int>(std::round(duration / dt));
    std::vector<Sample> out;
    out.reserve(total_steps / sample_stride + 2);

    State s = initial;
    if (allow_slack && s.mode == StringMode::Taut && std::abs(s.phi) > p.max_phi_taut()) {
        s = make_consistent_state(p, s.theta, s.dtheta, s.phi, s.dphi, s.t);
    }

    out.push_back(make_sample(p, s));
    for (int step = 1; step <= total_steps; ++step) {
        s = step_rk4(p, s, dt, allow_slack);
        if (step % sample_stride == 0) {
            out.push_back(make_sample(p, s));
        }
    }
    return out;
}

// Compute observed frequency ratio wx/wy from mean-centered zero-crossings of x(t) and y(t)
inline double estimate_frequency_ratio(const std::vector<Sample>& samples) {
    if (samples.size() < 4) return 0.0;
    double mean_x = 0.0, mean_y = 0.0;
    for (const auto& s : samples) {
        mean_x += s.x;
        mean_y += s.y;
    }
    mean_x /= static_cast<double>(samples.size());
    mean_y /= static_cast<double>(samples.size());

    auto count_half_periods = [&](bool use_x) -> double {
        const double center = use_x ? mean_x : mean_y;
        std::vector<double> crossings;
        for (size_t i = 1; i < samples.size(); ++i) {
            double v0 = (use_x ? samples[i - 1].x : samples[i - 1].y) - center;
            double v1 = (use_x ? samples[i].x : samples[i].y) - center;
            if ((v0 <= 0.0 && v1 > 0.0) || (v0 >= 0.0 && v1 < 0.0)) {
                double denom = std::abs(v0) + std::abs(v1);
                if (denom > 1e-15) {
                    double frac = std::abs(v0) / denom;
                    crossings.push_back(samples[i - 1].t + frac * (samples[i].t - samples[i - 1].t));
                }
            }
        }
        if (crossings.size() < 2) return 0.0;
        double avg_half_T = (crossings.back() - crossings.front()) / static_cast<double>(crossings.size() - 1);
        return (avg_half_T > 0.0) ? (kPi / avg_half_T) : 0.0;
    };

    double wx = count_half_periods(true);
    double wy = count_half_periods(false);
    if (wy <= 0.0) return 0.0;
    return wx / wy;
}

} // namespace bowditch
