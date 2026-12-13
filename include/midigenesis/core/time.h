#pragma once
// Integer tick timeline, rational beats, PPQ, tempo map and meter map (MG-011).
#include <cstdint>
#include <numeric>
#include <string>
#include <string_view>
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

// MG-513 musical position: 0-based bar, beat (the meter's denominator note) and tick within the beat.
struct MusicalPosition {
    int bar = 0;
    int beat = 0;
    Tick tick = 0;
    bool operator==(const MusicalPosition&) const = default;
};
// "bar.beat.tick" with 1-based bar and beat and a 0-based tick, e.g. "3.1.0".
std::string formatPosition(const MusicalPosition& p);
Result<MusicalPosition> parsePosition(std::string_view text);  // time.bad_position

// tickToBar stops counting here (0-based), so a bar number never overflows, also not the one after it.
inline constexpr int kLastBar = 2'000'000'000;

class TimeMap {
public:
    explicit TimeMap(int ppq = 480);
    int ppq() const { return ppq_; }

    // Tempo
    void setTempo(Tick tick, double bpm);
    void setTempoMicros(Tick tick, std::uint32_t micros);
    // MG-3550: many changes with one sort. The result is that of setTempoMicros (setMeter) for each change in the given order: a later
    // change replaces an earlier one at the same place. An invalid change throws what the single call throws, and nothing is changed.
    void setTempos(const std::vector<TempoChange>& changes);
    void setMeters(const std::vector<MeterChange>& changes);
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

    // MG-513 exact conversions (additive: the functions above are unchanged and keep their results).
    // Exact elapsed microseconds (stepwise integer tempo map); throws std::invalid_argument for a negative tick and
    // std::overflow_error ("time.overflow") instead of returning a wrong value.
    Rational tickToMicros(Tick tick) const;
    Tick microsToTickExact(const Rational& micros) const;  // largest tick whose exact time <= micros (floor)
    Tick microsToTick(std::int64_t micros) const;          // floor; <= 0 gives 0
    MusicalPosition positionAt(Tick tick) const;           // throws std::invalid_argument for a negative tick
    Result<Tick> tickAt(const MusicalPosition& p) const;   // time.bad_position
    MusicalPosition positionAtSeconds(double seconds) const;  // floor to the microsecond, then to the tick

    Status validate() const;

private:
    int ppq_;
    std::vector<TempoChange> tempos_;
    std::vector<MeterChange> meters_;
    std::vector<Tick> meterStarts_;  // the first tick of each metre change

    std::size_t meterIndexAtBar(int bar) const;
    Tick barLength(const MeterChange& m) const { return static_cast<Tick>(ppq_) * 4 / m.denominator * m.numerator; }
    void updateMeterStarts(std::size_t from);
    void checkMeter(const MeterChange& m) const;
};

}  // namespace mg
