//
// snow.js
//
// BMC64 - A bare metal Commodore emulator for Raspberry Pi
// Copyright (C) 2026 aminch <https://github.com/aminch>
//
// This program is free software: you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation, either version 3 of the License, or
// (at your option) any later version.
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License
// along with this program.  If not, see <https://www.gnu.org/licenses/>.
//
// Snow falling over the page from 19 to 31 December, by the browser's
// clock (the Pi has none of its own): near flakes big, bright and fast,
// far ones small and faint, the biggest as turning six-armed stars; gusts
// of wind now and then; a drift that builds up along the bottom; a Santa
// hat on the sidebar logo. A button in the corner turns it off ("Be the
// Grinch") and on again ("Ho ho ho!"); off is remembered until next year in
// this browser. Left out for anyone who asks for reduced motion.
//

const STOP_KEY = "bmc64.snowStopped";
const FLAKES = 80;
const STAR_RADIUS = 2.6;   // flakes this big or bigger are drawn as stars
const BIN_WIDTH = 6;       // the drift's resolution, in CSS pixels
const DRIFT_MAX = 24;      // how deep the drift can get, in CSS pixels

const HAT_SVG =
  '<svg viewBox="0 0 100 80" aria-hidden="true">' +
  '<path d="M16 62 C28 34 48 10 80 12 C72 24 68 42 76 62 Z" fill="#d62d2d"/>' +
  '<path d="M48 62 C54 40 62 22 80 12 C72 24 68 42 76 62 Z" fill="#a81f2a"/>' +
  '<rect x="8" y="54" width="78" height="17" rx="8.5" fill="#f4f4f4"/>' +
  '<circle cx="82" cy="12" r="9" fill="#f4f4f4"/>' +
  "</svg>";

function inSeason(now) {
  return now.getMonth() === 11 && now.getDate() >= 19;
}

export function initSnow() {
  const now = new Date();
  const year = String(now.getFullYear());
  if (!inSeason(now)) return;
  if (window.matchMedia("(prefers-reduced-motion: reduce)").matches) return;

  let stopped = false;
  try {
    stopped = localStorage.getItem(STOP_KEY) === year;
  } catch (e) {
    /* no storage: snow every visit */
  }

  const button = document.createElement("button");
  button.type = "button";
  button.className = "btn snow-toggle";
  // Both labels are in the button, one hidden, so it is the same size
  // either way.
  const grinch = document.createElement("span");
  grinch.textContent = "Be the Grinch";
  const hoHoHo = document.createElement("span");
  hoHoHo.textContent = "Ho ho ho!";
  button.append(grinch, hoHoHo);
  document.body.appendChild(button);

  let stopSnow = null;
  function show() {
    grinch.classList.toggle("off", !stopSnow);
    hoHoHo.classList.toggle("off", !!stopSnow);
    button.title = stopSnow ? "Stop the snow" : "Let it snow";
  }
  button.addEventListener("click", () => {
    if (stopSnow) {
      stopSnow();
      stopSnow = null;
    } else {
      stopSnow = startSnow();
    }
    try {
      if (stopSnow) localStorage.removeItem(STOP_KEY);
      else localStorage.setItem(STOP_KEY, year);
    } catch (e) {
      /* this visit only */
    }
    show();
  });

  if (!stopped) stopSnow = startSnow();
  show();
}

// Starts the snow and the hat; returns what stops them.
function startSnow() {
  const canvas = document.createElement("canvas");
  canvas.className = "snow";
  canvas.setAttribute("aria-hidden", "true");
  document.body.appendChild(canvas);
  const removeHat = addHat();

  const ctx = canvas.getContext("2d");
  let w = 0;
  let h = 0;
  let frame = 0;
  let drift = [];          // the drift's depth at each BIN_WIDTH step

  // Wind: now and then a gust picks up, blows a while, then dies down.
  let wind = 0;
  let windTarget = 0;
  let windFrames = 300 + Math.random() * 400;

  function resize() {
    const dpr = window.devicePixelRatio || 1;
    w = window.innerWidth;
    h = window.innerHeight;
    canvas.width = Math.round(w * dpr);
    canvas.height = Math.round(h * dpr);
    ctx.setTransform(dpr, 0, 0, dpr, 0, 0);
    // Keep the drift's shape across a resize.
    const old = drift;
    const bins = Math.ceil(w / BIN_WIDTH) + 1;
    drift = Array.from({ length: bins }, (_, i) =>
      old.length ? old[Math.min(old.length - 1, Math.floor((i * old.length) / bins))] : 0);
  }

  // Depth 0 is far away (small, faint, slow), 1 is close.
  function flake(top) {
    const depth = Math.random() ** 1.5;
    const r = 0.8 + depth * 3;
    return {
      x: Math.random() * w,
      y: top ? -10 : Math.random() * h,
      r,
      depth,
      speed: 0.25 + depth * 1.1 + Math.random() * 0.15,
      // Made once here, not on every frame: no garbage for the browser to
      // stop and collect.
      color: "rgba(255, 255, 255, " + (0.3 + depth * 0.6).toFixed(2) + ")",
      sway: Math.random() * Math.PI * 2,
      spin: Math.random() * Math.PI,
      spinSpeed: (Math.random() - 0.5) * 0.02,
    };
  }

  function driftAt(x) {
    const i = Math.max(0, Math.min(drift.length - 1, Math.round(x / BIN_WIDTH)));
    return drift[i];
  }

  // A flake landing heaps a little snow where it fell, spread to each side.
  function land(f) {
    const i = Math.round(f.x / BIN_WIDTH);
    const amount = 0.4 + f.depth * 0.8;
    for (let d = -2; d <= 2; d++) {
      const j = i + d;
      if (j < 0 || j >= drift.length) continue;
      drift[j] = Math.min(DRIFT_MAX, drift[j] + amount * (1 - Math.abs(d) * 0.35));
    }
  }

  function star(f) {
    const len = f.r * 2.2;
    ctx.save();
    ctx.translate(f.x, f.y);
    ctx.rotate(f.spin);
    ctx.strokeStyle = f.color;
    ctx.lineWidth = Math.max(1, f.r * 0.35);
    ctx.lineCap = "round";
    ctx.beginPath();
    for (let a = 0; a < 6; a++) {
      ctx.rotate(Math.PI / 3);
      ctx.moveTo(0, 0);
      ctx.lineTo(0, -len);
      // a small V on each arm
      ctx.moveTo(0, -len * 0.55);
      ctx.lineTo(len * 0.28, -len * 0.8);
      ctx.moveTo(0, -len * 0.55);
      ctx.lineTo(-len * 0.28, -len * 0.8);
    }
    ctx.stroke();
    ctx.restore();
  }

  function drawDrift() {
    ctx.fillStyle = "rgba(240, 244, 255, 0.92)";
    ctx.beginPath();
    ctx.moveTo(0, h);
    ctx.lineTo(0, h - drift[0]);
    for (let i = 1; i < drift.length; i++) {
      const x0 = (i - 1) * BIN_WIDTH;
      const x1 = i * BIN_WIDTH;
      ctx.quadraticCurveTo(x0, h - drift[i - 1], (x0 + x1) / 2, h - (drift[i - 1] + drift[i]) / 2);
    }
    ctx.lineTo(w, h);
    ctx.closePath();
    ctx.fill();
  }

  // `k` is how many 60 Hz frames have passed, so the snow moves at the same
  // speed on any screen, and a late frame moves it further instead of
  // freezing it.
  function step(k) {
    windFrames -= k;
    if (windFrames <= 0) {
      windTarget = windTarget ? 0 : (Math.random() - 0.5) * 3;
      windFrames = windTarget ? 120 + Math.random() * 180 : 400 + Math.random() * 500;
    }
    wind += (windTarget - wind) * (1 - 0.99 ** k);

    for (const f of flakes) {
      f.y += f.speed * k;
      f.sway += 0.01 * k;
      f.spin += f.spinSpeed * k;
      // Near flakes are pushed further by the wind.
      f.x += (Math.sin(f.sway) * 0.4 + wind * (0.4 + f.depth)) * k;
      if (f.x < -10) f.x += w + 20;
      else if (f.x > w + 10) f.x -= w + 20;
      if (f.y >= h - driftAt(f.x)) {
        land(f);
        Object.assign(f, flake(true));
      }
    }
  }

  let last = 0;
  function draw(time) {
    // At most 100 ms at a time: after a long stall (or a hidden tab) the
    // snow carries on from where it was instead of leaping ahead.
    const ms = last ? Math.min(100, time - last) : 1000 / 60;
    last = time;
    step(ms / (1000 / 60));
    ctx.clearRect(0, 0, w, h);
    // Far to near, so near flakes pass in front.
    for (const f of flakes) {
      if (f.r >= STAR_RADIUS) {
        star(f);
      } else {
        ctx.fillStyle = f.color;
        ctx.beginPath();
        ctx.arc(f.x, f.y, f.r, 0, Math.PI * 2);
        ctx.fill();
      }
    }
    drawDrift();
    frame = requestAnimationFrame(draw);
  }

  resize();
  const flakes = Array.from({ length: FLAKES }, () => flake(false))
    .sort((a, b) => a.depth - b.depth);
  window.addEventListener("resize", resize);
  // Browsers already pause animation frames in hidden tabs.
  frame = requestAnimationFrame(draw);

  return () => {
    cancelAnimationFrame(frame);
    window.removeEventListener("resize", resize);
    canvas.remove();
    removeHat();
  };
}

// Puts a Santa hat on the sidebar logo; returns what takes it off again.
function addHat() {
  const logo = document.querySelector(".sidebar-mark");
  if (!logo) return () => {};
  const wrap = document.createElement("div");
  wrap.className = "mark-wrap";
  const hat = document.createElement("span");
  hat.className = "santa-hat";
  hat.innerHTML = HAT_SVG;
  logo.replaceWith(wrap);
  wrap.append(logo, hat);
  return () => wrap.replaceWith(logo);
}
