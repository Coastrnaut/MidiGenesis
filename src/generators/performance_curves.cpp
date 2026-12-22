#include "performance_curves.h"

#include <algorithm>
#include <cmath>
#include <complex>
#include <numeric>
#include <map>
#include "midigenesis/generators/math.h"
#include "midigenesis/generators/generators.h"
#include <set>
#include <utility>

#include "midigenesis/core/portable_math.h"
#include "midigenesis/generators/dynamical_systems.h"
#include "midigenesis/generators/integer_sequences.h"
#include "midigenesis/generators/reaction_automata.h"

namespace mg::gen {
namespace {
using Values = std::vector<double>;
using Events = std::vector<Note>;
using R = Result<Events>;
using Driver = Result<Values> (*)(const StrategyInput&, RandomStream&);
struct Curve {
    PerformanceEditor descriptor;
    Driver driver;
};

// Scalar transforms only. Consume the supplied velocity distribution, never
// the pitch, note-placement or part-writing path of the corresponding engine.
template<class T>
Values samples(const std::vector<T>& input) {
    Values values;
    for (auto v : input) values.push_back(static_cast<double>(v));
    return values;
}

Values totals(const std::vector<std::vector<int>>& rows) {
    Values values;
    for (const auto& row : rows) values.push_back(std::accumulate(row.begin(),row.end(),0.0));
    return values;
}

Result<Values> flow(bool rossler, bool split) {
    AttractorSpec a;
    a.steps = split ? 1600 : 1200;
    if (rossler) {
        a.system = "rossler";
        a.a = 0.2;
        a.b = 0.2;
        a.c = 5.7;
        a.steps = 3000;
    }
    auto orbit = attractor(a);
    if (!orbit) return orbit.error();
    Values v;
    for (std::size_t i = 0; i < orbit->size(); i += rossler ? 20 : split ? 12 : 8) {
        const auto& p = orbit->at(i);
        v.push_back(rossler ? p.y : p.x);
        if (split) v.push_back(p.z);
    }
    return v;
}

std::vector<int> binary(int count, double probability, RandomStream& rng) {
    std::vector<int> row(static_cast<std::size_t>(count));
    for (auto& x : row) x = rng.chance(probability) ? 1 : 0;
    return row;
}

const Curve* findCurve(const std::string& id) {
    static const std::map<std::string,Curve> curves{
        {"fibonacci_degrees", {{"velocity","dynamics","velocity ranks: Fibonacci residues mod 7"},
            [](const StrategyInput&, RandomStream&) -> Result<Values> {
                return samples(mapToDegrees(seq::fibonacci(48),7));
            }}},
        {"lucas_degrees", {{"velocity","dynamics","velocity ranks: Lucas residues mod 8"},
            [](const StrategyInput&, RandomStream&) -> Result<Values> {
                return samples(mapToDegrees(seq::lucas(40),8));
            }}},
        {"catalan_contour", {{"velocity","dynamics","velocity ranks: Catalan ten-term reset"},
            [](const StrategyInput&, RandomStream&) -> Result<Values> {
                return samples(seq::catalan(10));
            }}},
        {"collatz_melody", {{"velocity","dynamics","velocity ranks: Collatz orbit of 27"},
            [](const StrategyInput&, RandomStream&) -> Result<Values> {
                return samples(seq::collatz(27,200));
            }}},
        {"recaman_melody", {{"velocity","dynamics","velocity ranks: Recaman residues mod 15"},
            [](const StrategyInput&, RandomStream&) -> Result<Values> {
                return samples(mapToDegrees(seq::recaman(64),15));
            }}},
        {"van_der_corput_melody", {{"velocity","dynamics","velocity ranks: base-two radical inverse"},
            [](const StrategyInput&, RandomStream&) -> Result<Values> {
                return seq::vanDerCorput(64,2);
            }}},
        {"stern_diatomic_melody", {{"velocity","dynamics","velocity ranks: Stern residues mod 11"},
            [](const StrategyInput&, RandomStream&) -> Result<Values> {
                return samples(mapToDegrees(seq::sternDiatomic(64),11));
            }}},
        {"norgard_infinity_series", {{"velocity","dynamics","velocity ranks: infinity series clamped at seven"},
            [](const StrategyInput&, RandomStream&) -> Result<Values> {
                auto v = samples(seq::norgard(64));
                for (auto& x : v) x = std::clamp(x,-7.0,7.0);
                return v;
            }}},
        {"is_rudin_shapiro_walk", {{"velocity","dynamics","velocity ranks: cumulative Rudin-Shapiro signs"},
            [](const StrategyInput&, RandomStream&) -> Result<Values> {
                Values v;
                int level = 0;
                for (int i=0;i<64;++i) v.push_back(level += intseq::rudinShapiro(i));
                return v;
            }}},
        {"is_golomb_staircase", {{"velocity","dynamics","velocity ranks: Golomb staircase"},
            [](const StrategyInput&, RandomStream&) -> Result<Values> {
                return samples(seq::golomb(64));
            }}},
        {"is_prime_gap_rhythm", {{"velocity","dynamics","velocity ranks: successive prime gaps"},
            [](const StrategyInput&, RandomStream&) -> Result<Values> {
                return samples(intseq::primeGaps(64));
            }}},
        {"is_beatty_hocket", {{"velocity","dynamics","velocity ranks: differences of consecutive Beatty values"},
            [](const StrategyInput&, RandomStream&) -> Result<Values> {
                Values v;
                for (int i=1;i<=64;++i) v.push_back(static_cast<double>(intseq::beattySqrt2(i+1)-intseq::beattySqrt2(i)));
                return v;
            }}},
        {"ca_rule110_melody", {{"velocity","dynamics","velocity ranks: rule 110 population"},
            [](const StrategyInput&, RandomStream&) -> Result<Values> {
                return totals(elementaryCA(110,12,63,{0,0,0,0,0,0,0,0,0,0,0,1}));
            }}},
        {"ca_rule90_texture", {{"velocity","dynamics","velocity ranks: rule 90 live cells"},
            [](const StrategyInput&, RandomStream&) -> Result<Values> {
                return totals(elementaryCA(90,15,15));
            }}},
        {"ca_rule184_pulse", {{"velocity","dynamics","velocity ranks: rule 184 local traffic density"},
            [](const StrategyInput&, RandomStream& rng) -> Result<Values> {
                Values v;
                for (const auto& row : elementaryCA(184,24,127,binary(24,0.45,rng)))
                    v.push_back(std::accumulate(row.begin()+6,row.begin()+18,0.0));
                return v;
            }}},
        {"life_texture", {{"velocity","dynamics","velocity ranks: population in the active Life column"},
            [](const StrategyInput&, RandomStream& rng) -> Result<Values> {
                std::vector<std::vector<int>> state(8);
                for (auto& row : state) row=binary(8,0.35,rng);
                Values v;
                for (int step=0;step<64;++step) {
                    int live=0;
                    for (const auto& row : state) live+=row[v.size()%8];
                    state=lifeSteps(state,1);
                    v.push_back(live);
                }
                return v;
            }}},
        {"ra_gray_scott_rhythm", {{"velocity","dynamics","velocity ranks: Gray-Scott concentration"},
            [](const StrategyInput&, RandomStream& rng) -> Result<Values> {
                Values v;
                for (const auto& row : ra::grayScottBars(8,rng.range(0,7),16))
                    for (auto x : row) v.push_back(x);
                return v;
            }}},
        {"ra_excitable_ring", {{"velocity","dynamics","velocity ranks: excitation count on ring"},
            [](const StrategyInput&, RandomStream& rng) -> Result<Values> {
                Values v;
                for (const auto& row : ra::excitableRun(15,rng.range(0,14),9,128))
                    v.push_back(static_cast<double>(std::count(row.begin(),row.end(),1)));
                return v;
            }}},
        {"ra_cyclic_waves", {{"velocity","dynamics","velocity ranks: changed cells in cyclic update"},
            [](const StrategyInput&, RandomStream& rng) -> Result<Values> {
                std::vector<int> state(16);
                for (auto& x : state) x=rng.range(0,2);
                Values v;
                for (int i=0;i<64;++i) {
                    auto next=ra::cyclicUpdate(state,3);
                    int changed=0;
                    for (std::size_t j=0;j<next.size();++j) if (next[j]!=state[j]) ++changed;
                    v.push_back(changed);
                    state=std::move(next);
                }
                return v;
            }}},
        {"ra_coupled_cells", {{"velocity","dynamics","velocity ranks: three oscillator firing count"},
            [](const StrategyInput&, RandomStream& rng) -> Result<Values> {
                Values v;
                // One draw per statement: C++ leaves argument order unspecified, and MSVC drew the coupling first (right to
                // left) while Clang drew the cells first. This keeps MSVC's order, so Windows output is unchanged.
                const auto coupling = rng.range(1,2);
                const auto c0 = rng.range(0,7);
                const auto c1 = rng.range(0,7);
                const auto c2 = rng.range(0,7);
                for (const auto& row : ra::coupledRun({c0,c1,c2},8,coupling,128))
                    v.push_back(static_cast<double>(row.size()));
                return v;
            }}},
        {"ra_reversible_palindrome", {{"velocity","dynamics","velocity ranks: reversible automaton population"},
            [](const StrategyInput&, RandomStream& rng) -> Result<Values> {
                std::vector<int> prev(8,0), row=binary(8,0.5,rng);
                Values v;
                for (int i=0;i<16;++i) {
                    v.push_back(std::accumulate(row.begin(),row.end(),0.0));
                    auto next=ra::reversibleNext(prev,row,90);
                    prev=row;
                    row=std::move(next);
                }
                for (int i=15;i>=0;--i) v.push_back(v[static_cast<std::size_t>(i)]);
                return v;
            }}},
        {"lorenz_melody", {{"velocity","dynamics","velocity ranks: Lorenz x"},
            [](const StrategyInput&, RandomStream&) -> Result<Values> {
                return flow(false,false);
            }}},
        {"lorenz_two_voice", {{"velocity","dynamics","velocity ranks: Lorenz x and z interleaved"},
            [](const StrategyInput&, RandomStream&) -> Result<Values> {
                return flow(false,true);
            }}},
        {"rossler_melody", {{"velocity","dynamics","velocity ranks: Rossler y"},
            [](const StrategyInput&, RandomStream&) -> Result<Values> {
                return flow(true,false);
            }}},
        {"henon_melody", {{"velocity","dynamics","velocity ranks: Henon x"},
            [](const StrategyInput&, RandomStream&) -> Result<Values> {
                return discreteMap("henon",1.4,0.1,128,0.1);
            }}},
        {"logistic_melody", {{"velocity","dynamics","velocity ranks: logistic map"},
            [](const StrategyInput& in, RandomStream&) -> Result<Values> {
                return discreteMap("logistic",in.param("r"),0.31,128);
            }}},
        {"ds_ikeda_dynamics", {{"velocity","dynamics","velocity ranks: quantized Ikeda y"},
            [](const StrategyInput&, RandomStream& rng) -> Result<Values> {
                Values v;
                for (auto p : dyn::ikedaOrbit(dyn::ikedaInit(rng.range(0,15)),128)) v.push_back(dyn::quantise(p.y,-2.5,1.0,64));
                return v;
            }}},
        {"ds_rossler_spikes", {{"velocity","dynamics","velocity ranks: Rossler z spike height"},
            [](const StrategyInput&, RandomStream& rng) -> Result<Values> {
                Values v;
                for (auto p : dyn::rosslerSamples(dyn::rosslerInit(rng.range(0,15)),128)) v.push_back(p.z);
                return v;
            }}},
        {"ds_thomas_rotation", {{"velocity","dynamics","velocity ranks: dominant Thomas coordinate"},
            [](const StrategyInput&, RandomStream& rng) -> Result<Values> {
                Values v;
                for (auto p : dyn::thomasSamples(dyn::thomasInit(rng.range(0,15)),128)) v.push_back(std::max({p.x,p.y,p.z}));
                return v;
            }}},
        {"ds_standard_map_two_voice", {{"velocity","dynamics","velocity ranks: standard map angle and momentum"},
            [](const StrategyInput&, RandomStream& rng) -> Result<Values> {
                Values v;
                for (auto p : dyn::standardOrbit(dyn::standardInit(rng.range(0,15)),1.5,64)) { v.push_back(p.x); v.push_back(p.y); }
                return v;
            }}},
        {"ds_circle_map_lock", {{"velocity","dynamics","velocity ranks: circle lift winding increments"},
            [](const StrategyInput&, RandomStream& rng) -> Result<Values> {
                auto s=dyn::circleLift(rng.range(0,15)/16.0,0.54,0.95,128);
                Values v;
                for (std::size_t i=1;i<s.size();++i) v.push_back(std::floor(s[i])-std::floor(s[i-1]));
                return v;
            }}},
        {"ds_tent_rational_rhythm", {{"velocity","dynamics","velocity ranks: rational tent orbit"},
            [](const StrategyInput&, RandomStream& rng) -> Result<Values> {
                const auto q=dyn::tentDenominators().at(static_cast<std::size_t>(rng.below(8)));
                return samples(dyn::tentOrbit(q,rng.range(1,q-1),128));
            }}},
        {"pink_noise_melody", {{"velocity","dynamics","velocity ranks: Voss-McCartney noise"},
            [](const StrategyInput&, RandomStream& rng) -> Result<Values> {
                return pinkNoise(64,6,rng);
            }}},
        {"random_walk_melody", {{"velocity","dynamics","velocity ranks: constrained walk"},
            [](const StrategyInput& in, RandomStream& rng) -> Result<Values> {
                return samples(constrainedWalk(0,64,-6,8,static_cast<int>(in.param("max_step")),2,rng));
            }}},
        {"zipf_melody", {{"velocity","dynamics","velocity ranks: Zipf ranks"},
            [](const StrategyInput&, RandomStream& rng) -> Result<Values> {
                Values v;
                for (int i=0;i<64;++i) v.push_back(zipf(8,1.0,rng));
                return v;
            }}},
        {"poisson_onsets", {{"velocity","dynamics","velocity ranks: exponential gap weights"},
            [](const StrategyInput& in, RandomStream& rng) -> Result<Values> {
                Values v;
                for (int i=0;i<128;++i) v.push_back(std::round(sampleDistribution("exponential",in.param("rate"),0,rng)*4.0));
                return v;
            }}},
        {"gaussian_brownian_melody", {{"velocity","dynamics","velocity ranks: reflected Gaussian walk"},
            [](const StrategyInput&, RandomStream& rng) -> Result<Values> {
                Values v{0};
                for (int i=1;i<64;++i) {
                    double d=std::round(rng.gaussian(0,1.3));
                    if (v.back()+d>8 || v.back()+d< -6) d=-d;
                    v.push_back(std::clamp(v.back()+d,-6.0,8.0));
                }
                return v;
            }}},
        {"levy_flight_melody", {{"velocity","dynamics","velocity ranks: bounded Pareto walk"},
            [](const StrategyInput&, RandomStream& rng) -> Result<Values> {
                Values v{0};
                for (int i=1;i<64;++i) {
                    double d=std::min(7.0,std::floor(pmath::pow(std::max(1e-9,rng.uniform()),-1.0/1.5)));
                    v.push_back(std::clamp(v.back()+(rng.chance(0.5)?d:-d),-6.0,9.0));
                }
                return v;
            }}},
        {"fourier_contour", {{"velocity","dynamics","velocity ranks: three harmonic amplitudes"},
            [](const StrategyInput&, RandomStream& rng) -> Result<Values> {
                const auto a=rng.uniform(0,6.28), b=rng.uniform(0,6.28), c=rng.uniform(0,6.28);
                Values v;
                for (int i=0;i<64;++i) {
                    double x=i/64.0*6.283;
                    v.push_back(pmath::sin(x+a)+0.5*pmath::sin(3*x+b)+0.25*pmath::sin(7*x+c));
                }
                return v;
            }}},
        {"lissajous_two_voice", {{"velocity","dynamics","velocity ranks: two Lissajous coordinates"},
            [](const StrategyInput&, RandomStream&) -> Result<Values> {
                Values v;
                for (int i=0;i<32;++i) {
                    const auto x=i/32.0*6.283;
                    v.push_back(pmath::sin(3*x));
                    v.push_back(pmath::sin(2*x+0.785));
                }
                return v;
            }}},
        {"mandelbrot_escape_melody", {{"velocity","dynamics","velocity ranks: Mandelbrot escape counts"},
            [](const StrategyInput& in, RandomStream&) -> Result<Values> {
                Values v;
                for (int i=0;i<64;++i) {
                    std::complex<double> c(-2.0+2.5*i/63.0,in.param("imag")), z{};
                    int count=0;
                    while (count<48 && std::abs(z)<=2.0) { z=z*z+c; ++count; }
                    v.push_back(count%12);
                }
                return v;
            }}},
        {"fractal_self_similar_melody", {{"velocity","dynamics","velocity ranks: base-four digit weights"},
            [](const StrategyInput&, RandomStream& rng) -> Result<Values> {
                const int weights[]={0,rng.range(1,2),rng.range(-2,-1),rng.range(0,2)};
                Values v;
                for (int i=0;i<64;++i) {
                    int sum=0;
                    for (int j=i;j>0;j/=4) sum+=weights[j%4];
                    v.push_back(std::clamp(sum,-7,9));
                }
                return v;
            }}},
    };
    auto it=curves.find(id);
    return it==curves.end() ? nullptr : &it->second;
}



// A grid is a selector only. It never supplies an attack. A matched note
// gives back one eighth of its gate, capped at 20 ticks.
const std::map<std::string,PerformanceEditor> gridSelectors{
    {"euclidean_melody", {"duration","release","performance grid: Euclidean pulse mask"}},
    {"cantor_rhythm", {"duration","release","performance grid: second-order Cantor triplets"}},
    {"thue_morse_rhythm", {"duration","release","performance grid: Thue-Morse ones"}},
    {"fibonacci_word_rhythm", {"duration","release","performance grid: Fibonacci word zeros"}},
    {"ca_rule30_rhythm", {"duration","release","performance grid: Rule 30 center column"}},
    {"tent_map_rhythm", {"duration","release","performance grid: tent iterates above half"}},
    {"tresillo_bass", {"duration","release","performance grid: per-bar tresillo slots"}}
};

R trimMatches(const std::string& id, Events notes, const StrategyInput& in) {
    const Tick begin=in.ctx.barTick(in.startBar);
    const Tick end=in.ctx.barTick(in.startBar+in.bars);
    const Tick beat=in.ctx.timeMap.ticksPerBeat(in.startBar);
    Tick step=120;
    std::vector<bool> mask;
    const bool perBar=id=="tresillo_bass";
    if (perBar) {
        step=beat/2;
        mask={true,false,false,true,false,false,true,false};
    } else if (id=="euclidean_melody") {
        step=beat/4;
        mask=euclidean(static_cast<int>(in.param("pulses")),16);
    } else if (id=="cantor_rhythm") {
        step=beat/3;
        mask=cantorRhythm(2);
    } else if (id=="thue_morse_rhythm") {
        for (int bit:seq::thueMorse(64)) mask.push_back(bit==1);
    } else if (id=="fibonacci_word_rhythm") {
        for (int bit:seq::fibonacciWord(128)) mask.push_back(bit==0);
    } else if (id=="ca_rule30_rhythm") {
        const auto count=(end-begin)/step;
        if (count<1 || count>65536) return R::fail("edit.grid","Grid length outside 1..65536 steps");
        for (const auto& row:elementaryCA(30,33,static_cast<int>(count))) mask.push_back(row.at(16)==1);
    } else if (id=="tent_map_rhythm") {
        const auto series=discreteMap("tent",1.97,0.123,512);
        if (!series) return series.error();
        for (double x:series.value()) mask.push_back(x>0.5);
    }
    if (mask.empty() || step<=0) return R::fail("edit.grid","Empty grid");
    for (auto& n:notes) {
        const Tick origin=perBar ? in.ctx.barTick(in.ctx.timeMap.tickToBar(n.start).bar) : begin;
        const Tick pos=n.start-origin;
        const Tick index=(pos+step/2)/step;
        if (origin+index*step>=end || std::abs(pos-index*step)>step/8) continue;
        if (perBar && (index>=8 || index*step>=in.ctx.timeMap.ticksPerBar(in.ctx.timeMap.tickToBar(n.start).bar))) continue;
        if (mask[static_cast<std::size_t>(index)%mask.size()]) n.duration-=std::min<Tick>(20,n.duration/8);
    }
    return notes;
}

// Duration models act on the release only. Use the catalogue's duration
// classes as relative gate weights, with a maximum cut of one quarter.
struct Gate {
    PerformanceEditor descriptor;
    std::vector<Tick> weights;
    Tick maximum;
    Gate(const char* label, std::vector<Tick> values)
        : descriptor{"duration","release",label}, weights(std::move(values)),
          maximum(*std::max_element(weights.begin(),weights.end())) {}
};

const Gate* findGate(const std::string& id) {
    static const std::map<std::string,Gate> gates{
        {"tribonacci_degrees", {"gate cap: Tribonacci duration classes",mapToDurations(seq::tribonacci(40),{120,240,480})}},
        {"pell_rhythm", {"gate cap: Pell duration classes",mapToDurations(seq::pell(40),{120,240,360,480})}},
        {"padovan_rhythm", {"gate cap: Padovan duration classes",mapToDurations(seq::padovan(40),{240,480,720})}},
        {"golomb_durations", {"gate cap: Golomb duration classes",mapToDurations(seq::golomb(64),{120,240,360,480})}},
        {"isorhythm", {"gate cap: five-element talea",{480,240,240,720,240}}},
        {"kolakoski_rhythm", {"gate cap: Kolakoski duration classes",[] {
            std::vector<Tick> weights;
            for (auto n:seq::kolakoski(96)) weights.push_back(n==1 ? 240 : 480);
            return weights;
        }()}},
        {"prime_degrees", {"gate cap: successive prime gaps",[] {
            const auto primes=seq::primes(64);
            std::vector<std::int64_t> gaps;
            for (std::size_t i=1;i<primes.size();++i) gaps.push_back(primes[i]-primes[i-1]);
            return mapToDurations(gaps,{120,240,360,480,600,720});
        }()}}
    };
    const auto found=gates.find(id);
    return found==gates.end() ? nullptr : &found->second;
}

void shorten(Events& notes, const Gate& gate) {
    std::map<Tick,Tick> reduction;
    for (const auto& n:notes) reduction.emplace(n.start,0);
    std::size_t index=0;
    for (auto& entry:reduction)
        entry.second=gate.maximum-gate.weights[index++ % gate.weights.size()];
    for (auto& n:notes) {
        const auto fraction=static_cast<double>(reduction.at(n.start))/(4.0*gate.maximum);
        n.duration-=static_cast<Tick>(n.duration*fraction);
    }
}

const std::map<std::string,Contour> contours{
    {"contour_arch",Contour::Arch},{"contour_inverted_arch",Contour::InvertedArch},
    {"contour_ascending",Contour::Ascending},{"contour_descending",Contour::Descending},
    {"contour_wave",Contour::Wave},{"contour_flat",Contour::Flat}
};

// Rank the existing attack levels in a stable order. Equal weights retain original
// order. One weight per onset, so chord size does not advance the numerical model.
Status distribute(Events& out, const Values& curve) {
    if (curve.empty() || !std::all_of(curve.begin(),curve.end(),[](double x){return std::isfinite(x);}))
        return Status::fail("edit.curve","No finite values for this projection");
    std::map<Tick,double> weights;
    for (const auto& n:out) weights.emplace(n.start,0.0);
    std::size_t index=0;
    for (auto& entry:weights) entry.second=curve[index++ % curve.size()];
    std::vector<std::size_t> order(out.size());
    std::iota(order.begin(),order.end(),0);
    std::vector<int> velocities;
    for (const auto& n:out) velocities.push_back(n.velocity);
    std::stable_sort(velocities.begin(),velocities.end());
    std::stable_sort(order.begin(),order.end(),[&](std::size_t a,std::size_t b) {
        const auto x=weights.at(out[a].start), y=weights.at(out[b].start);
        if (x!=y) return x<y;
        return out[a].velocity<out[b].velocity;
    });
    for (std::size_t i=0;i<order.size();++i) out[order[i]].velocity=velocities[i];
    return okStatus();
}
} // namespace

const PerformanceEditor* curveEditor(const std::string& id) {
    if (auto it=gridSelectors.find(id); it!=gridSelectors.end()) return &it->second;
    if (const auto* gate=findGate(id)) return &gate->descriptor;
    if (const auto* curve=findCurve(id)) return &curve->descriptor;
    static const PerformanceEditor contour{"velocity","dynamics","two-bar contour over the supplied dynamic range"};
    return contours.contains(id) ? &contour : nullptr;
}

R editCurve(const std::string& id, Events out, const StrategyInput& in, RandomStream& rng) {
    if (gridSelectors.contains(id)) return trimMatches(id,std::move(out),in);
    if (const auto* gate=findGate(id)) {
        shorten(out,*gate);
        return out;
    }
    if (const auto* curve=findCurve(id)) {
        auto v=curve->driver(in,rng);
        if (!v) return v.error();
        if (auto status=distribute(out,v.value()); !status) return status.error();
        return out;
    }
    const auto found=contours.find(id);
    if (found==contours.end() || out.empty()) return R::fail("edit.curve","Unsupported or empty contour");
    int low=127,high=1;
    for (const auto& n:out) {
        low=std::min(low,n.velocity);
        high=std::max(high,n.velocity);
    }
    for (auto& n:out) {
        const int relative=in.ctx.timeMap.tickToBar(n.start).bar-in.startBar;
        const auto b=in.startBar+2*(relative/2);
        const Tick begin=in.ctx.barTick(b), end=in.ctx.barTick(std::min(b+2,in.startBar+in.bars));
        if (end<=begin) return R::fail("edit.curve","Invalid phrase span");
        const double phase=static_cast<double>(n.start-begin)/static_cast<double>(end-begin);
        const double weight=performanceContour(found->second,phase,PhraseSpec{}.climaxPosition);
        n.velocity=low+static_cast<int>(std::lround(weight*(high-low)));
    }
    return out;
}
} // namespace mg::gen
