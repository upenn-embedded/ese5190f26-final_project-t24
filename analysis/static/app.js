/* GripGuru live dashboard: receives samples from gripguru_live.py (Server-Sent Events)
 * and draws three real-time charts on <canvas>. No external libraries, so it works
 * offline on a hotspot. */
"use strict";

const KEEP_S = 600;            // seconds of data kept in the browser
const GAP_S = 0.5;             // break the line if samples are further apart than this

const cfg = { emg_vref: 5.0, adc_counts: 1024, target_tolerance_N: 5.0, hold_goal_s: 5.0 };
const D = { x: [], emgV: [], f: [], tgt: [], on: [], done: [], ratio: [] };
let generation = null;
let paused = false, pausedXMax = null;
let windowS = 30;
let thrV = 0.10, smoothS = 1.0, baselineV = null;
let calib = null;              // {until, sum, n} while measuring the rest baseline
let holdsCompleted = 0;
let hover = null;              // {x, chart, clientX, clientY}
let dirty = true;

const $ = (id) => document.getElementById(id);

// ---------------------------------------------------------------- data in
function resetData() {
  for (const k in D) D[k].length = 0;
  holdsCompleted = 0;
  pausedXMax = null;
  dirty = true;
}

function addSample(s) {
  const n = D.x.length;
  if (n && s.x < D.x[n - 1]) return;               // out of order: ignore
  D.x.push(s.x);
  D.emgV.push(s.emg * cfg.emg_vref / cfg.adc_counts);
  D.f.push(s.force);                                 // null when force is invalid
  D.tgt.push(s.target);
  D.on.push(s.on);
  D.done.push(s.done);
  if (s.done && !(n && D.done[n - 1])) holdsCompleted++;
  D.ratio.push(computeRatio(n));
  if (calib) {
    if (s.x <= calib.until) { calib.sum += D.emgV[n]; calib.n++; }
    else finishCalibration();
  }
}

function trim() {
  const n = D.x.length;
  if (!n) return;
  const cut = lowerBound(D.x, D.x[n - 1] - KEEP_S);
  if (cut > 500) for (const k in D) D[k].splice(0, cut);
}

/* Ratio at index k = mean(force) / (mean(EMG V) - baseline) over the trailing
 * smoothing window. Blank (null) if force is invalid or net EMG < threshold. */
function computeRatio(k) {
  if (D.f[k] == null) return null;
  let sf = 0, nf = 0, sv = 0, nv = 0;
  for (let j = k; j >= 0 && D.x[k] - D.x[j] <= smoothS; j--) {
    if (j < k && D.x[j + 1] - D.x[j] > GAP_S) break;
    if (D.f[j] != null) { sf += D.f[j]; nf++; }
    sv += D.emgV[j]; nv++;
  }
  const net = sv / nv - (baselineV || 0);
  if (!nf || net < thrV || net <= 0) return null;
  return (sf / nf) / net;
}

function recomputeRatios() {
  for (let k = 0; k < D.x.length; k++) D.ratio[k] = computeRatio(k);
  dirty = true;
}

// ---------------------------------------------------------------- baseline
function startCalibration() {
  const n = D.x.length;
  if (!n) { alert("No data yet: connect the device first."); return; }
  calib = { until: D.x[n - 1] + 3, sum: 0, n: 0 };
  $("calibrate").disabled = true;
  $("calibrate").textContent = "Relax hand… measuring";
}

function finishCalibration() {
  if (calib.n > 0) baselineV = calib.sum / calib.n;
  calib = null;
  $("calibrate").disabled = false;
  $("calibrate").textContent = "Set rest baseline (3 s)";
  updateBaselineUI();
  recomputeRatios();
}

function updateBaselineUI() {
  $("baseline-value").textContent = baselineV == null ? "none" : baselineV.toFixed(3) + " V";
  $("baseline-legend").hidden = baselineV == null;
}

// ---------------------------------------------------------------- helpers
function lowerBound(arr, v) {
  let lo = 0, hi = arr.length;
  while (lo < hi) { const m = (lo + hi) >> 1; if (arr[m] < v) lo = m + 1; else hi = m; }
  return lo;
}

function niceStep(range, ticks) {
  const raw = range / ticks, p = Math.pow(10, Math.floor(Math.log10(raw))), r = raw / p;
  return (r < 1.5 ? 1 : r < 3 ? 2 : r < 7 ? 5 : 10) * p;
}

function css(name) { return getComputedStyle($("link").closest(".viz-root")).getPropertyValue(name).trim(); }

function fmt(v, d) { return v == null || !isFinite(v) ? "–" : v.toFixed(d); }

// ---------------------------------------------------------------- charts
const charts = {
  force: {
    canvas: $("c-force"), unit: "N", decimals: 1,
    series: () => [
      { data: D.tgt, color: css("--s-target"), dash: [6, 4], width: 1.5, name: "Target" },
      { data: D.f, color: css("--s-force"), width: 2, name: "Force" },
    ],
    band: true, minTop: 10,
  },
  emg: {
    canvas: $("c-emg"), unit: "V", decimals: 3,
    series: () => [{ data: D.emgV, color: css("--s-emg"), width: 2, name: "EMG" }],
    hline: () => baselineV, minTop: 0.5,
  },
  ratio: {
    canvas: $("c-ratio"), unit: "N/V", decimals: 1,
    series: () => [{ data: D.ratio, color: css("--s-ratio"), width: 2, name: "Force/EMG" }],
    minTop: 1,
  },
};

function sizeCanvas(c) {
  const dpr = window.devicePixelRatio || 1;
  const w = c.clientWidth, h = c.clientHeight;
  if (c.width !== Math.round(w * dpr) || c.height !== Math.round(h * dpr)) {
    c.width = Math.round(w * dpr); c.height = Math.round(h * dpr);
  }
  const ctx = c.getContext("2d");
  ctx.setTransform(dpr, 0, 0, dpr, 0, 0);
  return { ctx, w, h };
}

function drawChart(chart, xMin, xMax) {
  const { ctx, w, h } = sizeCanvas(chart.canvas);
  const pad = { l: 52, r: 12, t: 8, b: 24 };
  const pw = w - pad.l - pad.r, ph = h - pad.t - pad.b;
  ctx.clearRect(0, 0, w, h);

  const i0 = Math.max(0, lowerBound(D.x, xMin) - 1);
  const i1 = Math.min(D.x.length, lowerBound(D.x, xMax) + 1);
  const series = chart.series();
  const tol = cfg.target_tolerance_N;

  // y range (all three measures are non-negative, so start at 0)
  let yMax = chart.minTop;
  for (const s of series) for (let i = i0; i < i1; i++) { const v = s.data[i]; if (v != null && v > yMax) yMax = v; }
  if (chart.band) for (let i = i0; i < i1; i++) if (D.tgt[i] > 0) yMax = Math.max(yMax, D.tgt[i] + tol);
  if (chart.hline && chart.hline() != null) yMax = Math.max(yMax, chart.hline());
  const step = niceStep(yMax * 1.08, 4);
  yMax = Math.ceil((yMax * 1.08) / step) * step;
  chart.yMax = yMax;

  const X = (x) => pad.l + ((x - xMin) / (xMax - xMin)) * pw;
  const Y = (y) => pad.t + ph - (y / yMax) * ph;
  chart.geom = { pad, pw, ph, X, xMin, xMax };

  // grid + y labels
  ctx.font = "12px system-ui, sans-serif";
  ctx.fillStyle = css("--text-secondary");
  ctx.strokeStyle = css("--grid");
  ctx.lineWidth = 1;
  ctx.textAlign = "right"; ctx.textBaseline = "middle";
  const yd = step < 0.1 ? 2 : step < 1 ? 1 : 0;
  for (let y = 0; y <= yMax + 1e-9; y += step) {
    const py = Math.round(Y(y)) + 0.5;
    ctx.beginPath(); ctx.moveTo(pad.l, py); ctx.lineTo(w - pad.r, py); ctx.stroke();
    ctx.fillText(y.toFixed(yd), pad.l - 8, py);
  }
  ctx.save();
  ctx.translate(12, pad.t + ph / 2); ctx.rotate(-Math.PI / 2);
  ctx.textAlign = "center"; ctx.fillText(chart.unit, 0, 0);
  ctx.restore();

  // x labels: seconds since start
  ctx.textAlign = "center"; ctx.textBaseline = "top";
  const xs = niceStep(xMax - xMin, 6);
  for (let x = Math.ceil(xMin / xs) * xs; x <= xMax; x += xs) {
    if (x < 0) continue;
    ctx.fillText(x.toFixed(0) + " s", X(x), pad.t + ph + 6);
  }
  ctx.strokeStyle = css("--axis");
  ctx.beginPath(); ctx.moveTo(pad.l, pad.t + ph + 0.5); ctx.lineTo(w - pad.r, pad.t + ph + 0.5); ctx.stroke();

  ctx.save();
  ctx.beginPath(); ctx.rect(pad.l, pad.t, pw, ph); ctx.clip();

  // target ±5 N band
  if (chart.band) {
    ctx.fillStyle = css("--s-band");
    let start = -1;
    const flush = (end) => {
      if (start < 0) return;
      ctx.beginPath();
      for (let i = start; i < end; i++) ctx.lineTo(X(D.x[i]), Y(D.tgt[i] + tol));
      for (let i = end - 1; i >= start; i--) ctx.lineTo(X(D.x[i]), Y(Math.max(0, D.tgt[i] - tol)));
      ctx.closePath(); ctx.fill();
      start = -1;
    };
    for (let i = i0; i < i1; i++) {
      const brk = D.tgt[i] <= 0 || (i > i0 && (D.x[i] - D.x[i - 1] > GAP_S || D.tgt[i] !== D.tgt[i - 1]));
      if (brk) flush(i);
      if (D.tgt[i] > 0 && start < 0) start = i;
    }
    flush(i1);
  }

  // horizontal reference (rest baseline)
  if (chart.hline && chart.hline() != null) {
    ctx.strokeStyle = css("--text-secondary"); ctx.setLineDash([4, 4]); ctx.lineWidth = 1.5;
    const py = Y(chart.hline());
    ctx.beginPath(); ctx.moveTo(pad.l, py); ctx.lineTo(w - pad.r, py); ctx.stroke();
    ctx.setLineDash([]);
  }

  // lines
  ctx.lineJoin = "round"; ctx.lineCap = "round";
  for (const s of series) {
    ctx.strokeStyle = s.color; ctx.lineWidth = s.width; ctx.setLineDash(s.dash || []);
    ctx.beginPath();
    let pen = false;
    for (let i = i0; i < i1; i++) {
      const v = s.data[i];
      if (v == null || (s === series[0] && chart.band && v <= 0)) { pen = false; continue; }
      if (pen && D.x[i] - D.x[i - 1] > GAP_S) pen = false;
      const px = X(D.x[i]), py = Y(v);
      if (pen) ctx.lineTo(px, py); else ctx.moveTo(px, py);
      pen = true;
    }
    ctx.stroke();
  }
  ctx.setLineDash([]);

  // crosshair (shared across charts)
  if (hover && hover.x >= xMin && hover.x <= xMax) {
    const k = nearestIndex(hover.x);
    if (k >= 0) {
      const px = Math.round(X(D.x[k])) + 0.5;
      ctx.strokeStyle = css("--text-secondary"); ctx.lineWidth = 1;
      ctx.beginPath(); ctx.moveTo(px, pad.t); ctx.lineTo(px, pad.t + ph); ctx.stroke();
      for (const s of series) {
        const v = s.data[k];
        if (v == null || (chart.band && s === series[0] && v <= 0)) continue;
        ctx.fillStyle = s.color; ctx.strokeStyle = css("--surface-1"); ctx.lineWidth = 2;
        ctx.beginPath(); ctx.arc(px, Y(v), 4.5, 0, Math.PI * 2); ctx.fill(); ctx.stroke();
      }
    }
  }
  ctx.restore();
}

function nearestIndex(x) {
  const n = D.x.length;
  if (!n) return -1;
  let k = lowerBound(D.x, x);
  if (k >= n) k = n - 1;
  if (k > 0 && Math.abs(D.x[k - 1] - x) < Math.abs(D.x[k] - x)) k--;
  return k;
}

function viewRange() {
  const n = D.x.length;
  const latest = n ? D.x[n - 1] : 0;
  const xMax = paused && pausedXMax != null ? pausedXMax : Math.max(latest, windowS);
  return [xMax - windowS, xMax];
}

// ---------------------------------------------------------------- tooltip
function updateTooltip() {
  const tip = $("tooltip");
  if (!hover) { tip.hidden = true; return; }
  const k = nearestIndex(hover.x);
  if (k < 0) { tip.hidden = true; return; }
  const row = (color, name, val) =>
    `<div class="row"><span><i style="background:${color}"></i>${name}</span><strong>${val}</strong></div>`;
  tip.innerHTML =
    `<div class="t">${D.x[k].toFixed(1)} s</div>` +
    row(css("--s-force"), "Force", fmt(D.f[k], 1) + " N") +
    row(css("--s-target"), "Target", fmt(D.tgt[k], 1) + " N") +
    row(css("--s-emg"), "EMG", fmt(D.emgV[k], 3) + " V") +
    row(css("--s-ratio"), "Force/EMG", fmt(D.ratio[k], 1) + " N/V") +
    row("transparent", "On target", D.on[k] ? "Yes" : "No");
  tip.hidden = false;
  const r = tip.getBoundingClientRect();
  let left = hover.clientX + 14;
  if (left + r.width > window.innerWidth - 8) left = hover.clientX - r.width - 14;
  tip.style.left = left + "px";
  tip.style.top = Math.max(8, hover.clientY - r.height / 2) + "px";
}

for (const name in charts) {
  const c = charts[name].canvas;
  c.addEventListener("mousemove", (e) => {
    const g = charts[name].geom;
    if (!g) return;
    const rect = c.getBoundingClientRect();
    const px = e.clientX - rect.left;
    if (px < g.pad.l || px > g.pad.l + g.pw) { hover = null; }
    else hover = { x: g.xMin + ((px - g.pad.l) / g.pw) * (g.xMax - g.xMin), clientX: e.clientX, clientY: e.clientY };
    dirty = true;
  });
  c.addEventListener("mouseleave", () => { hover = null; dirty = true; });
}

// ---------------------------------------------------------------- tiles
function updateTiles() {
  const n = D.x.length;
  if (!n) return;
  const k = n - 1;
  $("v-force").textContent = fmt(D.f[k], 1);
  $("v-target").textContent = D.tgt[k] > 0 ? fmt(D.tgt[k], 1) : "–";
  $("v-emg").textContent = fmt(D.emgV[k], 3);
  $("v-ratio").textContent = fmt(D.ratio[k], 1);

  let holdS = 0;
  if (D.on[k]) {
    let j = k;
    while (j > 0 && D.on[j - 1] && D.x[j] - D.x[j - 1] <= GAP_S) j--;
    holdS = D.x[k] - D.x[j];
  }
  const tile = document.querySelector(".tile.hold");
  const done = !!D.done[k];
  tile.classList.toggle("done", done);
  $("v-hold").textContent = done ? "Done ✓" : holdS.toFixed(1);
  $("v-hold-unit").textContent = done ? "" : `s / ${cfg.hold_goal_s} s`;
  $("hold-bar").style.width = (done ? 100 : Math.min(100, (100 * holdS) / cfg.hold_goal_s)) + "%";
  $("v-holds").textContent = holdsCompleted ? `· ${holdsCompleted} completed` : "";

  if (calib) {
    const left = Math.max(0, calib.until - D.x[k]);
    $("calibrate").textContent = `Relax hand… ${left.toFixed(1)} s`;
  }
}

function updateLink(st) {
  const el = $("link");
  el.classList.remove("live", "searching", "lost");
  if (st.connected) {
    el.classList.add("live");
    el.textContent = `Live · ${st.esp_ip} · ${st.loss_pct}% packets lost`;
  } else if (st.received > 0) {
    el.classList.add("lost");
    el.textContent = "Connection lost: reconnecting…";
  } else {
    el.classList.add("searching");
    el.textContent = "Searching for GripGuru…";
  }
  const rec = $("record");
  rec.classList.toggle("on", st.recording);
  rec.textContent = st.recording ? `■ Stop recording (${st.record_count})` : "● Record CSV";
  rec.title = st.record_path ? "Last file: " + st.record_path : "";
}

// ---------------------------------------------------------------- loop
function frame() {
  if (dirty) {
    const [xMin, xMax] = viewRange();
    for (const name in charts) drawChart(charts[name], xMin, xMax);
    updateTiles();
    updateTooltip();
    dirty = false;
  }
  requestAnimationFrame(frame);
}

function connect() {
  const es = new EventSource("/events");
  es.onmessage = (ev) => {
    const msg = JSON.parse(ev.data);
    if (msg.status.generation !== generation) {
      if (generation !== null) resetData();
      generation = msg.status.generation;
    }
    for (const s of msg.samples) addSample(s);
    if (msg.samples.length) { trim(); dirty = true; }
    updateLink(msg.status);
  };
  es.onerror = () => {
    const el = $("link");
    el.classList.remove("live", "searching"); el.classList.add("lost");
    el.textContent = "Dashboard server stopped: is gripguru_live.py running?";
  };
}

// ---------------------------------------------------------------- controls
$("window").addEventListener("change", (e) => { windowS = +e.target.value; dirty = true; });
$("pause").addEventListener("click", (e) => {
  paused = !paused;
  pausedXMax = paused ? viewRange()[1] : null;
  e.target.textContent = paused ? "Resume" : "Pause";
  e.target.classList.toggle("on", paused);
  dirty = true;
});
$("clear").addEventListener("click", () => fetch("/api/clear", { method: "POST" }));
$("record").addEventListener("click", async () => {
  const on = $("record").classList.contains("on");
  const res = await fetch(on ? "/api/record/stop" : "/api/record/start", { method: "POST" });
  updateLink(await res.json());
});
$("thr").addEventListener("change", (e) => { thrV = Math.max(0, +e.target.value || 0); recomputeRatios(); });
$("smooth").addEventListener("change", (e) => { smoothS = Math.max(0, +e.target.value || 0); recomputeRatios(); });
$("calibrate").addEventListener("click", startCalibration);
$("baseline-clear").addEventListener("click", () => { baselineV = null; updateBaselineUI(); recomputeRatios(); });
window.addEventListener("resize", () => { dirty = true; });
matchMedia("(prefers-color-scheme: dark)").addEventListener("change", () => { dirty = true; });

fetch("/api/config").then((r) => r.json()).then((c) => {
  Object.assign(cfg, c);
  $("vref").textContent = cfg.emg_vref.toFixed(2);
}).finally(() => { connect(); requestAnimationFrame(frame); });
