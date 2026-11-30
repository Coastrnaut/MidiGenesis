#include "midigenesis/core/time.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace mg {

Rational::Rational(std::int64_t n, std::int64_t d) {
    if (d == 0) throw std::invalid_argument("Rational: zero denominator");
    if (d < 0) { n = -n; d = -d; }
    std::int64_t g = std::gcd(n < 0 ? -n : n, d);
    if (g == 0) g = 1;
    num = n / g;
    den = d / g;
}

std::uint32_t TempoChange::microsFromBpm(double bpm) {
    if (!(bpm > 0.0) || !std::isfinite(bpm)) throw std::invalid_argument("tempo must be positive and finite");
    double us = std::round(60'000'000.0 / bpm);
    if (us < 1.0 || us > 16'777'215.0) throw std::out_of_range("tempo outside MIDI range");
    return static_cast<std::uint32_t>(us);
}

TimeMap::TimeMap(int ppq) : ppq_(ppq) {
    if (ppq <= 0 || ppq > 32767) throw std::invalid_argument("PPQ must be in 1..32767");
    tempos_.push_back({0, 500000});
    meters_.push_back({0, 4, 4});
}

void TimeMap::setTempo(Tick tick, double bpm) { setTempoMicros(tick, TempoChange::microsFromBpm(bpm)); }

void TimeMap::setTempoMicros(Tick tick, std::uint32_t micros) {
    if (tick < 0) throw std::invalid_argument("tempo tick negative");
    if (micros == 0 || micros > 16'777'215u) throw std::out_of_range("tempo micros outside MIDI range");
    auto it = std::find_if(tempos_.begin(), tempos_.end(), [&](const TempoChange& t) { return t.tick == tick; });
    if (it != tempos_.end()) { it->microsPerQuarter = micros; return; }
    tempos_.push_back({tick, micros});
    std::sort(tempos_.begin(), tempos_.end(), [](const TempoChange& a, const TempoChange& b) { return a.tick < b.tick; });
}

std::uint32_t TimeMap::microsAt(Tick tick) const {
    std::uint32_t m = tempos_.front().microsPerQuarter;
    for (const auto& t : tempos_) {
        if (t.tick <= tick) m = t.microsPerQuarter; else break;
    }
    return m;
}
double TimeMap::bpmAt(Tick tick) const { return 60'000'000.0 / static_cast<double>(microsAt(tick)); }

static bool isPow2(int v) { return v > 0 && (v & (v - 1)) == 0; }

void TimeMap::setMeter(int bar, int numerator, int denominator) {
    if (bar < 0) throw std::invalid_argument("meter bar negative");
    if (numerator < 1 || numerator > 64) throw std::invalid_argument("meter numerator out of range");
    if (!isPow2(denominator) || denominator > 64) throw std::invalid_argument("meter denominator must be power of two <= 64");
    if ((static_cast<Tick>(ppq_) * 4) % denominator != 0) throw std::invalid_argument("PPQ not divisible for meter denominator");
    auto it = std::find_if(meters_.begin(), meters_.end(), [&](const MeterChange& m) { return m.bar == bar; });
    if (it != meters_.end()) { it->numerator = numerator; it->denominator = denominator; return; }
    meters_.push_back({bar, numerator, denominator});
    std::sort(meters_.begin(), meters_.end(), [](const MeterChange& a, const MeterChange& b) { return a.bar < b.bar; });
}

MeterChange TimeMap::meterAtBar(int bar) const {
    MeterChange m = meters_.front();
    for (const auto& x : meters_) {
        if (x.bar <= bar) m = x; else break;
    }
    return m;
}

Tick TimeMap::ticksPerBeat(int bar) const {
    MeterChange m = meterAtBar(bar);
    return static_cast<Tick>(ppq_) * 4 / m.denominator;
}
Tick TimeMap::ticksPerBar(int bar) const { return ticksPerBeat(bar) * meterAtBar(bar).numerator; }

Tick TimeMap::barToTick(int bar) const {
    if (bar < 0) throw std::invalid_argument("bar negative");
    Tick t = 0;
    for (std::size_t i = 0; i < meters_.size(); ++i) {
        int segStart = meters_[i].bar;
        int segEnd = (i + 1 < meters_.size()) ? meters_[i + 1].bar : bar;
        if (segStart >= bar) break;
        int end = std::min(segEnd, bar);
        Tick tpb = static_cast<Tick>(ppq_) * 4 / meters_[i].denominator * meters_[i].numerator;
        t += tpb * (end - segStart);
    }
    return t;
}

BarPosition TimeMap::tickToBar(Tick tick) const {
    if (tick < 0) throw std::invalid_argument("tick negative");
    Tick t = 0;
    for (std::size_t i = 0; i < meters_.size(); ++i) {
        Tick tpb = static_cast<Tick>(ppq_) * 4 / meters_[i].denominator * meters_[i].numerator;
        bool last = i + 1 == meters_.size();
        if (!last) {
            Tick segTicks = tpb * (meters_[i + 1].bar - meters_[i].bar);
            if (tick < t + segTicks) {
                Tick off = tick - t;
                return {meters_[i].bar + static_cast<int>(off / tpb), off % tpb};
            }
            t += segTicks;
        } else {
            Tick off = tick - t;
            return {meters_[i].bar + static_cast<int>(off / tpb), off % tpb};
        }
    }
    return {0, tick};
}

double TimeMap::tickToSeconds(Tick tick) const {
    double secs = 0.0;
    Tick prev = 0;
    std::uint32_t micros = tempos_.front().microsPerQuarter;
    for (const auto& t : tempos_) {
        if (t.tick >= tick) break;
        secs += static_cast<double>(t.tick - prev) * micros / (1e6 * ppq_);
        prev = t.tick;
        micros = t.microsPerQuarter;
    }
    secs += static_cast<double>(tick - prev) * micros / (1e6 * ppq_);
    return secs;
}

Tick TimeMap::secondsToTick(double seconds) const {
    if (seconds <= 0) return 0;
    double secs = 0.0;
    Tick prev = 0;
    std::uint32_t micros = tempos_.front().microsPerQuarter;
    for (const auto& t : tempos_) {
        double segSecs = static_cast<double>(t.tick - prev) * micros / (1e6 * ppq_);
        if (secs + segSecs > seconds) break;
        secs += segSecs;
        prev = t.tick;
        micros = t.microsPerQuarter;
    }
    return prev + static_cast<Tick>(std::llround((seconds - secs) * 1e6 * ppq_ / micros));
}

Tick TimeMap::quartersToTick(const Rational& q) const {
    Rational t = q * Rational(ppq_);
    if (t.num % t.den != 0) throw std::invalid_argument("quarter position not representable at this PPQ");
    return t.num / t.den;
}

Status TimeMap::validate() const {
    if (tempos_.empty() || tempos_.front().tick != 0) return Status::fail("time.no_initial_tempo", "tempo map must start at tick 0");
    if (meters_.empty() || meters_.front().bar != 0) return Status::fail("time.no_initial_meter", "meter map must start at bar 0");
    for (std::size_t i = 1; i < tempos_.size(); ++i)
        if (tempos_[i].tick <= tempos_[i - 1].tick) return Status::fail("time.tempo_order", "tempo changes must be strictly increasing");
    for (std::size_t i = 1; i < meters_.size(); ++i)
        if (meters_[i].bar <= meters_[i - 1].bar) return Status::fail("time.meter_order", "meter changes must be strictly increasing");
    return okStatus();
}

}  // namespace mg
