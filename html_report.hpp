#pragma once

#include <fstream>
#include <iomanip>
#include <sstream>
#include <string>
#include <vector>

namespace bowditch {

struct ExperimentRow {
    std::string group;
    std::string name;
    double l1;
    double d;
    double zA;
    double zB;
    double l2;
    double h_eff;
    double gamma;
    double beta;
    double x0_cm;
    double y0_cm;
    double phase_deg;
    double ratio_theory;
    double ratio_measured;
    double rel_energy_drift;
    double min_tension;
    double slack_pct;
    bool all_taut;
};

inline void write_html_report(const std::string& path,
                              const std::vector<ExperimentRow>& rows) {
    std::ofstream out(path);
    out << R"HTML(<!DOCTYPE html>
<html lang="ru">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<title>Маятник Боудича — 3D симуляция со штативными лапками и координатным столом</title>
<style>
  :root {
    --bg: #050505;
    --surface: #0a0a0a;
    --surface-2: #111111;
    --border: #1d1d1d;
    --border-hover: #363636;
    --text: #ededed;
    --text-dim: #787878;
    --text-faint: #4a4a4a;
    --white: #ffffff;
    --warn: #d4a64a;
    --accent: #9ee04b;
  }
  * { box-sizing: border-box; margin: 0; padding: 0; }
  html { color-scheme: dark; }
  body {
    background: var(--bg);
    color: var(--text);
    font-family: 'Inter', -apple-system, BlinkMacSystemFont, 'Segoe UI', system-ui, sans-serif;
    font-size: 14px;
    line-height: 1.55;
    -webkit-font-smoothing: antialiased;
    padding: 36px 24px 64px;
  }
  .container { max-width: 1280px; margin: 0 auto; }

  header.hero {
    display: flex;
    justify-content: space-between;
    align-items: flex-end;
    gap: 24px;
    padding-bottom: 24px;
    border-bottom: 1px solid var(--border);
    margin-bottom: 28px;
    flex-wrap: wrap;
  }
  .hero h1 {
    font-size: 1.65rem;
    font-weight: 600;
    letter-spacing: -0.025em;
    color: var(--white);
    margin-bottom: 6px;
  }
  .hero p {
    color: var(--text-dim);
    max-width: 780px;
    font-size: 0.9rem;
  }
  .badge-mono {
    font-family: 'JetBrains Mono', 'Fira Code', Consolas, monospace;
    font-size: 0.75rem;
    color: var(--text-dim);
    border: 1px solid var(--border);
    padding: 5px 10px;
    border-radius: 999px;
    background: var(--surface);
    white-space: nowrap;
  }

  .panel {
    background: var(--surface);
    border: 1px solid var(--border);
    border-radius: 12px;
    padding: 20px;
    margin-bottom: 20px;
  }
  .panel-header {
    display: flex;
    justify-content: space-between;
    align-items: center;
    gap: 12px;
    margin-bottom: 14px;
    flex-wrap: wrap;
  }
  .panel-title {
    font-size: 0.85rem;
    font-weight: 600;
    letter-spacing: 0.04em;
    text-transform: uppercase;
    color: #b8b8b8;
  }
  .hint {
    font-size: 0.78rem;
    color: var(--text-dim);
  }

  .sim-grid {
    display: grid;
    grid-template-columns: 1.25fr 1fr;
    gap: 18px;
    align-items: stretch;
  }
  @media (max-width: 980px) { .sim-grid { grid-template-columns: 1fr; } }

  .viewport-box {
    display: flex;
    flex-direction: column;
    background: #060606;
    border: 1px solid var(--border);
    border-radius: 10px;
    overflow: hidden;
  }
  .viewport-bar {
    display: flex;
    justify-content: space-between;
    align-items: center;
    padding: 9px 13px;
    border-bottom: 1px solid #151515;
    background: #080808;
    gap: 8px;
    flex-wrap: wrap;
  }
  .viewport-label {
    font-size: 0.76rem;
    letter-spacing: 0.05em;
    text-transform: uppercase;
    color: #9e9e9e;
    font-weight: 600;
  }
  .cam-pills { display: flex; gap: 4px; flex-wrap: wrap; }
  .cam-pills button {
    padding: 3px 8px;
    font-size: 0.72rem;
    border-radius: 6px;
    background: transparent;
    border: 1px solid #222;
    color: #999;
    font-weight: 500;
  }
  .cam-pills button:hover, .cam-pills button.active {
    border-color: #666;
    color: var(--white);
    background: #141414;
  }

  .canvas-wrap {
    position: relative;
    width: 100%;
    height: 460px;
    background: #050505;
  }
  canvas {
    width: 100%;
    height: 100%;
    display: block;
  }
  #view3dCanvas { cursor: grab; touch-action: none; }
  #view3dCanvas:active { cursor: grabbing; }
  #lissajousCanvas { cursor: crosshair; touch-action: none; }

  .overlay-hint {
    position: absolute;
    left: 12px;
    bottom: 10px;
    font-size: 0.72rem;
    color: #6a6a6a;
    pointer-events: none;
    user-select: none;
    font-family: 'JetBrains Mono', Consolas, monospace;
  }

  .telemetry {
    display: grid;
    grid-template-columns: repeat(auto-fit, minmax(140px, 1fr));
    gap: 8px;
    margin-top: 16px;
  }
  .metric {
    background: #070707;
    border: 1px solid #171717;
    border-radius: 8px;
    padding: 9px 11px;
  }
  .metric .k {
    font-size: 0.7rem;
    text-transform: uppercase;
    letter-spacing: 0.05em;
    color: var(--text-dim);
    margin-bottom: 2px;
  }
  .metric .v {
    font-family: 'JetBrains Mono', 'Fira Code', Consolas, monospace;
    font-variant-numeric: tabular-nums;
    font-size: 0.85rem;
    color: var(--white);
    font-weight: 500;
  }
  .metric .v.warn { color: var(--warn); }
  .metric .v.accent { color: var(--accent); }
  .ctrl-head b.accent { color: var(--accent); }

  .controls-dock {
    margin-top: 18px;
    padding-top: 18px;
    border-top: 1px solid var(--border);
  }
  .controls-grid {
    display: grid;
    grid-template-columns: repeat(5, 1fr);
    gap: 14px 16px;
  }
  @media (max-width: 1080px) { .controls-grid { grid-template-columns: repeat(3, 1fr); } }
  @media (max-width: 680px) { .controls-grid { grid-template-columns: repeat(2, 1fr); } }
  @media (max-width: 440px) { .controls-grid { grid-template-columns: 1fr; } }

  .ctrl {
    display: flex;
    flex-direction: column;
    gap: 6px;
  }
  .ctrl-head {
    display: flex;
    justify-content: space-between;
    align-items: baseline;
    font-size: 0.78rem;
    color: var(--text-dim);
    gap: 6px;
  }
  .ctrl-head b {
    font-family: 'JetBrains Mono', Consolas, monospace;
    font-variant-numeric: tabular-nums;
    color: var(--text);
    font-weight: 500;
    white-space: nowrap;
  }
  .ctrl-sub {
    font-size: 0.68rem;
    color: var(--text-faint);
  }

  input[type="range"] {
    -webkit-appearance: none;
    appearance: none;
    width: 100%;
    height: 2px;
    background: #262626;
    border-radius: 2px;
    outline: none;
    cursor: pointer;
  }
  input[type="range"]::-webkit-slider-thumb {
    -webkit-appearance: none;
    appearance: none;
    width: 12px;
    height: 12px;
    border-radius: 50%;
    background: #ededed;
    border: 2px solid #050505;
    box-shadow: 0 0 0 1px #555;
    transition: transform 0.12s ease, background 0.12s ease;
  }
  input[type="range"]::-webkit-slider-thumb:hover {
    transform: scale(1.18);
    background: #ffffff;
  }
  input[type="range"]::-moz-range-thumb {
    width: 12px;
    height: 12px;
    border-radius: 50%;
    background: #ededed;
    border: 2px solid #050505;
    box-shadow: 0 0 0 1px #555;
  }

  .actions-row {
    display: flex;
    justify-content: space-between;
    align-items: center;
    gap: 12px;
    margin-top: 18px;
    flex-wrap: wrap;
  }
  .btn-group { display: flex; gap: 8px; flex-wrap: wrap; align-items: center; }
  button {
    background: var(--surface-2);
    color: #d4d4d4;
    border: 1px solid var(--border);
    padding: 7px 12px;
    border-radius: 7px;
    font-size: 0.79rem;
    font-weight: 500;
    cursor: pointer;
    transition: border-color 0.15s ease, color 0.15s ease, background 0.15s ease;
    font-family: inherit;
  }
  button:hover {
    border-color: var(--border-hover);
    color: var(--white);
    background: #171717;
  }
  button.primary {
    background: var(--white);
    color: #050505;
    border-color: var(--white);
    font-weight: 600;
  }
  button.primary:hover {
    background: #dcdcdc;
    border-color: #dcdcdc;
    color: #000;
  }
  button.active-accent {
    border-color: var(--accent);
    color: var(--accent);
    background: rgba(158, 224, 75, 0.10);
  }
  .sep-label {
    font-size: 0.74rem;
    color: var(--text-faint);
    text-transform: uppercase;
    letter-spacing: 0.06em;
    margin-right: 2px;
  }

  .section-head {
    display: flex;
    justify-content: space-between;
    align-items: baseline;
    margin: 34px 0 14px;
    padding-bottom: 10px;
    border-bottom: 1px solid var(--border);
  }
  .section-head h2 {
    font-size: 1.05rem;
    font-weight: 600;
    letter-spacing: -0.01em;
    color: var(--white);
  }
  .section-head span {
    font-size: 0.8rem;
    color: var(--text-dim);
  }

  .svg-card {
    background: var(--surface);
    border: 1px solid var(--border);
    border-radius: 12px;
    padding: 18px;
    margin-bottom: 16px;
  }
  .svg-card h3 {
    font-size: 0.86rem;
    font-weight: 500;
    color: #c2c2c2;
    margin-bottom: 12px;
  }
  .svg-card img {
    width: 100%;
    border-radius: 8px;
    border: 1px solid #161616;
    display: block;
    background: #050505;
  }

  .table-wrap { overflow-x: auto; }
  table {
    width: 100%;
    border-collapse: collapse;
    font-size: 0.79rem;
    font-variant-numeric: tabular-nums;
  }
  th, td {
    padding: 9px 10px;
    border-bottom: 1px solid #161616;
    text-align: left;
    white-space: nowrap;
  }
  th {
    color: var(--text-dim);
    font-weight: 500;
    font-size: 0.72rem;
    text-transform: uppercase;
    letter-spacing: 0.04em;
    border-bottom: 1px solid var(--border);
  }
  td { font-family: 'JetBrains Mono', Consolas, monospace; color: #d8d8d8; }
  tbody tr:hover { background: #0f0f0f; }
  .ok { color: #b5b5b5; }
  .warn { color: var(--warn); }
  code {
    font-family: 'JetBrains Mono', Consolas, monospace;
    background: #141414;
    border: 1px solid #222;
    padding: 1px 5px;
    border-radius: 4px;
    font-size: 0.85em;
    color: #e0e0e0;
  }

  .author-watermark {
    position: fixed;
    right: 16px;
    bottom: 14px;
    z-index: 9999;
    display: inline-flex;
    align-items: center;
    gap: 7px;
    padding: 6px 11px;
    border-radius: 999px;
    background: rgba(10, 10, 10, 0.82);
    border: 1px solid #242424;
    backdrop-filter: blur(8px);
    -webkit-backdrop-filter: blur(8px);
    color: #9a9a9a;
    text-decoration: none;
    font-family: 'JetBrains Mono', 'Fira Code', Consolas, monospace;
    font-size: 0.72rem;
    letter-spacing: 0.01em;
    transition: border-color 0.16s ease, color 0.16s ease, background 0.16s ease;
  }
  .author-watermark:hover {
    border-color: #555;
    color: #ffffff;
    background: rgba(18, 18, 18, 0.94);
  }
  .author-watermark svg {
    width: 13px;
    height: 13px;
    fill: currentColor;
    flex-shrink: 0;
  }
</style>
</head>
<body>
<div class="container">
  <header class="hero">
    <div>
      <h1>Маятник Боудича</h1>
      <p>
        Точная 3D-динамика Y-маятника со штативными лапками независимой высоты <code>z_A, z_B</code>,
        выпуском шара по координатной плоскости стола <code>(x₀, y₀)</code> (<code>Δψ = 0°</code> по умолчанию)
        и гибридным переходом прослабления нити (<code>RK4</code>, <code>|φ| = arctg(D/h)</code>).
      </p>
    </div>
    <div class="badge-mono">C++ / RK4 · dt = 1 ms · (x₀, y₀) + z_A, z_B</div>
  </header>

  <section class="panel">
    <div class="panel-header">
      <span class="panel-title">Интерактивная симуляция установки</span>
      <span class="hint">3D: ЛКМ — вращать · Колесо — масштаб · ПКМ — сдвиг | 2D-стол: клик/перетаскивание задаёт (x₀, y₀)</span>
    </div>

    <div class="sim-grid">
      <div class="viewport-box">
        <div class="viewport-bar">
          <span class="viewport-label">3D установка (штативы + лапки A, B + стол)</span>
          <div class="cam-pills">
            <button onclick="setCamPreset('iso')" id="cam_iso" class="active">3D</button>
            <button onclick="setCamPreset('front')" id="cam_front">X–Z</button>
            <button onclick="setCamPreset('side')" id="cam_side">Y–Z</button>
            <button onclick="setCamPreset('top')" id="cam_top">X–Y</button>
            <button onclick="toggle3DTrail()" id="btn3dTrail" class="active">3D след</button>
          </div>
        </div>
        <div class="canvas-wrap">
          <canvas id="view3dCanvas"></canvas>
          <div class="overlay-hint" id="camHint">yaw 38° · pitch 22°</div>
        </div>
      </div>

      <div class="viewport-box">
        <div class="viewport-bar">
          <span class="viewport-label">Координатная плоскость на столе (X–Y)</span>
          <div class="cam-pills">
            <button onclick="clearTrail()">Очистить след</button>
          </div>
        </div>
        <div class="canvas-wrap">
          <canvas id="lissajousCanvas"></canvas>
          <div class="overlay-hint" id="scaleHint">±20.0 см · клик задаёт (x₀, y₀)</div>
        </div>
      </div>
    </div>

    <div class="telemetry">
      <div class="metric"><div class="k">h / h_eff</div><div class="v" id="m_h">0.400 / 0.400 м</div></div>
      <div class="metric"><div class="k">Лапки Δz / α</div><div class="v" id="m_tilt">0.0 см · 0.0°</div></div>
      <div class="metric"><div class="k">ωx / ωy (теор.)</div><div class="v" id="m_ratio">1.5000</div></div>
      <div class="metric"><div class="k">Старт (x₀, y₀)</div><div class="v" id="m_start">+8.0, +8.0 см</div></div>
      <div class="metric"><div class="k">φ крит. / равновес.</div><div class="v" id="m_phic">36.9° / 0.0°</div></div>
      <div class="metric"><div class="k">Время t</div><div class="v" id="m_t">0.00 с</div></div>
      <div class="metric"><div class="k">Энергия E / E₀ (КПД)</div><div class="v" id="m_e">0.000 Дж</div></div>
      <div class="metric"><div class="k">T₂ / T_A / T_B</div><div class="v" id="m_tensions">0.00 / 0.00 / 0.00 Н</div></div>
      <div class="metric"><div class="k">Состояние нитей</div><div class="v" id="m_mode">НАТЯНУТЫ</div></div>
    </div>

    <div class="controls-dock">
      <div class="controls-grid">
        <label class="ctrl">
          <div class="ctrl-head"><span>Верхняя нить l₁</span><b id="v_l1">0.500 м</b></div>
          <input id="s_l1" type="range" min="0.020" max="1.600" step="0.001" value="0.500">
        </label>
        <label class="ctrl">
          <div class="ctrl-head"><span>Полуразнос d</span><b id="v_d">0.300 м</b></div>
          <input id="s_d" type="range" min="0.005" max="0.650" step="0.001" value="0.300">
        </label>
        <label class="ctrl">
          <div class="ctrl-head"><span>Нижняя нить l₂</span><b id="v_l2">0.320 м</b></div>
          <input id="s_l2" type="range" min="0.010" max="0.900" step="0.001" value="0.320">
        </label>
        <label class="ctrl">
          <div class="ctrl-head"><span>Высота лапки A (z_A)</span><b id="v_zA">0.850 м</b></div>
          <input id="s_zA" type="range" min="0.050" max="1.900" step="0.001" value="0.850">
        </label>
        <label class="ctrl">
          <div class="ctrl-head"><span>Высота лапки B (z_B)</span><b id="v_zB">0.850 м</b></div>
          <input id="s_zB" type="range" min="0.050" max="1.900" step="0.001" value="0.850">
        </label>
        <label class="ctrl">
          <div class="ctrl-head"><span>Старт X₀ (стол)</span><b id="v_x0">+8.0 см</b></div>
          <input id="s_x0" type="range" min="-0.350" max="0.350" step="0.001" value="0.080">
        </label>
        <label class="ctrl">
          <div class="ctrl-head"><span>Старт Y₀ (стол)</span><b id="v_y0">+8.0 см</b></div>
          <input id="s_y0" type="range" min="-0.350" max="0.350" step="0.001" value="0.080">
        </label>
        <label class="ctrl">
          <div class="ctrl-head"><span>Сдвиг фаз Δψ <span class="ctrl-sub">(опц.)</span></span><b id="v_ps">0°</b></div>
          <input id="s_ps" type="range" min="0" max="180" step="1" value="0">
        </label>
        <label class="ctrl">
          <div class="ctrl-head"><span>Вязкое трение γ</span><b id="v_g">0.010 1/с</b></div>
          <input id="s_g" type="range" min="-0.250" max="0.250" step="0.001" value="0.010">
        </label>
        <label class="ctrl">
          <div class="ctrl-head"><span>Аэродинам. трение β</span><b id="v_b">0.050 1/м</b></div>
          <input id="s_b" type="range" min="-0.800" max="0.800" step="0.001" value="0.050">
        </label>
      </div>

      <div class="actions-row">
        <div class="btn-group">
          <button class="primary" onclick="resetSim()">Перезапустить</button>
          <button onclick="togglePause()" id="pauseBtn">Пауза</button>
          <button onclick="levelClamps()">Выровнять лапки</button>
          <button onclick="setDampingPreset(0, 0)">Без затухания</button>
          <button onclick="setDampingPreset(0.02, 0.10)">Реалистичное</button>
          <button onclick="setDampingPreset(-0.04, 0.00)">Накачка (КПД &gt; 100%)</button>
          <label style="display:inline-flex;align-items:center;gap:8px;margin-left:6px;color:var(--text-dim);font-size:0.78rem;">
            <span>Скорость <b id="v_sp" style="color:var(--text);font-family:'JetBrains Mono',Consolas,monospace">1.00×</b></span>
            <input id="s_sp" type="range" min="0.05" max="3.0" step="0.05" value="1.00" style="width:88px">
          </label>
        </div>
        <div class="btn-group">
          <span class="sep-label">Пресеты ωx:ωy</span>
          <button onclick="setPreset(2, 1)">2 : 1</button>
          <button onclick="setPreset(3, 2)">3 : 2</button>
          <button onclick="setPreset(4, 3)">4 : 3</button>
          <button onclick="setPreset(5, 4)">5 : 4</button>
          <button onclick="setPreset(5, 3)">5 : 3</button>
          <button onclick="setPreset(Math.SQRT2, 1)">√2 : 1</button>
          <button id="btnHuman" onclick="toggleHumanMode()">Человечек</button>
        </div>
      </div>
    </div>
  </section>

  <div class="section-head">
    <h2>Вычислительные эксперименты (C++)</h2>
    <span>Точная 3D-динамика RK4 · выпуск из покоя (Δψ = 0°) по координатной плоскости (x₀, y₀)</span>
  </div>

  <div class="svg-card">
    <h3>1. Схема установки Y-маятника со штативными лапками A, B и координатным столом</h3>
    <img src="figures/00_schematic.svg" alt="Схема маятника Боудича">
  </div>

  <div class="svg-card">
    <h3>2. Серия 1 — Зависимость от отношения частот (геометрия h / l₂, Δψ = 0°)</h3>
    <img src="figures/01_frequency_ratios.svg" alt="Отношение частот">
  </div>

  <div class="svg-card">
    <h3>3. Серия 2 — Влияние разности высот лапок подвеса Δz = z_B − z_A</h3>
    <img src="figures/02_clamp_heights.svg" alt="Разность высот лапок">
  </div>

  <div class="svg-card">
    <h3>4. Серия 3 — Начальное положение на координатной плоскости (x₀, y₀) и нелинейность</h3>
    <img src="figures/03_nonlinearity_xy.svg" alt="Нелинейность по координатам (x0, y0)">
  </div>

  <div class="svg-card">
    <h3>5. Серия 4 — Влияние вязкого (γ) и аэродинамического (β) затухания</h3>
    <img src="figures/04_damping_effect.svg" alt="Затухание">
  </div>

  <div class="svg-card">
    <h3>6. Серия 5 — Влияние разноса точек подвеса 2d</h3>
    <img src="figures/05_suspension_span_d.svg" alt="Разнос точек подвеса">
  </div>

  <section class="panel">
    <div class="panel-header">
      <span class="panel-title">Сводная таблица экспериментов</span>
      <span class="hint">Энергия в консервативных сериях (γ = β = 0) сохраняется с точностью ~10⁻¹² даже при асимметрии лапок и прослаблении</span>
    </div>
    <div class="table-wrap">
      <table>
        <thead>
          <tr>
            <th>Серия</th><th>Эксперимент</th><th>l₁ (м)</th><th>d (м)</th><th>z_A / z_B (м)</th><th>l₂ (м)</th>
            <th>h_eff (м)</th><th>γ / β</th><th>(x₀, y₀) см</th>
            <th>ωx/ωy (теор)</th><th>ωx/ωy (изм)</th><th>ΔE/E₀</th><th>Натяжение</th>
          </tr>
        </thead>
        <tbody>
)HTML";

    out << std::fixed;
    for (const auto& r : rows) {
        out << "          <tr>"
            << "<td>" << r.group << "</td>"
            << "<td>" << r.name << "</td>"
            << "<td>" << std::setprecision(3) << r.l1 << "</td>"
            << "<td>" << std::setprecision(3) << r.d << "</td>"
            << "<td>" << std::setprecision(2) << r.zA << " / " << r.zB << "</td>"
            << "<td>" << std::setprecision(3) << r.l2 << "</td>"
            << "<td>" << std::setprecision(3) << r.h_eff << "</td>"
            << "<td>" << std::setprecision(2) << r.gamma << " / " << r.beta << "</td>"
            << "<td>" << std::setprecision(1) << r.x0_cm << ", " << r.y0_cm << "</td>"
            << "<td>" << std::setprecision(4) << r.ratio_theory << "</td>"
            << "<td>" << std::setprecision(4) << r.ratio_measured << "</td>"
            << "<td>" << std::scientific << std::setprecision(2) << r.rel_energy_drift << std::fixed << "</td>"
            << "<td class=\"" << (r.all_taut ? "ok" : "warn") << "\">";
        if (r.all_taut) {
            out << "OK (T≥" << std::setprecision(2) << r.min_tension << " Н)";
        } else {
            out << "Прослабление (" << std::setprecision(1) << r.slack_pct << "%)";
        }
        out << "</td></tr>\n";
    }

    out << R"HTML(        </tbody>
      </table>
    </div>
  </section>
</div>

<script>
(() => {
  'use strict';

  const g = 9.81;
  const m = 0.25;
  const DEG = Math.PI / 180;

  const MODE_SLACK_A = -1;
  const MODE_TAUT    =  0;
  const MODE_SLACK_B =  1;

  const c3d = document.getElementById('view3dCanvas');
  const c2d = document.getElementById('lissajousCanvas');
  const ctx3d = c3d.getContext('2d');
  const ctx2d = c2d.getContext('2d');

  const els = {
    l1: document.getElementById('s_l1'),
    d:  document.getElementById('s_d'),
    l2: document.getElementById('s_l2'),
    zA: document.getElementById('s_zA'),
    zB: document.getElementById('s_zB'),
    x0: document.getElementById('s_x0'),
    y0: document.getElementById('s_y0'),
    ps: document.getElementById('s_ps'),
    g:  document.getElementById('s_g'),
    b:  document.getElementById('s_b'),
    sp: document.getElementById('s_sp'),
    v_l1: document.getElementById('v_l1'),
    v_d:  document.getElementById('v_d'),
    v_l2: document.getElementById('v_l2'),
    v_zA: document.getElementById('v_zA'),
    v_zB: document.getElementById('v_zB'),
    v_x0: document.getElementById('v_x0'),
    v_y0: document.getElementById('v_y0'),
    v_ps: document.getElementById('v_ps'),
    v_g:  document.getElementById('v_g'),
    v_b:  document.getElementById('v_b'),
    v_sp: document.getElementById('v_sp'),
    m_h: document.getElementById('m_h'),
    m_tilt: document.getElementById('m_tilt'),
    m_ratio: document.getElementById('m_ratio'),
    m_start: document.getElementById('m_start'),
    m_phic: document.getElementById('m_phic'),
    m_t: document.getElementById('m_t'),
    m_e: document.getElementById('m_e'),
    m_tensions: document.getElementById('m_tensions'),
    m_mode: document.getElementById('m_mode'),
    pauseBtn: document.getElementById('pauseBtn'),
    camHint: document.getElementById('camHint'),
    scaleHint: document.getElementById('scaleHint'),
    btn3dTrail: document.getElementById('btn3dTrail'),
    btnHuman: document.getElementById('btnHuman')
  };

  let st = null;
  let e0 = 0;
  let trail = [];
  let startPt = null;
  let dynamicMaxR = 0.22;
  let paused = false;
  let runawayStopped = false;
  let humanMode = false;
  let show3DTrail = true;

  // Standing human silhouette (closed Catmull-Rom spline, arc-length parameterized)
  const HUMAN_PERIOD = 6.5;
  const HUMAN_LUT = (() => {
    const pts = [
      [ 0.000,  0.140], [ 0.022,  0.135], [ 0.032,  0.118], [ 0.026,  0.098],
      [ 0.012,  0.088], [ 0.014,  0.078], [ 0.045,  0.075], [ 0.095,  0.042],
      [ 0.088,  0.028], [ 0.040,  0.052], [ 0.032,  0.005], [ 0.042, -0.025],
      [ 0.062, -0.125], [ 0.042, -0.132], [ 0.010, -0.040], [ 0.000, -0.032],
      [-0.010, -0.040], [-0.042, -0.132], [-0.062, -0.125], [-0.042, -0.025],
      [-0.032,  0.005], [-0.040,  0.052], [-0.088,  0.028], [-0.095,  0.042],
      [-0.045,  0.075], [-0.014,  0.078], [-0.012,  0.088], [-0.026,  0.098],
      [-0.032,  0.118], [-0.022,  0.135]
    ];
    const cr = (a, b, c, d, t) => {
      const t2 = t * t, t3 = t2 * t;
      return 0.5 * ((2 * b) + (-a + c) * t + (2 * a - 5 * b + 4 * c - d) * t2 + (-a + 3 * b - 3 * c + d) * t3);
    };
    const raw = [];
    const n = pts.length, sub = 20;
    for (let i = 0; i < n; i++) {
      const p0 = pts[(i - 1 + n) % n], p1 = pts[i], p2 = pts[(i + 1) % n], p3 = pts[(i + 2) % n];
      for (let s = 0; s < sub; s++) {
        const u = s / sub;
        raw.push([cr(p0[0], p1[0], p2[0], p3[0], u), cr(p0[1], p1[1], p2[1], p3[1], u)]);
      }
    }
    const cum = [0];
    for (let i = 1; i <= raw.length; i++) {
      const a = raw[i - 1], b = raw[i % raw.length];
      cum.push(cum[i - 1] + Math.hypot(b[0] - a[0], b[1] - a[1]));
    }
    const total = cum[cum.length - 1];
    const M = 600, lut = [];
    let idx = 0;
    for (let k = 0; k < M; k++) {
      const target = (k / M) * total;
      while (idx < raw.length - 1 && cum[idx + 1] < target) idx++;
      const seg = cum[idx + 1] - cum[idx];
      const f = seg > 1e-12 ? (target - cum[idx]) / seg : 0;
      const a = raw[idx], b = raw[(idx + 1) % raw.length];
      lut.push([a[0] + (b[0] - a[0]) * f, a[1] + (b[1] - a[1]) * f]);
    }
    return lut;
  })();

  function evalHumanXY(p, t) {
    const scale = (p.gamma !== 0) ? Math.max(0.15, Math.min(1.65, Math.exp(-0.5 * p.gamma * t))) : 1.0;
    const u = (((t / HUMAN_PERIOD) % 1) + 1) % 1;
    const f = u * HUMAN_LUT.length;
    const i0 = Math.floor(f) % HUMAN_LUT.length;
    const i1 = (i0 + 1) % HUMAN_LUT.length;
    const a = f - Math.floor(f);
    const x = p.xEq + scale * (HUMAN_LUT[i0][0] + (HUMAN_LUT[i1][0] - HUMAN_LUT[i0][0]) * a);
    const y = scale * (HUMAN_LUT[i0][1] + (HUMAN_LUT[i1][1] - HUMAN_LUT[i0][1]) * a);
    return { x, y };
  }

  function makeHumanState(p, t) {
    const dtV = 0.002;
    const pos = evalHumanXY(p, t);
    const nxt = evalHumanXY(p, t + dtV);
    const s0 = makeStateFromXY(p, pos.x, pos.y, 0);
    const s1 = makeStateFromXY(p, nxt.x, nxt.y, 0);
    s0.t = t;
    if (s0.mode === MODE_TAUT && s1.mode === MODE_TAUT) {
      s0.dth = (s1.th - s0.th) / dtV;
      s0.dph = (s1.ph - s0.ph) / dtV;
    } else if (s0.mode === s1.mode) {
      s0.dux = (s1.ux - s0.ux) / dtV;
      s0.duy = (s1.uy - s0.uy) / dtV;
      s0.duz = (s1.uz - s0.uz) / dtV;
      normalizeUnit(s0);
    }
    return s0;
  }
  let simAccum = 0;
  let lastTs = null;
  let last2DLayout = { cx: 200, cy: 200, sc: 1000, half: 180 };

  function fmtSignedCm(meters) {
    const cm = meters * 100;
    return (cm >= 0 ? '+' : '') + cm.toFixed(1) + ' см';
  }

  // =========================================================================
  // EXACT 3-MODE HYBRID PHYSICS ENGINE WITH INDEPENDENT CLAMP HEIGHTS zA, zB
  // =========================================================================
  function getParams(changedId = '') {
    let l1 = parseFloat(els.l1.value);
    let d  = parseFloat(els.d.value);
    let zA = parseFloat(els.zA.value);
    let zB = parseFloat(els.zB.value);

    // Ensure geometric validity: D = hypot(d, (zB-zA)/2) <= l1 - gap
    const minD = parseFloat(els.d.min);
    const gap = Math.min(0.015, Math.max(0.002, 0.15 * l1));
    const maxD = Math.max(minD + 0.001, l1 - gap);
    if (d > maxD - 0.001) {
      d = Math.max(minD, +(maxD - 0.001).toFixed(3));
      els.d.value = d.toFixed(3);
    }
    const maxHalfDz = Math.sqrt(Math.max(0, maxD * maxD - d * d));
    const maxDz = 2 * maxHalfDz;
    if (Math.abs(zB - zA) > maxDz) {
      const sgn = (zB >= zA) ? 1 : -1;
      if (changedId === 's_zA') {
        zA = +(zB - sgn * maxDz).toFixed(3);
        els.zA.value = zA.toFixed(3);
      } else {
        zB = +(zA + sgn * maxDz).toFixed(3);
        els.zB.value = zB.toFixed(3);
      }
    }

    const l2 = parseFloat(els.l2.value);
    const gamma = parseFloat(els.g.value);
    const beta  = parseFloat(els.b.value);
    const x0 = parseFloat(els.x0.value);
    const y0 = parseFloat(els.y0.value);
    const psi = parseFloat(els.ps.value) * DEG;
    const speed = parseFloat(els.sp.value);

    const dz = zB - zA;
    const zMid = 0.5 * (zA + zB);
    const D = Math.hypot(d, 0.5 * dz);
    const alpha = Math.atan2(0.5 * dz, d);
    const ca = Math.cos(alpha), sa = Math.sin(alpha);
    const h = Math.sqrt(Math.max(1e-6, l1 * l1 - D * D));
    const hEff = h / ca;
    const phiCrit = Math.atan2(D, h);
    const eqTaut = Math.abs(alpha) < phiCrit;
    const xEq = eqTaut ? (h * sa) : (alpha > 0 ? d : -d);
    const zEq = eqTaut ? (zMid - h * ca - l2) : (Math.max(zA, zB) - (l1 + l2));
    const L = l1 + l2;
    const ratio = eqTaut ? Math.sqrt((hEff + l2) / l2) : 1.0;

    els.v_l1.textContent = l1.toFixed(3) + ' м';
    els.v_d.textContent  = d.toFixed(3) + ' м';
    els.v_l2.textContent = l2.toFixed(3) + ' м';
    els.v_zA.textContent = zA.toFixed(3) + ' м';
    els.v_zB.textContent = zB.toFixed(3) + ' м';
    els.v_x0.textContent = fmtSignedCm(x0);
    els.v_y0.textContent = fmtSignedCm(y0);
    els.v_ps.textContent = els.ps.value + '°';
    els.v_g.textContent  = gamma.toFixed(3) + ' 1/с';
    els.v_b.textContent  = beta.toFixed(3) + ' 1/м';
    els.v_g.classList.toggle('accent', gamma < 0);
    els.v_b.classList.toggle('accent', beta < 0);
    els.v_sp.textContent = speed.toFixed(2) + '×';

    return {
      l1, d, zA, zB, dz, zMid, D, alpha, ca, sa, h, hEff,
      l2, L, gamma, beta, x0, y0, psi, speed,
      phiCrit, eqTaut, xEq, zEq, ratio
    };
  }

  function rk4StepVec(y, t, dt, rhs) {
    const n = y.length;
    const k1 = rhs(y, t);
    const y2 = new Array(n);
    for (let i = 0; i < n; i++) y2[i] = y[i] + 0.5 * dt * k1[i];
    const k2 = rhs(y2, t + 0.5 * dt);
    const y3 = new Array(n);
    for (let i = 0; i < n; i++) y3[i] = y[i] + 0.5 * dt * k2[i];
    const k3 = rhs(y3, t + 0.5 * dt);
    const y4 = new Array(n);
    for (let i = 0; i < n; i++) y4[i] = y[i] + dt * k3[i];
    const k4 = rhs(y4, t + dt);

    const out = new Array(n);
    for (let i = 0; i < n; i++) {
      out[i] = y[i] + (dt / 6) * (k1[i] + 2 * k2[i] + 2 * k3[i] + k4[i]);
    }
    return out;
  }

  function normalizeUnit(s) {
    const n = Math.hypot(s.ux, s.uy, s.uz);
    if (n > 1e-12) { s.ux /= n; s.uy /= n; s.uz /= n; }
    const dot = s.ux * s.dux + s.uy * s.duy + s.uz * s.duz;
    s.dux -= dot * s.ux;
    s.duy -= dot * s.uy;
    s.duz -= dot * s.uz;
  }

  function tautToSlack(p, s, sgn) {
    const st_ = Math.sin(s.th), ct = Math.cos(s.th);
    const sp = Math.sin(s.ph), cp = Math.cos(s.ph);
    const R = p.h + p.l2 * cp;
    const u1 = sp, u2 = cp * st_, u3 = -cp * ct;
    const v1 = p.l2 * s.dph * cp;
    const v2 = -p.l2 * s.dph * sp * st_ + R * s.dth * ct;
    const v3 =  p.l2 * s.dph * sp * ct  + R * s.dth * st_;
    const out = {
      ...s,
      mode: sgn > 0 ? MODE_SLACK_B : MODE_SLACK_A,
      ux:  u1 * p.ca - u3 * p.sa,
      uy:  u2,
      uz:  u1 * p.sa + u3 * p.ca,
      dux: (v1 * p.ca - v3 * p.sa) / p.L,
      duy: v2 / p.L,
      duz: (v1 * p.sa + v3 * p.ca) / p.L
    };
    normalizeUnit(out);
    return out;
  }

  function slackToTaut(p, s) {
    const sgn = s.mode === MODE_SLACK_B ? 1 : -1;
    const ph = sgn * p.phiCrit;
    const u2 = s.uy;
    const u3 = -s.ux * p.sa + s.uz * p.ca;
    const th = Math.atan2(u2, -u3);
    const st_ = Math.sin(th), ct = Math.cos(th);
    const sp = Math.sin(ph), cp = Math.cos(ph);
    const R = p.h + p.l2 * cp;

    const vx = p.L * s.dux, vy = p.L * s.duy, vz = p.L * s.duz;
    const v1 =  vx * p.ca + vz * p.sa;
    const v2 =  vy;
    const v3 = -vx * p.sa + vz * p.ca;

    const vPhi = v1 * cp - v2 * sp * st_ + v3 * sp * ct;
    const vTheta = v2 * ct + v3 * st_;
    return {
      ...s,
      mode: MODE_TAUT,
      th, ph,
      dph: vPhi / p.l2,
      dth: vTheta / R
    };
  }

  function rhsTaut(p, y) {
    const th = y[0], dth = y[1], ph = y[2], dph = y[3];
    const st_ = Math.sin(th), ct = Math.cos(th);
    const sp = Math.sin(ph), cp = Math.cos(ph);
    const R = p.h + p.l2 * cp;
    const Rs = Math.abs(R) < 1e-9 ? (R >= 0 ? 1e-9 : -1e-9) : R;
    const vMag = Math.hypot(p.l2 * dph, R * dth);
    const dragRate = p.gamma + p.beta * vMag;
    return [
      dth,
      (2 * p.l2 * sp * dph * dth - g * p.ca * st_) / Rs - dragRate * dth,
      dph,
      -(R * sp * dth * dth) / p.l2 - (g / p.l2) * (cp * p.sa + sp * p.ca * ct) - dragRate * dph
    ];
  }

  function rk4TautRaw(p, s, dt) {
    const y1 = rk4StepVec([s.th, s.dth, s.ph, s.dph], s.t, dt, y => rhsTaut(p, y));
    return { ...s, th: y1[0], dth: y1[1], ph: y1[2], dph: y1[3], t: s.t + dt };
  }

  function rhsSlack(p, y) {
    const ux = y[0], uy = y[1], uz = y[2];
    const dux = y[3], duy = y[4], duz = y[5];
    const du2 = dux * dux + duy * duy + duz * duz;
    const vMag = p.L * Math.sqrt(du2);
    const dragRate = p.gamma + p.beta * vMag;
    const radial = (g * uz) / p.L - du2;
    return [
      dux, duy, duz,
      radial * ux - dragRate * dux,
      radial * uy - dragRate * duy,
      -g / p.L + radial * uz - dragRate * duz
    ];
  }

  function rk4SlackRaw(p, s, dt) {
    const y1 = rk4StepVec([s.ux, s.uy, s.uz, s.dux, s.duy, s.duz], s.t, dt, y => rhsSlack(p, y));
    const out = {
      ...s,
      ux: y1[0], uy: y1[1], uz: y1[2],
      dux: y1[3], duy: y1[4], duz: y1[5],
      t: s.t + dt
    };
    normalizeUnit(out);
    return out;
  }

  function u1Proj(p, s) {
    return s.ux * p.ca + s.uz * p.sa;
  }

  function stepHybrid(p, initial, dt) {
    const u1Crit = p.D / p.l1;
    let cur = initial;
    let rem = dt;
    for (let iter = 0; iter < 4 && rem > 1e-12; iter++) {
      if (cur.mode === MODE_TAUT) {
        const next = rk4TautRaw(p, cur, rem);
        if (Math.abs(next.ph) <= p.phiCrit) return next;
        const sgn = next.ph > 0 ? 1 : -1;
        if (sgn * cur.ph >= p.phiCrit) {
          cur = tautToSlack(p, { ...cur, ph: sgn * p.phiCrit }, sgn);
          continue;
        }
        let lo = 0, hi = 1;
        for (let b = 0; b < 32; b++) {
          const mid = 0.5 * (lo + hi);
          const sm = rk4TautRaw(p, cur, mid * rem);
          if (sgn * sm.ph > p.phiCrit) hi = mid; else lo = mid;
        }
        const alpha = 0.5 * (lo + hi);
        const boundary = rk4TautRaw(p, cur, alpha * rem);
        boundary.ph = sgn * p.phiCrit;
        cur = tautToSlack(p, boundary, sgn);
        rem *= (1 - alpha);
      } else {
        const sgn = cur.mode === MODE_SLACK_B ? 1 : -1;
        const next = rk4SlackRaw(p, cur, rem);
        if (sgn * u1Proj(p, next) >= u1Crit) return next;
        if (sgn * u1Proj(p, cur) <= u1Crit) {
          cur = slackToTaut(p, cur);
          continue;
        }
        let lo = 0, hi = 1;
        for (let b = 0; b < 32; b++) {
          const mid = 0.5 * (lo + hi);
          const sm = rk4SlackRaw(p, cur, mid * rem);
          if (sgn * u1Proj(p, sm) < u1Crit) hi = mid; else lo = mid;
        }
        const alpha = 0.5 * (lo + hi);
        const boundary = rk4SlackRaw(p, cur, alpha * rem);
        cur = slackToTaut(p, boundary);
        rem *= (1 - alpha);
      }
    }
    return cur;
  }

  // Exact inverse kinematics from table coordinate plane (x0, y0) + optional phase shift
  function makeStateFromXY(p, x0, y0, psiRad) {
    const u1Crit = p.D / p.l1;

    const evalTautX = (phi, ty) => {
      const R = p.h + p.l2 * Math.cos(phi);
      const rad = Math.max(0, R * R - ty * ty);
      return p.l2 * Math.sin(phi) * p.ca + p.sa * Math.sqrt(rad);
    };
    const evalTautZ = (phi, ty) => {
      const R = p.h + p.l2 * Math.cos(phi);
      const rad = Math.max(0, R * R - ty * ty);
      return p.zMid + p.l2 * Math.sin(phi) * p.sa - p.ca * Math.sqrt(rad);
    };

    const trySolveStatic = (tx, ty) => {
      // 1. Taut
      if (Math.abs(ty) <= p.h + p.l2 - 1e-9) {
        let phiLim = p.phiCrit;
        const Rc = p.h + p.l2 * Math.cos(p.phiCrit);
        if (Math.abs(ty) > Rc) {
          const cl = Math.max(-1, Math.min(1, (Math.abs(ty) - p.h) / p.l2));
          phiLim = Math.min(p.phiCrit, Math.acos(cl));
        }
        if (phiLim >= 0) {
          const Nscan = 48;
          let found = false, bestPhi = 0, bestZ = 1e18;
          let prevPhi = -phiLim, prevF = evalTautX(prevPhi, ty) - tx;
          for (let i = 1; i <= Nscan; i++) {
            const curPhi = -phiLim + (2 * phiLim) * (i / Nscan);
            const curF = evalTautX(curPhi, ty) - tx;
            if (prevF === 0 || prevF * curF <= 0) {
              let lo = prevPhi, hi = curPhi, flo = prevF;
              for (let b = 0; b < 42; b++) {
                const mid = 0.5 * (lo + hi);
                const fmid = evalTautX(mid, ty) - tx;
                if (flo * fmid <= 0) hi = mid; else { lo = mid; flo = fmid; }
              }
              const rPhi = 0.5 * (lo + hi);
              if (Math.abs(evalTautX(rPhi, ty) - tx) < 1e-6) {
                const zc = evalTautZ(rPhi, ty);
                if (!found || zc < bestZ) { found = true; bestZ = zc; bestPhi = rPhi; }
              }
            }
            prevPhi = curPhi; prevF = curF;
          }
          if (found) {
            const R = p.h + p.l2 * Math.cos(bestPhi);
            const sinT = Math.max(-1, Math.min(1, ty / R));
            return {
              th: Math.asin(sinT), dth: 0, ph: bestPhi, dph: 0,
              ux: 0, uy: 0, uz: -1, dux: 0, duy: 0, duz: 0,
              mode: MODE_TAUT, t: 0
            };
          }
        }
      }
      // 2. SlackB (pivoted at A = (-d, 0, zA))
      {
        const dx = tx + p.d, r2 = dx * dx + ty * ty;
        if (r2 <= (0.998 * p.L) * (0.998 * p.L)) {
          const ux = dx / p.L, uy = ty / p.L;
          const uz = -Math.sqrt(Math.max(0, 1 - ux * ux - uy * uy));
          if (ux * p.ca + uz * p.sa >= u1Crit - 1e-8) {
            const s = { th: 0, dth: 0, ph: 0, dph: 0, ux, uy, uz, dux: 0, duy: 0, duz: 0, mode: MODE_SLACK_B, t: 0 };
            normalizeUnit(s);
            return s;
          }
        }
      }
      // 3. SlackA (pivoted at B = (+d, 0, zB))
      {
        const dx = tx - p.d, r2 = dx * dx + ty * ty;
        if (r2 <= (0.998 * p.L) * (0.998 * p.L)) {
          const ux = dx / p.L, uy = ty / p.L;
          const uz = -Math.sqrt(Math.max(0, 1 - ux * ux - uy * uy));
          if (ux * p.ca + uz * p.sa <= -u1Crit + 1e-8) {
            const s = { th: 0, dth: 0, ph: 0, dph: 0, ux, uy, uz, dux: 0, duy: 0, duz: 0, mode: MODE_SLACK_A, t: 0 };
            normalizeUnit(s);
            return s;
          }
        }
      }
      return null;
    };

    let s = trySolveStatic(x0, y0);
    if (!s) {
      let lo = 0, hi = 1;
      let best = trySolveStatic(p.xEq, 0) || {
        th: 0, dth: 0, ph: -p.alpha, dph: 0,
        ux: 0, uy: 0, uz: -1, dux: 0, duy: 0, duz: 0,
        mode: MODE_TAUT, t: 0
      };
      for (let b = 0; b < 32; b++) {
        const mid = 0.5 * (lo + hi);
        const cand = trySolveStatic(p.xEq + mid * (x0 - p.xEq), mid * y0);
        if (cand) { best = cand; lo = mid; } else hi = mid;
      }
      s = best;
    }

    if (Math.abs(psiRad) < 1e-12) return s;

    // Optional nonzero phase shift
    let th0 = s.th, ph0 = s.ph;
    if (s.mode !== MODE_TAUT) {
      const u1 = s.ux * p.ca + s.uz * p.sa;
      const u2 = s.uy;
      const u3 = -s.ux * p.sa + s.uz * p.ca;
      ph0 = Math.asin(Math.max(-1, Math.min(1, u1)));
      th0 = Math.atan2(u2, -u3);
    }
    const phiEq = -p.alpha;
    const phiAmp = ph0 - phiEq;
    const w0 = p.eqTaut ? Math.sqrt(g / p.l2) : Math.sqrt(g / p.L);
    const w2 = w0 * w0 - 0.25 * p.gamma * p.gamma;
    const wx = w2 > 0 ? Math.sqrt(w2) : w0;
    const phiInit = phiEq + phiAmp * Math.cos(psiRad);
    const dphiInit = -phiAmp * wx * Math.sin(psiRad);

    const out = {
      th: th0, dth: 0, ph: phiInit, dph: dphiInit,
      ux: 0, uy: 0, uz: -1, dux: 0, duy: 0, duz: 0,
      mode: MODE_TAUT, t: 0
    };
    if (Math.abs(phiInit) > p.phiCrit) {
      const sgn = phiInit > 0 ? 1 : -1;
      return tautToSlack(p, out, sgn);
    }
    return out;
  }

  function evalSample(p, s) {
    const V0 = m * g * p.zEq;
    if (s.mode === MODE_TAUT) {
      const st_ = Math.sin(s.th), ct = Math.cos(s.th);
      const sp = Math.sin(s.ph), cp = Math.cos(s.ph);
      const R = p.h + p.l2 * cp;
      const kx = p.h * p.sa * ct;
      const ky = p.h * st_;
      const kz = p.zMid - p.h * p.ca * ct;
      const x  = p.l2 * sp * p.ca + R * p.sa * ct;
      const y  = R * st_;
      const z  = p.zMid + p.l2 * sp * p.sa - R * p.ca * ct;
      const vMag = Math.hypot(p.l2 * s.dph, R * s.dth);
      const T = 0.5 * m * vMag * vMag;
      const V = m * g * z;
      const power = -m * (p.gamma + p.beta * vMag) * vMag * vMag;
      const gRad = g * (cp * p.ca * ct - sp * p.sa);
      const T2 = m * (gRad + p.l2 * s.dph * s.dph + R * cp * s.dth * s.dth);
      const TA = 0.5 * p.l1 * (cp / p.h + sp / p.D) * T2;
      const TB = 0.5 * p.l1 * (cp / p.h - sp / p.D) * T2;
      return { x, y, z, kx, ky, kz, energy: T + (V - V0), power, T2, TA, TB, mode: s.mode };
    } else {
      const sgn = s.mode === MODE_SLACK_B ? 1 : -1;
      const ax = -sgn * p.d;
      const az = s.mode === MODE_SLACK_B ? p.zA : p.zB;
      const kx = ax + p.l1 * s.ux, ky = p.l1 * s.uy, kz = az + p.l1 * s.uz;
      const x  = ax + p.L * s.ux,  y  = p.L * s.uy,  z  = az + p.L * s.uz;
      const du2 = s.dux * s.dux + s.duy * s.duy + s.duz * s.duz;
      const vMag = p.L * Math.sqrt(du2);
      const T = 0.5 * m * vMag * vMag;
      const V = m * g * z;
      const power = -m * (p.gamma + p.beta * vMag) * vMag * vMag;
      const T2 = m * (-g * s.uz + p.L * du2);
      const TA = s.mode === MODE_SLACK_B ? T2 : 0;
      const TB = s.mode === MODE_SLACK_A ? T2 : 0;
      return { x, y, z, kx, ky, kz, energy: T + (V - V0), power, T2, TA, TB, mode: s.mode };
    }
  }

  function resetSim(changedId = '') {
    const p = getParams(changedId);
    st = humanMode ? makeHumanState(p, 0) : makeStateFromXY(p, p.x0, p.y0, p.psi);
    runawayStopped = false;

    const smp = evalSample(p, st);
    e0 = smp.energy;
    trail = [{ x: smp.x, y: smp.y, z: smp.z, mode: smp.mode }];
    startPt = { x: smp.x, y: smp.y };

    const extent = humanMode
      ? Math.max(0.16, Math.abs(p.xEq) + 0.14)
      : Math.max(Math.abs(smp.x), Math.abs(smp.y), Math.abs(p.xEq) + 0.015, 0.015);
    dynamicMaxR = Math.max(0.02, extent * 1.35);
    simAccum = 0;

    if (typeof cam !== 'undefined') {
      const floorZ = Math.min(0, p.zEq - Math.min(0.10, 0.25 * (p.h + p.l2)));
      const topZ = Math.max(p.zA, p.zB);
      const span = Math.max(0.12, topZ - floorZ, 2 * p.d + 0.08);
      cam.targetTz = floorZ + 0.48 * span;
      const minComfortDist = Math.max(0.28, span * 2.15);
      if (cam.targetDist < minComfortDist * 0.72 || cam.targetDist > minComfortDist * 2.2) {
        cam.targetDist = Math.max(0.32, span * 2.35);
      }
    }
  }

  function clearTrail() {
    if (!st) return;
    const p = getParams();
    const smp = evalSample(p, st);
    trail = [{ x: smp.x, y: smp.y, z: smp.z, mode: smp.mode }];
    startPt = { x: smp.x, y: smp.y };
  }

  function levelClamps() {
    const mid = 0.5 * (parseFloat(els.zA.value) + parseFloat(els.zB.value));
    els.zA.value = mid.toFixed(3);
    els.zB.value = mid.toFixed(3);
    resetSim();
  }

  function setPreset(num, den) {
    if (humanMode) {
      humanMode = false;
      els.btnHuman.classList.remove('active-accent');
    }
    const ratio = num / den;
    let l2 = parseFloat(els.l2.value);
    let d  = parseFloat(els.d.value);
    const zA0 = parseFloat(els.zA.value);
    const zB0 = parseFloat(els.zB.value);
    const dz = zB0 - zA0;
    const D = Math.hypot(d, 0.5 * dz);
    const ca = d / D;
    let h = l2 * (ratio * ratio - 1) * ca;
    let l1 = Math.sqrt(h * h + D * D);

    const minL1 = parseFloat(els.l1.min);
    const maxL1 = parseFloat(els.l1.max);
    const minL2 = parseFloat(els.l2.min);
    const minD  = parseFloat(els.d.min);
    if (l1 > maxL1 - 0.01) {
      const hMax = Math.sqrt(Math.max(1e-4, (maxL1 - 0.02) ** 2 - D * D));
      l2 = Math.max(minL2, +(hMax / ((ratio * ratio - 1) * ca)).toFixed(3));
      els.l2.value = l2.toFixed(3);
      h = l2 * (ratio * ratio - 1) * ca;
      l1 = Math.sqrt(h * h + D * D);
    }
    const gap = Math.min(0.02, Math.max(0.003, 0.15 * l1));
    if (l1 < D + gap) {
      d = Math.max(minD, +(l1 - gap - 0.002).toFixed(3));
      els.d.value = d.toFixed(3);
      l1 = Math.sqrt(h * h + d * d + 0.25 * dz * dz);
    }
    els.l1.value = Math.max(minL1, Math.min(maxL1, l1)).toFixed(3);

    // Ensure clamps are high enough above table z=0 so bob clears the table
    const drop = h * ca + l2;
    const clearance = Math.min(0.13, Math.max(0.02, 0.25 * drop));
    const minMid = drop + clearance;
    const curMid = 0.5 * (zA0 + zB0);
    if (curMid < minMid) {
      const shift = minMid - curMid;
      els.zA.value = Math.min(1.90, zA0 + shift).toFixed(3);
      els.zB.value = Math.min(1.90, zB0 + shift).toFixed(3);
    }
    resetSim();
  }

  function togglePause() {
    paused = !paused;
    els.pauseBtn.textContent = paused ? 'Продолжить' : 'Пауза';
  }

  function toggle3DTrail() {
    show3DTrail = !show3DTrail;
    els.btn3dTrail.classList.toggle('active', show3DTrail);
  }

  function setDampingPreset(gVal, bVal) {
    els.g.value = gVal.toFixed(3);
    els.b.value = bVal.toFixed(3);
    resetSim();
  }

  function toggleHumanMode() {
    humanMode = !humanMode;
    els.btnHuman.classList.toggle('active-accent', humanMode);
    if (humanMode) {
      els.l1.value = '0.500';
      els.d.value  = '0.300';
      els.l2.value = '0.320';
      els.zA.value = '0.850';
      els.zB.value = '0.850';
      els.g.value  = '0.000';
      els.b.value  = '0.000';
    }
    resetSim();
  }

  window.resetSim = resetSim;
  window.clearTrail = clearTrail;
  window.levelClamps = levelClamps;
  window.setPreset = setPreset;
  window.setDampingPreset = setDampingPreset;
  window.toggleHumanMode = toggleHumanMode;
  window.togglePause = togglePause;
  window.toggle3DTrail = toggle3DTrail;

  // =========================================================================
  // INTERACTIVE 2D COORDINATE PLANE CLICK / DRAG TO PLACE (x0, y0)
  // =========================================================================
  let dragging2D = false;
  function pickXYFromCanvas(e) {
    if (humanMode) {
      humanMode = false;
      els.btnHuman.classList.remove('active-accent');
    }
    const rect = c2d.getBoundingClientRect();
    const px = e.clientX - rect.left;
    const py = e.clientY - rect.top;
    const wx = (px - last2DLayout.cx) / last2DLayout.sc;
    const wy = -(py - last2DLayout.cy) / last2DLayout.sc;
    const clampX = Math.max(-0.35, Math.min(0.35, Math.round(wx / 0.001) * 0.001));
    const clampY = Math.max(-0.35, Math.min(0.35, Math.round(wy / 0.001) * 0.001));
    els.x0.value = clampX.toFixed(3);
    els.y0.value = clampY.toFixed(3);
    resetSim();
  }
  c2d.addEventListener('pointerdown', e => {
    dragging2D = true;
    c2d.setPointerCapture(e.pointerId);
    pickXYFromCanvas(e);
  });
  c2d.addEventListener('pointermove', e => {
    if (!dragging2D) return;
    pickXYFromCanvas(e);
  });
  c2d.addEventListener('pointerup', () => { dragging2D = false; });
  c2d.addEventListener('pointercancel', () => { dragging2D = false; });

  // =========================================================================
  // INTERACTIVE 3D ORBIT CAMERA
  // =========================================================================
  const cam = {
    yaw: 0.62, pitch: 0.34, dist: 2.05,
    tx: 0, ty: 0, tz: 0.42,
    targetYaw: 0.62, targetPitch: 0.34, targetDist: 2.05,
    targetTx: 0, targetTy: 0, targetTz: 0.42,
    fov: 42 * DEG
  };

  function setActiveCamButton(id) {
    ['cam_iso', 'cam_front', 'cam_side', 'cam_top'].forEach(k => {
      const b = document.getElementById(k);
      if (b) b.classList.toggle('active', k === id);
    });
  }

  function setCamPreset(name) {
    const p = getParams();
    const floorZ = Math.min(0, p.zEq - Math.min(0.10, 0.25 * (p.h + p.l2)));
    const span = Math.max(0.12, Math.max(p.zA, p.zB) - floorZ, 2 * p.d + 0.08);
    cam.targetTx = 0; cam.targetTy = 0; cam.targetTz = floorZ + 0.48 * span;
    cam.targetDist = Math.max(0.32, span * 2.35);
    if (name === 'iso') { cam.targetYaw = 0.62; cam.targetPitch = 0.34; setActiveCamButton('cam_iso'); }
    else if (name === 'front') { cam.targetYaw = 0.0; cam.targetPitch = 0.06; setActiveCamButton('cam_front'); }
    else if (name === 'side') { cam.targetYaw = Math.PI * 0.5; cam.targetPitch = 0.06; setActiveCamButton('cam_side'); }
    else if (name === 'top') { cam.targetYaw = 0.0; cam.targetPitch = 1.48; setActiveCamButton('cam_top'); }
  }
  window.setCamPreset = setCamPreset;

  let dragging = false, dragMode = 'orbit', lastX = 0, lastY = 0, pinchDist = null;
  c3d.addEventListener('contextmenu', e => e.preventDefault());
  c3d.addEventListener('pointerdown', e => {
    dragging = true;
    dragMode = (e.button === 2 || e.shiftKey) ? 'pan' : 'orbit';
    lastX = e.clientX; lastY = e.clientY;
    c3d.setPointerCapture(e.pointerId);
    setActiveCamButton('');
  });
  c3d.addEventListener('pointermove', e => {
    if (!dragging) return;
    const dx = e.clientX - lastX, dy = e.clientY - lastY;
    lastX = e.clientX; lastY = e.clientY;
    if (dragMode === 'orbit') {
      cam.targetYaw  -= dx * 0.0075;
      cam.targetPitch = Math.max(-1.45, Math.min(1.52, cam.targetPitch + dy * 0.0075));
    } else {
      const panScale = cam.targetDist * 0.0014;
      const cy = Math.cos(cam.yaw), sy = Math.sin(cam.yaw);
      cam.targetTx -= dx * panScale * cy;
      cam.targetTy -= dx * panScale * sy;
      cam.targetTz += dy * panScale;
    }
  });
  const endDrag = () => { dragging = false; };
  c3d.addEventListener('pointerup', endDrag);
  c3d.addEventListener('pointercancel', endDrag);
  c3d.addEventListener('dblclick', () => setCamPreset('iso'));
  c3d.addEventListener('wheel', e => {
    e.preventDefault();
    cam.targetDist = Math.max(0.12, Math.min(6.0, cam.targetDist * Math.exp(e.deltaY * 0.0011)));
  }, { passive: false });
  c3d.addEventListener('touchstart', e => {
    if (e.touches.length === 2) {
      pinchDist = Math.hypot(e.touches[0].clientX - e.touches[1].clientX, e.touches[0].clientY - e.touches[1].clientY);
    }
  }, { passive: true });
  c3d.addEventListener('touchmove', e => {
    if (e.touches.length === 2 && pinchDist) {
      const nd = Math.hypot(e.touches[0].clientX - e.touches[1].clientX, e.touches[0].clientY - e.touches[1].clientY);
      cam.targetDist = Math.max(0.12, Math.min(6.0, cam.targetDist * (pinchDist / nd)));
      pinchDist = nd;
    }
  }, { passive: true });
  c3d.addEventListener('touchend', () => { pinchDist = null; });

  function buildCameraBasis(W, H) {
    const cp = Math.cos(cam.pitch), sp = Math.sin(cam.pitch);
    const cy = Math.cos(cam.yaw),   sy = Math.sin(cam.yaw);
    const ex = cam.tx + cam.dist * cp * sy;
    const ey = cam.ty - cam.dist * cp * cy;
    const ez = cam.tz + cam.dist * sp;
    let fx = cam.tx - ex, fy = cam.ty - ey, fz = cam.tz - ez;
    const fn = Math.hypot(fx, fy, fz) || 1;
    fx /= fn; fy /= fn; fz /= fn;
    let rx = fy, ry = -fx, rz = 0;
    const rn = Math.hypot(rx, ry) || 1;
    rx /= rn; ry /= rn;
    const ux = ry * fz - rz * fy;
    const uy = rz * fx - rx * fz;
    const uz = rx * fy - ry * fx;
    const focal = (Math.min(W, H) * 0.5) / Math.tan(cam.fov * 0.5);
    return {
      ex, ey, ez, fx, fy, fz, rx, ry, rz, ux, uy, uz, focal, W, H,
      project(x, y, z) {
        const dx = x - ex, dy = y - ey, dz = z - ez;
        const depth = dx * fx + dy * fy + dz * fz;
        if (depth <= 0.01) return null;
        const px = dx * rx + dy * ry + dz * rz;
        const py = dx * ux + dy * uy + dz * uz;
        const sc = focal / depth;
        return { sx: W * 0.5 + px * sc, sy: H * 0.5 - py * sc, depth, scale: sc };
      }
    };
  }

  function syncCanvasSize(canvas, ctx) {
    const dpr = Math.min(window.devicePixelRatio || 1, 2);
    const rect = canvas.getBoundingClientRect();
    const w = Math.max(200, Math.round(rect.width));
    const h = Math.max(200, Math.round(rect.height));
    if (canvas.width !== Math.round(w * dpr) || canvas.height !== Math.round(h * dpr)) {
      canvas.width = Math.round(w * dpr);
      canvas.height = Math.round(h * dpr);
    }
    ctx.setTransform(dpr, 0, 0, dpr, 0, 0);
    return { W: w, H: h };
  }

  function drawLine3D(ctx, cb, p1, p2, color, width, dash = null) {
    const a = cb.project(p1[0], p1[1], p1[2]);
    const b = cb.project(p2[0], p2[1], p2[2]);
    if (!a || !b) return;
    ctx.save();
    ctx.strokeStyle = color;
    ctx.lineWidth = width;
    ctx.lineCap = 'round';
    if (dash) ctx.setLineDash(dash);
    ctx.beginPath();
    ctx.moveTo(a.sx, a.sy);
    ctx.lineTo(b.sx, b.sy);
    ctx.stroke();
    ctx.restore();
  }

  function drawSlackString3D(ctx, cb, p1, p2, trueLen) {
    const chord = Math.hypot(p2[0] - p1[0], p2[1] - p1[1], p2[2] - p1[2]);
    const excess = Math.max(0, trueLen - chord);
    const sag = Math.sqrt(0.375 * Math.max(0.02, chord) * excess);
    const segs = 16;
    ctx.save();
    ctx.strokeStyle = 'rgba(212, 166, 74, 0.78)';
    ctx.lineWidth = 1.6;
    ctx.setLineDash([4, 3]);
    ctx.beginPath();
    let started = false;
    for (let i = 0; i <= segs; i++) {
      const t = i / segs;
      const x = p1[0] + (p2[0] - p1[0]) * t;
      const y = p1[1] + (p2[1] - p1[1]) * t;
      const z = p1[2] + (p2[2] - p1[2]) * t - 4 * sag * t * (1 - t);
      const pr = cb.project(x, y, z);
      if (!pr) continue;
      if (!started) { ctx.moveTo(pr.sx, pr.sy); started = true; }
      else ctx.lineTo(pr.sx, pr.sy);
    }
    ctx.stroke();
    ctx.restore();
  }

  // =========================================================================
  // RENDER 3D APPARATUS: TABLE COORDINATE PLANE + TWO RETORT STANDS & CLAMPS
  // =========================================================================
  function render3D(p, smp) {
    const { W, H } = syncCanvasSize(c3d, ctx3d);

    const ease = 0.16;
    cam.yaw   += (cam.targetYaw   - cam.yaw)   * ease;
    cam.pitch += (cam.targetPitch - cam.pitch) * ease;
    cam.dist  += (cam.targetDist  - cam.dist)  * ease;
    cam.tx    += (cam.targetTx    - cam.tx)    * ease;
    cam.ty    += (cam.targetTy    - cam.ty)    * ease;
    cam.tz    += (cam.targetTz    - cam.tz)    * ease;

    const cb = buildCameraBasis(W, H);

    const bgGrad = ctx3d.createRadialGradient(W * 0.5, H * 0.45, 20, W * 0.5, H * 0.5, Math.max(W, H) * 0.72);
    bgGrad.addColorStop(0, '#0d0d0d');
    bgGrad.addColorStop(1, '#040404');
    ctx3d.fillStyle = bgGrad;
    ctx3d.fillRect(0, 0, W, H);

    const floorZ = Math.min(0, p.zEq - Math.min(0.10, 0.25 * (p.h + p.l2)));
    const scaleRef = Math.min(1, Math.max(0.20, Math.max(p.zA, p.zB, p.l1 + p.l2) / 0.6));
    const standX = p.d + Math.min(0.15, Math.max(0.035, 0.15 * scaleRef));
    const gridHalf = Math.max(standX + 0.14 * scaleRef, 0.50 * scaleRef);

    // 1. Tabletop coordinate plane grid (adaptive step for small setups)
    const gridStep = (gridHalf < 0.22) ? 0.02 : 0.05;
    const gridN = Math.ceil(gridHalf / gridStep);
    const gridSpan = gridN * gridStep;
    for (let i = -gridN; i <= gridN; i++) {
      const v = i * gridStep;
      const isAxis = (i === 0);
      const isMajor = (i % 2 === 0);
      const col = isAxis ? '#383838' : (isMajor ? '#1b1b1b' : '#101010');
      drawLine3D(ctx3d, cb, [-gridSpan, v, floorZ], [gridSpan, v, floorZ], col, isAxis ? 1.3 : 0.8);
      drawLine3D(ctx3d, cb, [v, -gridSpan, floorZ], [v, gridSpan, floorZ], col, isAxis ? 1.3 : 0.8);
    }

    const lx = cb.project(gridSpan + 0.05 * scaleRef, 0, floorZ);
    const ly = cb.project(0, gridSpan + 0.05 * scaleRef, floorZ);
    ctx3d.fillStyle = '#5e5e5e';
    ctx3d.font = '11px "JetBrains Mono", Consolas, monospace';
    if (lx) ctx3d.fillText('+X', lx.sx - 4, lx.sy + 4);
    if (ly) ctx3d.fillText('+Y', ly.sx - 4, ly.sy + 4);

    // Equilibrium marker on the table coordinate plane
    if (Math.abs(p.xEq) > 1e-4) {
      const eqTick = 0.025 * scaleRef;
      drawLine3D(ctx3d, cb, [p.xEq - eqTick, 0, floorZ], [p.xEq + eqTick, 0, floorZ], '#d4a64a', 1.4);
      drawLine3D(ctx3d, cb, [p.xEq, -eqTick, floorZ], [p.xEq, eqTick, floorZ], '#d4a64a', 1.4);
    }

    // 2. Floor Lissajous projection trace
    if (trail.length > 1) {
      const chunks = 28;
      const step = Math.max(1, Math.floor(trail.length / chunks));
      ctx3d.lineCap = 'round';
      ctx3d.lineJoin = 'round';
      for (let start = 0; start < trail.length - 1; start += step) {
        const end = Math.min(trail.length - 1, start + step);
        const f = start / trail.length;
        ctx3d.strokeStyle = `rgba(255, 255, 255, ${(0.05 + 0.28 * f).toFixed(3)})`;
        ctx3d.lineWidth = 1.15;
        ctx3d.beginPath();
        let started = false;
        for (let k = start; k <= end; k++) {
          const pr = cb.project(trail[k].x, trail[k].y, floorZ);
          if (!pr) continue;
          if (!started) { ctx3d.moveTo(pr.sx, pr.sy); started = true; }
          else ctx3d.lineTo(pr.sx, pr.sy);
        }
        ctx3d.stroke();
      }
    }

    // 3. Two independent laboratory retort stands (штативы) with sliding clamps (лапки)
    const rodTopZ = Math.max(p.zA, p.zB) + 0.16 * scaleRef;
    const baseHalfX = 0.075 * scaleRef, baseHalfY = 0.11 * scaleRef;
    const drawStand = (sx, clampZ, anchorPos) => {
      // Heavy rectangular stand base on the table
      const b1 = [sx - baseHalfX, -baseHalfY, floorZ];
      const b2 = [sx + baseHalfX, -baseHalfY, floorZ];
      const b3 = [sx + baseHalfX,  baseHalfY, floorZ];
      const b4 = [sx - baseHalfX,  baseHalfY, floorZ];
      drawLine3D(ctx3d, cb, b1, b2, '#3a3a3a', 2.0);
      drawLine3D(ctx3d, cb, b2, b3, '#3a3a3a', 2.0);
      drawLine3D(ctx3d, cb, b3, b4, '#3a3a3a', 2.0);
      drawLine3D(ctx3d, cb, b4, b1, '#3a3a3a', 2.0);
      // Vertical steel rod
      drawLine3D(ctx3d, cb, [sx, 0, floorZ], [sx, 0, rodTopZ], '#4c4c4c', 2.8);
      // Clamp bosshead + arm (лапка) extending horizontally from rod to anchor point
      const boss = [sx, 0, clampZ];
      drawLine3D(ctx3d, cb, boss, anchorPos, '#a6a6a6', 2.6);
      const prBoss = cb.project(boss[0], boss[1], boss[2]);
      if (prBoss) {
        const br = Math.max(3.0, 0.014 * scaleRef * prBoss.scale);
        ctx3d.fillStyle = '#787878';
        ctx3d.beginPath(); ctx3d.arc(prBoss.sx, prBoss.sy, br, 0, Math.PI * 2); ctx3d.fill();
        ctx3d.strokeStyle = '#050505'; ctx3d.lineWidth = 1; ctx3d.stroke();
      }
    };

    const A = [-p.d, 0, p.zA];
    const B = [ p.d, 0, p.zB];
    drawStand(-standX, p.zA, A);
    drawStand( standX, p.zB, B);

    // Subtle dashed axis AB (clearly shows tilt when zA != zB)
    drawLine3D(ctx3d, cb, A, B, Math.abs(p.dz) > 1e-4 ? 'rgba(212,166,74,0.45)' : '#232323', 1.1, [4, 4]);

    // 4. Optional 3D ribbon trail
    if (show3DTrail && trail.length > 1) {
      const max3D = Math.min(trail.length, 480);
      const offset = trail.length - max3D;
      const chunks = 20;
      const step = Math.max(1, Math.floor(max3D / chunks));
      ctx3d.lineCap = 'round';
      for (let s0 = 0; s0 < max3D - 1; s0 += step) {
        const s1 = Math.min(max3D - 1, s0 + step);
        const f = s0 / max3D;
        ctx3d.strokeStyle = `rgba(255, 255, 255, ${(0.03 + 0.34 * f * f).toFixed(3)})`;
        ctx3d.lineWidth = 0.8 + 0.9 * f;
        ctx3d.beginPath();
        let started = false;
        for (let k = s0; k <= s1; k++) {
          const pt = trail[offset + k];
          const pr = cb.project(pt.x, pt.y, pt.z);
          if (!pr) continue;
          if (!started) { ctx3d.moveTo(pr.sx, pr.sy); started = true; }
          else ctx3d.lineTo(pr.sx, pr.sy);
        }
        ctx3d.stroke();
      }
    }

    // 5. Bob shadow & plumb line to coordinate table
    const K = [smp.kx, smp.ky, smp.kz];
    const P = [smp.x, smp.y, smp.z];
    const Pfloor = [smp.x, smp.y, floorZ];

    drawLine3D(ctx3d, cb, P, Pfloor, 'rgba(255,255,255,0.16)', 1.0, [2, 3]);
    const prShadow = cb.project(Pfloor[0], Pfloor[1], Pfloor[2]);
    if (prShadow) {
      const shR = Math.max(2.5, 0.022 * scaleRef * prShadow.scale);
      ctx3d.fillStyle = 'rgba(255,255,255,0.22)';
      ctx3d.beginPath();
      ctx3d.ellipse(prShadow.sx, prShadow.sy, shR, shR * Math.max(0.28, Math.abs(Math.sin(cam.pitch))), 0, 0, Math.PI * 2);
      ctx3d.fill();
    }

    // 6. Upper strings AK and BK
    if (smp.mode === MODE_SLACK_A) {
      drawSlackString3D(ctx3d, cb, A, K, p.l1);
      drawLine3D(ctx3d, cb, B, K, '#e0e0e0', 2.0);
    } else if (smp.mode === MODE_SLACK_B) {
      drawLine3D(ctx3d, cb, A, K, '#e0e0e0', 2.0);
      drawSlackString3D(ctx3d, cb, B, K, p.l1);
    } else {
      const tSum = Math.max(1e-6, smp.TA + smp.TB);
      const aL = Math.round(115 + 115 * (smp.TA / tSum));
      const bL = Math.round(115 + 115 * (smp.TB / tSum));
      drawLine3D(ctx3d, cb, A, K, `rgb(${aL},${aL},${aL})`, 1.85);
      drawLine3D(ctx3d, cb, B, K, `rgb(${bL},${bL},${bL})`, 1.85);
    }

    // 7. Lower string KP
    drawLine3D(ctx3d, cb, K, P, '#f5f5f5', 2.1);

    // 8. Depth-sorted nodes
    const nodes = [
      { pos: A, radius: 0.011 * scaleRef, kind: 'anchor', label: `A (${(p.zA*100).toFixed(1)}см)` },
      { pos: B, radius: 0.011 * scaleRef, kind: 'anchor', label: `B (${(p.zB*100).toFixed(1)}см)` },
      { pos: K, radius: 0.012 * scaleRef, kind: 'knot',   label: 'K' },
      { pos: P, radius: 0.028 * scaleRef, kind: 'bob',    label: ''  }
    ].map(n => ({ ...n, pr: cb.project(n.pos[0], n.pos[1], n.pos[2]) }))
     .filter(n => n.pr !== null)
     .sort((a, b) => b.pr.depth - a.pr.depth);

    for (const n of nodes) {
      const { sx, sy, scale } = n.pr;
      const r = Math.max(n.kind === 'bob' ? 6.5 : 3.2, n.radius * scale);
      if (n.kind === 'anchor') {
        ctx3d.fillStyle = '#dcdcdc';
        ctx3d.beginPath(); ctx3d.arc(sx, sy, r, 0, Math.PI * 2); ctx3d.fill();
        ctx3d.strokeStyle = '#050505'; ctx3d.lineWidth = 1; ctx3d.stroke();
        ctx3d.fillStyle = '#888888';
        ctx3d.font = '10px "JetBrains Mono", Consolas, monospace';
        ctx3d.fillText(n.label, sx - 18, sy - r - 6);
      } else if (n.kind === 'knot') {
        ctx3d.fillStyle = smp.mode === MODE_TAUT ? '#9c9c9c' : '#d4a64a';
        ctx3d.beginPath(); ctx3d.arc(sx, sy, r, 0, Math.PI * 2); ctx3d.fill();
        ctx3d.strokeStyle = '#050505'; ctx3d.lineWidth = 1.2; ctx3d.stroke();
      } else {
        const halo = ctx3d.createRadialGradient(sx, sy, r * 0.4, sx, sy, r * 2.5);
        halo.addColorStop(0, 'rgba(255,255,255,0.16)');
        halo.addColorStop(1, 'rgba(255,255,255,0)');
        ctx3d.fillStyle = halo;
        ctx3d.beginPath(); ctx3d.arc(sx, sy, r * 2.5, 0, Math.PI * 2); ctx3d.fill();

        const grad = ctx3d.createRadialGradient(sx - r * 0.34, sy - r * 0.34, r * 0.1, sx, sy, r);
        grad.addColorStop(0, '#ffffff');
        grad.addColorStop(0.55, '#c8c8c8');
        grad.addColorStop(1, '#3c3c3c');
        ctx3d.fillStyle = grad;
        ctx3d.beginPath(); ctx3d.arc(sx, sy, r, 0, Math.PI * 2); ctx3d.fill();
      }
    }

    const yawDeg = (((cam.yaw / DEG) % 360) + 360) % 360;
    const pitchDeg = cam.pitch / DEG;
    els.camHint.textContent = `yaw ${yawDeg.toFixed(0)}° · pitch ${pitchDeg.toFixed(0)}° · zoom ${(2.05 / cam.dist).toFixed(2)}×`;

    ctx3d.save();
    ctx3d.fillStyle = 'rgba(237, 237, 237, 0.36)';
    ctx3d.font = '10.5px "JetBrains Mono", Consolas, monospace';
    ctx3d.textAlign = 'right';
    ctx3d.fillText('by Arseny · github.com/arsennnnny', W - 12, H - 11);
    ctx3d.restore();
  }

  // =========================================================================
  // RENDER 2D COORDINATE PLANE ON TABLE (X-Y, CLICKABLE TO SET (x0, y0))
  // =========================================================================
  function render2D(p, smp) {
    const { W, H } = syncCanvasSize(c2d, ctx2d);
    ctx2d.fillStyle = '#050505';
    ctx2d.fillRect(0, 0, W, H);

    const curExtent = Math.max(Math.abs(smp.x), Math.abs(smp.y), Math.abs(p.xEq) + 0.015) * 1.18;
    if (curExtent > dynamicMaxR) dynamicMaxR = curExtent;

    const pad = 28;
    const half = Math.min(W, H) * 0.5 - pad;
    const cx = W * 0.5, cy = H * 0.5;
    const sc = half / dynamicMaxR;
    last2DLayout = { cx, cy, sc, half };

    // Coordinate paper grid (adaptive step down to 0.5 cm for tiny amplitudes)
    const stepM = (dynamicMaxR > 0.90) ? 0.25
                : (dynamicMaxR > 0.32) ? 0.10
                : (dynamicMaxR > 0.12) ? 0.05
                : (dynamicMaxR > 0.04) ? 0.01
                : 0.005;
    const majorEvery = (stepM === 0.25 || stepM === 0.10) ? 1 : (stepM === 0.05) ? 2 : (stepM === 0.01) ? 5 : 2;
    const maxN = Math.floor(dynamicMaxR / stepM);
    for (let i = -maxN; i <= maxN; i++) {
      if (i === 0) continue;
      const dpx = i * stepM * sc;
      const isMajor = (Math.abs(i) % majorEvery === 0);
      ctx2d.strokeStyle = isMajor ? '#181818' : '#101010';
      ctx2d.lineWidth = 1;
      ctx2d.beginPath();
      ctx2d.moveTo(cx + dpx, cy - half); ctx2d.lineTo(cx + dpx, cy + half);
      ctx2d.moveTo(cx - half, cy - dpx); ctx2d.lineTo(cx + half, cy - dpx);
      ctx2d.stroke();
    }

    // Outer frame & main X/Y axes
    ctx2d.strokeStyle = '#1d1d1d';
    ctx2d.lineWidth = 1;
    ctx2d.strokeRect(cx - half, cy - half, half * 2, half * 2);

    ctx2d.strokeStyle = '#2a2a2a';
    ctx2d.beginPath();
    ctx2d.moveTo(cx - half, cy); ctx2d.lineTo(cx + half, cy);
    ctx2d.moveTo(cx, cy - half); ctx2d.lineTo(cx, cy + half);
    ctx2d.stroke();

    // Axis labels & cm ticks
    ctx2d.fillStyle = '#5a5a5a';
    ctx2d.font = '10px "JetBrains Mono", Consolas, monospace';
    ctx2d.fillText('+X (см)', cx + half - 44, cy - 6);
    ctx2d.fillText('+Y (см)', cx + 6, cy - half + 12);
    const labelEvery = (stepM === 0.05 && dynamicMaxR > 0.22) ? 2
                     : (stepM === 0.01 && dynamicMaxR > 0.08) ? 5
                     : (stepM === 0.01) ? 2
                     : (stepM === 0.005) ? 2
                     : 1;
    for (let i = -maxN; i <= maxN; i++) {
      if (i === 0 || Math.abs(i) % labelEvery !== 0) continue;
      const cm = i * stepM * 100;
      const lbl = Math.abs(cm - Math.round(cm)) < 1e-6 ? String(Math.round(cm)) : cm.toFixed(1);
      const dpx = i * stepM * sc;
      ctx2d.fillStyle = '#484848';
      ctx2d.fillText(lbl, cx + dpx - 7, cy + 12);
      ctx2d.fillText(lbl, cx + 4, cy - dpx + 3);
    }

    // Shifted equilibrium crosshair when zA != zB
    if (Math.abs(p.xEq) > 1e-4) {
      const ex = cx + p.xEq * sc;
      ctx2d.strokeStyle = 'rgba(212, 166, 74, 0.55)';
      ctx2d.setLineDash([3, 3]);
      ctx2d.beginPath();
      ctx2d.moveTo(ex, cy - half); ctx2d.lineTo(ex, cy + half);
      ctx2d.stroke();
      ctx2d.setLineDash([]);
      ctx2d.fillStyle = '#d4a64a';
      ctx2d.beginPath(); ctx2d.arc(ex, cy, 3.2, 0, Math.PI * 2); ctx2d.fill();
      ctx2d.font = '9.5px "JetBrains Mono", Consolas, monospace';
      ctx2d.fillText(`x_eq=${(p.xEq*100).toFixed(1)}см`, ex + 5, cy - 6);
    }

    // Batched luminance-graded trajectory
    if (trail.length > 1) {
      const n = trail.length;
      const chunks = 40;
      const step = Math.max(1, Math.floor(n / chunks));
      ctx2d.lineCap = 'round';
      ctx2d.lineJoin = 'round';
      for (let start = 0; start < n - 1; start += step) {
        const end = Math.min(n - 1, start + step);
        const f = start / (n - 1);
        const lum = Math.round(52 + f * 203);
        const alpha = 0.28 + 0.72 * f;
        ctx2d.strokeStyle = `rgba(${lum},${lum},${lum},${alpha.toFixed(3)})`;
        ctx2d.lineWidth = 1.05 + 0.65 * f;
        ctx2d.beginPath();
        ctx2d.moveTo(cx + trail[start].x * sc, cy - trail[start].y * sc);
        for (let k = start + 1; k <= end; k++) {
          ctx2d.lineTo(cx + trail[k].x * sc, cy - trail[k].y * sc);
        }
        ctx2d.stroke();
      }
    }

    // Start marker (x0, y0)
    if (startPt) {
      const sx0 = cx + startPt.x * sc, sy0 = cy - startPt.y * sc;
      ctx2d.strokeStyle = '#9ee04b';
      ctx2d.lineWidth = 1.5;
      ctx2d.beginPath(); ctx2d.arc(sx0, sy0, 4.6, 0, Math.PI * 2); ctx2d.stroke();
      ctx2d.fillStyle = '#9ee04b';
      ctx2d.font = '9.5px "JetBrains Mono", Consolas, monospace';
      ctx2d.fillText(`(${(startPt.x*100).toFixed(1)}, ${(startPt.y*100).toFixed(1)})`, sx0 + 7, sy0 - 6);
    }

    // Current bob marker
    const bx = cx + smp.x * sc, by = cy - smp.y * sc;
    ctx2d.strokeStyle = smp.mode === MODE_TAUT ? 'rgba(255,255,255,0.28)' : 'rgba(212,166,74,0.55)';
    ctx2d.lineWidth = 1.2;
    ctx2d.beginPath(); ctx2d.arc(bx, by, 7.5, 0, Math.PI * 2); ctx2d.stroke();

    ctx2d.fillStyle = smp.mode === MODE_TAUT ? '#ffffff' : '#d4a64a';
    ctx2d.beginPath(); ctx2d.arc(bx, by, 3.8, 0, Math.PI * 2); ctx2d.fill();

    els.scaleHint.textContent = `±${(dynamicMaxR*100).toFixed(1)} см · клик на плоскости задаёт (x₀, y₀)`;

    ctx2d.save();
    ctx2d.fillStyle = 'rgba(237, 237, 237, 0.36)';
    ctx2d.font = '10.5px "JetBrains Mono", Consolas, monospace';
    ctx2d.textAlign = 'right';
    ctx2d.fillText('by Arseny · github.com/arsennnnny', W - 12, H - 11);
    ctx2d.restore();
  }

  // =========================================================================
  // MAIN LOOP (RK4 with adaptive sub-stepping & runaway guard for gamma/beta < 0)
  // =========================================================================
  let sampleCounter = 0;
  const MAX_SPEED = 80.0;

  function isStateFinite(s) {
    return Number.isFinite(s.th) && Number.isFinite(s.dth) &&
           Number.isFinite(s.ph) && Number.isFinite(s.dph) &&
           Number.isFinite(s.ux) && Number.isFinite(s.uy) && Number.isFinite(s.uz) &&
           Number.isFinite(s.dux) && Number.isFinite(s.duy) && Number.isFinite(s.duz);
  }

  function stateSpeed(p, s) {
    if (s.mode === MODE_TAUT) {
      const R = p.h + p.l2 * Math.cos(s.ph);
      return Math.hypot(p.l2 * s.dph, R * s.dth);
    }
    return p.L * Math.hypot(s.dux, s.duy, s.duz);
  }

  function frame(ts) {
    if (lastTs === null) lastTs = ts;
    const realDt = Math.min(0.05, Math.max(0, (ts - lastTs) / 1000));
    lastTs = ts;

    const p = getParams();
    if (!paused && !runawayStopped) {
      if (humanMode) {
        const subSteps = 4;
        const stepDt = (realDt * p.speed) / subSteps;
        for (let k = 0; k < subSteps; k++) {
          const nextT = st.t + stepDt;
          st = makeHumanState(p, nextT);
          const smpH = evalSample(p, st);
          trail.push({ x: smpH.x, y: smpH.y, z: smpH.z, mode: smpH.mode });
          if (trail.length > 5000) trail.shift();
        }
      } else {
        simAccum += realDt * p.speed;
        const baseDt = (p.l2 < 0.04) ? 0.00025 : (p.l2 < 0.10 ? 0.0005 : 0.001);
        const omegaEst = (st.mode === MODE_TAUT)
          ? Math.max(Math.abs(st.dth), Math.abs(st.dph))
          : Math.hypot(st.dux, st.duy, st.duz);
        const dt = Math.max(0.0001, Math.min(baseDt, 0.025 / Math.max(1, omegaEst)));
        const maxGuard = Math.round(120 * (0.001 / dt));
        const trailEvery = Math.max(1, Math.round(0.004 / dt));
        let guard = 0;
        while (simAccum >= dt && guard < maxGuard) {
          const nextSt = stepHybrid(p, st, dt);
          if (!isStateFinite(nextSt) || stateSpeed(p, nextSt) > MAX_SPEED) {
            runawayStopped = true;
            simAccum = 0;
            break;
          }
          st = nextSt;
          simAccum -= dt;
          guard++;
          sampleCounter++;
          if (sampleCounter % trailEvery === 0) {
            const smp = evalSample(p, st);
            trail.push({ x: smp.x, y: smp.y, z: smp.z, mode: smp.mode });
            if (trail.length > 5000) trail.shift();
          }
        }
      }
    }

    const smp = evalSample(p, st);
    render3D(p, smp);
    render2D(p, smp);

    const relDrift = (e0 > 1e-9) ? Math.abs(smp.energy - e0) / e0 : 0;
    const ePct = (e0 > 1e-9) ? (100 * smp.energy / e0) : 0;
    const ePctStr = (ePct >= 1e5) ? (ePct.toExponential(2) + '%')
                  : (ePct >= 1000) ? (ePct.toFixed(0) + '%')
                  : (ePct.toFixed(1) + '%');
    els.m_h.textContent = `${p.h.toFixed(3)} / ${p.hEff.toFixed(3)} м`;
    els.m_tilt.textContent = `${(p.dz*100 >= 0 ? '+' : '')}${(p.dz*100).toFixed(1)} см · ${(p.alpha/DEG).toFixed(1)}°`;
    els.m_ratio.textContent = p.ratio.toFixed(4);
    if (startPt) {
      els.m_start.textContent = `${fmtSignedCm(startPt.x)}, ${fmtSignedCm(startPt.y)}`;
    }
    els.m_phic.textContent = `${(p.phiCrit/DEG).toFixed(1)}° / ${(-p.alpha/DEG).toFixed(1)}°`;
    els.m_t.textContent = st.t.toFixed(2) + ' с';
    els.m_e.textContent = (p.gamma === 0 && p.beta === 0)
      ? `${smp.energy.toFixed(4)} Дж (${relDrift.toExponential(1)})`
      : `${smp.energy.toFixed(4)} Дж (${ePctStr})`;
    els.m_e.classList.toggle('accent', (p.gamma < 0 || p.beta < 0) && ePct > 100.05);
    els.m_tensions.textContent = `${smp.T2.toFixed(2)} / ${smp.TA.toFixed(2)} / ${smp.TB.toFixed(2)} Н`;

    if (humanMode) {
      els.m_mode.textContent = 'РЕЖИМ: ЧЕЛОВЕЧЕК';
      els.m_mode.classList.remove('warn');
      els.m_mode.classList.add('accent');
    } else if (runawayStopped) {
      els.m_mode.textContent = 'РАЗГОН (ПРЕДЕЛ)';
      els.m_mode.classList.add('warn');
      els.m_mode.classList.remove('accent');
    } else if (smp.mode === MODE_TAUT) {
      els.m_mode.textContent = (p.gamma < 0 || p.beta < 0) ? 'НАТЯНУТЫ · НАКАЧКА' : 'НАТЯНУТЫ';
      els.m_mode.classList.remove('warn');
      els.m_mode.classList.toggle('accent', p.gamma < 0 || p.beta < 0);
    } else if (smp.mode === MODE_SLACK_B) {
      els.m_mode.textContent = 'СЛАБИНА B';
      els.m_mode.classList.add('warn');
      els.m_mode.classList.remove('accent');
    } else {
      els.m_mode.textContent = 'СЛАБИНА A';
      els.m_mode.classList.add('warn');
      els.m_mode.classList.remove('accent');
    }

    requestAnimationFrame(frame);
  }

  ['s_l1', 's_d', 's_l2', 's_zA', 's_zB', 's_x0', 's_y0', 's_ps', 's_g', 's_b'].forEach(id => {
    document.getElementById(id).addEventListener('input', () => resetSim(id));
  });
  els.sp.addEventListener('input', () => getParams());

  resetSim();
  setCamPreset('iso');
  cam.yaw = cam.targetYaw; cam.pitch = cam.targetPitch;
  cam.dist = cam.targetDist; cam.tz = cam.targetTz;
  requestAnimationFrame(frame);
})();
</script>
<a class="author-watermark" href="https://github.com/arsennnnny" target="_blank" rel="noopener noreferrer" title="Author: Arseny (@arsennnnny)">
  <svg viewBox="0 0 16 16" aria-hidden="true"><path d="M8 0C3.58 0 0 3.58 0 8c0 3.54 2.29 6.53 5.47 7.59.4.07.55-.17.55-.38 0-.19-.01-.82-.01-1.49-2.01.37-2.53-.49-2.69-.94-.09-.23-.48-.94-.82-1.13-.28-.15-.68-.52-.01-.53.63-.01 1.08.58 1.23.82.72 1.21 1.87.87 2.33.66.07-.52.28-.87.51-1.07-1.78-.2-3.64-.89-3.64-3.95 0-.87.31-1.59.82-2.15-.08-.2-.36-1.02.08-2.12 0 0 .67-.21 2.2.82.64-.18 1.32-.27 2-.27s1.36.09 2 .27c1.53-1.04 2.2-.82 2.2-.82.44 1.1.16 1.92.08 2.12.51.56.82 1.27.82 2.15 0 3.07-1.87 3.75-3.65 3.95.29.25.54.73.54 1.48 0 1.07-.01 1.93-.01 2.2 0 .21.15.46.55.38A8.01 8.01 0 0 0 16 8c0-4.42-3.58-8-8-8z"/></svg>
  <span>by Arseny · github.com/arsennnnny</span>
</a>
</body>
</html>
)HTML";
}

} // namespace bowditch
