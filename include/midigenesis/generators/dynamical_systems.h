#pragma once
// MG-238 dynamical systems research: six finite, bounded, deterministic strategies driven by classical dynamical
// systems implemented here from their published equations: the Rössler flow (Rössler 1976), Thomas' cyclically
// symmetric flow (Thomas 1999), the Ikeda ring-cavity map (Ikeda 1979; planar form of Hammel, Jones and Moloney 1985),
// the tent map on exact rationals, the sine circle map (Jensen, Bak and Bohr 1983) and the Chirikov standard map
// (Chirikov 1979). Flows use fixed-step RK4 in double precision with a fixed evaluation order; every loop has a fixed
// iteration count. Pure C++20, no Qt. See specs/238-mg-238-dynamical-systems-research.
#include <string>
#include <vector>

#include "midigenesis/generators/math.h"

namespace mg::gen::dyn {

inline constexpr int kMinBars = 2;
inline constexpr int kMinSpan = 12;     // high - low
inline constexpr int kMaxSteps = 8192;  // half-beat steps per run

struct V3 { double x = 0, y = 0, z = 0; };
struct V2 { double x = 0, y = 0; };

// min(levels - 1, floor(levels * (clamp(v, lo, hi) - lo) / (hi - lo))).
int quantise(double v, double lo, double hi, int levels);

// Flows: samples after a fixed transient, one every 10 RK4 steps (Rössler dt 0.02, transient 500; Thomas dt 0.05,
// transient 400).
V3 rosslerDerivative(V3 s);  // a = b = 0.2, c = 5.7
V3 thomasDerivative(V3 s);   // b = 0.208186
std::vector<V3> rosslerSamples(V3 init, int count);
std::vector<V3> thomasSamples(V3 init, int count);

// Ikeda map, u = 0.9: t = 0.4 - 6 / (1 + x^2 + y^2); x' = 1 + u (x cos t - y sin t); y' = u (x sin t + y cos t).
V2 ikedaStep(V2 s);
std::vector<V2> ikedaOrbit(V2 init, int count);  // after 100 transient iterates

// Tent map on x = p / q (q odd): p -> q - |q - 2p|; exact. First element p0.
std::vector<int> tentOrbit(int q, int p0, int count);

// Lifted sine circle map theta' = theta + omega - k / (2 pi) sin(2 pi theta); returns count + 1 values.
std::vector<double> circleLift(double theta0, double omega, double k, int count);

// Standard map on [0, 2 pi)^2, state (theta, p): p' = p + k sin theta, theta' = theta + p' (both mod 2 pi).
V2 standardStep(V2 s, double k);
std::vector<V2> standardOrbit(V2 init, double k, int count);  // count + 1 states, first = init

// Seeded initial conditions, i in 0..15.
V3 rosslerInit(int i);
V3 thomasInit(int i);
V2 ikedaInit(int i);
V2 standardInit(int i);
const std::vector<int>& tentDenominators();      // {11, 13, 19, 23, 25, 27, 29, 31}
const std::vector<double>& circleOmegas();       // {0.30, 0.38, 0.42, 0.50, 0.58, 0.62}
const std::vector<double>& standardKs();         // {0.6, 0.97, 1.5}

// The notes strategy `id` renders from the same stream the registered strategy receives.
Result<std::vector<Note>> dynamicalStrategy(const std::string& id, const StrategyInput& in, RandomStream& rng);

// Appends the six MG-238 strategies (ds_*). Called at the end of registerBuiltinStrategies.
void registerDynamicalSystemStrategies(GeneratorRegistry& r);

}  // namespace mg::gen::dyn
