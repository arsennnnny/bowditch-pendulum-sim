# Complete Mathematical Derivation — 3D Bowditch (Y-Pendulum) Model

> **Author:** Arseny ([`@arsennnnny`](https://github.com/arsennnnny))

---

## Contents
1. [Geometry & Tilted Suspension Axis $AB$ ($z_A \neq z_B$)](#1-geometry--tilted-suspension-axis-ab-z_a-neq-z_b)
2. [Orthonormal Basis & Exact 3D Bob Coordinates](#2-orthonormal-basis--exact-3d-bob-coordinates)
3. [Lagrangian & Exact 3D Equations of Motion (Taut Regime)](#3-lagrangian--exact-3d-equations-of-motion-taut-regime)
4. [Equilibrium, Small-Angle Frequencies & Non-Monotonic Peak $r(\Delta z)$](#4-equilibrium-small-angle-frequencies--non-monotonic-peak-rdelta-z)
5. [String Tensions $T_2, T_A, T_B$ & Exact Slackening Criterion](#5-string-tensions-t_2-t_a-t_b--exact-slackening-criterion)
6. [Hybrid Dynamics in the Slack Regime & $C^1$ Switching](#6-hybrid-dynamics-in-the-slack-regime--c1-switching)
7. [Inverse Kinematics from Tabletop Start $(x_0, y_0)$ & Finite-Sphere Correction](#7-inverse-kinematics-from-tabletop-start-x_0-y_0--finite-sphere-correction)
8. [RK4 Numerical Solver & Accuracy Verification](#8-rk4-numerical-solver--accuracy-verification)

---

## 1. Geometry & Tilted Suspension Axis $AB$ ($z_A \neq z_B$)

Two inextensible upper strings of equal length $l_1$ are anchored to two clamps with independent heights $z_A$ and $z_B$ above the tabletop ($z = 0$):

$$A = (-d,\; 0,\; z_A), \qquad B = (+d,\; 0,\; z_B)$$

Define the clamp height difference, average height, and midpoint $M$:

$$\Delta z = z_B - z_A, \qquad \bar{z} = \frac{z_A + z_B}{2}, \qquad M = \frac{A + B}{2} = (0,\; 0,\; \bar{z})$$

From the right triangle with legs $2d$ and $\Delta z$, the 3D half-span $D$ along the tilted axis $AB$ and its tilt angle $\alpha$ relative to the horizontal are:

$$D = \sqrt{d^2 + \left(\frac{\Delta z}{2}\right)^2}, \qquad \tan\alpha = \frac{z_B - z_A}{2d}, \qquad \cos\alpha = \frac{d}{D}, \qquad \sin\alpha = \frac{\Delta z}{2D}$$

While both upper strings remain taut, the massless knot $K$ stays equidistant ($l_1$) from $A$ and $B$, so it moves on a circle of radius $h$ centered at $M$ in the plane perpendicular to axis $AB$:

$$h = \sqrt{l_1^2 - D^2} \qquad (\text{existence condition: } l_1 > D)$$

---

## 2. Orthonormal Basis & Exact 3D Bob Coordinates

Introduce a fixed right-handed orthonormal basis aligned with the tilted axis $AB$:

$$\hat{e}_1 = (\cos\alpha,\; 0,\; \sin\alpha), \qquad \hat{e}_2 = (0,\; 1,\; 0), \qquad \hat{e}_3 = (-\sin\alpha,\; 0,\; \cos\alpha)$$

Because the knot $K$ is massless ($m_K = 0$), static force balance $\vec{T}_A + \vec{T}_B + \vec{T}_2 = \vec{0}$ forces all three strings to lie in the single plane $AKB$ for any tilt $\alpha$. Define two generalized coordinates:
- $\theta$ — rotation angle of plane $AKB$ about $\hat{e}_1$ (measured from $-\hat{e}_3$ toward $+\hat{e}_2$);
- $\varphi$ — deflection angle of the lower string $KP$ (length $l_2$) inside plane $AKB$ relative to the radial direction $\hat{e}_r(\theta) = \sin\theta\,\hat{e}_2 - \cos\theta\,\hat{e}_3$.

The position vectors of knot $K$ and bob $P$ (mass $m$) are:

$$\vec{r}_K = M + h\,\hat{e}_r(\theta), \qquad \vec{r}_P = M + l_2\sin\varphi\,\hat{e}_1 + R(\varphi)\,\hat{e}_r(\theta)$$

where the radial distance from bob $P$ to axis $AB$ is:

$$R(\varphi) = h + l_2\cos\varphi$$

Expanding $\vec{r}_P$ in tabletop laboratory coordinates $(x, y, z)$:

$$x = l_2\sin\varphi\cos\alpha + R(\varphi)\sin\alpha\cos\theta$$

$$y = R(\varphi)\sin\theta$$

$$z = \bar{z} + l_2\sin\varphi\sin\alpha - R(\varphi)\cos\alpha\cos\theta$$

---

## 3. Lagrangian & Exact 3D Equations of Motion (Taut Regime)

Differentiating $\vec{r}_P$ with respect to time using the orthogonality of $\hat{e}_1$, $\hat{e}_r(\theta)$, and $\hat{e}_\theta(\theta) = \frac{d\hat{e}_r}{d\theta} = \cos\theta\,\hat{e}_2 + \sin\theta\,\hat{e}_3$:

$$\vec{v} = \dot{\vec{r}}_P = l_2\cos\varphi\,\dot\varphi\,\hat{e}_1 - l_2\sin\varphi\,\dot\varphi\,\hat{e}_r + R(\varphi)\dot\theta\,\hat{e}_\theta$$

Hence the squared speed of the bob is:

$$|\vec{v}|^2 = l_2^2\dot\varphi^2 + R(\varphi)^2\dot\theta^2$$

Kinetic energy $T$, gravitational potential energy $V$, and Lagrangian $L = T - V$:

$$T = \frac{1}{2}m\Big(l_2^2\dot\varphi^2 + R(\varphi)^2\dot\theta^2\Big)$$

$$V = mgz = mg\Big[\bar{z} + l_2\sin\varphi\sin\alpha - R(\varphi)\cos\alpha\cos\theta\Big]$$

Include combined linear (viscous, $\gamma$) and quadratic (aerodynamic, $\beta$) drag:

$$\vec{F}_{\text{drag}} = -m\big(\gamma + \beta|\vec{v}|\big)\vec{v}$$

Generalized dissipative forces:

$$Q_\theta = \vec{F}_{\text{drag}}\cdot\frac{\partial \vec{r}_P}{\partial \theta} = -m\big(\gamma + \beta|\vec{v}|\big)R^2\dot\theta, \qquad Q_\varphi = \vec{F}_{\text{drag}}\cdot\frac{\partial \vec{r}_P}{\partial \varphi} = -m\big(\gamma + \beta|\vec{v}|\big)l_2^2\dot\varphi$$

### Equation for $\theta$
$$\frac{\partial L}{\partial \dot\theta} = m R^2\dot\theta, \qquad \frac{d}{dt}\!\left(\frac{\partial L}{\partial \dot\theta}\right) = m R^2\ddot\theta - 2m R\,l_2\sin\varphi\,\dot\varphi\,\dot\theta, \qquad \frac{\partial L}{\partial \theta} = -mg R\cos\alpha\sin\theta$$

Substituting into $\frac{d}{dt}\!\left(\frac{\partial L}{\partial \dot\theta}\right) - \frac{\partial L}{\partial \theta} = Q_\theta$ and dividing by $mR^2$:

$$\boxed{\ddot\theta = \frac{2 l_2 \sin\varphi\,\dot\varphi\,\dot\theta - g\cos\alpha\sin\theta}{R(\varphi)} - \big(\gamma + \beta|\vec{v}|\big)\dot\theta}$$

### Equation for $\varphi$
$$\frac{\partial L}{\partial \dot\varphi} = m l_2^2\dot\varphi, \qquad \frac{\partial L}{\partial \varphi} = -m R\,l_2\sin\varphi\,\dot\theta^2 - mg l_2\big(\cos\varphi\sin\alpha + \sin\varphi\cos\alpha\cos\theta\big)$$

Substituting into $\frac{d}{dt}\!\left(\frac{\partial L}{\partial \dot\varphi}\right) - \frac{\partial L}{\partial \varphi} = Q_\varphi$ and dividing by $ml_2^2$:

$$\boxed{\ddot\varphi = -\frac{R(\varphi)\sin\varphi\,\dot\theta^2}{l_2} - \frac{g}{l_2}\big(\cos\varphi\sin\alpha + \sin\varphi\cos\alpha\cos\theta\big) - \big(\gamma + \beta|\vec{v}|\big)\dot\varphi}$$

---

## 4. Equilibrium, Small-Angle Frequencies & Non-Monotonic Peak $r(\Delta z)$

Setting $\dot\theta = \dot\varphi = \ddot\theta = \ddot\varphi = 0$ (for $|\alpha| < \varphi_{\text{crit}}$) yields the static equilibrium:

$$\sin\theta_{\text{eq}} = 0 \implies \theta_{\text{eq}} = 0, \qquad \sin(\varphi_{\text{eq}} + \alpha) = 0 \implies \varphi_{\text{eq}} = -\alpha$$

The lower string $KP$ hangs vertically, and the equilibrium point shifts horizontally toward the lower clamp:

$$x_{\text{eq}} = h\sin\alpha, \qquad y_{\text{eq}} = 0, \qquad z_{\text{eq}} = \bar{z} - h\cos\alpha - l_2$$

Linearizing around $(\theta = 0,\; \varphi = -\alpha + \tilde\varphi)$ for small perturbations $\theta, \tilde\varphi \ll 1$ (with $R(-\alpha) = h + l_2\cos\alpha$):

$$\ddot{\tilde\varphi} + \frac{g}{l_2}\tilde\varphi = 0, \qquad \ddot\theta + \frac{g\cos\alpha}{h + l_2\cos\alpha}\theta = 0$$

The small-angle eigenfrequencies and effective upper height are:

$$\omega_x = \sqrt{\frac{g}{l_2}}, \qquad \omega_y = \sqrt{\frac{g}{h_{\text{eff}} + l_2}}, \qquad h_{\text{eff}} = \frac{h}{\cos\alpha} = \frac{hD}{d}$$

Resulting frequency ratio:

$$\boxed{r(\Delta z) = \frac{\omega_x}{\omega_y} = \sqrt{1 + \frac{h}{l_2\cos\alpha}} = \sqrt{1 + \frac{D\sqrt{l_1^2 - D^2}}{d\,l_2}}}$$

For level clamps ($z_A = z_B \Rightarrow \alpha = 0, D = d$), this reduces to the classical Bowditch pendulum formula:

$$r = \sqrt{1 + \frac{h}{l_2}}, \qquad l_1 = \sqrt{d^2 + \big(l_2(r^2 - 1)\big)^2}$$

### Non-Monotonic Dependence on $\Delta z$
Maximizing $f(D^2) = D^2(l_1^2 - D^2)$ gives $\frac{df}{d(D^2)} = l_1^2 - 2D^2 = 0$:

$$D^* = \frac{l_1}{\sqrt{2}} \implies \Delta z^* = 2\sqrt{\frac{l_1^2}{2} - d^2} \qquad (\text{exists when } l_1 > d\sqrt{2})$$

Raising one clamp therefore causes $r(\Delta z)$ to **increase** up to $\Delta z^*$ and then **decrease**.

---

## 5. String Tensions $T_2, T_A, T_B$ & Exact Slackening Criterion

Projecting Newton's second law for bob $P$ onto the unit vector along the lower string $\hat{u}_{KP} = \sin\varphi\,\hat{e}_1 + \cos\varphi\,\hat{e}_r(\theta)$ (noting $\vec{F}_{\text{drag}}\cdot\hat{u}_{KP} \equiv 0$):

$$\boxed{T_2 = m\Big[g\big(\cos\varphi\cos\alpha\cos\theta - \sin\varphi\sin\alpha\big) + l_2\dot\varphi^2 + R(\varphi)\cos\varphi\,\dot\theta^2\Big]}$$

From force equilibrium at the massless knot $K$ ($\vec{T}_A + \vec{T}_B + \vec{T}_2 = \vec{0}$) in plane $AKB$:

$$\begin{cases} (T_A + T_B)\dfrac{h}{l_1} = T_2\cos\varphi \\[8pt] (T_A - T_B)\dfrac{D}{l_1} = T_2\sin\varphi \end{cases} \implies \boxed{T_{A,B} = \frac{l_1}{2}\left(\frac{\cos\varphi}{h} \pm \frac{\sin\varphi}{D}\right)T_2}$$

Both upper strings stay taut ($T_A > 0, T_B > 0$) as long as:

$$|\varphi| < \varphi_{\text{crit}} = \arctan\!\left(\frac{D}{h}\right), \qquad x_{\text{crit}} = l_2\sin\varphi_{\text{crit}} = l_2\frac{D}{l_1} \quad (\text{for } \alpha = 0)$$

- When $\varphi \le -\varphi_{\text{crit}}$, $T_A \to 0$ (**string $A$ goes slack**).
- When $\varphi \ge +\varphi_{\text{crit}}$, $T_B \to 0$ (**string $B$ goes slack**).
- When $z_B > z_A$, the equilibrium sits at $\varphi_{\text{eq}} = -\alpha < 0$, shrinking the slack margin on the lower clamp $A$ to $\varphi_{\text{crit}} - \alpha$ and producing **one-sided slackening**.

---

## 6. Hybrid Dynamics in the Slack Regime & $C^1$ Switching

Once one upper string goes slack (e.g., $T_B = 0$), knot $K$ is released and the remaining taut upper string aligns collinearly with $KP$. The bob moves as a 3D spherical pendulum of total length $L = l_1 + l_2$ pivoted at the active clamp $S \in \{A, B\}$ with unit direction vector $\hat{u} = (\vec{r}_P - S)/L$:

$$\ddot{\vec{u}} = \frac{\vec{g}_{\perp}}{L} - |\dot{\vec{u}}|^2\vec{u} - \big(\gamma + \beta L|\dot{\vec{u}}|\big)\dot{\vec{u}}, \qquad \vec{g}_{\perp} = \vec{g} - (\vec{g}\cdot\hat{u})\hat{u}$$

The slack string becomes taut again when the distance from knot $K = S + l_1\hat{u}$ to the opposite clamp returns to $l_1$:

$$|\vec{u}\cdot\hat{e}_1| = \frac{D}{l_1}$$

The exact switching instant inside step $\Delta t$ is localized via bisection to tolerance $10^{-12}$, preserving continuous position and velocity (**$C^1$ smoothness**) without artificial energy loss.

---

## 7. Inverse Kinematics from Tabletop Start $(x_0, y_0)$ & Finite-Sphere Correction

### Tabletop Release Coordinates $(x_0, y_0)$
For release from rest ($\dot\theta_0 = \dot\varphi_0 = 0, \Delta\psi = 0^\circ$) at tabletop coordinates $(x_0, y_0)$ in the taut regime, the nonlinear system

$$\begin{cases} x_0 = l_2\sin\varphi_0\cos\alpha + R(\varphi_0)\sin\alpha\cos\theta_0 \\ y_0 = R(\varphi_0)\sin\theta_0 \end{cases}$$

is solved numerically with a $\varphi_{\text{crit}}$ check; if $(x_0, y_0)$ lies beyond the slack boundary, the state is initialized directly in the spherical-pendulum regime of length $L = l_1 + l_2$ about the nearer clamp.

### Physical-Pendulum Correction for a Solid Sphere
For a uniform solid sphere of radius $R_{\text{bob}}$ at the end of string $l_2$ ($I_0 = \frac{2}{5}mR_{\text{bob}}^2$), the effective lower length is:

$$l_{2,\text{eff}} = (l_2 + R_{\text{bob}}) + \frac{2R_{\text{bob}}^2}{5(l_2 + R_{\text{bob}})}$$

---

## 8. RK4 Numerical Solver & Accuracy Verification

The first-order ODE system $\dot{\mathbf{Y}} = \mathbf{F}(\mathbf{Y})$ is integrated with classical 4th-order Runge–Kutta (`RK4`) at $\Delta t = 1\text{ ms}$:

$$\mathbf{Y}_{n+1} = \mathbf{Y}_n + \frac{\Delta t}{6}\big(\mathbf{k}_1 + 2\mathbf{k}_2 + 2\mathbf{k}_3 + \mathbf{k}_4\big)$$

Solver verification (`main.cpp`):
- Measured convergence order under step refinement: $p = 3.98 \approx 4$.
- Relative mechanical energy drift in conservative runs ($\gamma = \beta = 0$) over $18\text{ s}$: $\Delta E / E_0 \sim 10^{-12}$, even across repeated Taut $\leftrightarrow$ Slack transitions.
