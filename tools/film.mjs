// film.mjs – plays a list of presses into the Vibe and films it: display, stage and sound exactly as the .wasm makes them.
//   node tools/film.mjs build/dfd-acid-engine-2.wasm tools/film.json build/v   -> screen.mkv, stage.mkv, audio.f32
import fs from 'fs'; import { spawn } from 'child_process';
const [, , file, script, out] = process.argv, S = JSON.parse(fs.readFileSync(script)), files = new Map(); let I;
if (fs.existsSync(`${out}/start`)) for (const n of fs.readdirSync(`${out}/start`)) files.set(n, fs.readFileSync(`${out}/start/${n}`));   // the state it wakes up with (tools/lines.py)
I = new WebAssembly.Instance(new WebAssembly.Module(fs.readFileSync(file)), { env: { vibe_host_log() {}, vibe_host_request() {}, vibe_host_store(op, np, nl, dp, len) { const m = I.exports.memory.buffer, n = Buffer.from(m, np, nl).toString(), f = files.get(n); if (op === 0) { if (!f) return -1; const k = Math.min(len, f.length); new Uint8Array(m, dp, k).set(f.subarray(0, k)); return k; } if (op === 1) { files.set(n, Buffer.from(new Uint8Array(m, dp, len))); return 0; } if (op === 2) return f ? f.length : -1; return -1; } } });
const e = I.exports; e.vibe_wasm_init(48000);
const enc = (n, w, h) => spawn('ffmpeg', ['-v', 'error', '-y', '-f', 'rawvideo', '-pix_fmt', 'rgb565le', '-s', `${w}x${h}`, '-r', '30', '-i', '-', '-c:v', 'ffv1', '-pix_fmt', 'bgr0', `${out}/${n}.mkv`], { stdio: ['pipe', 'inherit', 'inherit'] });
const a = enc('screen', 480, 320), b = enc('stage', 960, 540), ev = S.events.slice().sort((x, y) => x[0] - y[0]), snd = fs.openSync(`${out}/audio.f32`, 'w');
const w = (p, d) => new Promise((r) => (p.stdin.write(d) ? r() : p.stdin.once('drain', r)));
let done = 0; const N = Math.round(S.seconds * 30);
for (let f = 0; f < N; f++) {
  const until = (f + 1) * 1600;                       // 48000 / 30
  while (done < until) { const n = Math.min(128, until - done), t = done / 48000; while (ev.length && ev[0][0] <= t) { const x = ev.shift(); e.vibe_wasm_event(x[1], x[2], x[3], x[4], x[5] || 0); } e.vibe_wasm_audio(n, 0); const io = new Float32Array(e.memory.buffer, e.vibe_wasm_io(), 768), o = new Float32Array(n * 2); for (let i = 0; i < n; i++) { o[i * 2] = io[256 + i]; o[i * 2 + 1] = io[512 + i]; } fs.writeSync(snd, Buffer.from(o.buffer)); done += n; }
  await w(a, Buffer.from(new Uint8Array(e.memory.buffer, e.vibe_wasm_draw(), 480 * 320 * 2))); await w(b, Buffer.from(new Uint8Array(e.memory.buffer, e.vibe_wasm_stage_draw(), 960 * 540 * 2)));
}
a.stdin.end(); b.stdin.end(); if (S.keep) for (const [n, d] of files) fs.writeFileSync(`${S.keep}/${n}`, d);
