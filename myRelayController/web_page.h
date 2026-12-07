// ============================================================
//  The setup website: one page with HTML, style and JavaScript.
//  You do not need to edit this file. To give the relays your own
//  names on the page, change the NAMES line below.
// ============================================================
#pragma once

#include <Arduino.h>

static const char WEB_PAGE[] PROGMEM = R"rawpage(<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Relay Controller</title>
<style>
:root{--bg:#f2f4f7;--card:#fff;--ink:#101828;--muted:#667085;--line:#e4e7ec;--blue:#1d4ed8;--green:#15803d;--red:#b42318;--warn:#b54708}
*{box-sizing:border-box}
body{margin:0;background:var(--bg);color:var(--ink);font:16px/1.4 system-ui,-apple-system,"Segoe UI",Roboto,sans-serif}
main{max-width:460px;margin:0 auto;padding:16px 14px 28px}
h1{font-size:22px;margin:4px 2px 14px}
h2{font-size:17px;margin:0}
.card{background:var(--card);border:1px solid var(--line);border-radius:14px;padding:14px;margin-bottom:12px}
.row{display:flex;justify-content:space-between;align-items:baseline;gap:8px}
.label{color:var(--muted);font-size:13px}
.big{font-size:24px;font-variant-numeric:tabular-nums}
.bar{height:6px;background:var(--line);border-radius:3px;margin-top:10px;overflow:hidden}
.bar div{height:100%;width:0;background:var(--blue);transition:width .25s linear}
.note{margin:10px 0 0;font-size:14px;color:var(--warn)}
.head{display:flex;justify-content:space-between;align-items:center;margin-bottom:10px}
.switch{min-width:68px;padding:7px 12px;border-radius:999px;border:1px solid #d0d5dd;background:#f9fafb;color:var(--muted);font:inherit;font-weight:700}
.switch.on{background:var(--green);border-color:var(--green);color:#fff}
.times{display:grid;grid-template-columns:1fr 1fr;gap:14px}
.times .label{display:block;margin-bottom:4px}
.hm{display:flex;align-items:center;gap:4px}
.hm input{width:100%;min-width:0;padding:10px 4px;font:inherit;font-size:18px;text-align:center;border:1px solid #d0d5dd;border-radius:8px;background:#fff;color:var(--ink);font-variant-numeric:tabular-nums;-moz-appearance:textfield;appearance:textfield}
.hm input::-webkit-outer-spin-button,.hm input::-webkit-inner-spin-button{-webkit-appearance:none;margin:0}
.hm input:focus{outline:2px solid var(--blue);outline-offset:0;border-color:var(--blue)}
.hm input.bad{border-color:var(--red);background:#fef3f2}
.hint{font-size:13px;color:var(--muted);margin:2px 2px 14px}
#done{width:100%;padding:14px;font:inherit;font-size:18px;font-weight:700;border:0;border-radius:12px;background:var(--blue);color:#fff}
button:disabled,input:disabled{opacity:.5}
#msg{min-height:1.4em;margin:12px 2px 0;font-weight:600}
#msg.bad{color:var(--red)}
#msg.good{color:var(--green)}
</style>
</head>
<body>
<main>
<h1>Relay Controller</h1>

<section class="card">
  <div class="row"><span class="label">ESP32 time</span><span class="label">Setup closes in</span></div>
  <div class="row"><b class="big" id="clock">--:--:--</b><b class="big"><span id="left">--</span> s</b></div>
  <div class="bar"><div id="fill"></div></div>
  <p class="note" id="note" hidden></p>
</section>

<form id="form" novalidate>
  <div id="relays"></div>
  <p class="hint">24-hour time: hour 0&ndash;23, minute 0&ndash;59.<br>
    ON later than OFF runs over midnight, e.g. ON 22:00, OFF 06:00.<br>
    Same ON and OFF time = no timer for that relay (button only).</p>
  <button id="done" type="submit">Done</button>
  <p id="msg" role="status"></p>
</form>
<noscript>This page needs JavaScript.</noscript>
</main>

<script>
const NAMES = ["Relay 1", "Relay 2", "Relay 3", "Relay 4"];
const BOXES = [  // [box name, words for messages, highest number, placeholder]
  ["on_h", "ON-Time hour", 23, "hr"], ["on_m", "ON-Time minute", 59, "min"],
  ["off_h", "OFF-Time hour", 23, "hr"], ["off_m", "OFF-Time minute", 59, "min"]];

const $ = id => document.getElementById(id);
let filled = false, locked = false, deadline = 0, total = 1, failures = 0;

// ---- Build the four relay cards --------------------------------
function box(r, b) {
  return `<input id="r${r}_${b[0]}" type="number" inputmode="numeric" min="0" max="${b[2]}"
    step="1" placeholder="${b[3]}" required data-max="${b[2]}" aria-label="${NAMES[r - 1]} ${b[1]}">`;
}
$("relays").innerHTML = NAMES.map((name, i) => {
  const r = i + 1;
  return `<section class="card">
    <div class="head"><h2>${name}</h2>
      <button type="button" class="switch" id="sw${r}" aria-pressed="false">OFF</button></div>
    <div class="times">
      <div><span class="label">ON-Time</span>
        <div class="hm">${box(r, BOXES[0])}<b>:</b>${box(r, BOXES[1])}</div></div>
      <div><span class="label">OFF-Time</span>
        <div class="hm">${box(r, BOXES[2])}<b>:</b>${box(r, BOXES[3])}</div></div>
    </div></section>`;
}).join("");

const inputs = [...document.querySelectorAll("#relays input")];
NAMES.forEach((name, i) => { $("sw" + (i + 1)).onclick = () => toggle(i + 1); });

// ---- Checking the boxes: whole numbers 0-23 and 0-59 only --------
function check(el) {
  const v = el.value.trim();
  const ok = /^\d{1,2}$/.test(v) && Number(v) <= Number(el.dataset.max);
  el.classList.toggle("bad", !ok);
  return ok;
}
inputs.forEach(el => el.addEventListener("input", () => {
  if (!el.classList.contains("bad")) return;
  check(el);                                   // red goes away once it is right
  if (!document.querySelector("#relays input.bad")) say("");
}));

function say(text, kind) { $("msg").textContent = text; $("msg").className = kind || ""; }

function lock(text, kind) {
  if (locked) return;
  locked = true;
  document.querySelectorAll("input, button").forEach(el => { el.disabled = true; });
  say(text, kind);
  $("msg").scrollIntoView({block: "nearest"});
}

// ---- Done -----------------------------------------------------
$("form").addEventListener("submit", async e => {
  e.preventDefault();
  if (locked) return;
  const wrong = inputs.filter(el => !check(el));
  if (wrong.length) {
    const el = wrong[0], what = el.getAttribute("aria-label");
    const empty = el.value.trim() === "" && !el.validity.badInput;
    say(empty ? `Fill in every box. Empty: ${what}.`
      : `${what} must be a whole number from 0 to ${el.dataset.max}.`, "bad");
    el.focus();
    return;
  }
  const body = new URLSearchParams();
  inputs.forEach(el => body.append(el.id, String(Number(el.value))));
  $("done").disabled = true;
  say("Saving...");
  let answer;
  try {
    answer = await (await fetch("/save", {method: "POST", body})).json();
  } catch (err) {
    answer = {ok: false, error: "no connection to the ESP32"};
  }
  if (answer.ok) {
    lock("Saved! The relays now follow these times. The ESP32 switches its WiFi off now.", "good");
  } else {
    $("done").disabled = false;
    say("Not saved: " + answer.error, "bad");
  }
});

// ---- Toggle buttons -------------------------------------------
async function toggle(r) {
  if (locked) return;
  try {
    show(await (await fetch("/toggle", {method: "POST", body: new URLSearchParams({relay: r})})).json());
  } catch (err) {
    say("No connection to the ESP32.", "bad");
  }
}

// ---- Live status from the ESP32 --------------------------------
function clockNote(s) {
  if (s.clock === "unknown") return `Getting the time from the internet. Without internet the clock starts at ${s.start}.`;
  if (s.clock === "no-internet") return `No internet: the clock started at ${s.start} when the ESP32 was switched on.`;
  const [h, m] = s.time.split(":").map(Number), d = new Date();
  let diff = Math.abs(h * 60 + m - (d.getHours() * 60 + d.getMinutes()));
  diff = Math.min(diff, 1440 - diff);
  return diff > 2 ? "The ESP32 time is not the same as this phone's. Check TIME_ZONE in config.h." : "";
}

let last = null;
function show(s) {
  last = s;
  total = s.total;
  deadline = Date.now() + s.left * 1000;
  $("clock").textContent = s.time || "--:--:--";
  s.relays.forEach((x, i) => {
    const b = $("sw" + (i + 1));
    b.textContent = x.on ? "ON" : "OFF";
    b.classList.toggle("on", x.on);
    b.setAttribute("aria-pressed", String(x.on));
  });
  if (!filled) {  // put the saved times into the boxes, once
    filled = true;
    if (s.hasTimes) s.relays.forEach((x, i) => BOXES.forEach((b, k) => {
      $(`r${i + 1}_${b[0]}`).value = String(x.times[k]).padStart(2, "0");
    }));
  }
  tick();
}

function tick() {
  const note = failures >= 3 ? "No connection to the ESP32. Trying again..."
             : last ? clockNote(last) : "";
  $("note").textContent = note;
  $("note").hidden = !note;
  if (!deadline || locked) return;
  const left = Math.max(0, Math.ceil((deadline - Date.now()) / 1000));
  $("left").textContent = left;
  $("fill").style.width = (100 * (total - left) / total) + "%";
  if (left === 0) lock("Setup time is over and the ESP32's WiFi is off. " +
                       "Switch the ESP32 off and on again to change the times.");
}

async function poll() {
  if (locked) return;
  try {
    show(await (await fetch("/state", {cache: "no-store"})).json());
    failures = 0;
  } catch (err) {
    failures++;  // the phone may be reconnecting; keep trying
    tick();
  }
  setTimeout(poll, 1000);
}
setInterval(tick, 250);
poll();
</script>
</body>
</html>
)rawpage";
