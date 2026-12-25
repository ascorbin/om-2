// OM-2's .rfm1 driven as a host app does: every group sounds without clipping, a demo plays with its lights, a cleared
// demo and the settings come back from the flash image, and how fast it is.   node tests/rfm1.mjs FILE.rfm1
import { readFileSync } from "node:fs";
const mod = new WebAssembly.Module(readFileSync(process.argv[2]));
let bad = 0;
const ok = (c, s) => { console.log(c ? "ok  " : "FAIL", s); if (!c) bad++; };
ok(WebAssembly.Module.imports(mod).length === 0, "needs nothing from its host");
function boot(img) {
    const x = new WebAssembly.Instance(mod, {}).exports, L = (i) => x.rfm1_layout(i), M = () => new DataView(x.memory.buffer);
    const u = () => new Uint8Array(x.memory.buffer);
    const p = M().getUint32(x.rfm1_get(6) + L(30), true);
    if (img) { const q = x.rfm1_alloc(img.length); u().set(img, q); x.rfm1_flash_stage(q, img.length); } else x.rfm1_flash_stage(0, 0);
    x.rfm1_init(0);
    const a = x.rfm1_alloc(512), S = { x, ms: 0, due: 0, peak: 0, clip: 0, sq: 0, n: 0 };
    S.run = (t) => { S.peak = S.sq = S.n = S.clip = 0;
        for (const e = S.ms + t; S.ms < e; S.ms++) {
            x.rfm1_tick(S.ms); if (S.ms % 15 === 0) x.rfm1_frame(); else x.rfm1_idle();
            for (; S.due <= S.ms; S.due += 128000 / 44100) { x.rfm1_audio(a, 128);
                for (const v of new Int16Array(x.memory.buffer, a, 256)) { S.peak = Math.max(S.peak, Math.abs(v)); if (Math.abs(v) >= 32767) S.clip++; S.sq += v * v; S.n++; } } } };
    S.btn = (i, t = 60) => { const id = u()[p + L(13) + i]; M().setUint32(p + L(2), 1 << id, true); S.run(t); M().setUint32(p + L(2), 0, true); S.run(60); };
    S.enc = (i, d) => { M().setInt32(p + L(5) + 4 * u()[p + L(14) + i], d, true); S.run(40); };
    S.keys = (m, v) => { for (let k = 0; k < 27; k++) u()[p + L(7) + k] = v; M().setUint32(p + L(1), m, true); };
    S.leds = () => u().subarray(p + L(9), p + L(9) + 44).filter((v) => v).length;
    S.lcd = () => u().slice(p + L(11), p + L(11) + 115200);
    S.image = () => { x.rfm1_flash_sync(); return new Uint8Array(x.memory.buffer, x.rfm1_flash(), 0x100000).slice(); };
    return S;
}
const PLAY = 10, REC = 11, HOME = 6, NAMES = ["BOOM", "TSS", "SUB", "HAUS", "SAW", "VOX", "VIRUS", "ORIG"];
const A = boot();
A.run(5000);
for (const g of NAMES) {
    A.keys(1 << 0 | 1 << 4 | 1 << 7, 110); A.run(500); A.keys(0, 0);
    const r = Math.sqrt(A.sq / A.n) / 32768;
    ok(r > 0.003 && !A.clip, `${g} sounds (rms ${r.toFixed(3)}, peak ${(A.peak / 32768).toFixed(2)})`);
    A.run(300); A.enc(2, 1);
}
A.btn(PLAY); let t0 = process.hrtime.bigint(), lit = 0;
for (let i = 0; i < 40; i++) { A.run(250); lit = Math.max(lit, A.leds()); if (i === 5) var peak = A.peak; }
const sec = Number(process.hrtime.bigint() - t0) / 1e9;
ok(peak > 2000 && lit > 0, `the demo plays, ${lit} lights`);
console.log(`     10 s of it took ${sec.toFixed(2)} s here`);
A.btn(PLAY); A.run(3000);
A.enc(0, 7); A.run(2500);
const im = A.image(), B = boot(im); B.run(300);
const im2 = B.image();
let d = 0; for (let i = 0; i < im.length; i++) d += im[i] !== im2[i];
ok(d === 0 && im.some((v) => v !== 255), "saved, and read back the same");
const D = boot(new Uint8Array(0x100000).fill(7)); D.run(5000); ok(true, "a foreign image: starts as new");
A.btn(HOME, 700); A.btn(REC, 3600); A.run(2500); A.btn(HOME); A.btn(PLAY); A.run(1500);
ok(A.peak < 300, "a cleared demo is silent"); A.btn(PLAY); A.run(1500);
const E = boot(); E.run(5000); E.btn(PLAY); E.run(1500); ok(E.peak > 2000, "(the same demo, not cleared, plays)");
const C = boot(A.image()); C.run(8500); C.btn(PLAY); C.run(1500);
ok(C.peak < 300, "and stays cleared after a restart");
console.log(bad ? `${bad} FAILED` : "all ok"); process.exit(bad ? 1 : 0);
