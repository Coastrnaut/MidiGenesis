#pragma once
// Integer tick timeline, rational beats, PPQ, tempo map and meter map (MG-011).
#include <cstdint>
#include <numeric>
#include <string>
#include <vector>

#include "midigenesis/core/result.h"

namespace mg {

using Tick = std::int64_t;

struct Rational {
    std::int64_t num = 0;
    std::int64_t den = 1;
    Rational() = default;
    Rational(std::int64_t n, std::int64_t d = 1);
    Rational operator+(const Rational& o) const { return {num * o.den + o.num * den, den * o.den}; }
    Rational operator-(const Rational& o) const { return {num * o.den - o.num * den, den * o.den}; }
    Rational operator*(const Rational& o) const { return {num * o.num, den * o.den}; }
    Rational operator/(const Rational& o) const { return {num * o.den, den * o.num}; }
    bool operator==(const Rational& o) const { return num == o.num && den == o.den; }
    bool operator<(const Rational& o) const { return num * o.den < o.num * den; }
    double toDouble() const { return static_cast<double>(num) / static_cast<double>(den); }
};

struct TempoChange {
    Tick tick = 0;
    std::uint32_t microsPerQuarter = 500000;  // exact MIDI representation (120 BPM)
    double bpm() const { return 60'000'000.0 / static_cast<double>(microsPerQuarter); }
    static std::uint32_t microsFromBpm(double bpm);
};

struct MeterChange {
    int bar = 0;          // meter changes are anchored to bar boundaries (0-based bar index)
    int numerator = 4;
    int denominator = 4;  // power of two
};

struct BarPosition {
    int bar = 0;       // 0-based
    Tick tickInBar = 0;
};

class TimeMap {
public:
    explicit TimeMap(int ppq = 480);
    int ppq() const { return ppq_; }

    // Tempo
    void setTempo(Tick tick, double bpm);
    void setTempoMicros(Tick tick, std::uint32_t micros);
    const std::vector<TempoChange>& tempos() const { return tempos_; }
    double bpmAt(Tick tick) const;
    std::uint32_t microsAt(Tick tick) const;

    // Meter
    void setMeter(int bar, int numerator, int denominator);
    const std::vector<MeterChange>& meters() const { return meters_; }
    MeterChange meterAtBar(int bar) const;
    Tick ticksPerBar(int bar) const;
    Tick ticksPerBeat(int bar) const;  // beat = denominator note value
    Tick barToTick(int bar) const;
    BarPosition tickToBar(Tick tick) const;
    Tick meterTickAtBar(int bar) const { return barToTick(bar); }

    // Conversion (exact rational where possible)
    double tickToSeconds(Tick tick) const;
    Tick secondsToTick(double seconds) const;
    Rational tickToQuarters(Tick tick) const { return Rational(tick, ppq_); }
    Tick quartersToTick(const Rational& q) const;

    Status validate() const;

private:
    int ppq_;
    std::vector<TempoChange> tempos_;
    std::vector<MeterChange> meters_;
};

}  // namespace mg
