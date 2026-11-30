#pragma once
// MG-245 narrative energy planning: five seeded, bounded arrangement strategies that realise a per-bar energy target
// through density, dynamics and register only. Energy model (exact, read from the notes of bar b):
//   E_b = (D_b + V_b + R_b) / 3,  D_b = onsets / N,  V_b = (velocity - 40) / 80,  R_b = highest rank / (P - 1)
// with N half beats per bar, one velocity per bar and P scale pitches in the register. A component target t is
// realised as onsets clamp(round(t N), 1, N), velocity 40 + round(80 t) and highest rank round(t (P - 1)), so
// |E_b - target_b| <= (1 / N + 1 / 160 + 1 / (2 (P - 1))) / 3. Pure C++20, no Qt.
// See specs/245-mg-245-narrative-energy-planning.
#include <string>
#include <vector>

#include "midigenesis/generators/math.h"

namespace mg::gen::ne {

inline constexpr int kMinBars = 4;
inline constexpr int kMinSpan = 12;      // high - low
inline constexpr int kMaxSteps = 8192;   // half-beat steps per run

// Per-bar component targets in [0, 1] for density, dynamics and register.
struct Target { double density; double dynamics; double reg; double energy() const { return (density + dynamics + reg) / 3.0; } };

// The per-bar targets of strategy `id` for `bars` bars; draws the plan's seeded choices from rng first (the strategy
// draws them from the same stream before choosing pitches). Error energy.unknown_strategy for an unknown id.
Result<std::vector<Target>> targetCurve(const std::string& id, int bars, RandomStream& rng);
// Bar centre position x_b = (b + 1/2) / bars.
double barPosition(int b, int bars);
// Piecewise-linear interpolation through (x_i, y_i), x ascending; clamped outside.
double piecewiseLinear(const std::vector<double>& xs, const std::vector<double>& ys, double x);
// Realisation of a component target (see header comment).
int onsetsFor(double t, int n);
int velocityFor(double t);
int highestRankFor(double t, int positions);
// The guaranteed bound on |E_b - target energy| for N half beats and P positions.
double realisationBound(int n, int positions);

// The notes strategy `id` renders from the same stream the registered strategy receives.
Result<std::vector<Note>> narrativeEnergyStrategy(const std::string& id, const StrategyInput& in, RandomStream& rng);

// Appends the five MG-245 strategies (ne_*). Called at the end of registerBuiltinStrategies.
void registerNarrativeEnergyStrategies(GeneratorRegistry& r);

}  // namespace mg::gen::ne
