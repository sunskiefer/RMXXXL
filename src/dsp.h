// RMXXXL DSP building blocks. Everything runs at 44.1 kHz on float stereo, in blocks of up to 32 frames.
//
// Isolator and Filter follow Mixxx 2.5 (GPL-2.0-or-later):
//  - src/effects/backends/builtin/linkwitzriley8eqeffect.cpp  (LR8 isolator: band split order, gain placement,
//    246 / 2484 Hz default crossovers)
//  - src/engine/filters/enginefilterlinkwitzriley8.cpp        (LR8 = Butterworth-4 "LpBu4"/"HpBu4" run twice)
//  - src/effects/backends/builtin/filtereffect.cpp            (RBJ biquad LPF + HPF, 13..22050 Hz, Q 0.4..4,
//    the resonance clamp near crossing corners)
// Mixxx builds its coefficients with fidlib; here they are the same bilinear-transform designs written out
// directly (RBJ cookbook biquads; a Butterworth-4 is two biquads with Q 0.5412 and 1.3066).
#pragma once
#include <math.h>
#include <stdint.h>
#include <string.h>

namespace rfx {

const float kSampleRate = 44100.0f;
const float kPi = 3.14159265358979f;

template <typename T> inline T Clamp(T x, T lo, T hi) { return x < lo ? lo : (x > hi ? hi : x); }
inline float DbToGain(float db) { return powf(10.0f, db * 0.05f); }

// ---------------------------------------------------------------- biquad (transposed direct form II)
struct BiquadCoefs {
  float b0, b1, b2, a1, a2;
  void Identity() { b0 = 1.0f; b1 = b2 = a1 = a2 = 0.0f; }
  void LowPass(float f, float q) {
    float w = 2.0f * kPi * Clamp(f, 5.0f, 0.45f * kSampleRate) / kSampleRate;
    float cw = cosf(w), alpha = sinf(w) / (2.0f * q), a0 = 1.0f + alpha;
    b0 = (1.0f - cw) * 0.5f / a0; b1 = (1.0f - cw) / a0; b2 = b0;
    a1 = -2.0f * cw / a0; a2 = (1.0f - alpha) / a0;
  }
  void HighPass(float f, float q) {
    float w = 2.0f * kPi * Clamp(f, 5.0f, 0.45f * kSampleRate) / kSampleRate;
    float cw = cosf(w), alpha = sinf(w) / (2.0f * q), a0 = 1.0f + alpha;
    b0 = (1.0f + cw) * 0.5f / a0; b1 = -(1.0f + cw) / a0; b2 = b0;
    a1 = -2.0f * cw / a0; a2 = (1.0f - alpha) / a0;
  }
};

struct BiquadState {
  float z1, z2;
  void Reset() { z1 = z2 = 0.0f; }
  inline float Run(const BiquadCoefs& c, float x) {
    float y = c.b0 * x + z1;
    z1 = c.b1 * x - c.a1 * y + z2;
    z2 = c.b2 * x - c.a2 * y;
    return y;
  }
};

// Linkwitz-Riley 8th order = Butterworth-4 squared = 4 biquads (Q pair applied twice).
const float kBw4Q[2] = { 0.54119610f, 1.30656296f };

struct Lr8 {
  BiquadCoefs c[2];
  BiquadState s[2][4];   // [channel][stage]
  bool lr4;              // Linkwitz-Riley 4th order instead: Butterworth 2 squared (24 dB/oct, gentler, less ringing)
  void SetLow(float f) {
    if (lr4) c[0].LowPass(f, 0.70710678f); else { c[0].LowPass(f, kBw4Q[0]); c[1].LowPass(f, kBw4Q[1]); }
  }
  void SetHigh(float f) {
    if (lr4) c[0].HighPass(f, 0.70710678f); else { c[0].HighPass(f, kBw4Q[0]); c[1].HighPass(f, kBw4Q[1]); }
  }
  void Reset() { memset(s, 0, sizeof s); }
  inline float Run(int ch, float x) {
    if (lr4) { x = s[ch][0].Run(c[0], x); return s[ch][2].Run(c[0], x); }
    x = s[ch][0].Run(c[0], x);
    x = s[ch][1].Run(c[1], x);
    x = s[ch][2].Run(c[0], x);
    return s[ch][3].Run(c[1], x);
  }
};

// ---------------------------------------------------------------- isolator (Mixxx LinkwitzRiley8EQEffect)
// knob 0..1: 0 = kill, 0.5 = unity, 1 = +6 dB
inline float IsoGain(float knob) {
  if (knob <= 0.01f) return 0.0f;
  if (knob <= 0.5f) { float t = knob * 2.0f; return t * t; }
  return DbToGain(6.0f * (knob - 0.5f) * 2.0f);
}

struct Isolator {
  Lr8 low1, high1, low2, high2;   // 1 = low/mid crossover, 2 = mid/high crossover (Mixxx's names)
  float lo_freq, hi_freq;
  float old_low, old_mid, old_high;

  void Init() {
    memset(this, 0, sizeof *this);
    old_low = old_mid = old_high = 1.0f;
    SetFreqs(246.0f, 2484.0f);
  }
  // LR8 (Mixxx, default) or LR4 crossovers. A change resets the filters (a few ms of settling).
  void SetOrder(bool four) {
    if (low1.lr4 == four) return;
    Lr8* f[4] = { &low1, &high1, &low2, &high2 };
    for (Lr8* x : f) { x->lr4 = four; x->Reset(); }
    float lo = lo_freq, hi = hi_freq; lo_freq = hi_freq = 0.0f;
    SetFreqs(lo, hi);
  }
  void SetFreqs(float lo, float hi) {
    if (hi < lo * 1.5f) hi = lo * 1.5f;
    if (lo == lo_freq && hi == hi_freq) return;
    lo_freq = lo; hi_freq = hi;
    low1.SetLow(lo); high1.SetHigh(lo);
    low2.SetLow(hi); high2.SetHigh(hi);
  }
  // In place. Gains ramp across the block, as Mixxx's applyRampingGain/addWithRampingGain do.
  void Process(float* l, float* r, int n, float g_low, float g_mid, float g_high) {
    float inv = 1.0f / n;
    for (int i = 0; i < n; ++i) {
      float t = (i + 1) * inv;
      float gl = old_low + (g_low - old_low) * t;
      float gm = old_mid + (g_mid - old_mid) * t;
      float gh = old_high + (g_high - old_high) * t;
      float* io[2] = { &l[i], &r[i] };
      for (int ch = 0; ch < 2; ++ch) {
        float x = *io[ch];
        float hb = high2.Run(ch, x);        // HighPass first run
        float lb = low2.Run(ch, x);         // LowPass first run, for low and band
        hb = hb * gh + lb * gm;
        float mb = high1.Run(ch, hb);       // HighPass + band pass, second run
        lb = low1.Run(ch, lb);              // LowPass second run
        *io[ch] = lb * gl + mb;
      }
    }
    old_low = g_low; old_mid = g_mid; old_high = g_high;
  }
};

// ---------------------------------------------------------------- filter (Mixxx FilterEffect, one bipolar knob)
const float kMinCorner = 13.0f, kMaxCorner = 22050.0f;

struct DjFilter {
  BiquadCoefs lpc, hpc;
  BiquadState lps[2], hps[2];
  float lpf, hpf, q;          // current corners
  bool lp_on, hp_on;          // stage active in the last block
  bool lp_on_next, hp_on_next;

  void Init() { memset(this, 0, sizeof *this); lpf = kMaxCorner; hpf = kMinCorner; q = 0.7071f; }

  // Mixxx's resonance clamp: when the corners get close, high Q would make a huge peak.
  static float ClampQ(float hp, float lp, float q) {
    float ratio = hp / lp;
    if (ratio < 1.414f && ratio >= 1.0f) { ratio -= 1.0f; return fminf(q, 2.0f + ratio * ratio * ratio * 29.0f); }
    if (ratio < 1.0f && ratio >= 0.7f) return fminf(q, 2.0f);
    if (ratio < 0.7f && ratio > 0.1f) { ratio -= 0.1f; return fminf(q, 4.0f - 2.0f / 0.6f * ratio); }
    return q;
  }

  void Set(float new_lpf, float new_hpf, float new_q) {
    lpf = new_lpf; hpf = new_hpf; q = new_q;
    float cq = ClampQ(hpf, lpf, q);
    bool lp = lpf < kMaxCorner - 1.0f, hp = hpf > kMinCorner + 0.5f;
    if (lp) { if (!lp_on) { lps[0].Reset(); lps[1].Reset(); } lpc.LowPass(lpf, cq); }
    if (hp) { if (!hp_on) { hps[0].Reset(); hps[1].Reset(); } hpc.HighPass(hpf, cq); }
    lp_on_next = lp; hp_on_next = hp;
  }

  // In place. A stage that switches off crossfades to dry over the block (Mixxx: processAndPauseFilter).
  void Process(float* l, float* r, int n) {
    float* ch[2] = { l, r };
    if (hp_on || hp_on_next) Stage(ch, n, hpc, hps, hp_on, hp_on_next);
    if (lp_on || lp_on_next) Stage(ch, n, lpc, lps, lp_on, lp_on_next);
    hp_on = hp_on_next; lp_on = lp_on_next;
  }

 private:
  static void Stage(float** ch, int n, const BiquadCoefs& c, BiquadState* s, bool was_on, bool is_on) {
    float inv = 1.0f / n;
    for (int k = 0; k < 2; ++k) {
      for (int i = 0; i < n; ++i) {
        float dry = ch[k][i], wet = s[k].Run(c, dry);
        if (was_on && !is_on) { float t = (i + 1) * inv; ch[k][i] = wet + (dry - wet) * t; }
        else if (!was_on && is_on) { float t = (i + 1) * inv; ch[k][i] = dry + (wet - dry) * t; }
        else ch[k][i] = wet;
      }
    }
  }
};

// Bipolar knob -1..1 -> corners. Left: low-pass sweeps down; right: high-pass sweeps up (log scale, as Mixxx's
// linked quick-effect filter). The ends stop at 40 Hz / 16 kHz so a full turn is a near-kill, not a click to silence.
inline void FilterCorners(float knob, float* lpf, float* hpf) {
  *lpf = kMaxCorner; *hpf = kMinCorner;
  if (knob < -0.02f) *lpf = 20000.0f * powf(40.0f / 20000.0f, (-knob - 0.02f) / 0.98f);
  if (knob > 0.02f) *hpf = 20.0f * powf(16000.0f / 20.0f, (knob - 0.02f) / 0.98f);
}
inline float ResonanceQ(float knob) { return 0.4f * powf(10.0f, Clamp(knob, 0.0f, 1.0f)); }   // 0.4..4

// ---------------------------------------------------------------- one-pole filters for loops
struct OnePole {
  float a, z[2];
  void SetLowPass(float f) { a = 1.0f - expf(-2.0f * kPi * f / kSampleRate); }
  inline float Low(int ch, float x) { z[ch] += a * (x - z[ch]); return z[ch]; }
  inline float High(int ch, float x) { z[ch] += a * (x - z[ch]); return x - z[ch]; }
};

// ---------------------------------------------------------------- tempo-synced echo
const int kEchoLen = 1 << 18;   // 5.9 s per channel: 1 bar at 41 BPM

// Per-block echo settings (engine -> Echo::Process).
struct EchoSettings {
  float delay;      // target delay in samples
  bool free;        // Free mode: the time glides like a tape echo's speed knob (pitch moves); Sync: crossfades
  float feedback;   // 0..0.95
  float drive;      // 0..1: tape saturation in the loop (0 = clean, 1 = about +12 dB into the saturator)
  float tone;       // Hz: low-pass in the loop (each repeat darker)
  float low_cut;    // Hz: high-pass on what goes in, so a master's kick and bass stay dry and tight
  float wow;        // 0..1: wow and flutter depth (0.3 = the 1.3.1 amount)
  float width;      // 0..2: stereo width of the repeats (0 mono, 1 as recorded, 2 extra wide)
  float duck;       // 0..1: lowers the repeats while the dry signal plays, they bloom in the gaps
  float filter;     // -1..1: T3-style loop filter, open at 0, low-pass to the left, high-pass to the right
  bool freeze;      // close the input and loop what is there, endlessly (the loop filter stays active)
  bool skip;        // Free mode style: false Tape (slow glide), true Skip (fast jumps, T3 Free Run style)
};

struct Echo {
  float* buf;      // [kEchoLen * 2] interleaved
  int write;
  // Two read heads. In Sync, a beat change (new division, a tempo jump) crossfades from head A to head B, so the
  // repeats already in the loop keep their pitch and stay on the grid; small tempo drift glides slowly. In Free,
  // head A follows the Time knob like a tape speed control: the repeats slide in pitch, the classic echo build-up.
  float delay_a, delay_b, fade;   // fade 0 = all A, 1 = all B
  bool fading;
  float damp[2], tone[2];         // two low-pass poles in the loop
  float rumble[2];                // loop high-pass state (fixed 140 Hz: no mud build-up)
  float lc1[2], lc2[2];           // input low cut, two poles (12 dB/oct)
  float wow_s, wow_c, flut_s, flut_c;   // wow (slow) and flutter (fast) as rotating sin/cos pairs
  float duck_env;
  float svf1[2], svf2[2];         // loop filter state (2-pole state-variable, TPT form)
  float freeze_amt;               // 0..1, ramps in ~10 ms so Freeze never clicks

  static const int kFadeLen = 2048;          // ~46 ms equal-power crossfade between heads
  static constexpr float kJump = 0.02f;      // a Sync target more than 2% away is a jump (crossfade), less a glide
  static constexpr float kFreeGlide = 0.00012f;   // Free: ~190 ms glide towards the Time knob
  static constexpr float kMaxSlide = 0.6f;   // Free: the heads move at most 0.6 sample per sample (pitch 0.4x..1.6x)
  static constexpr float kSkipGlide = 0.003f;    // Free, Skip style: ~8 ms, quick pitch-and-rhythm jumps
  static constexpr float kSkipSlide = 0.9f;

  void Init(float* mem) {
    buf = mem; memset(buf, 0, sizeof(float) * kEchoLen * 2);
    write = 0; delay_a = delay_b = 22050.0f; fade = 0.0f; fading = false; clear_left = 0;
    wow_s = 0.0f; wow_c = 1.0f; flut_s = 0.96f; flut_c = 0.27f;
    ResetFilters();
  }
  void ResetFilters() {
    for (int c = 0; c < 2; ++c) damp[c] = tone[c] = rumble[c] = lc1[c] = lc2[c] = svf1[c] = svf2[c] = 0.0f;
    duck_env = 0.0f; freeze_amt = 0.0f;
  }
  void Clear() { memset(buf, 0, sizeof(float) * kEchoLen * 2); ResetFilters(); }
  // Panic: silent at once, the 2 MB buffer zeroed a slice per call (64 calls, ~46 ms) so no audio block pays for it all.
  static const int kClearSlices = 64;
  int clear_left;
  void StartClear() { clear_left = kClearSlices; ResetFilters(); }

  // 4-point Hermite read of one channel: keeps the highs when the heads move (wow/flutter, glides), unlike linear.
  inline float Read(float d, int c) const {
    float pos = static_cast<float>(write) - d;
    while (pos < 0.0f) pos += kEchoLen;
    int i1 = static_cast<int>(pos);
    float t = pos - i1;
    int i0 = (i1 - 1) & (kEchoLen - 1), i2 = (i1 + 1) & (kEchoLen - 1), i3 = (i1 + 2) & (kEchoLen - 1);
    i1 &= kEchoLen - 1;
    float y0 = buf[i0 * 2 + c], y1 = buf[i1 * 2 + c], y2 = buf[i2 * 2 + c], y3 = buf[i3 * 2 + c];
    float c1 = 0.5f * (y2 - y0), c2 = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3, c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
    return ((c3 * t + c2) * t + c1) * t + y1;
  }
  // Soft tape-style saturation: transparent at low levels, rounds off peaks, so high feedback warms up and compresses
  // instead of building into hard clipping.
  static inline float Sat(float x) {
    x = Clamp(x, -3.0f, 3.0f);
    return x * (27.0f + x * x) / (27.0f + 9.0f * x * x);
  }
  static inline float PoleCoef(float hz) { return 1.0f - expf(-2.0f * kPi * Clamp(hz, 10.0f, 18000.0f) / kSampleRate); }

  // send_l/r: what goes in; adds the wet echo to out_l/r (which hold the dry signal: Duck listens to it).
  void Process(const float* send_l, const float* send_r, float* out_l, float* out_r, int n, const EchoSettings& st) {
    if (clear_left > 0) {
      const int slice = kEchoLen * 2 / kClearSlices;
      memset(buf + (kClearSlices - clear_left) * slice, 0, sizeof(float) * slice);
      --clear_left;
      return;
    }
    float target = Clamp(st.delay, 64.0f, static_cast<float>(kEchoLen - 8));
    float feedback = Clamp(st.feedback, 0.0f, 0.95f);
    if (!st.free) {
      // A jump: start (or restart) a crossfade to the new length. Mid-fade, the louder head becomes head A.
      float ref = fading ? delay_b : delay_a;
      if (fabsf(target - ref) > kJump * ref) {
        if (fading && fade > 0.5f) delay_a = delay_b;
        delay_b = target; fade = 0.0f; fading = true;
      }
    }
    const float fade_step = 1.0f / kFadeLen;
    const float wow_w = 2.0f * kPi * 0.55f / kSampleRate, flut_w = 2.0f * kPi * 6.3f / kSampleRate;
    const float wcs = cosf(wow_w), wsn = sinf(wow_w), fcs = cosf(flut_w), fsn = sinf(flut_w);
    const float wow_d = 23.0f * Clamp(st.wow, 0.0f, 1.0f), flut_d = 5.3f * Clamp(st.wow, 0.0f, 1.0f);
    const float damp_a = PoleCoef(st.tone), tone_a = PoleCoef(st.tone * 1.25f), rumble_a = PoleCoef(140.0f);
    const float lc_a = PoleCoef(st.low_cut);
    const bool low_cut_on = st.low_cut > 25.0f;
    const float drive = 1.0f + 3.0f * Clamp(st.drive, 0.0f, 1.0f), inv_drive = 1.0f / drive;
    const float width = Clamp(st.width, 0.0f, 2.0f), duck = Clamp(st.duck, 0.0f, 1.0f);
    const float duck_rel = expf(-1.0f / (0.25f * kSampleRate));   // repeats come back over ~250 ms
    // T3-style loop filter: open in the middle; left sweeps a low-pass 20 kHz -> 250 Hz, right a high-pass
    // 20 Hz -> 4 kHz. Butterworth (Q 0.707, no peak), so even a frozen loop never grows.
    const float fx = Clamp(st.filter, -1.0f, 1.0f);
    const bool filt_on = fabsf(fx) > 0.02f, filt_hp = fx > 0.0f;
    float f_a1 = 0.0f, f_a2 = 0.0f, f_a3 = 0.0f;
    const float f_k = 1.41421356f;
    if (filt_on) {
      float fc = filt_hp ? 20.0f * powf(200.0f, fx) : 20000.0f * powf(0.0125f, -fx);
      float g = tanf(kPi * Clamp(fc, 10.0f, 20000.0f) / kSampleRate);
      f_a1 = 1.0f / (1.0f + g * (g + f_k)); f_a2 = g * f_a1; f_a3 = g * f_a2;
    }
    const float glide = st.skip ? kSkipGlide : kFreeGlide, slide = st.skip ? kSkipSlide : kMaxSlide;
    const float freeze_step = 1.0f / 441.0f, freeze_target = st.freeze ? 1.0f : 0.0f;
    for (int i = 0; i < n; ++i) {
      freeze_amt = freeze_target > freeze_amt ? fminf(1.0f, freeze_amt + freeze_step) : fmaxf(0.0f, freeze_amt - freeze_step);
      if (st.free) {
        // the Time knob as a tape speed control: glide, with the head speed capped so it never runs backwards
        float step = Clamp((target - delay_a) * glide, -slide, slide);
        delay_a += step;
        if (fading) delay_b += Clamp((target - delay_b) * glide, -slide, slide);
      } else if (!fading) { delay_a += (target - delay_a) * 0.00005f; delay_b = delay_a; }
      else delay_b += (target - delay_b) * 0.00005f;
      // wow ~0.55 Hz and flutter ~6.3 Hz; the right channel runs a quarter turn ahead, so the sides wander apart a
      // little, like a real machine's heads.
      float ws = wow_s * wcs + wow_c * wsn, wc = wow_c * wcs - wow_s * wsn; wow_s = ws; wow_c = wc;
      float fs = flut_s * fcs + flut_c * fsn, fc = flut_c * fcs - flut_s * fsn; flut_s = fs; flut_c = fc;
      float mod_l = wow_d * ws + flut_d * fs, mod_r = wow_d * wc + flut_d * fc;
      float wl = Read(delay_a + mod_l, 0), wr = Read(delay_a + mod_r, 1);
      if (fading) {
        float bl = Read(delay_b + mod_l, 0), br = Read(delay_b + mod_r, 1);
        float ga = cosf(0.5f * kPi * fade), gb = sinf(0.5f * kPi * fade);   // equal power: the heads are uncorrelated
        wl = wl * ga + bl * gb; wr = wr * ga + br * gb;
        fade += fade_step;
        if (fade >= 1.0f) { fading = false; fade = 0.0f; delay_a = delay_b; }
      }
      // the loop filter acts on every repeat, the first included, and again on each pass
      if (filt_on) {
        float* wp[2] = { &wl, &wr };
        for (int c = 0; c < 2; ++c) {
          float x = *wp[c], v3 = x - svf2[c];
          float v1 = f_a1 * svf1[c] + f_a2 * v3, v2 = svf2[c] + f_a2 * svf1[c] + f_a3 * v3;
          svf1[c] = 2.0f * v1 - svf1[c]; svf2[c] = 2.0f * v2 - svf2[c];
          *wp[c] = filt_hp ? x - f_k * v1 - v2 : v2;
        }
      }
      // the loop: two low-pass poles (Tone) and a 140 Hz high-pass, then saturation. Freeze closes the input and
      // takes the loop to unity: no Tone, no saturation, feedback 1, only the loop filter left.
      float in[2] = { send_l[i], send_r[i] }, w[2] = { wl, wr };
      const float fz = freeze_amt, open_in = 1.0f - fz, fbk = feedback + (1.0f - feedback) * fz;
      for (int c = 0; c < 2; ++c) {
        float x = in[c];
        if (low_cut_on) { lc1[c] += lc_a * (x - lc1[c]); x -= lc1[c]; lc2[c] += lc_a * (x - lc2[c]); x -= lc2[c]; }
        tone[c] += tone_a * (w[c] - tone[c]);
        damp[c] += damp_a * (tone[c] - damp[c]);
        rumble[c] += rumble_a * (damp[c] - rumble[c]);
        float colored = damp[c] - rumble[c];
        float fb = colored + (w[c] - colored) * fz;
        float sum = x * open_in + fb * fbk;
        float sat = Sat(sum * drive) * inv_drive;
        buf[write * 2 + c] = sat + (sum - sat) * fz;
      }
      write = (write + 1) & (kEchoLen - 1);
      // what you hear: width (mid/side) and duck (the repeats dip under the dry signal)
      float mid = 0.5f * (wl + wr), side = 0.5f * (wl - wr) * width;
      float dry = fmaxf(fabsf(out_l[i]), fabsf(out_r[i]));
      duck_env = dry > duck_env ? dry : duck_env * duck_rel;
      float g = 1.0f - duck * Clamp(duck_env * 2.5f, 0.0f, 0.9f);
      out_l[i] += (mid + side) * g;
      out_r[i] += (mid - side) * g;
    }
    float wn = 1.0f / sqrtf(wow_s * wow_s + wow_c * wow_c), fn = 1.0f / sqrtf(flut_s * flut_s + flut_c * flut_c);
    wow_s *= wn; wow_c *= wn; flut_s *= fn; flut_c *= fn;
  }
};

// ---------------------------------------------------------------- tape: Echo Out / Vinyl Brake / Backspin
// Records the final mix continuously. A release plays from that recording instead of the live signal for its
// length, then fades back to live:
//   0 Echo Out:    the last `segment` samples before the press, repeated, each repeat `feedback` quieter and darker
//   1 Vinyl Brake: playback slows from 1x to a stop
//   2 Backspin:    fast reverse (-3x), slowing to a stop
const int kTapeLen = 1 << 19;   // 11.9 s per channel

struct Tape {
  float* buf;          // [kTapeLen * 2]
  int write;
  bool active;
  int kind;
  float read_pos;      // fractional absolute index into buf (brake, backspin)
  int seg_start;       // Echo Out: first sample of the repeated segment
  int segment;         // Echo Out: segment length in samples
  float feedback, echo_gain;
  float lp[2];         // Echo Out: darkening per repeat
  float t, length;     // samples since start, total
  float fade;          // return crossfade, 0..1 (1 = live)

  void Init(float* mem) {
    buf = mem; memset(buf, 0, sizeof(float) * kTapeLen * 2);
    write = 0; active = false; fade = 1.0f; lp[0] = lp[1] = 0.0f; held[0] = held[1] = 0.0f;
  }

  void Stop() { active = false; fade = 1.0f; }   // Panic: back to live at once (the recording itself is harmless)

  void Start(int k, float len_samples, float segment_samples, float fb) {
    kind = k;
    length = Clamp(len_samples, 2205.0f, kTapeLen * 0.3f);
    t = 0.0f;
    active = true;
    read_pos = static_cast<float>((write - 1 + kTapeLen) & (kTapeLen - 1));
    segment = static_cast<int>(Clamp(segment_samples, 1102.0f, kTapeLen * 0.3f));
    seg_start = (write - segment + kTapeLen) & (kTapeLen - 1);
    feedback = Clamp(fb, 0.3f, 0.85f);
    echo_gain = 1.0f;
    lp[0] = lp[1] = 0.0f;
  }

  inline float Rate() const {
    float y = 1.0f - t / length;
    if (kind == 1) return y * y;            // brake: platter slows to a stop
    return -3.0f * y * y;                   // backspin: fast reverse, slowing
  }

  // In place on the final mix.
  void Process(float* l, float* r, int n) {
    for (int i = 0; i < n; ++i) {
      buf[write * 2] = l[i];
      buf[write * 2 + 1] = r[i];
      write = (write + 1) & (kTapeLen - 1);
      if (!active) {
        if (fade < 1.0f) {
          fade = fminf(1.0f, fade + 1.0f / 441.0f);   // 10 ms back to live
          l[i] = held[0] * (1.0f - fade) + l[i] * fade;
          r[i] = held[1] * (1.0f - fade) + r[i] * fade;
          held[0] *= 0.995f; held[1] *= 0.995f;
        }
        continue;
      }
      float tl, tr;
      if (kind == 0) {
        int k = static_cast<int>(t) % segment;
        if (k == 0 && t > 0.0f) echo_gain *= feedback;
        int idx = (seg_start + k) & (kTapeLen - 1);
        float a = 0.35f;   // one-pole low-pass, darkening a little more on every repeat
        lp[0] += a * (buf[idx * 2] - lp[0]);
        lp[1] += a * (buf[idx * 2 + 1] - lp[1]);
        float edge = fminf(1.0f, fminf(k, segment - k) / 64.0f);   // no clicks at the loop points
        tl = lp[0] * echo_gain * edge;
        tr = lp[1] * echo_gain * edge;
      } else {
        float rate = Rate();
        read_pos += rate;
        while (read_pos < 0.0f) read_pos += kTapeLen;
        while (read_pos >= kTapeLen) read_pos -= kTapeLen;
        int i0 = static_cast<int>(read_pos);
        float fr = read_pos - i0;
        int i1 = (i0 + 1) & (kTapeLen - 1);
        float g = fminf(1.0f, fabsf(rate) * 4.0f);   // fade out as the platter stops, avoids a DC step
        tl = (buf[i0 * 2] + (buf[i1 * 2] - buf[i0 * 2]) * fr) * g;
        tr = (buf[i0 * 2 + 1] + (buf[i1 * 2 + 1] - buf[i0 * 2 + 1]) * fr) * g;
      }
      // the first 64 samples crossfade from live into the tape
      float in = fminf(1.0f, t / 64.0f);
      l[i] = l[i] * (1.0f - in) + tl * in;
      r[i] = r[i] * (1.0f - in) + tr * in;
      held[0] = l[i]; held[1] = r[i];
      t += 1.0f;
      if (t >= length) { active = false; fade = 0.0f; }
    }
  }
  float held[2];       // last tape output, faded under the returning live signal
};

// ---------------------------------------------------------------- brickwall limiter
// Stereo-linked look-ahead peak limiter. Drive pushes the signal in, Ceiling is the absolute output maximum.
// The gain needed for each incoming sample is known kLookahead samples before that sample is played; a sliding
// minimum over that window, smoothed to reach its value within the window, pulls the gain down before the peak
// arrives (no distortion on transients), and a final clamp at the ceiling makes it a true brickwall even if the
// smoothing lags. Adds kLookahead samples (1.45 ms) of latency.
const int kLookahead = 64;

struct Limiter {
  float delay[kLookahead][2];
  float need[kLookahead];        // gain each delayed sample needs
  int pos;
  float gain;
  float gr_db;                   // last block's deepest gain reduction (for a display)

  void Init() { memset(this, 0, sizeof *this); gain = 1.0f; for (int i = 0; i < kLookahead; ++i) need[i] = 1.0f; }

  void Process(float* l, float* r, int n, float drive_db, float ceiling_db, float release_ms) {
    float drive = DbToGain(drive_db), ceiling = DbToGain(ceiling_db);
    float attack = 1.0f - expf(-1.0f / (kLookahead / 5.0f));            // ~99 % within the look-ahead
    float release = 1.0f - expf(-1.0f / (Clamp(release_ms, 1.0f, 2000.0f) * 0.001f * kSampleRate));
    float deepest = 1.0f;
    for (int i = 0; i < n; ++i) {
      float a = l[i] * drive, b = r[i] * drive;
      float peak = fmaxf(fabsf(a), fabsf(b));
      need[pos] = peak > ceiling ? ceiling / peak : 1.0f;
      float out_l = delay[pos][0], out_r = delay[pos][1];
      delay[pos][0] = a; delay[pos][1] = b;
      pos = (pos + 1) % kLookahead;
      float target = 1.0f;
      for (int k = 0; k < kLookahead; ++k) target = fminf(target, need[k]);
      gain += (target - gain) * (target < gain ? attack : release);
      float y_l = out_l * gain, y_r = out_r * gain;
      l[i] = Clamp(y_l, -ceiling, ceiling);    // the brickwall
      r[i] = Clamp(y_r, -ceiling, ceiling);
      if (gain < deepest) deepest = gain;
    }
    gr_db = 20.0f * log10f(fmaxf(deepest, 1e-6f));
  }
};

// ---------------------------------------------------------------- noise riser
struct Noise {
  uint32_t seed[2];
  BiquadCoefs hp, lp;
  BiquadState hps[2], lps[2];
  void Init(uint32_t s) { seed[0] = s | 1u; seed[1] = (s * 2654435761u) | 1u; memset(hps, 0, sizeof hps); memset(lps, 0, sizeof lps); }
  inline float White(int ch) {
    seed[ch] ^= seed[ch] << 13; seed[ch] ^= seed[ch] >> 17; seed[ch] ^= seed[ch] << 5;
    return (static_cast<int32_t>(seed[ch]) * (1.0f / 2147483648.0f));
  }
  void Clear() { memset(hps, 0, sizeof hps); memset(lps, 0, sizeof lps); }
  void Set(float hp_freq) { hp.HighPass(hp_freq, 0.9f); lp.LowPass(fminf(hp_freq * 6.0f, 16000.0f), 0.7f); }
  void Add(float* l, float* r, int n, float level) {
    if (level <= 0.0001f) return;
    for (int i = 0; i < n; ++i) {
      l[i] += level * lps[0].Run(lp, hps[0].Run(hp, White(0)));
      r[i] += level * lps[1].Run(lp, hps[1].Run(hp, White(1)));
    }
  }
};

}  // namespace rfx
