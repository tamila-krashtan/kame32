#pragma once

constexpr char ServoPageHead[] = R"HTML(<!doctype html>
<html lang="en"><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1">
<title>Kame32 Servo Control</title>
<style>
*{box-sizing:border-box}body{margin:0;background:#eef3ef;color:#182823;font:16px system-ui,sans-serif}
main{max-width:32rem;margin:auto;padding:1.25rem}h1{font-size:1.6rem;margin:.3rem 0 1rem}
button{width:100%;padding:.8rem;border:0;border-radius:.5rem;background:#962b34;color:white;font:inherit;font-weight:700}
section{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:.75rem}
fieldset{min-width:0;margin:0;padding:.15rem .65rem .35rem;border:1px solid #d4ded7;border-radius:.65rem;background:white}
legend{padding:0 .25rem;font-weight:700}
label{display:block;padding:.65rem 0;border-bottom:1px solid #e1e8e3}
label:last-child{border:0}output{float:right;font-variant-numeric:tabular-nums}input{display:block;width:100%;margin:.45rem 0 0;accent-color:#23654e}
nav{margin-bottom:1rem}a{color:#23654e}
.bounds{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:.4rem}
.bounds label{border:0;padding:.25rem 0 .65rem}.bounds input{font:inherit}
#save{background:#23654e;margin-top:1rem}
.wide{grid-column:1/-1}.check{display:flex;align-items:center;gap:.4rem;padding-top:1.4rem}
.check input{width:auto;margin:0}.actions{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:.5rem;margin-top:.5rem}
.actions button{background:#55615b}
.gaits{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:.5rem;margin:.75rem 0}
.gaits button{background:#23654e}
.gaits button[aria-pressed=true]{background:#e0a526;color:#182823;box-shadow:inset 0 0 0 3px #182823}
#battery{font-weight:700;font-variant-numeric:tabular-nums}#battery.low{color:#962b34}
@media(max-width:420px){.bounds{grid-template-columns:1fr;gap:0}}
</style><main>
)HTML";

constexpr char ServoPageStart[] = R"HTML(<h1>Kame32 Servo Control</h1>
<nav><a href="/limits">Servo limits</a> · <a href="/tune">Gait tuning</a></nav><p id="battery" aria-live="polite">Battery: …</p><button id="stop">STOP · Release servos</button>
<div class="gaits"><button data-gait="home">Home</button><button data-gait="walk">Walk</button>
<button data-gait="left">Turn left</button><button data-gait="right">Turn right</button>
<button data-gait="jump">Jump</button><button data-gait="wave">Wave</button></div>
<p id="status" aria-live="polite">Move a slider to set its pulse width.</p><section>
)HTML";

constexpr char LimitsPageStart[] = R"HTML(<h1>Servo limits</h1>
<nav><a href="/">Back to servo control</a></nav>
<p>Set each servo’s minimum and maximum pulse width in µs.</p>
<form id="limits"><section>
)HTML";

constexpr char TunePageStart[] = R"HTML(<h1>Gait tuning</h1>
<nav><a href="/">Back to servo control</a></nav>
<p>Trim shifts a servo's centre (about 11 µs per degree). Reverse flips its direction in gaits.
Walk values are degrees from centre. Saved settings apply to running gaits immediately.</p>
<form id="tune"><section>
)HTML";

constexpr char TunePageEnd[] = R"HTML(</section><button id="save">Save settings</button>
<div class="actions"><button type="button" id="home">Home pose</button>
<button type="button" id="reset">Restore defaults</button></div>
<p id="status" role="status"></p></form></main><script>
const form = document.querySelector('#tune');
const status = document.querySelector('#status');
const buttons = form.querySelectorAll('button');
async function post(path, body) {
  buttons.forEach(b => b.disabled = true);
  try {
    const response = await fetch(path, {method: 'POST', headers: {'X-Kame32-Control': '1'}, body});
    return response;
  } finally {
    buttons.forEach(b => b.disabled = false);
  }
}
form.addEventListener('submit', async event => {
  event.preventDefault();
  status.textContent = 'Saving…';
  try {
    const response = await post('/tune', new URLSearchParams(new FormData(form)));
    status.textContent = await response.text();
  } catch {
    status.textContent = 'Connection lost. Reload this page to check the saved settings.';
  }
});
document.querySelector('#home').onclick = async () => {
  try {
    const response = await post('/gait', 'home');
    status.textContent = response.ok ? 'Moving to home pose. Outputs release after 2 s.' : 'Home failed.';
  } catch { status.textContent = 'Connection lost.'; }
};
document.querySelector('#reset').onclick = async () => {
  if (!confirm('Restore default trims and walk settings?')) return;
  try {
    const response = await post('/tune', 'reset=1');
    if (response.ok) location.reload(); else status.textContent = await response.text();
  } catch { status.textContent = 'Connection lost.'; }
};
</script></html>)HTML";

constexpr char LimitsPageEnd[] = R"HTML(</section><button id="save">Save limits</button>
<p id="status" role="status"></p></form></main><script>
const form = document.querySelector('#limits');
const save = document.querySelector('#save');
const status = document.querySelector('#status');
form.addEventListener('submit', async event => {
  event.preventDefault();
  save.disabled = true;
  status.textContent = 'Saving…';
  try {
    const response = await fetch('/limits', {
      method: 'POST', headers: {'X-Kame32-Control': '1'},
      body: new URLSearchParams(new FormData(form))
    });
    status.textContent = await response.text();
  } catch {
    status.textContent = 'Connection lost. Reload this page to check the saved limits.';
  } finally {
    save.disabled = false;
  }
});
</script></html>)HTML";

constexpr char ServoPageEnd[] = R"HTML(</section></main><script>
const pending = new Map();
const status = document.querySelector('#status');
let busy = false, holding = false, stopPending = false, gaitPending = null;
// Walk and turns run until stopped: highlight the running one; pressing it again goes Home.
const gaitButtons = document.querySelectorAll('button[data-gait]');
const continuousGaits = ['walk', 'left', 'right'];
let activeGait = null, gaitChangedAt = 0;
function showGait(gait) {
  activeGait = continuousGaits.includes(gait) ? gait : null;
  gaitButtons.forEach(b => b.setAttribute('aria-pressed', b.dataset.gait === activeGait));
}
showGait(null);

async function send(path, body = '') {
  const response = await fetch(path, {method: 'POST', headers: {'X-Kame32-Control': '1'},
    body, signal: AbortSignal.timeout(1500)});
  if (!response.ok) throw Error();
}

async function flush() {
  if (busy) return;
  busy = true;
  try {
    while (stopPending || gaitPending || pending.size) {
      if (stopPending) {
        stopPending = false;
        holding = false;
        await send('/stop');
        status.textContent = 'Stop sent.';
      } else if (gaitPending) {
        const gait = gaitPending;
        gaitPending = null;
        await send('/gait', gait);
        holding = true;
        status.textContent = gait === 'home' ? 'Moving to home pose.'
          : `Gait: ${gait}. Press it again to stop. Sliders do not follow gait positions.`;
      } else {
        const [channel, {pulse, location}] = pending.entries().next().value;
        pending.delete(channel);
        await send('/servo', `${channel} ${pulse}`);
        holding = true;
        status.textContent = `Sent ${pulse} µs to ${location}.`;
      }
    }
  } catch {
    holding = false;
    pending.clear();
    gaitPending = null;
    showGait(null);
    status.textContent = 'Command failed. Check the Wi-Fi connection and try again.';
  } finally {
    busy = false;
    if (stopPending || gaitPending || pending.size) flush();
  }
}

document.querySelectorAll('input[data-channel]').forEach(slider => slider.addEventListener('input', () => {
  slider.previousElementSibling.value = `${slider.value} µs`;
  pending.set(slider.dataset.channel, {pulse: slider.value, location: slider.dataset.location});
  gaitPending = null;
  showGait(null); // a slider move ends the gait on the robot
  flush();
}));
document.querySelector('#stop').onclick = () => {
  pending.clear();
  gaitPending = null;
  showGait(null);
  stopPending = true;
  flush();
};
gaitButtons.forEach(button => button.onclick = () => {
  pending.clear();
  const gait = button.dataset.gait === activeGait ? 'home' : button.dataset.gait;
  gaitPending = gait;
  gaitChangedAt = Date.now();
  showGait(gait);
  flush();
});
const battery = document.querySelector('#battery');
// Typical resting Li-ion/LiPo cell voltage (mV) vs charge (%); interpolated.
const chargeTable = [[4200,100],[4150,95],[4110,90],[4080,85],[4020,80],[3980,75],[3950,70],
  [3910,65],[3870,60],[3850,55],[3840,50],[3820,45],[3800,40],[3790,35],[3770,30],[3750,25],
  [3730,20],[3710,15],[3690,10],[3610,5],[3270,0]];
function chargePercent(cellMv) {
  if (cellMv >= chargeTable[0][0]) return 100;
  for (let i = 1; i < chargeTable.length; i++) {
    const [mv, pct] = chargeTable[i], [mvHi, pctHi] = chargeTable[i - 1];
    if (cellMv >= mv) return Math.round(pct + (pctHi - pct) * (cellMv - mv) / (mvHi - mv));
  }
  return 0;
}
async function updateBattery() {
  try {
    const response = await fetch('/status', {cache: 'no-store', signal: AbortSignal.timeout(1500)});
    const state = await response.json();
    const low = state.batteryMv !== undefined && state.batteryMv < state.lowMv;
    battery.textContent = state.batteryMv !== undefined
      ? `Battery: ${(state.batteryMv / 1000).toFixed(2)} V · ~${chargePercent(state.batteryMv / state.cells)}%` +
        `${low ? ' · low, charge soon' : ''}`
      : `Battery: ${state.battery === 'disabled' ? 'not measured' : 'reading unavailable'}`;
    battery.classList.toggle('low', low);
    // Follow the robot's gait (it may have timed out or been changed over BLE), but not
    // right after a local press, whose command may not have reached the robot yet.
    if (!gaitPending && Date.now() - gaitChangedAt > 2000) showGait(state.gait);
  } catch {
    battery.textContent = 'Battery: no connection';
    battery.classList.remove('low');
  }
}
updateBattery();
setInterval(updateBattery, 3000);
document.addEventListener('visibilitychange', () => { if (!document.hidden) updateBattery(); });
setInterval(async () => {
  if (!holding || busy || document.hidden) return;
  busy = true;
  try { await send('/hold'); }
  catch { holding = false; showGait(null); }
  finally { busy = false; flush(); }
}, 500);

</script></html>)HTML";
