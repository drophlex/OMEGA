// OMEGA — mix-bus / mastering engine, browser edition. Polaris Sound Lab.
// A line-for-line port of Source/Engine.h (the plug-in's engine): the same filters, constants, stages and order.
// Stereo only (the plug-in also does surround). The oversampler is a half-band FIR (the plug-in uses JUCE's
// polyphase IIR half-band): the same job, a slightly different filter shape.
'use strict';
const OM = (() => {
const kPi = Math.PI;
const dbToGain = db => Math.pow(10, db * 0.05);
const gainToDb = g => 20 * Math.log10(Math.max(g, 1e-9));
const sat01 = x => x < 0 ? 0 : (x > 1 ? 1 : x);
const clamp = (lo, hi, v) => v < lo ? lo : (v > hi ? hi : v);

class Biquad {
  constructor() { this.b0 = 1; this.b1 = 0; this.b2 = 0; this.a1 = 0; this.a2 = 0; this.z1 = 0; this.z2 = 0; }
  process(x) { const y = this.b0 * x + this.z1; this.z1 = this.b1 * x - this.a1 * y + this.z2; this.z2 = this.b2 * x - this.a2 * y; return y; }
  clear() { this.z1 = this.z2 = 0; }
  set(nb0, nb1, nb2, na0, na1, na2) { const i = 1 / na0; this.b0 = nb0 * i; this.b1 = nb1 * i; this.b2 = nb2 * i; this.a1 = na1 * i; this.a2 = na2 * i; }
  static fc(sr, f) { return clamp(10, sr * 0.45, f); }
  lowpass(sr, f, q = 0.7071) { f = Biquad.fc(sr, f); const w = 2 * kPi * f / sr, c = Math.cos(w), al = Math.sin(w) / (2 * q); this.set((1 - c) / 2, 1 - c, (1 - c) / 2, 1 + al, -2 * c, 1 - al); }
  highpass(sr, f, q = 0.7071) { f = Biquad.fc(sr, f); const w = 2 * kPi * f / sr, c = Math.cos(w), al = Math.sin(w) / (2 * q); this.set((1 + c) / 2, -(1 + c), (1 + c) / 2, 1 + al, -2 * c, 1 - al); }
  bandpass(sr, f, q) { f = Biquad.fc(sr, f); const w = 2 * kPi * f / sr, c = Math.cos(w), al = Math.sin(w) / (2 * q); this.set(al, 0, -al, 1 + al, -2 * c, 1 - al); }
  peak(sr, f, q, db) {
    f = Biquad.fc(sr, f); const A = Math.pow(10, db / 40), w = 2 * kPi * f / sr, c = Math.cos(w), al = Math.sin(w) / (2 * q);
    this.set(1 + al * A, -2 * c, 1 - al * A, 1 + al / A, -2 * c, 1 - al / A);
  }
  lowShelf(sr, f, db, S = 0.8) {
    f = Biquad.fc(sr, f); const A = Math.pow(10, db / 40), w = 2 * kPi * f / sr, c = Math.cos(w), s = Math.sin(w);
    const al = s / 2 * Math.sqrt((A + 1 / A) * (1 / S - 1) + 2), sa = 2 * Math.sqrt(A) * al;
    this.set(A * ((A + 1) - (A - 1) * c + sa), 2 * A * ((A - 1) - (A + 1) * c), A * ((A + 1) - (A - 1) * c - sa), (A + 1) + (A - 1) * c + sa, -2 * ((A - 1) + (A + 1) * c), (A + 1) + (A - 1) * c - sa);
  }
  highShelf(sr, f, db, S = 0.8) {
    f = Biquad.fc(sr, f); const A = Math.pow(10, db / 40), w = 2 * kPi * f / sr, c = Math.cos(w), s = Math.sin(w);
    const al = s / 2 * Math.sqrt((A + 1 / A) * (1 / S - 1) + 2), sa = 2 * Math.sqrt(A) * al;
    this.set(A * ((A + 1) + (A - 1) * c + sa), -2 * A * ((A - 1) + (A + 1) * c), A * ((A + 1) + (A - 1) * c - sa), (A + 1) - (A - 1) * c + sa, 2 * ((A - 1) - (A + 1) * c), (A + 1) - (A - 1) * c - sa);
  }
}

// Linkwitz–Riley 4th order (two cascaded Butterworth): LP + HP sum flat in magnitude
class LR4 {
  constructor() { this.lp1 = new Biquad(); this.lp2 = new Biquad(); this.hp1 = new Biquad(); this.hp2 = new Biquad(); this.lo = 0; this.hi = 0; }
  set(sr, f) { this.lp1.lowpass(sr, f); this.lp2.lowpass(sr, f); this.hp1.highpass(sr, f); this.hp2.highpass(sr, f); }
  clear() { this.lp1.clear(); this.lp2.clear(); this.hp1.clear(); this.hp2.clear(); }
  split(x) { this.lo = this.lp2.process(this.lp1.process(x)); this.hi = this.hp2.process(this.hp1.process(x)); }
}

// Universes (character presets): low, mid, high, air, glue, attackMs, releaseMs, punch, harmonics, width, clip, tame
const U = (en, es, tagEn, tagEs, low, mid, high, air, glue, attackMs, releaseMs, punch, harmonics, width, clip, tame, colour) =>
  ({ en, es, tagEn, tagEs, low, mid, high, air, glue, attackMs, releaseMs, punch, harmonics, width, clip, tame, colour });
const kUniverses = [
  U('Nebula', 'Nebulosa', 'Warm glue, smooth top', 'Pegamento cálido, agudos suaves', 1.6, 0.0, 0.8, 1.2, 0.55, 18, 160, 0.15, 0.45, 0.20, 0.20, 0.45, '#b67cff'),
  U('Pulsar', 'Púlsar', 'Punch and groove', 'Golpe y groove', 2.2, -0.6, 1.4, 1.0, 0.60, 32, 110, 0.60, 0.35, 0.15, 0.45, 0.35, '#58e1ff'),
  U('Quasar', 'Cuásar', 'Bright, wide, modern', 'Brillante, ancho, moderno', 2.6, -1.0, 2.2, 2.6, 0.70, 22, 120, 0.35, 0.50, 0.40, 0.45, 0.30, '#ffd166'),
  U('Supernova', 'Supernova', 'Loud and dense', 'Fuerte y denso', 2.2, -0.4, 1.8, 1.8, 0.85, 15, 90, 0.40, 0.60, 0.25, 0.75, 0.40, '#ff5a4e'),
  U('Event Horizon', 'Horizonte', 'Dark, vintage, heavy', 'Oscuro, vintage, pesado', 2.4, 0.4, -1.4, -0.6, 0.65, 25, 180, 0.25, 0.70, 0.10, 0.35, 0.70, '#ff4fd8'),
  U('Pure Light', 'Luz pura', 'Transparent mastering', 'Mastering transparente', 0.0, 0.0, 0.0, 0.3, 0.30, 30, 200, 0.0, 0.05, 0.0, 0.10, 0.25, '#e8ecff'),
];

const defaultSettings = () => ({ universe: 0, amount: 0.5, inputDb: 0, outputDb: 0, low: 0, mid: 0, high: 0, air: 0,
  tame: 0, punch: 0, glue: 0, harmonics: 0, width: 0, clip: 0, bassMonoHz: 0, ceilingDb: -1.0, driveDb: 0,
  warmth: 0, stardust: 0, character: 0 });

// ITU-R BS.1770 / EBU R128 loudness
class LoudnessMeter {
  prepare(sr, numCh) {
    this.sr = sr; this.numCh = numCh;
    this.pre = []; this.rlb = [];
    let f0 = 1681.974450955533, G = 3.999843853973347, Q = 0.7071752369554196;
    let K = Math.tan(kPi * f0 / sr), Vh = Math.pow(10, G / 20), Vb = Math.pow(Vh, 0.4996667741545416);
    let a0 = 1 + K / Q + K * K;
    const pb0 = (Vh + Vb * K / Q + K * K) / a0, pb1 = 2 * (K * K - Vh) / a0, pb2 = (Vh - Vb * K / Q + K * K) / a0;
    const pa1 = 2 * (K * K - 1) / a0, pa2 = (1 - K / Q + K * K) / a0;
    f0 = 38.13547087602444; Q = 0.5003270373238773; K = Math.tan(kPi * f0 / sr);
    a0 = 1 + K / Q + K * K;
    const ra1 = 2 * (K * K - 1) / a0, ra2 = (1 - K / Q + K * K) / a0;
    for (let c = 0; c < numCh; c++) {
      const p = new Biquad(), r = new Biquad();
      p.set(pb0, pb1, pb2, 1, pa1, pa2); r.set(1, -2, 1, 1, ra1, ra2);
      this.pre.push(p); this.rlb.push(r);
    }
    this.blockLen = Math.floor(sr * 0.1); this.blocks = new Float64Array(30); this.acc = 0; this.accN = 0;
    this.hist = []; this.momentary = -100; this.shortTerm = -100;
  }
  static toLufs(ms) { return ms <= 1e-12 ? -100 : -0.691 + 10 * Math.log10(ms); }
  process(ch, n) {
    for (let i = 0; i < n; i++) {
      let s = 0;
      for (let c = 0; c < this.numCh; c++) { const y = this.rlb[c].process(this.pre[c].process(ch[c][i])); s += y * y; }
      this.acc += s; this.accN++;
      if (this.accN >= this.blockLen) {
        const ms = this.acc / this.accN; this.acc = 0; this.accN = 0;
        this.blocks.copyWithin(0, 1); this.blocks[29] = ms;
        let m4 = 0; for (let k = 26; k < 30; k++) m4 += this.blocks[k];
        let m30 = 0; for (let k = 0; k < 30; k++) m30 += this.blocks[k];
        this.momentary = LoudnessMeter.toLufs(m4 / 4); this.shortTerm = LoudnessMeter.toLufs(m30 / 30);
        this.hist.push(m4 / 4); if (this.hist.length > 36000) this.hist.shift();
      }
    }
  }
  integrated() {
    const L = LoudnessMeter.toLufs; let s = 0, n = 0;
    for (const v of this.hist) if (L(v) > -70) { s += v; n++; }
    if (!n) return -100;
    const rel = L(s / n) - 10; s = 0; n = 0;
    for (const v of this.hist) if (L(v) > -70 && L(v) > rel) { s += v; n++; }
    return n ? L(s / n) : -100;
  }
  resetIntegrated() { this.hist = []; }
}

// 2^L oversampling with half-band FIR stages (linear phase)
class Oversampler {
  constructor(numCh, log2, maxBlock) {
    this.numCh = numCh; this.L = log2;
    const N = 47, c = (N - 1) / 2, h = new Float64Array(N);
    const i0 = x => { let s = 1, t = 1; for (let k = 1; k < 30; k++) { t *= (x / (2 * k)) * (x / (2 * k)); s += t; } return s; };
    const beta = 8.0;
    for (let t = 0; t < N; t++) {
      const k = t - c, sinc = k === 0 ? 0.5 : Math.sin(kPi * k / 2) / (kPi * k);
      const r = k / c; h[t] = sinc * i0(beta * Math.sqrt(Math.max(0, 1 - r * r))) / i0(beta);
    }
    let sum = 0; for (let t = 0; t < N; t++) sum += h[t]; for (let t = 0; t < N; t++) h[t] /= sum;
    this.h = h; this.N = N;
    this.upHist = []; this.dnHist = []; this.bufs = [];
    for (let s = 0; s < log2; s++) {
      this.upHist.push(Array.from({ length: numCh }, () => new Float64Array(N)));
      this.dnHist.push(Array.from({ length: numCh }, () => new Float64Array(2 * N)));
      this.bufs.push(Array.from({ length: numCh }, () => new Float32Array(maxBlock << (s + 1))));
    }
    this.hp = new Int32Array(log2 * numCh); this.dp = new Int32Array(log2 * numCh);
    let lat = 0; for (let s = 1; s <= log2; s++) lat += 2 * c / (1 << s);
    this.latency = lat;
  }
  // in: arrays at the base rate (length n) → returns arrays at 2^L·n
  up(chans, n) {
    let src = chans, len = n;
    const h = this.h, N = this.N;
    for (let s = 0; s < this.L; s++) {
      const out = this.bufs[s];
      for (let c = 0; c < this.numCh; c++) {
        const hist = this.upHist[s][c], o = out[c], x = src[c];
        let p = this.hp[s * this.numCh + c];
        for (let m = 0; m < len; m++) {
          hist[p] = x[m];
          for (let ph = 0; ph < 2; ph++) {
            let acc = 0;
            for (let t = ph, q = p - (t - ph) / 2; t < N; t += 2, q--) acc += h[t] * hist[(q + N) % N];
            o[2 * m + ph] = 2 * acc;
          }
          p = (p + 1) % N;
        }
        this.hp[s * this.numCh + c] = p;
      }
      src = out; len *= 2;
    }
    this.hi = src; this.hiLen = len;
    return src;
  }
  // back down to the base rate, into chans
  down(chans, n) {
    const h = this.h, N = this.N;
    let src = this.hi, len = this.hiLen;
    for (let s = this.L - 1; s >= 0; s--) {
      const dst = s === 0 ? chans : this.bufs[s - 1], half = len / 2;
      for (let c = 0; c < this.numCh; c++) {
        const hist = this.dnHist[s][c], x = src[c], o = dst[c];
        let p = this.dp[s * this.numCh + c];
        for (let m = 0; m < half; m++) {
          hist[p] = x[2 * m]; p = (p + 1) % (2 * N);
          hist[p] = x[2 * m + 1];
          let acc = 0;
          for (let t = 0, q = p; t < N; t++, q--) acc += h[t] * hist[(q + 2 * N) % (2 * N)];
          o[m] = acc;
          p = (p + 1) % (2 * N);
        }
        this.dp[s * this.numCh + c] = p;
      }
      src = dst; len = half;
    }
  }
}

class Engine {
  prepare(sampleRate, maxBlock, osLog2 = 2) {
    const nc = 2;
    this.sr = sampleRate; this.numCh = nc; this.osLog2 = osLog2;
    this.grBand = [0, 0, 0]; this.grLimit = 0; this.clipAct = 0; this.satAct = 0; this.tameAct = 0; this.punchAct = 0; this.widthNow = 1; this.corr = 1;
    this.os = new Oversampler(nc, osLog2, maxBlock);
    this.osRate = this.sr * (1 << osLog2);
    this.laLen = Math.max(4, Math.round(0.0015 * this.osRate));
    this.laDelay = Array.from({ length: nc }, () => new Float64Array(this.laLen + 2)); this.laPos = 0;
    this.minQ = Array.from({ length: this.laLen * 4 + 8 }, () => [0, 1]); this.qHead = this.qTail = 0; this.idx = 0;
    this.boxBuf = new Float64Array(this.laLen).fill(1); this.boxSum = this.laLen; this.boxPos = 0;
    this.limEnv = 1;
    const mk = () => Array.from({ length: nc }, () => new Biquad());
    this.eqLow = mk(); this.eqMid = mk(); this.eqHigh = mk(); this.eqAir = mk(); this.tameEq = mk(); this.dcBlock = mk();
    this.xo1 = Array.from({ length: nc }, () => new LR4()); this.xo2 = Array.from({ length: nc }, () => new LR4()); this.ap = Array.from({ length: nc }, () => new LR4());
    for (let c = 0; c < nc; c++) { this.xo1[c].set(this.sr, 150); this.xo2[c].set(this.sr, 3000); this.ap[c].set(this.sr, 3000); this.dcBlock[c].highpass(this.osRate, 8, 0.7071); }
    this.bandEnv = [0, 0, 0]; this.bandGr = [0, 0, 0];
    this.tameDet = new Biquad(); this.tameDet.bandpass(this.sr, 4200, 0.9); this.broadDet = this.tameEnv = 0; this.tameGrDb = 0; this.tameApplied = 0;
    this.sideHp = new Biquad(); this.sideHp.highpass(this.sr, 120);
    this.punchFast = this.punchSlow = 0;
    this.dryDelay = Array.from({ length: nc }, () => new Float32Array(16384)); this.dryPos = 0;
    this.widthSm = 1; this.corrN = 0; this.corrD1 = this.corrD2 = 1e-9;
    this.last = { low: NaN, mid: NaN, high: NaN, air: NaN }; this.lastMono = -1; this.force = true; this.monoBassOn = false;
    // PRO 1.3: the Sun (warmth), Stardust (cymbal air), Character (tube ↔ tape)
    this.sunLow = mk(); this.sunHigh = mk(); this.warmDc = mk(); this.dustShelf = mk();
    this.dustHp = Array.from({ length: nc }, () => [new Biquad(), new Biquad(), new Biquad(), new Biquad()]);
    for (let c = 0; c < nc; c++) { this.warmDc[c].highpass(this.sr, 12); this.dustHp[c][0].highpass(this.osRate, 7000); this.dustHp[c][1].highpass(this.osRate, 7000); this.dustHp[c][2].highpass(this.osRate, 11000); this.dustHp[c][3].highpass(this.osRate, 11000); }
    this.warmLp1 = [0, 0]; this.warmLp2 = [0, 0]; this.lastWarm = -1; this.lastDust = -1;
    this.latency = Math.round(this.os.latency + this.laLen / (1 << osLog2));
  }

  updateCoeffs(s) {
    const Un = kUniverses[clamp(0, kUniverses.length - 1, s.universe)], a = s.amount;
    const low = Un.low * a + s.low, mid = Un.mid * a + s.mid, high = Un.high * a + s.high, air = Un.air * a + s.air;
    const L = this.last;
    if (this.force || Math.abs(low - L.low) > 0.01 || Math.abs(mid - L.mid) > 0.01 || Math.abs(high - L.high) > 0.01 || Math.abs(air - L.air) > 0.01 || isNaN(L.low))
      for (let c = 0; c < this.numCh; c++) { this.eqLow[c].lowShelf(this.sr, 90, low); this.eqMid[c].peak(this.sr, 1100, 0.6, mid); this.eqHigh[c].highShelf(this.sr, 5500, high); this.eqAir[c].highShelf(this.sr, 14000, air, 1.0); }
    L.low = low; L.mid = mid; L.high = high; L.air = air;
    const monoBass = s.bassMonoHz >= 20;
    if (this.force || Math.abs(s.bassMonoHz - this.lastMono) > 0.5) { this.sideHp.highpass(this.sr, monoBass ? s.bassMonoHz : 120); this.lastMono = s.bassMonoHz; }
    this.monoBassOn = monoBass;
    const wm = s.warmth || 0, ds = s.stardust || 0;
    if (this.force || Math.abs(wm - this.lastWarm) > 0.004) { for (let c = 0; c < this.numCh; c++) { this.sunLow[c].lowShelf(this.sr, 240, 3.0 * wm, 0.7); this.sunHigh[c].highShelf(this.sr, 7500, -1.8 * wm, 0.7); } this.lastWarm = wm; }
    if (this.force || Math.abs(ds - this.lastDust) > 0.004) { for (let c = 0; c < this.numCh; c++) this.dustShelf[c].highShelf(this.osRate, 10000, 4.5 * ds, 0.9); this.lastDust = ds; }
    this.force = false;
  }

  // ch: [L, R] Float32Array(n), processed in place
  process(ch, n, s) {
    if (!n) return;
    const nc = this.numCh, sr = this.sr;
    this.updateCoeffs(s);
    const Un = kUniverses[clamp(0, kUniverses.length - 1, s.universe)], a = s.amount;

    for (let c = 0; c < nc; c++) { const d = this.dryDelay[c], x = ch[c]; for (let i = 0; i < n; i++) d[(this.dryPos + i) & 16383] = x[i]; }

    // 1. input gain + tone EQ
    const inG = dbToGain(s.inputDb);
    for (let c = 0; c < nc; c++) {
      const x = ch[c], e1 = this.eqLow[c], e2 = this.eqMid[c], e3 = this.eqHigh[c], e4 = this.eqAir[c];
      for (let i = 0; i < n; i++) x[i] = e4.process(e3.process(e2.process(e1.process(x[i] * inG))));
      const wm = s.warmth || 0;
      if (wm > 0.001) {
        // the Sun: low-mid bloom + softer top + even harmonics of the body (< 700 Hz)
        const sl = this.sunLow[c], sh = this.sunHigh[c], dc = this.warmDc[c], wLp = 1 - Math.exp(-2 * kPi * 700 / sr), g = 1 + 2.5 * wm;
        let l1 = this.warmLp1[c], l2 = this.warmLp2[c];
        for (let i = 0; i < n; i++) {
          let v = sh.process(sl.process(x[i]));
          l1 += wLp * (v - l1); l2 += wLp * (l1 - l2);
          v += wm * (0.55 * (Math.tanh(g * l2) / g - l2) + 0.30 * dc.process(l2 * l2 * 1.6));
          x[i] = v;
        }
        this.warmLp1[c] = l1; this.warmLp2[c] = l2;
      }
    }

    // 2. tame (dynamic de-harsh), punch (transient shaper), 3-band glue
    const tameAmt = sat01(Un.tame * (0.4 + 0.6 * a) + s.tame * 0.5);
    const punchAmt = clamp(0, 1, Un.punch * a + s.punch * 0.5);
    const glueAmt = clamp(0, 1, Un.glue * (0.3 + 0.7 * a) + s.glue * 0.4);
    const atkC = Math.exp(-1 / (Un.attackMs * 0.001 * sr)), relC = Math.exp(-1 / (Un.releaseMs * 0.001 * sr));
    const detC = Math.exp(-1 / (0.008 * sr));
    const pfA = Math.exp(-1 / (0.0008 * sr)), pfR = Math.exp(-1 / (0.05 * sr));
    const psA = Math.exp(-1 / (0.02 * sr)), psR = Math.exp(-1 / (0.2 * sr));
    const tA = Math.exp(-1 / (0.004 * sr)), tR = Math.exp(-1 / (0.08 * sr));
    const thrBase = [-18, -21, -25], ratioMax = [3.0, 2.6, 2.8];
    const bandGrMin = [0, 0, 0]; let tameMax = 0, punchMax = 0;
    const lo = [0, 0], mi = [0, 0], hi = [0, 0], bpk = [0, 0, 0], bg = [0, 0, 0];
    for (let i = 0; i < n; i++) {
      let peak = 0;
      for (let c = 0; c < nc; c++) peak = Math.max(peak, Math.abs(ch[c][i]));
      const pIn = peak;
      this.punchFast = pIn > this.punchFast ? pfA * this.punchFast + (1 - pfA) * pIn : pfR * this.punchFast + (1 - pfR) * pIn;
      this.punchSlow = pIn > this.punchSlow ? psA * this.punchSlow + (1 - psA) * pIn : psR * this.punchSlow + (1 - psR) * pIn;
      let pg = 1;
      if (punchAmt > 0.001 && this.punchSlow > 1e-5) {
        pg = clamp(0.7, 1.8, Math.pow(this.punchFast / this.punchSlow, 0.7 * punchAmt));
        punchMax = Math.max(punchMax, gainToDb(pg));
      }
      let mono = 0; for (let c = 0; c < nc; c++) mono += ch[c][i]; mono /= nc;
      const th = this.tameDet.process(mono);
      this.tameEnv = th * th > this.tameEnv ? tA * this.tameEnv + (1 - tA) * th * th : tR * this.tameEnv + (1 - tR) * th * th;
      this.broadDet = mono * mono > this.broadDet ? tA * this.broadDet + (1 - tA) * mono * mono : tR * this.broadDet + (1 - tR) * mono * mono;
      const tameIn = 10 * Math.log10((this.tameEnv + 1e-12) / (this.broadDet + 1e-12));
      const over = tameIn + 9;
      const tgt = over > 0 ? -Math.min(6, over * 0.8) * tameAmt : 0;
      this.tameGrDb += 0.002 * (tgt - this.tameGrDb);
      tameMax = Math.min(tameMax, this.tameGrDb);
      if (Math.abs(this.tameGrDb - this.tameApplied) > 0.1) { this.tameApplied = this.tameGrDb; for (let c = 0; c < nc; c++) this.tameEq[c].peak(sr, 4200, 0.8, this.tameApplied); }

      bpk[0] = bpk[1] = bpk[2] = 0;
      for (let c = 0; c < nc; c++) {
        let v = this.tameEq[c].process(ch[c][i] * pg);
        const x1 = this.xo1[c]; x1.split(v); let l = x1.lo; const rest = x1.hi;
        const x2 = this.xo2[c]; x2.split(rest); const m = x2.lo, h = x2.hi;
        const ap = this.ap[c]; ap.split(l); l = ap.lo + ap.hi;
        lo[c] = l; mi[c] = m; hi[c] = h;
        bpk[0] = Math.max(bpk[0], Math.abs(l)); bpk[1] = Math.max(bpk[1], Math.abs(m)); bpk[2] = Math.max(bpk[2], Math.abs(h));
      }
      for (let b = 0; b < 3; b++) {
        this.bandEnv[b] = detC * this.bandEnv[b] + (1 - detC) * bpk[b] * bpk[b];
        const lvl = 10 * Math.log10(this.bandEnv[b] + 1e-12);
        const thr = thrBase[b] + (1 - glueAmt) * 14;
        const ratio = 1 + (ratioMax[b] - 1) * glueAmt;
        const knee = 8, ov = lvl - thr;
        let gr = 0;
        if (ov > knee * 0.5) gr = -ov * (1 - 1 / ratio);
        else if (ov > -knee * 0.5) gr = -(1 - 1 / ratio) * (ov + knee * 0.5) * (ov + knee * 0.5) / (2 * knee);
        const rc = gr < this.bandGr[b] ? atkC : (relC * (1 - 0.4 * sat01(-this.bandGr[b] / 12)));
        this.bandGr[b] = rc * this.bandGr[b] + (1 - rc) * gr;
        bandGrMin[b] = Math.min(bandGrMin[b], this.bandGr[b]);
        const makeup = (1 - 1 / ratio) * Math.max(0, -thr - 12) * 0.18 * glueAmt;
        bg[b] = dbToGain(this.bandGr[b] + makeup);
      }
      for (let c = 0; c < nc; c++) ch[c][i] = lo[c] * bg[0] + mi[c] * bg[1] + hi[c] * bg[2];
    }
    this.grBand = bandGrMin; this.tameAct = tameMax; this.punchAct = punchMax;

    // 3. stereo: width on the sides above ~120 Hz, mono bass, correlation guard
    const wAmt = clamp(-1, 1, Un.width * a + s.width * 0.6);
    let widthTarget = 1 + 0.4 * wAmt;
    {
      const L = ch[0], R = ch[1];
      for (let i = 0; i < n; i++) {
        const l = L[i], r = R[i];
        this.corrN = l * r + 0.9997 * (this.corrN - l * r);
        this.corrD1 = l * l + 0.9997 * (this.corrD1 - l * l);
        this.corrD2 = r * r + 0.9997 * (this.corrD2 - r * r);
      }
      const cc = this.corrN / Math.sqrt(this.corrD1 * this.corrD2 + 1e-12);
      this.corr = cc;
      if (cc < 0.35) widthTarget = Math.min(widthTarget, 1 + 0.4 * wAmt * sat01((cc - 0.15) / 0.2));
      for (let i = 0; i < n; i++) {
        this.widthSm += 0.0005 * (widthTarget - this.widthSm);
        const mid = 0.5 * (L[i] + R[i]); let side = 0.5 * (L[i] - R[i]);
        const sideHi = this.sideHp.process(side), sideLo = side - sideHi;
        side = (this.monoBassOn ? 0 : sideLo) + sideHi * this.widthSm;
        L[i] = mid + side; R[i] = mid - side;
      }
      this.widthNow = this.widthSm;
    }

    // 4. oversampled harmonics + clipper + lookahead limiter
    const harm = clamp(0, 1, Un.harmonics * a + s.harmonics * 0.5);
    const clipAmt = clamp(0, 1, Un.clip * a + s.clip * 0.5);
    const drive = dbToGain(s.driveDb);
    const ceiling = dbToGain(s.ceilingDb - 0.25);
    const clipThr = ceiling * (1 + (1 - clipAmt) * 1.2);
    const os = this.os.up(ch, n), on = n << this.osLog2;
    let satMax = 0, clipMax = 0, grMin = 0;
    const chr = clamp(-1, 1, s.character || 0), dust = s.stardust || 0;
    const k = (1 + 3.5 * harm) * (1 + 0.45 * Math.max(0, chr));
    const asym = harm * (0.08 + 0.16 * Math.max(0, -chr)) * (1 - 0.85 * Math.max(0, chr));
    const limRel = Math.exp(-1 / (0.12 * this.osRate)), limRelFast = Math.exp(-1 / (0.035 * this.osRate));
    const laLen = this.laLen, minQ = this.minQ, mq = minQ.length;
    for (let i = 0; i < on; i++) {
      let pk = 0;
      for (let c = 0; c < nc; c++) {
        let v = os[c][i] * drive;
        if (dust > 0.001) {
          // Stardust: clean air shelf + only the new harmonics of the band above 7 kHz
          const hp = this.dustHp[c];
          const h7 = hp[1].process(hp[0].process(v));
          const air = hp[3].process(hp[2].process(h7 - Math.tanh(12 * h7) / 12));
          v = this.dustShelf[c].process(v) + 2.8 * dust * air;
        }
        if (harm > 0.001) {
          const sh = Math.tanh(k * (v + asym * v * v)) / k;
          const wet = 0.35 + 0.65 * harm;
          const y = v + wet * (sh - v);
          satMax = Math.max(satMax, Math.abs(y - v));
          v = this.dcBlock[c].process(y);
        }
        const av = Math.abs(v);
        if (av > clipThr * 0.7) {
          const knee0 = clipThr * 0.7, span = clipThr - knee0, t = (av - knee0) / span;
          const out = knee0 + span * Math.tanh(t);
          clipMax = Math.max(clipMax, av - out);
          v = v < 0 ? -out : out;
        }
        os[c][i] = v;
        pk = Math.max(pk, Math.abs(v));
      }
      const req = pk > ceiling ? ceiling / pk : 1;
      while (this.qTail > this.qHead && minQ[(this.qTail - 1) % mq][1] >= req) this.qTail--;
      const slot = minQ[this.qTail % mq]; slot[0] = this.idx; slot[1] = req; this.qTail++;
      while (minQ[this.qHead % mq][0] <= this.idx - laLen - 1) this.qHead++;
      const wmin = minQ[this.qHead % mq][1];
      this.idx++;
      const tgt = wmin, rel = this.limEnv < 0.8 ? limRel : limRelFast;
      this.limEnv = tgt < this.limEnv ? tgt : (this.limEnv * rel + (1 - rel) * tgt);
      this.boxSum += this.limEnv - this.boxBuf[this.boxPos]; this.boxBuf[this.boxPos] = this.limEnv; this.boxPos = (this.boxPos + 1) % laLen;
      const g = this.boxSum / laLen;
      grMin = Math.min(grMin, gainToDb(g));
      for (let c = 0; c < nc; c++) {
        const d = this.laDelay[c], delayed = d[this.laPos];
        d[this.laPos] = os[c][i]; os[c][i] = delayed * g;
      }
      this.laPos = (this.laPos + 1) % laLen;
    }
    this.os.down(ch, n);
    this.satAct = satMax; this.clipAct = gainToDb(1 + clipMax); this.grLimit = grMin;

    // 5. output trim + final sample-peak safety at the ceiling
    const outG = dbToGain(s.outputDb), hard = dbToGain(s.ceilingDb);
    for (let c = 0; c < nc; c++) { const x = ch[c]; for (let i = 0; i < n; i++) x[i] = clamp(-hard, hard, x[i] * outG); }
    this.dryPos = (this.dryPos + n) & 16383;
  }

  // dry signal aligned with the processed output (same latency)
  readDry(dst, n) {
    const start = this.dryPos - n - this.latency;
    for (let c = 0; c < this.numCh; c++) { const d = this.dryDelay[c], y = dst[c]; for (let i = 0; i < n; i++) y[i] = d[(start + i) & 16383]; }
  }
}

return { Engine, LoudnessMeter, kUniverses, defaultSettings, dbToGain, gainToDb };
})();
if (typeof module !== 'undefined') module.exports = OM;
