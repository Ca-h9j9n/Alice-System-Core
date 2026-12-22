// Portable, sample-clock MIDI fallback for libretro builds without FluidSynth.
// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

class SimpleMidi {
    struct Event { uint64_t tick, sample; uint32_t msg; };
    struct Voice {
        bool active = false, releasing = false;
        int channel = 0, note = 0, program = 0;
        double phase = 0, env = 0;
        uint32_t noise = 1;
    };
    std::vector<Event> events;
    std::array<Voice, 64> voices{};
    std::array<int, 16> program{}, volume{}, pan{}, bend{};
    size_t cursor = 0;
    uint64_t position = 0, length = 0;
    int rate = 44100, repeats = 0;
    bool looped = false;
    static uint32_t be(const std::vector<uint8_t>& b, size_t p, int n) {
        uint32_t x = 0;
        while (n-- && p < b.size()) x = (x << 8) | b[p++];
        return x;
    }
public:
    bool open(const std::vector<uint8_t>& b, int hz, int loops) {
        if (b.size() < 14 || be(b,0,4) != 0x4d546864 || be(b,4,4) < 6) return false;
        unsigned division = be(b,12,2), tracks = be(b,10,2);
        if (!division || division & 0x8000 || tracks > 256) return false;
        size_t p = 8 + be(b,4,4);
        for (unsigned t = 0; t < tracks; ++t) {
            if (p > b.size() || b.size()-p < 8 || be(b,p,4) != 0x4d54726b) return false;
            size_t size = be(b,p+4,4); p += 8;
            if (size > b.size()-p) return false;
            size_t end = p + size;
            uint64_t tick = 0;
            uint8_t running = 0;
            auto vlq = [&](uint32_t& value) {
                value = 0;
                for (int i=0; i<4 && p<end; ++i) {
                    uint8_t c=b[p++]; value=(value<<7)|(c&127);
                    if (!(c&128)) return true;
                }
                return false;
            };
            while (p < end) {
                uint32_t delta;
                if (!vlq(delta) || p >= end) return false;
                tick += delta;
                uint8_t status = b[p];
                if (status & 128) { ++p; if (status < 0xf0) running=status; }
                else { status=running; if (!status) return false; }
                if (status == 0xff) {
                    if (p >= end) return false;
                    int type=b[p++]; uint32_t n;
                    if (!vlq(n) || n > end-p) return false;
                    if (type == 0x51 && n == 3) events.push_back({tick,0,0x1000000u | be(b,p,3)});
                    p += n;
                } else if (status == 0xf0 || status == 0xf7) {
                    uint32_t n; if (!vlq(n) || n > end-p) return false; p += n; running=0;
                } else if (status < 0xf0) {
                    int n = ((status & 0xf0)==0xc0 || (status & 0xf0)==0xd0) ? 1 : 2;
                    if (size_t(n)>end-p) return false;
                    uint8_t a=b[p++], c=n==2 ? b[p++] : 0;
                    events.push_back({tick,0,uint32_t(status)|(uint32_t(a)<<8)|(uint32_t(c)<<16)});
                } else return false;
            }
        }
        if (events.empty()) return false;
        std::stable_sort(events.begin(), events.end(), [](auto& a, auto& b){return a.tick < b.tick;});
        long double sample = 0; uint64_t last = 0; uint32_t tempo = 500000;
        rate = hz;
        for (auto& e : events) {
            sample += (long double)(e.tick-last)*tempo*rate/(division*1000000.0L);
            if (sample > 0x1p52L) return false;
            e.sample = uint64_t(sample); last=e.tick;
            if (e.msg & 0x1000000u) tempo=e.msg & 0xffffffu;
        }
        length = uint64_t(sample) + rate/4;
        repeats = loops > 0 ? loops-1 : -1;
        reset_channels();
        return true;
    }
    void reset_channels() {
        voices = {}; program.fill(0); volume.fill(100); pan.fill(64); bend.fill(8192);
        cursor=0; position=0;
    }
    void render(int16_t* out, int frames) {
        constexpr double tau = 6.283185307179586;
        for (int i=0; i<frames; ++i) {
            if (position >= length) {
                looped=true;
                if (repeats != 0) { if (repeats > 0) --repeats; reset_channels(); }
                else { voices={}; continue; }
            }
            while (cursor < events.size() && events[cursor].sample <= position) {
                uint32_t m=events[cursor++].msg;
                if (m & 0x1000000u) continue;
                int ch=m&15, op=m&0xf0, a=(m>>8)&127, v=(m>>16)&127;
                if (op==0xc0) program[ch]=a;
                else if (op==0xe0) bend[ch]=a+(v<<7);
                else if (op==0xb0) {
                    if (a==7) volume[ch]=v;
                    if (a==10) pan[ch]=v;
                    if (a==120 || a==123) for (auto& w:voices) if (w.channel==ch) w.releasing=true;
                } else if (op==0x80 || (op==0x90 && !v)) {
                    for (auto& w:voices) if (w.active && w.channel==ch && w.note==a) w.releasing=true;
                } else if (op==0x90) {
                    auto it=std::find_if(voices.begin(),voices.end(),[](auto& w){return !w.active;});
                    if (it==voices.end()) it=voices.begin();
                    *it={true,false,ch,a,program[ch],0, v/127.0, uint32_t(a+1)};
                }
            }
            double l=0,r=0;
            for (auto& w:voices) if (w.active) {
                double freq=440.0*std::exp2((w.note-69+(bend[w.channel]-8192)/4096.0)/12.0);
                double x=std::sin(w.phase);
                if (w.channel==9) {
                    w.noise=w.noise*1664525u+1013904223u;
                    x=(int32_t(w.noise)>>8)/8388608.0;
                    w.env*=0.9995;
                } else {
                    // Different harmonic balances for GM program families.
                    double harmonic=(w.program/8==0 ? 0.32 : 0.16 + (w.program/8%4)*0.08);
                    x=(x+harmonic*std::sin(2*w.phase)+0.10*std::sin(3*w.phase))/1.5;
                }
                w.phase += tau*freq/rate;
                if (w.phase >= tau) w.phase=std::fmod(w.phase,tau);
                if (w.releasing) w.env*=0.997;
                if (w.env<0.0002) {w.active=false; continue;}
                double amp=x*w.env*volume[w.channel]/127.0*2600;
                l+=amp*(127-pan[w.channel])/127.0; r+=amp*pan[w.channel]/127.0;
            }
            auto mix=[](int16_t old, double x){return int16_t(std::clamp(double(old)+x,-32768.0,32767.0));};
            out[i*2]=mix(out[i*2],l); out[i*2+1]=mix(out[i*2+1],r);
            ++position;
        }
    }
    uint64_t duration_samples() const { return length; }
    bool has_looped() const { return looped; }
};
