// Everything heard in the game is synthesised here; there are no sound files.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <mmsystem.h>
#include "net.h"
#include <atomic>
#include <mutex>
#include <thread>
#include <vector>
namespace {
constexpr int SR = 44100, N = 1024, BUFS = 4;
struct Note { float delay, f0, f1, dur, vol, noise; int wave; float curve; }; // wave: 0 sine, 1 triangle, 2 soft square, 3 bell
struct Voice { Note n; float t, ph, ph2, lp; };
std::vector<Note> recipe(Sfx s) {
    switch (s) {
    case S_POP: return {{0, 280, 720, .09f, .5f, 0, 0, 2}, {0, 90, 60, .05f, .4f, .4f, 0, 2}};
    case S_SHOOT: return {{0, 520, 130, .16f, .5f, .25f, 0, 2}, {0, 90, 50, .1f, .5f, .5f, 0, 2}};
    case S_SPARK: return {{0, 980, 320, .13f, .28f, .15f, 1, 2}, {0, 1900, 900, .06f, .12f, .5f, 0, 2}};
    case S_EAT: return {{0, 240, 160, .07f, .5f, .5f, 1, 2}, {.09f, 260, 150, .07f, .5f, .5f, 1, 2}, {.19f, 280, 420, .10f, .4f, .1f, 0, 2}};
    case S_HAPPY: return {{0, 660, 670, .16f, .3f, 0, 3, 2}, {.09f, 880, 890, .16f, .3f, 0, 3, 2}, {.18f, 1175, 1180, .32f, .3f, 0, 3, 2}};
    case S_RUBY: return {{0, 1320, 1320, .30f, .22f, 0, 3, 3}, {.05f, 1980, 1980, .35f, .16f, 0, 3, 3}};
    case S_COIN: return {{0, 988, 988, .09f, .28f, 0, 3, 1.5f}, {.07f, 1319, 1319, .34f, .30f, 0, 3, 3}};
    case S_BUILD: return {{0, 130, 70, .14f, .7f, .5f, 1, 2}, {.13f, 150, 80, .14f, .7f, .5f, 1, 2}, {.27f, 523, 523, .3f, .2f, 0, 3, 2}, {.33f, 784, 784, .4f, .2f, 0, 3, 2}};
    case S_CLICK: return {{0, 700, 500, .035f, .22f, .2f, 1, 1}};
    case S_ERROR: return {{0, 210, 190, .10f, .3f, 0, 2, 1}, {.11f, 165, 150, .16f, .3f, 0, 2, 1}};
    case S_HURT: return {{0, 260, 90, .22f, .7f, .35f, 1, 2}, {0, 80, 45, .2f, .7f, .2f, 0, 2}};
    case S_HIT: return {{0, 340, 120, .07f, .4f, .6f, 1, 2}};
    case S_FOEDIE: return {{0, 420, 70, .4f, .4f, .3f, 1, 2}, {.05f, 900, 200, .3f, .15f, .6f, 0, 2}};
    case S_ROAR: return {{0, 95, 48, 1.1f, .8f, .45f, 2, 1.2f}, {0, 140, 62, .9f, .5f, .3f, 1, 1.2f}};
    case S_SLAM: return {{0, 95, 32, .45f, 1.f, .25f, 0, 2}, {0, 300, 80, .14f, .5f, .9f, 0, 2}};
    case S_ZAP: return {{0, 720, 210, .2f, .3f, .2f, 2, 2}};
    case S_JUMP: return {{0, 190, 330, .10f, .25f, .2f, 0, 1.5f}};
    case S_LAND: return {{0, 110, 60, .10f, .5f, .6f, 0, 2}};
    case S_STEP: return {{0, 150, 80, .055f, .28f, .85f, 0, 2}};
    case S_CHIRP: return {{0, 620, 940, .08f, .3f, 0, 0, 1}, {.10f, 800, 1180, .10f, .3f, 0, 0, 1.4f}};
    case S_QUEST: return {{0, 523, 523, .22f, .26f, 0, 3, 2}, {.11f, 659, 659, .22f, .26f, 0, 3, 2}, {.22f, 784, 784, .24f, .26f, 0, 3, 2}, {.34f, 1047, 1047, .7f, .28f, 0, 3, 2}};
    case S_DEATH: return {{0, 330, 300, .4f, .4f, 0, 1, 1.5f}, {.32f, 262, 240, .4f, .4f, 0, 1, 1.5f}, {.64f, 175, 90, 1.3f, .5f, .05f, 1, 1.5f}};
    case S_WIN: return {{0, 392, 392, .3f, .3f, 0, 3, 2}, {.15f, 523, 523, .3f, .3f, 0, 3, 2}, {.30f, 659, 659, .3f, .3f, 0, 3, 2}, {.45f, 784, 784, 1.2f, .35f, 0, 3, 2}, {.45f, 1047, 1047, 1.4f, .25f, 0, 3, 2}};
    case S_BELL: return {{0, 220, 219, 2.6f, .6f, 0, 3, 2.4f}, {0, 554, 552, 1.8f, .3f, 0, 3, 2.4f}, {0, 881, 880, 1.2f, .18f, 0, 3, 2.4f}};
    case S_SPLASH: return {{0, 600, 150, .35f, .5f, 1, 0, 2}};
    case S_UPGRADE: return {{0, 440, 440, .15f, .28f, 0, 3, 2}, {.08f, 660, 660, .15f, .28f, 0, 3, 2}, {.16f, 990, 990, .5f, .3f, 0, 3, 2}, {0, 100, 60, .15f, .5f, .5f, 0, 2}};
    case S_CHOP: return {{0, 210, 90, .09f, .6f, .55f, 1, 2}, {0, 620, 300, .05f, .3f, .3f, 1, 2}};
    case S_CLANG: return {{0, 1240, 1236, .5f, .26f, 0, 3, 3}, {0, 2130, 2126, .3f, .14f, 0, 3, 3}, {0, 160, 90, .06f, .5f, .5f, 1, 2}};
    case S_SAW: return {{0, 520, 760, .12f, .20f, .9f, 2, 1}};
    default: return {{0, 880, 860, .09f, .25f, 0, 2, 1}, {.13f, 880, 860, .09f, .25f, 0, 2, 1}};
    }
}
std::mutex mu; std::vector<Voice> pending; Beds beds; std::atomic<bool> run{false}; std::thread th; HWAVEOUT dev; HANDLE ev;
uint32_t rs = 12345; float rnd() { rs ^= rs << 13; rs ^= rs >> 17; rs ^= rs << 5; return float(rs) * (2.f / 4294967296.f) - 1; }
void loop() {
    WAVEFORMATEX f{WAVE_FORMAT_PCM, 2, SR, SR * 4, 4, 16, 0}; ev = CreateEventA(nullptr, FALSE, FALSE, nullptr);
    if (waveOutOpen(&dev, WAVE_MAPPER, &f, DWORD_PTR(ev), 0, CALLBACK_EVENT) != MMSYSERR_NOERROR) return; // no sound card: play on in silence
    static int16_t pcm[BUFS][N * 2]; WAVEHDR h[BUFS]{}; for (int i = 0; i < BUFS; i++) { h[i].lpData = LPSTR(pcm[i]); h[i].dwBufferLength = sizeof pcm[i]; waveOutPrepareHeader(dev, &h[i], sizeof h[i]); h[i].dwFlags |= WHDR_DONE; }
    std::vector<Voice> vs; Beds b{}; double T = 0; float w1 = 0, w2 = 0, s1 = 0, s2 = 0, r1 = 0, j1 = 0, sea = 0, noteT = 1.5f, drum = 0, dph = 0; int beat = 0;
    static float dl[2][SR]; int dp = 0; const int taps[4] = {7001, 11003, 16007, 21001};
    static const float scaleA[7] = {261.6f, 293.7f, 329.6f, 392, 440, 523.3f, 587.3f}, scaleB[7] = {220, 261.6f, 293.7f, 311.1f, 392, 440, 466.2f};
    while (run) {
        bool any = false;
        for (auto& q : h) if (q.dwFlags & WHDR_DONE) {
            any = true; Beds t; { std::lock_guard<std::mutex> g(mu); vs.insert(vs.end(), pending.begin(), pending.end()); pending.clear(); t = beds; }
            int16_t* o = reinterpret_cast<int16_t*>(q.lpData);
            for (int i = 0; i < N; i++) {
                float k = .0002f; for (float Beds::*m : {&Beds::suck, &Beds::wind, &Beds::night, &Beds::sea, &Beds::rumble, &Beds::boss, &Beds::gloom, &Beds::jet, &Beds::master}) b.*m += (t.*m - b.*m) * k;
                T += 1.0 / SR; float x = 0, wet = 0, n = rnd();
                noteT -= 1.f / SR;
                if (noteT <= 0 && b.boss < .3f) { const float* sc = t.scale ? scaleB : scaleA; float v = .055f * (1 - b.gloom * .4f); float fr = sc[(rs >> 9) % 7] * (((rs >> 17) & 3) == 0 ? 2.f : 1.f); vs.push_back({{0, fr, fr, 2.4f, v, 0, 3, 2.2f}, 0, 0, 0, 0}); if (((rs >> 21) & 3) == 0) vs.push_back({{.02f, fr * .5f, fr * .5f, 3.2f, v, 0, 1, 1.6f}, 0, 0, 0, 0}); static const float gaps[4] = {.45f, .9f, 1.8f, 3.2f}; noteT = gaps[(rs >> 13) & 3]; }
                w1 += (n - w1) * (.012f + .010f * sinf(float(T) * .37f)); w2 += (w1 - w2) * .03f; x += w2 * 2.6f * b.wind;
                s1 += (n - s1) * (.10f + .05f * b.suck); s2 += (s1 - s2) * .22f; x += (s1 - s2) * .42f * b.suck + sinf(float(T) * TAU * 92) * .05f * b.suck;
                sea += (n - sea) * .05f; x += sea * .40f * b.sea * powf(.5f + .5f * sinf(float(T) * .75f), 2.f);
                r1 += (n - r1) * .006f; x += r1 * 2.6f * b.rumble;
                if (b.jet > .01f) { j1 += (n - j1) * .055f; x += (j1 * 1.5f + sinf(float(T) * TAU * 71 + j1 * 5) * .10f) * b.jet * .55f; } // the jetpack: a warm roar with a hum below
                if (b.night > .01f) { float c = fmodf(float(T), 1.3f); float e = c < .42f ? powf(fabsf(sinf(c * 52)), 3.f) : 0; x += sinf(float(T) * TAU * 4150) * .014f * e * b.night; float c2 = fmodf(float(T) + .7f, 2.9f); if (c2 < .5f) x += sinf(float(T) * TAU * 3480) * .009f * powf(fabsf(sinf(c2 * 40)), 3.f) * b.night; }
                if (b.gloom > .01f) x += (sinf(float(T) * TAU * 55) + .6f * sinf(float(T) * TAU * 58.3f) + .3f * sinf(float(T) * TAU * 82.6f)) * .045f * b.gloom;
                if (b.boss > .02f) { drum -= 1.f / SR; if (drum <= 0) { drum = .24f; beat = (beat + 1) & 15; dph = 0; if (beat % 4 == 0) { static const float bs[4] = {55, 55, 65.4f, 49}; float fr = bs[(beat / 4) & 3]; vs.push_back({{0, fr * 2, fr * 2, .9f, .16f * b.boss, 0, 2, 1.2f}, 0, 0, 0, 0}); } }
                    static const float pat[16] = {1, 0, .4f, 0, .8f, 0, .3f, .5f, 1, 0, .4f, .6f, .8f, .3f, .5f, .7f}; float e = .24f - drum; dph += (48 + 110 * expf(-e * 40)) / SR; x += sinf(dph * TAU) * expf(-e * 14) * .42f * pat[beat] * b.boss; x += (n - s1) * expf(-e * 60) * .05f * b.boss; }
                for (auto& v : vs) { if (v.n.delay > 0) { v.n.delay -= 1.f / SR; continue; } float u = v.t / v.n.dur; if (u >= 1) continue; float fr = v.n.f0 + (v.n.f1 - v.n.f0) * u; v.ph += fr / SR; if (v.ph > 1) v.ph -= 1; v.ph2 += fr * 2.76f / SR; if (v.ph2 > 1) v.ph2 -= 1; float s = sinf(v.ph * TAU);
                    if (v.n.wave == 1) s = 4 * fabsf(v.ph - .5f) - 1; else if (v.n.wave == 2) s = tanhf(s * 3) * .6f; else if (v.n.wave == 3) s = s + .28f * sinf(v.ph2 * TAU) * (1 - u) * (1 - u); v.lp += (n - v.lp) * std::min(1.f, fr * 6 / SR + .04f); s = s * (1 - v.n.noise) + v.lp * 1.8f * v.n.noise;
                    float e = powf(1 - u, v.n.curve) * std::min(1.f, v.t * 350) * v.n.vol; x += s * e * .55f; wet += s * e * (v.n.wave == 3 ? .55f : .16f); v.t += 1.f / SR; }
                float L = 0, Rr = 0; for (int k2 = 0; k2 < 4; k2++) { int p = (dp - taps[k2] + SR) % SR; (k2 & 1 ? L : Rr) += dl[k2 & 1][p]; } dl[0][dp] = wet + Rr * .34f; dl[1][dp] = wet * .8f + L * .34f; dp = (dp + 1) % SR;
                float m = b.master * .9f; o[i * 2] = int16_t(tanhf((x + L * .5f) * m) * 30000); o[i * 2 + 1] = int16_t(tanhf((x + Rr * .5f) * m) * 30000);
            }
            std::erase_if(vs, [](const Voice& v) { return v.t >= v.n.dur; }); if (vs.size() > 40) vs.erase(vs.begin(), vs.end() - 40);
            q.dwFlags &= ~DWORD(WHDR_DONE); waveOutWrite(dev, &q, sizeof q);
        }
        if (!any) WaitForSingleObject(ev, 50);
    }
    waveOutReset(dev); for (auto& q : h) waveOutUnprepareHeader(dev, &q, sizeof q); waveOutClose(dev);
}
} // namespace
uint32_t g_ears = 1;
void audioInit() { run = true; th = std::thread(loop); }
void audioShutdown() { if (run) { run = false; th.join(); } }
void sfx(Sfx s, float vol, float pitch) { if (g_net.sharing()) g_net.sound(s, vol, pitch); if (!run || vol < .02f || !(g_ears & 1)) return; auto r = recipe(s); std::lock_guard<std::mutex> g(mu); if (pending.size() > 60) return; for (Note n : r) { n.vol *= vol; n.f0 *= pitch; n.f1 *= pitch; pending.push_back({n, 0, 0, 0, 0}); } }
void audioBeds(const Beds& b) { std::lock_guard<std::mutex> g(mu); beds = b; }
