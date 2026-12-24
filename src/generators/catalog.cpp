// MG-059 algorithm catalog: individually named, versioned generation strategies with parameter contracts and
// provenance. Each entry is a distinct algorithm or a musically distinct mapping; the catalog test rejects aliases.
#include <algorithm>
#include <cmath>
#include <complex>
#include <numeric>
#include <stdexcept>

#include "midigenesis/core/project.h"
#include "midigenesis/generators/math.h"
#include "midigenesis/generators/melody_search.h"
#include "midigenesis/generators/motif_transforms.h"
#include "midigenesis/generators/phrase_architecture.h"
#include "midigenesis/generators/melodic_expectation.h"
#include "midigenesis/generators/voice_leading.h"
#include "midigenesis/generators/harmonic_progressions.h"
#include "midigenesis/generators/tonal_motion.h"
#include "midigenesis/generators/counterpoint_expansion.h"
#include "midigenesis/generators/canonic_forms.h"
#include "midigenesis/generators/rhythm_grammar.h"
#include "midigenesis/generators/groove_algorithms.h"
#include "midigenesis/generators/percussion_composition.h"
#include "midigenesis/generators/bass_interaction.h"
#include "midigenesis/generators/accompaniment_textures.h"
#include "midigenesis/generators/arpeggio_extensions.h"
#include "midigenesis/generators/integer_sequences.h"
#include "midigenesis/generators/dynamical_systems.h"
#include "midigenesis/generators/reaction_automata.h"
#include "midigenesis/generators/graph_composition.h"
#include "midigenesis/generators/stochastic_phrases.h"
#include "midigenesis/generators/spectral_mappings.h"
#include "midigenesis/generators/minimalism_phase.h"
#include "midigenesis/generators/algorithmic_form.h"
#include "midigenesis/generators/narrative_energy.h"
#include "midigenesis/generators/orchestration_textures.h"
#include "midigenesis/generators/instrument_idioms.h"
#include "midigenesis/generators/family_strategies.h"
#include "midigenesis/generators/expression_generation.h"
#include "midigenesis/generators/transition_generation.h"
#include "midigenesis/generators/sequence_recurrence.h"
#include "midigenesis/core/portable_math.h"  // MG-1246

namespace mg::gen {

using theory::pc;

// ---------------- fixtures ----------------
Context catalogFixtureContext() {
    Context c;
    c.timeMap.setTempo(0, 128);
    c.key = {2, "minor"};
    const char* prog[] = {"i", "VI", "III", "VII"};
    for (int b = 0; b < 8; ++b) {
        auto ch = theory::romanToChord(prog[b % 4], c.key).value();
        ChordEvent e;
        e.start = c.timeMap.barToTick(b);
        e.duration = c.timeMap.ticksPerBar(b);
        e.roman = prog[b % 4];
        e.symbol = ch.symbol(true);
        e.root = ch.root;
        e.pitchClasses = ch.pitchClasses();
        c.chords.push_back(e);
    }
    return c;
}

StrategyInput catalogFixtureInput(const StrategyInfo& s) {
    StrategyInput in;
    in.ctx = catalogFixtureContext();
    in.role = s.roles.empty() ? TrackRole::Lead : s.roles.front();
    in.startBar = 0;
    in.bars = 8;
    switch (in.role) {
        case TrackRole::Drums: case TrackRole::Percussion: in.low = 27; in.high = 87; break;
        case TrackRole::Bass: in.low = 28; in.high = 60; break;
        case TrackRole::Pad: case TrackRole::Strings: case TrackRole::Piano: case TrackRole::Chords: in.low = 48; in.high = 84; break;
        case TrackRole::Arpeggio: in.low = 55; in.high = 91; break;
        default: in.low = 60; in.high = 91; break;
    }
    return in;
}

std::string catalogFingerprint(const std::vector<Note>& notes) {
    std::string s;
    for (const auto& n : notes) s += std::to_string(n.start) + "," + std::to_string(n.duration) + "," + std::to_string(n.pitch) + "," + std::to_string(n.velocity) + ";";
    return sha256Hex(s);
}

const GeneratorRegistry& GeneratorRegistry::builtin() {
    static const GeneratorRegistry r = [] {
        GeneratorRegistry g;
        registerBuiltinStrategies(g);
        return g;
    }();
    return r;
}

namespace {
using V = std::vector<Note>;
using R = Result<V>;
using Roles = std::vector<TrackRole>;
const Roles kLead = {TrackRole::Lead}, kBass = {TrackRole::Bass}, kDrums = {TrackRole::Drums}, kPad = {TrackRole::Pad},
            kArp = {TrackRole::Arpeggio}, kKeys = {TrackRole::Piano, TrackRole::Chords}, kStrings = {TrackRole::Strings};

Tick t0(const StrategyInput& in) { return in.ctx.barTick(in.startBar); }
Tick t1(const StrategyInput& in) { return in.ctx.barTick(in.startBar + in.bars); }
Tick beatOf(const StrategyInput& in) { return in.ctx.beatTicks(in.startBar); }
int tonicIn(const StrategyInput& in) { int mid = (in.low + in.high) / 2; return mid - pc(mid - in.ctx.key.tonic); }
int degPitch(const StrategyInput& in, int degree) { return theory::degreeToPitch(degree, tonicIn(in), in.ctx.scale()); }

V fromDegrees(const StrategyInput& in, const std::vector<int>& degrees, const std::vector<Tick>& durs, int velBase = 85) {
    V out;
    if (degrees.empty() || durs.empty()) return out;
    Tick t = t0(in), end = t1(in);
    for (std::size_t i = 0; t < end && i < 200000; ++i) {
        Tick d = std::max<Tick>(30, durs[i % durs.size()]);
        out.push_back({0, t, std::min(d, end - t), degPitch(in, degrees[i % degrees.size()]), std::clamp(velBase + (i % 4 == 0 ? 10 : 0), 1, 127)});
        t += d;
    }
    return out;
}

V fromPitches(const StrategyInput& in, const std::vector<int>& pitches, Tick step, int velBase = 85) {
    V out;
    if (pitches.empty() || step <= 0) return out;
    Tick t = t0(in), end = t1(in);
    for (std::size_t i = 0; t < end; ++i, t += step) out.push_back({0, t, std::min(step, end - t), pitches[i % pitches.size()], std::clamp(velBase + (i % 4 == 0 ? 8 : 0), 1, 127)});
    return out;
}

template <class PitchFn, class VelFn>
V fromPattern(const StrategyInput& in, const std::vector<bool>& pat, Tick step, PitchFn pitchAt, VelFn velAt, Tick durOverride = 0) {
    V out;
    if (pat.empty() || step <= 0) return out;
    Tick end = t1(in);
    int k = 0;
    for (Tick t = t0(in); t < end; t += step, ++k)
        if (pat[static_cast<std::size_t>(k) % pat.size()]) {
            Tick d = durOverride > 0 ? durOverride : step;
            out.push_back({0, t, std::min(d, end - t), pitchAt(k, t), std::clamp(velAt(k), 1, 127)});
        }
    return out;
}

int chordTonePitch(const StrategyInput& in, Tick t, int index, int around) {
    const ChordEvent* ch = in.ctx.chordAt(t);
    int p = ch ? ch->pitchClasses[static_cast<std::size_t>(((index % static_cast<int>(ch->pitchClasses.size())) + static_cast<int>(ch->pitchClasses.size())) % static_cast<int>(ch->pitchClasses.size()))] : in.ctx.key.tonic;
    return around + pc(p - around);
}

std::vector<int> scaleInRange(const StrategyInput& in) {
    std::vector<int> v;
    auto s = in.ctx.scale();
    for (int p = in.low; p <= in.high; ++p) if (theory::inScale(p, in.ctx.key.tonic, s)) v.push_back(p);
    return v;
}
// MG-3612 (F05 defects): engines that index the in-range scale pitches refuse a register holding none, instead of
// reading past an empty vector. Registers that hold at least one scale pitch keep their output.
R noScalePitch() { return R::fail("generator.register", "no scale pitch lies inside the requested register"); }

std::vector<double> logValues(const std::vector<std::int64_t>& v) {
    std::vector<double> out;
    for (auto x : v) out.push_back(pmath::log(1.0 + std::abs(double(x))));
    return out;
}

}  // namespace

// MG-2288: the baseline corpus of the markov_order1/2 strategies, now public; the data is unchanged.
const std::vector<TrainingSequence>& markovBaselineCorpus() {
    // Original exercises written for this project (provenance: original).
    static const std::vector<TrainingSequence> c = {
        {{62, 64, 65, 67, 69, 67, 65, 64, 62}, "original"}, {{69, 67, 65, 64, 65, 67, 69, 70, 69}, "original"},
        {{62, 65, 69, 67, 65, 64, 62, 61, 62}, "original"}, {{74, 72, 70, 69, 67, 69, 70, 72, 74}, "original"},
        {{62, 62, 64, 65, 64, 62, 69, 67, 65, 64, 62}, "original"}};
    return c;
}

namespace {

StrategyInfo S(std::string id, std::string name, std::string category, Roles roles, std::string description, std::string provenance,
               std::vector<ParamSpec> params = {}) {
    return {std::move(id), std::move(name), 1, std::move(category), std::move(roles), std::move(description), std::move(provenance), std::move(params)};
}

void add(GeneratorRegistry& r, StrategyInfo info, StrategyFn fn) {
    auto st = r.add(std::move(info), std::move(fn));
    if (!st) throw std::logic_error("catalog registration failed: " + st.error().message);
}

const ParamSpec kRest{"rest", 0.0, 0.5, 0.1, "probability of a rest at each grid position"};
// Not marked integer (MG-621): historical MGL fixtures and saved plans use fractional values (e.g. 2.5, read as 2).
// Marked truncated (mismatch item 15): the rounding stays, but MGL validation warns mgl.sem.param_truncated.
const ParamSpec kDensity{"density", 1.0, 4.0, 2.0, "notes per beat, a whole number; a fraction is rounded down (2.5 plays as 2)", false, false, true};
// MG-1263: an opt-in continuous density for the contour family (the default -1 leaves density in charge, outputs
// unchanged). Off is not 0: 0 is the lowest level, so the default filled in by a caller never changes the sound.
const ParamSpec kDensityLevel{"density_level", -1.0, 1.0, -1.0, "density as a level from 0 to 1: 1 + 3 x level notes per beat on average, fractions spread evenly over the beats (0 = one note per beat; below 0 = off, density decides)", false, true};
// MG-621: scale degrees the contour covers, centred in the register (0 = the whole register, the original behaviour).
const ParamSpec kSpan{"span", 0.0, 14.0, 0.0, "scale degrees the contour spans, centred in the register (0 = whole register)", true, true};

// MG-253 seed policies. Verified by `catalog_tool diversity-check` over seeds 1..8 on the catalog fixture:
// independent = all outputs identical; limited = the seed changes the output only among a few fixed options or in
// non-semantic detail. Every other strategy is open (seeds must give semantically distinct material).
void applySeedPolicies(GeneratorRegistry& r) {
    const char* const accompaniment = "Fixed accompaniment figure rendered on the context chords; harmony, metre and register vary it, not the seed.";
    const char* const bassIdiom = "Fixed bass idiom placed on the context chord roots; deterministic in the seed.";
    const char* const arpeggio = "Fixed arpeggio ordering over the context chords; the pattern and the gate parameter define it.";
    const char* const closedRhythm = "Closed-form rhythm (Euclidean, polyrhythmic, timeline, Cantor or additive grouping) set by its parameters.";
    const char* const sequence = "Maps a fixed integer sequence to pitch or rhythm; the sequence, not the seed, defines the material.";
    const char* const automaton = "Elementary cellular automaton evolved from a fixed initial row; deterministic.";
    const char* const chaos = "Iterates a deterministic chaotic system from fixed initial conditions; parameters, not the seed, change the trajectory.";
    const char* const lsystem = "Deterministic L-system expansion of a fixed axiom and rule set.";
    const char* const closedForm = "Closed-form mapping (harmonic series, Shepard ascent, Lissajous curve or escape-time line) set by its parameters.";
    const char* const groove = "Deterministic timing or accent transform of a fixed pattern; the amount parameter sets the feel.";
    const char* const humanise = "The seed only humanises velocities with a small jitter; notes, rhythm and accent pattern are fixed by the context.";
    const char* const firstVoicing = "The seed picks the first voicing from a short ranked pool of best candidates; the rest follows deterministically.";
    const std::pair<const char*, const char*> independent[] = {
        {"comp_broken", accompaniment}, {"comp_ostinato", accompaniment}, {"comp_alberti", accompaniment},
        {"bass_root_fifth", bassIdiom}, {"bass_syncopated", bassIdiom}, {"bass_arpeggiated", bassIdiom}, {"bass_octave", bassIdiom}, {"tresillo_bass", bassIdiom},
        {"arp_up", arpeggio}, {"arp_down", arpeggio}, {"arp_updown", arpeggio}, {"arp_downup", arpeggio}, {"arp_converge", arpeggio}, {"arp_diverge", arpeggio},
        {"euclid_drum_layers", closedRhythm}, {"polyrhythm_layers", closedRhythm}, {"additive_meter_riff", closedRhythm}, {"clave_son", closedRhythm}, {"cantor_rhythm", closedRhythm},
        {"fibonacci_degrees", sequence}, {"lucas_degrees", sequence}, {"tribonacci_degrees", sequence}, {"pell_rhythm", sequence}, {"padovan_rhythm", sequence},
        {"catalan_contour", sequence}, {"prime_degrees", sequence}, {"collatz_melody", sequence}, {"thue_morse_rhythm", sequence}, {"rudin_shapiro_accents", sequence},
        {"kolakoski_rhythm", sequence}, {"golomb_durations", sequence}, {"recaman_melody", sequence}, {"van_der_corput_melody", sequence},
        {"fibonacci_word_rhythm", sequence}, {"stern_diatomic_melody", sequence}, {"norgard_infinity_series", sequence}, {"look_and_say_density", sequence},
        {"ca_rule30_rhythm", automaton}, {"ca_rule90_texture", automaton}, {"ca_rule110_melody", automaton},
        {"lorenz_melody", chaos}, {"lorenz_two_voice", chaos}, {"rossler_melody", chaos}, {"logistic_melody", chaos}, {"tent_map_rhythm", chaos}, {"henon_melody", chaos},
        {"lsys_algae_rhythm", lsystem}, {"lsys_koch_melody", lsystem}, {"lsys_dragon_turns", lsystem}, {"lsys_plant_branching", lsystem}, {"lsys_sierpinski_arrowhead", lsystem},
        {"harmonic_series_melody", closedForm}, {"shepard_ascent", closedForm}, {"lissajous_two_voice", closedForm}, {"mandelbrot_escape_melody", closedForm},
        {"drone_fifths", "Sustained tonic-fifth drone over the context harmony; no stochastic choice."},
        {"riser_build", "Fixed ascending transition gesture across the span."},
        {"groove_swing_riff", groove}, {"gv_laid_back_bass", groove}, {"gv_push_pull", groove}, {"gv_swing_curve", groove},
    };
    const std::pair<const char*, const char*> limited[] = {
        {"comp_block", humanise}, {"pad_voice_led", humanise}, {"bass_walking", humanise}, {"bass_pedal", humanise}, {"drums_ambient_pulse", humanise}, {"pc_brush_accents", humanise},
        {"at_ragtime_alternating", "The seed only chooses the octave of each bass note and the register of the chord voicing; pitch classes and rhythm are fixed."},
        {"vl_assignment_motion", firstVoicing}, {"hp_pedal_point", firstVoicing},
        {"hp_secondary_dominant_chain", "The chain is fixed; the seed only chooses the first voicing."},
        {"rg_hemiola", "With the default variant the seed only chooses which grouping comes first (metric or hemiola): two variants. "
                       "variant 1 fixes metric first and 2 hemiola first, so 2 matches the default on a seed that picks hemiola first."},
        {"rg_cross_rhythm", "With the default variant the seed chooses one ratio from a short list of allowed cross-rhythms."},
        {"ax_alternating_inversion", "The seed chooses the odd-cycle inversion (first or second) and the starting octave: four variants."},
    };
    for (const auto& [id, why] : independent)
        if (auto st = r.declareSeedPolicy(id, SeedPolicy::Independent, why); !st) throw std::logic_error("seed policy: " + st.error().message);
    for (const auto& [id, why] : limited)
        if (auto st = r.declareSeedPolicy(id, SeedPolicy::Limited, why); !st) throw std::logic_error("seed policy: " + st.error().message);
}}  // namespace

void registerBuiltinStrategies(GeneratorRegistry& r) {
    // ---------------- contour family (MG-031) ----------------
    const std::pair<Contour, const char*> contours[] = {{Contour::Ascending, "ascending"}, {Contour::Descending, "descending"}, {Contour::Arch, "arch"},
                                                        {Contour::InvertedArch, "inverted_arch"}, {Contour::Wave, "wave"}, {Contour::Flat, "flat"}};
    for (auto [shape, nm] : contours) {
        add(r, S(std::string("contour_") + nm, std::string("Contour phrase (") + nm + ")", "melody", kLead,
                 std::string("Grid melody whose pitch follows a ") + nm + " contour over each two-bar phrase, snapping strong beats to chord tones.",
                 "Melodic contour theory (e.g. Huron's contour typology); original implementation", {kRest, kDensity, kSpan, kDensityLevel}),
            [shape](const StrategyInput& in, RandomStream& rng) -> R {
                V out;
                for (int b = in.startBar; b < in.startBar + in.bars; b += 2) {
                    PhraseSpec s;
                    s.contour = shape; s.startBar = b; s.bars = std::min(2, in.startBar + in.bars - b);
                    s.low = in.low; s.high = in.high; s.restProbability = in.param("rest"); s.notesPerBeat = static_cast<int>(in.param("density"));
                    s.spanDegrees = static_cast<int>(in.param("span"));
                    s.densityLevel = in.param("density_level");
                    auto p = generatePhrase(s, in.ctx, rng);
                    if (!p) return p;
                    out.insert(out.end(), p.value().begin(), p.value().end());
                }
                return out;
            });
    }
    // ---------------- motif family (MG-032..MG-035) ----------------
    auto motifStrategy = [&](const char* id, const char* name, const char* desc, std::function<Motif(const Motif&, int)> transformForRep) {
        add(r, S(id, name, "motif", kLead, desc, "Classical motivic development technique; original implementation", {{"length", 3, 8, 5, "motif length in notes", true}, chordSnapParam()}),
            // MG-621: chord_snap works per statement (chooseChordStatement): each copy of the motif moves as a whole, so
            // the copies keep the motif's intervals; no note-level snap afterwards (it would break the repeated pattern).
            [transformForRep](const StrategyInput& in, RandomStream& rng) -> R {
                Motif m = makeMotif(rng, static_cast<int>(in.param("length")), beatOf(in));
                V out;
                Tick t = t0(in);
                const bool snap = in.param("chord_snap") >= 0.5;
                std::map<std::vector<int>, int> used;  // MG-621 statement snap: interval patterns already stated
                for (int rep = 0; t < t1(in) && rep < 512; ++rep) {
                    Motif x = transformForRep(m, rep);
                    auto notes = snap ? chooseChordStatement([&](int k) { return placeMotif(k ? transpose(x, k) : x, t, in.ctx, tonicIn(in)); }, in.ctx, in.low, in.high, t1(in), used)
                                      : placeMotif(x, t, in.ctx, tonicIn(in));
                    for (auto& n : notes) if (n.start < t1(in)) out.push_back(n);
                    Tick len = 0; for (auto d : x.durations) len += d;
                    t += std::max<Tick>(len, beatOf(in));
                }
                return out;
            });
    };
    motifStrategy("motif_repetition", "Motif repetition", "Repeats one generated motif, transposing every fourth statement by a scale step for light variety.",
                  [](const Motif& m, int rep) { return rep % 4 == 3 ? transpose(m, 1) : m; });
    motifStrategy("motif_sequence_up", "Ascending sequence", "States the motif repeatedly, each statement a diatonic step higher, resetting every four statements.",
                  [](const Motif& m, int rep) { return transpose(m, rep % 4); });
    motifStrategy("motif_sequence_down", "Descending sequence", "States the motif repeatedly, each statement a diatonic step lower, resetting every four statements.",
                  [](const Motif& m, int rep) { return transpose(m, -(rep % 4)); });
    motifStrategy("motif_inversion_answer", "Inversion answer", "Alternates the motif with its melodic inversion, answering each statement with its mirror image.",
                  [](const Motif& m, int rep) { return rep % 2 ? invert(m) : m; });
    motifStrategy("motif_retrograde_answer", "Retrograde answer", "Alternates the motif with its retrograde (reversed pitch and rhythm order).",
                  [](const Motif& m, int rep) { return rep % 2 ? retrograde(m) : m; });
    motifStrategy("motif_augmentation_cycle", "Augmentation cycle", "Cycles the motif through original, augmented (double length) and transposed-augmented statements.",
                  [](const Motif& m, int rep) { return rep % 3 == 0 ? m : rep % 3 == 1 ? augment(m, 2) : transpose(augment(m, 2), 2); });
    const std::pair<PhrasePair, const char*> pairs[] = {{PhrasePair::CallResponse, "call_response"}, {PhrasePair::AntecedentConsequent, "antecedent_consequent"},
                                                        {PhrasePair::QuestionAnswer, "question_answer"}};
    for (auto [type, nm] : pairs) {
        add(r, S(nm, std::string("Phrase pair: ") + nm, "phrase", kLead, std::string("Builds paired two-bar phrases (") + nm + ") from a seed motif with an open first ending and tonic resolution.",
                 "Classical phrase structure (period forms); original implementation",
                 {chordSnapParam(),
                  // MG-2037: opt-in; 0 keeps every stored song.
                  {"cadence_on_chord", 0.0, 1.0, 0.0, "1 = the first phrase's ending (the half cadence) is a tone of the chord sounding under it (0 = the fixed degree)", true, true}}),
            withChordSnap([type](const StrategyInput& in, RandomStream& rng) -> R {
                V out;
                Motif m = makeMotif(rng, 4, beatOf(in));
                const auto cp = in.params.find("cadence_on_chord");
                const PhrasePairOptions po{cp != in.params.end() && cp->second >= 0.5};
                for (int b = in.startBar; b + 4 <= in.startBar + in.bars; b += 4) {
                    auto p = generatePhrasePair(type, m, in.ctx.barTick(b), 2, in.ctx, tonicIn(in), rng, po);
                    if (!p) return p.error();
                    out.insert(out.end(), p.value().first.begin(), p.value().first.end());
                    out.insert(out.end(), p.value().second.begin(), p.value().second.end());
                }
                return out;
            }));
    }
    add(r, S("ornamented_phrase", "Ornamented phrase", "melody", kLead, "Arch-contour phrases elaborated with grace notes, passing and neighbor tones, syncopation and octave displacement.",
             "Ornamentation practice; original implementation", {{"amount", 0.0, 1.0, 0.4, "variation probability scale"}}),
        [](const StrategyInput& in, RandomStream& rng) -> R {
            PhraseSpec s; s.startBar = in.startBar; s.bars = in.bars; s.low = in.low; s.high = in.high; s.restProbability = 0.05;
            auto p = generatePhrase(s, in.ctx, rng);
            if (!p) return p;
            double a = in.param("amount");
            VariationOptions o{0.3 * a, 0.5 * a, 0.3 * a, 0.3 * a, 0.1 * a};
            return vary(p.value(), in.ctx, o, rng);
        });
    add(r, S("beam_search_melody", "Beam-search melody", "search", kLead, "Bounded beam search over scale pitches satisfying leap limits, strong-beat chord tones and a tonic ending.",
             "Constraint-based composition (beam search); original implementation", {{"max_leap", 2, 12, 5, "largest allowed leap in semitones", true}}),
        [](const StrategyInput& in, RandomStream& rng) -> R {
            SearchConstraints c; c.startBar = in.startBar; c.bars = in.bars; c.low = in.low; c.high = std::min(in.high, in.low + 19);
            c.maxLeap = static_cast<int>(in.param("max_leap")); c.notesPerBeat = 1;
            return constrainedMelody(c, in.ctx, rng);
        });
    for (int order : {1, 2}) {
        add(r, S("markov_order" + std::to_string(order), "Markov melody order " + std::to_string(order), "stochastic", kLead,
                 "Samples interval transitions from an order-" + std::to_string(order) + " Markov table trained on the project's original exercises.",
                 "Markov chain composition (Hiller & Isaacson tradition); trained only on original project fixtures"),
            [order](const StrategyInput& in, RandomStream& rng) -> R {
                auto m = trainMarkov(markovBaselineCorpus(), order);
                if (!m) return m.error();
                int n = static_cast<int>((t1(in) - t0(in)) / (beatOf(in) / 2));
                auto pitches = sampleMarkov(m.value(), tonicIn(in), n, in.low, in.high, rng);
                for (auto& p : pitches) p = theory::snapToScale(p, in.ctx.key.tonic, in.ctx.scale());
                return fromPitches(in, pitches, beatOf(in) / 2);
            });
    }
    add(r, S("first_species_counterpoint", "First-species counterpoint", "counterpoint", kLead, "Writes a strict first-species counterpoint line above a generated cantus firmus per phrase; only the counterpoint sounds.",
             "Species counterpoint (Fux, Gradus ad Parnassum, 1725); original implementation"),
        [](const StrategyInput& in, RandomStream& rng) -> R {
            const int shape[] = {0, 1, 2, 1, 3, 2, 1, 0};
            int base = in.low + 2 + pc(in.ctx.key.tonic - in.low - 2);
            std::vector<int> cantus;
            for (int i = 0; i < in.bars; ++i) cantus.push_back(theory::degreeToPitch(shape[i % 8], base, in.ctx.scale()));
            theory::CounterpointOptions opt; opt.lowLimit = in.low; opt.highLimit = in.high;
            auto cp = theory::generateFirstSpecies(cantus, in.ctx.key, opt, rng);
            if (!cp) return cp.error();
            V out;
            for (int i = 0; i < in.bars; ++i) out.push_back({0, in.ctx.barTick(in.startBar + i), in.ctx.timeMap.ticksPerBar(in.startBar + i), cp.value()[static_cast<std::size_t>(i)], 80});
            return out;
        });
    // ---------------- accompaniment, pads, bass, arpeggios, drums (MG-041..MG-045) ----------------
    for (const auto& style : compStyles())
        add(r, S("comp_" + style, "Accompaniment: " + style, "accompaniment", kKeys, "Chord accompaniment in " + style + " style using only current chord tones, clipped at chord changes.",
                 "Common keyboard accompaniment idioms; original implementation"),
            [style](const StrategyInput& in, RandomStream& rng) -> R { CompSpec s; s.style = style; s.startBar = in.startBar; s.bars = in.bars; s.low = in.low; s.high = in.high; return generateAccompaniment(s, in.ctx, rng); });
    add(r, S("pad_voice_led", "Voice-led pad", "texture", kPad, "Sustained four-voice pad, voice-led for minimal movement across every chord change.",
             "Voice-leading parsimony (neo-Riemannian practice); original implementation"),
        [](const StrategyInput& in, RandomStream& rng) -> R { PadSpec s; s.startBar = in.startBar; s.bars = in.bars; s.low = in.low; s.high = in.high; s.evolve = 0; return generatePad(s, in.ctx, rng); });
    add(r, S("pad_evolving_sparse", "Evolving sparse pad", "texture", kPad, "Voice-led pad with register evolution in the top voice and a sparse high counter-layer.",
             "Ambient texture practice; original implementation", {{"evolve", 0.0, 1.0, 0.5, "register evolution probability"}}),
        [](const StrategyInput& in, RandomStream& rng) -> R { PadSpec s; s.startBar = in.startBar; s.bars = in.bars; s.low = in.low; s.high = in.high; s.evolve = in.param("evolve"); s.sparseLayer = 0.6; return generatePad(s, in.ctx, rng); });
    for (const auto& style : bassStyles())
        add(r, S("bass_" + style, "Bass: " + style, "bass", kBass, "Bass line in " + style + " style aligned to chord roots with bounded leaps.",
                 "Common bass idioms (walking, pedal, root-fifth); original implementation"),
            [style](const StrategyInput& in, RandomStream& rng) -> R { BassSpec s; s.style = style; s.startBar = in.startBar; s.bars = in.bars; s.low = in.low; s.high = in.high; return generateBass(s, in.ctx, rng); });
    // MG-3487: version 2, a step without a chord plays the third of the key's scale (version 1: always the major third).
    for (const auto& pat : arpPatterns()) {
        StrategyInfo arpInfo = S("arp_" + pat, "Arpeggio: " + pat, "arpeggio", kArp, "Sixteenth-note chord arpeggio using the " + pat + " ordering with gate control.",
                                 "Arpeggiator conventions; original implementation", {{"gate", 0.1, 1.0, 0.7, "note length as fraction of step"}});
        arpInfo.version = 2;
        add(r, std::move(arpInfo),
            [pat](const StrategyInput& in, RandomStream& rng) -> R { ArpSpec s; s.pattern = pat; s.startBar = in.startBar; s.bars = in.bars; s.gate = in.param("gate"); s.basePitch = in.low + 5; s.notesPerBeat = 4; return generateArpeggio(s, in.ctx, rng); });
    }
    // Mismatch item 15 (MG-041): the energy description states exactly what generateDrums does with the value (checked
    // by core.chord_aware_engines step drum_energy); the engine itself is unchanged, so every fixture hash stays.
    auto drumEnergy = [](const std::string& style) {
        // MG-653 (R6-015): every value also scales hit velocities, so no range of values plays identical output.
        std::string d = "pattern energy: every value also scales hit velocities continuously (x0.65 at 0, x1.0 at the default 0.7, x1.15 at 1); "
                        "the pattern: values from 0 to 0.5 play the same base pattern; above 0.5 adds a crash on the first beat of the first bar";
        if (style == "four_on_floor") d += "; above 0.6 adds open hats on the off-beats of beats 2 and 4; above 0.8 adds closed hats on every other sixteenth";
        else if (style == "breakbeat") d += "; above 0.6 adds a kick on the eighth sixteenth of each bar";
        else if (style == "half_time") d += " and a kick on the seventh sixteenth of each bar";
        else if (style == "rock") d += "; above 0.6 adds a kick on the eleventh sixteenth of each bar";
        else d += "; the crash is its only effect in this style";
        return d;
    };
    // MG-653: version 2 (outputs at non-default energies changed: versioned fixture change; the default is unchanged) and
    // an opt-in `velocity` parameter (the discovery lab keeps sampling only energy).
    for (const auto& style : drumStyles()) {
        StrategyInfo drumInfo = S("drums_" + style, "Drums: " + style, "drums", kDrums, "General MIDI drum pattern in " + style + " style with accents, ghost notes and a closing fill.",
                                  "Genre drum conventions; original patterns",
                                  {{"energy", 0.0, 1.0, 0.7, drumEnergy(style)},
                                   {"velocity", 0.25, 1.5, 1.0, "scales every hit velocity (1 = unchanged), independent of the pattern", false, true},
                                   {"energy_velocity", 0.0, 1.0, 1.0,
                                    "1 = energy also scales hit velocities continuously; 0 = pattern thresholds only (the full-song engine sets 0 because it "
                                    "applies its own continuous section dynamics to every engine)", true, true},
                                   // MG-1550/MG-1493: the newer drum rules are opt-in, so every stored song and seed keeps its notes.
                                   {"rules", 1.0, 2.0, 1.0,
                                    "drum rules (1 or 2): 1 = the pattern every stored song was made with; 2 = a closed hat never sounds under an open "
                                    "hat, and below energy 0.5 the pattern thins (no hats between the eighth notes; under 0.35 hats and kicks only on "
                                    "the beats, so four_on_floor, whose hats are off the beats, has none, no open hats, ride on beats 1 and 3; under "
                                    "0.2 hats on beats 1 and 3, one kick per bar, only the last snare of the bar, ride on beat 1, no ghost notes; ghost "
                                    "notes scale with energy below 0.5)", true, true}});
        drumInfo.version = 2;
        add(r, std::move(drumInfo),
            [style](const StrategyInput& in, RandomStream& rng) -> R { DrumSpec s; s.style = style; s.startBar = in.startBar; s.bars = in.bars; s.energy = in.param("energy"); s.velocityScale = in.param("velocity"); s.energyVelocity = in.param("energy_velocity") >= 0.5; const double rules = in.param("rules"); if (rules != 1.0 && rules != 2.0) return R::fail("registry.param_integer", "parameter 'rules' must be 1 or 2"); s.rules = static_cast<int>(rules); return generateDrums(s, in.ctx, rng); });
    }
    // ---------------- rhythm family (MG-038..MG-040) ----------------
    add(r, S("euclidean_melody", "Euclidean melody", "rhythm", kLead, "Sixteenth-note Euclidean onset pattern E(k,16) carrying a stepwise scale walk on its onsets.",
             "Toussaint (2005), Euclidean rhythms; original implementation", {{"pulses", 3, 13, 7, "pulses k in E(k,16)", true}}),
        [](const StrategyInput& in, RandomStream& rng) -> R {
            auto pat = euclidean(static_cast<int>(in.param("pulses")), 16);
            int deg = 0;
            return fromPattern(in, pat, beatOf(in) / 4, [&](int, Tick) { deg += rng.range(-1, 1); deg = std::clamp(deg, -4, 6); return degPitch(in, deg); }, [](int k) { return k % 4 == 0 ? 100 : 80; });
        });
    add(r, S("euclid_drum_layers", "Euclidean drum layers", "drums", kDrums, "Kick, snare and hi-hat layers from independent Euclidean patterns with rotation.",
             "Toussaint (2005); original implementation", {{"kick", 2, 7, 4, "kick pulses", true}, {"hat", 5, 13, 9, "hat pulses", true}}),
        [](const StrategyInput& in, RandomStream&) -> R {
            Tick step = beatOf(in) / 4;
            auto k = euclidean(static_cast<int>(in.param("kick")), 16), sn = euclidean(2, 16, 4), h = euclidean(static_cast<int>(in.param("hat")), 16, 1);
            V out = fromPattern(in, k, step, [](int, Tick) { return gm::Kick; }, [](int) { return 110; }, 60);
            V s2 = fromPattern(in, sn, step, [](int, Tick) { return gm::Snare; }, [](int) { return 100; }, 60);
            V s3 = fromPattern(in, h, step, [](int, Tick) { return gm::ClosedHat; }, [](int i) { return i % 2 ? 65 : 80; }, 60);
            out.insert(out.end(), s2.begin(), s2.end());
            out.insert(out.end(), s3.begin(), s3.end());
            return out;
        });
    add(r, S("polyrhythm_layers", "Polyrhythmic layers", "rhythm", kLead, "Two pitched pulse layers in an a:b polyrhythm aligned at exact cycle boundaries.",
             "Polyrhythm practice (West African and minimalist traditions); original implementation", {{"a", 2, 7, 3, "upper layer pulses", true}, {"b", 2, 7, 2, "lower layer pulses", true}}),
        [](const StrategyInput& in, RandomStream&) -> R {
            int a = static_cast<int>(in.param("a")), b = static_cast<int>(in.param("b"));
            Tick bar = in.ctx.timeMap.ticksPerBar(in.startBar), cycle = bar;
            for (int m = 1; m <= 7 && (cycle % a || cycle % b); ++m) cycle = bar * (m + 1);
            auto layers = polyrhythm({a, b}, cycle);
            if (!layers) return layers.error();
            V out;
            for (Tick base = t0(in); base < t1(in); base += cycle)
                for (std::size_t l = 0; l < 2; ++l)
                    for (Tick o : layers.value()[l].onsets) {
                        Tick t = base + o;
                        if (t >= t1(in)) continue;
                        out.push_back({0, t, cycle / layers.value()[l].pulses / 2, chordTonePitch(in, t, l == 0 ? 2 : 0, l == 0 ? in.low + 12 : in.low), l == 0 ? 90 : 80});
                    }
            return out;
        });
    add(r, S("additive_meter_riff", "Additive-meter riff", "rhythm", kLead, "Eighth-note riff grouped additively (3+3+2 or 2+2+3) with accents on group starts.",
             "Additive rhythm (aksak, Balkan and Messiaen practice); original implementation", {{"variant", 0, 1, 0, "0 = 3+3+2, 1 = 2+2+3"}}),
        [](const StrategyInput& in, RandomStream&) -> R {
            std::vector<int> groups = in.param("variant") < 0.5 ? std::vector<int>{3, 3, 2} : std::vector<int>{2, 2, 3};
            auto onsets = additiveMeter(groups, beatOf(in) / 2).value();
            int cycle = std::accumulate(groups.begin(), groups.end(), 0);
            V out;
            Tick unit = beatOf(in) / 2;
            int k = 0;
            for (Tick t = t0(in); t < t1(in); t += unit, ++k) {
                Tick within = (k % cycle) * unit;
                bool accent = std::find(onsets.begin(), onsets.end(), within) != onsets.end();
                out.push_back({0, t, unit - 20, chordTonePitch(in, t, accent ? 0 : 2, in.low + 7), accent ? 105 : 70});
            }
            return out;
        });
    add(r, S("clave_son", "Son clave", "rhythm", {TrackRole::Percussion}, "Traditional 3-2 son clave timeline on claves, repeated across the span.",
             "Traditional Afro-Cuban timeline (public domain pattern); original implementation"),
        [](const StrategyInput& in, RandomStream&) -> R {
            std::vector<bool> pat(32, false);
            for (int i : {0, 6, 12, 20, 24}) pat[static_cast<std::size_t>(i)] = true;
            return fromPattern(in, pat, beatOf(in) / 4, [](int, Tick) { return 75; }, [](int) { return 100; }, 60);
        });
    add(r, S("tresillo_bass", "Tresillo bass", "bass", kBass, "Bass on the 3+3+2 tresillo rhythm, root then fifth then octave per bar.",
             "Traditional tresillo rhythm (public domain); original implementation"),
        [](const StrategyInput& in, RandomStream&) -> R {
            V out;
            for (int b = in.startBar; b < in.startBar + in.bars; ++b) {
                Tick bt = in.ctx.barTick(b), u = beatOf(in) / 2;
                int root = chordTonePitch(in, bt, 0, in.low + 2);
                const Tick offs[] = {0, 3 * u, 6 * u};
                const int ints[] = {0, 7, 12};
                for (int i = 0; i < 3; ++i) out.push_back({0, bt + offs[i], (i < 2 ? 3 * u : 2 * u) - 20, root + ints[i], i == 0 ? 105 : 90});
            }
            return out;
        });
    add(r, S("cantor_rhythm", "Cantor-set rhythm", "rhythm", kLead, "Triplet-grid rhythm from the level-2 Cantor set (middle thirds removed) on chord tones.",
             "Cantor ternary set (1883) mapped to rhythm; original implementation"),
        [](const StrategyInput& in, RandomStream&) -> R {
            auto pat = cantorRhythm(2);
            return fromPattern(in, pat, beatOf(in) / 3, [&](int k, Tick t) { return chordTonePitch(in, t, k / 3, in.low + 12); }, [](int k) { return k % 9 == 0 ? 100 : 82; });
        });
    // ---------------- integer sequence family (MG-053) ----------------
    const Tick e = 240, q = 480, s16 = 120;
    auto seqDeg = [&](const char* id, const char* name, const char* desc, const char* prov, std::function<std::vector<int>()> degs, std::vector<Tick> durs) {
        add(r, S(id, name, "sequence", kLead, desc, prov), [degs, durs](const StrategyInput& in, RandomStream&) -> R { return fromDegrees(in, degs(), durs); });
    };
    seqDeg("fibonacci_degrees", "Fibonacci degrees", "Scale degrees from Fibonacci numbers modulo 7, centered on the tonic, in steady eighths.", "Fibonacci sequence (OEIS A000045)",
           [] { return mapToDegrees(seq::fibonacci(48), 7); }, {e});
    seqDeg("lucas_degrees", "Lucas degrees", "Scale degrees from Lucas numbers modulo 8 with a long-short rhythmic cell.", "Lucas numbers (OEIS A000032)",
           [] { return mapToDegrees(seq::lucas(40), 8); }, {q, e});
    add(r, S("tribonacci_degrees", "Tribonacci melody", "sequence", kLead, "Degrees from tribonacci numbers modulo 9 with durations chosen by the same sequence modulo 3.", "Tribonacci numbers (OEIS A000073)"),
        [](const StrategyInput& in, RandomStream&) -> R { auto t = seq::tribonacci(40); return fromDegrees(in, mapToDegrees(t, 9), mapToDurations(t, {120, 240, 480})); });
    add(r, S("pell_rhythm", "Pell rhythm", "sequence", kLead, "Durations from Pell numbers modulo 4 carrying ascending chord-tone arpeggiation.", "Pell numbers (OEIS A000129)"),
        [](const StrategyInput& in, RandomStream&) -> R {
            auto d = mapToDurations(seq::pell(40), {120, 240, 360, 480});
            V out; Tick t = t0(in); int k = 0;
            for (std::size_t i = 0; t < t1(in); ++i, ++k) { Tick dd = d[i % d.size()]; out.push_back({0, t, std::min(dd, t1(in) - t), chordTonePitch(in, t, k, in.low + 12), 85}); t += dd; }
            return out;
        });
    add(r, S("padovan_rhythm", "Padovan rhythm", "sequence", kLead, "Durations from the Padovan sequence modulo 3 over a stepwise rising and falling line.", "Padovan sequence (OEIS A000931)"),
        [](const StrategyInput& in, RandomStream&) -> R {
            std::vector<int> degs; for (int i = 0; i < 16; ++i) degs.push_back(i < 8 ? i : 16 - i);
            return fromDegrees(in, degs, mapToDurations(seq::padovan(40), {240, 480, 720}));
        });
    add(r, S("catalan_contour", "Catalan contour", "sequence", kLead, "Log-scaled Catalan numbers normalized into the register as a rising, periodically reset contour.", "Catalan numbers (OEIS A000108)"),
        [](const StrategyInput& in, RandomStream&) -> R { auto c = seq::catalan(10); std::vector<std::int64_t> rep; for (int i = 0; i < 64; ++i) rep.push_back(c[static_cast<std::size_t>(i % 10)]); return fromPitches(in, mapToPitches(logValues(rep), in.low, in.high, in.ctx), e); });
    add(r, S("prime_degrees", "Prime melody", "sequence", kLead, "Degrees from primes modulo 7 with durations from consecutive prime gaps.", "Prime numbers (OEIS A000040) and prime gaps"),
        [](const StrategyInput& in, RandomStream&) -> R {
            auto p = seq::primes(64);
            std::vector<std::int64_t> gaps; for (std::size_t i = 1; i < p.size(); ++i) gaps.push_back(p[i] - p[i - 1]);
            return fromDegrees(in, mapToDegrees(p, 7), mapToDurations(gaps, {120, 240, 360, 480, 600, 720}));
        });
    add(r, S("collatz_melody", "Collatz melody", "sequence", kLead, "The Collatz trajectory of 27, log-scaled and normalized into scale pitches.", "Collatz 3x+1 problem (1937)"),
        [](const StrategyInput& in, RandomStream&) -> R { return fromPitches(in, mapToPitches(logValues(seq::collatz(27, 200)), in.low, in.high, in.ctx), e); });
    add(r, S("thue_morse_rhythm", "Thue-Morse rhythm", "sequence", kLead, "Sixteenth-note onsets where the Thue-Morse word is 1, alternating tonic and fifth.", "Thue-Morse sequence (OEIS A010060)"),
        [=](const StrategyInput& in, RandomStream&) -> R {
            auto tm = seq::thueMorse(64); std::vector<bool> pat; for (int b : tm) pat.push_back(b == 1);
            return fromPattern(in, pat, s16, [&](int k, Tick) { return degPitch(in, (k / 2) % 2 ? 4 : 0); }, [](int k) { return k % 4 == 0 ? 105 : 80; });
        });
    add(r, S("rudin_shapiro_accents", "Rudin-Shapiro accents", "sequence", kLead, "Eighth notes whose accents and step direction follow the Rudin-Shapiro ±1 sequence.", "Rudin-Shapiro sequence (OEIS A020985)"),
        [](const StrategyInput& in, RandomStream&) -> R {
            auto rs = seq::rudinShapiro(64); V out; int deg = 0; Tick t = t0(in);
            for (std::size_t i = 0; t < t1(in); ++i, t += 240) { int v = rs[i % rs.size()]; deg = std::clamp(deg + v, -5, 7); out.push_back({0, t, 220, degPitch(in, deg), v > 0 ? 105 : 65}); }
            return out;
        });
    add(r, S("kolakoski_rhythm", "Kolakoski rhythm", "sequence", kLead, "Self-describing Kolakoski sequence as eighth (1) and quarter (2) durations over a chord-tone line.", "Kolakoski sequence (OEIS A000002)"),
        [](const StrategyInput& in, RandomStream&) -> R {
            auto k = seq::kolakoski(96); V out; Tick t = t0(in); int idx = 0;
            for (std::size_t i = 0; t < t1(in); ++i, ++idx) { Tick d = k[i % k.size()] == 1 ? 240 : 480; out.push_back({0, t, std::min(d, t1(in) - t), chordTonePitch(in, t, idx, in.low + 12), 85}); t += d; }
            return out;
        });
    add(r, S("golomb_durations", "Golomb durations", "sequence", kLead, "Golomb's self-counting sequence as duration classes with a five-degree cyclic melody.", "Golomb sequence (OEIS A001462)"),
        [](const StrategyInput& in, RandomStream&) -> R { std::vector<int> d = {0, 2, 4, 1, 3}; return fromDegrees(in, d, mapToDurations(seq::golomb(64), {120, 240, 360, 480})); });
    add(r, S("recaman_melody", "Recaman melody", "sequence", kLead, "Recaman's sequence modulo 15 as wide-ranging scale degrees in eighths.", "Recaman sequence (OEIS A005132)"),
        [](const StrategyInput& in, RandomStream&) -> R { return fromDegrees(in, mapToDegrees(seq::recaman(64), 15), {240}); });
    add(r, S("van_der_corput_melody", "Van der Corput melody", "sequence", kLead, "Low-discrepancy van der Corput (base 2) fractions mapped evenly across the register.", "Van der Corput sequence (1935)"),
        [](const StrategyInput& in, RandomStream&) -> R { auto v = seq::vanDerCorput(64, 2); v.push_back(1.0); v.insert(v.begin(), 0.0); auto p = mapToPitches(v, in.low, in.high, in.ctx); p.erase(p.begin()); p.pop_back(); return fromPitches(in, p, 240); });
    add(r, S("fibonacci_word_rhythm", "Fibonacci word rhythm", "sequence", kLead, "Quasi-periodic sixteenth onsets from the Fibonacci word (0 = onset) with a slow degree drift.", "Fibonacci word (Sturmian sequence, OEIS A003849)"),
        [](const StrategyInput& in, RandomStream&) -> R {
            auto w = seq::fibonacciWord(128); std::vector<bool> pat; for (int b : w) pat.push_back(b == 0);
            return fromPattern(in, pat, 120, [&](int k, Tick) { return degPitch(in, (k / 16) % 5); }, [](int k) { return k % 8 == 0 ? 100 : 78; });
        });
    add(r, S("stern_diatomic_melody", "Stern diatomic melody", "sequence", kLead, "Stern's diatomic sequence modulo 11 as degrees, giving symmetric fractal arches.", "Stern's diatomic sequence (OEIS A002487)"),
        [](const StrategyInput& in, RandomStream&) -> R { return fromDegrees(in, mapToDegrees(seq::sternDiatomic(64), 11), {240}); });
    add(r, S("norgard_infinity_series", "Infinity series", "sequence", kLead, "Per Nørgård's self-similar infinity series used directly as scale degrees in eighths.", "Nørgård infinity series (1959, OEIS A004718)"),
        [](const StrategyInput& in, RandomStream&) -> R { std::vector<int> d; for (auto x : seq::norgard(64)) d.push_back(static_cast<int>(std::clamp<std::int64_t>(x, -7, 7))); return fromDegrees(in, d, {240}); });
    add(r, S("look_and_say_density", "Look-and-say density", "sequence", kLead, "Per-bar note density from look-and-say term lengths (capped), evenly spaced chord tones.", "Conway's look-and-say sequence (OEIS A005341)"),
        [](const StrategyInput& in, RandomStream&) -> R {
            auto len = seq::lookAndSayLengths(12); V out;
            for (int b = 0; b < in.bars; ++b) {
                int n = static_cast<int>(std::clamp<std::int64_t>(len[static_cast<std::size_t>(b % len.size())], 1, 8));
                Tick bt = in.ctx.barTick(in.startBar + b), bar = in.ctx.timeMap.ticksPerBar(in.startBar + b);
                for (int i = 0; i < n; ++i) out.push_back({0, bt + bar * i / n, bar / n - 10, chordTonePitch(in, bt, i, in.low + 12), 85});
            }
            return out;
        });
    // ---------------- cellular automata (MG-054) ----------------
    add(r, S("ca_rule30_rhythm", "Rule 30 rhythm", "automata", kLead, "Center column of elementary automaton rule 30 as sixteenth onsets on chord tones.", "Wolfram, elementary cellular automata (rule 30)"),
        [](const StrategyInput& in, RandomStream&) -> R {
            int steps = static_cast<int>((t1(in) - t0(in)) / 120);
            auto g = elementaryCA(30, 33, steps);
            std::vector<bool> pat; for (auto& row : g) pat.push_back(row[16] == 1);
            return fromPattern(in, pat, 120, [&](int k, Tick t) { return chordTonePitch(in, t, k % 3, in.low + 12); }, [](int k) { return k % 4 == 0 ? 100 : 80; });
        });
    add(r, S("ca_rule90_texture", "Rule 90 texture", "automata", kPad, "Rule 90 (Sierpinski) generations as polyphonic eighth-note chords: live cells sound scale pitches.", "Wolfram rule 90 / Sierpinski triangle"),
        [](const StrategyInput& in, RandomStream&) -> R {
            auto sc = scaleInRange(in); int w = std::min<int>(15, static_cast<int>(sc.size()));
            if (sc.empty()) return noScalePitch();
            int steps = static_cast<int>((t1(in) - t0(in)) / 240);
            auto g = elementaryCA(90, w, 15);
            V out;
            for (int k = 0; k < steps; ++k) {
                const auto& row = g[static_cast<std::size_t>(k % 16)];
                for (int c = 0; c < w; ++c) if (row[static_cast<std::size_t>(c)]) out.push_back({0, t0(in) + k * 240, 220, sc[static_cast<std::size_t>(c)], 60});
            }
            return out;
        });
    add(r, S("ca_rule110_melody", "Rule 110 melody", "automata", kLead, "Live-cell count of each rule 110 generation chooses the scale degree of a steady eighth line.", "Wolfram rule 110 (Cook's universality proof)"),
        [](const StrategyInput& in, RandomStream&) -> R {
            auto g = elementaryCA(110, 12, 63, {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1});
            std::vector<int> d; for (auto& row : g) d.push_back(std::accumulate(row.begin(), row.end(), 0) - 3);
            return fromDegrees(in, d, {240});
        });
    add(r, S("ca_rule184_pulse", "Rule 184 traffic pulse", "automata", kLead, "Traffic-flow rule 184 from a seeded random road: an occupied watched cell triggers a note whose pitch tracks local density.", "Wolfram rule 184 (traffic flow model)"),
        [](const StrategyInput& in, RandomStream& rng) -> R {
            std::vector<int> init(24); for (auto& c : init) c = rng.chance(0.45) ? 1 : 0;
            int steps = static_cast<int>((t1(in) - t0(in)) / 120);
            auto g = elementaryCA(184, 24, steps, init);
            V out;
            for (int k = 0; k < steps; ++k) {
                const auto& row = g[static_cast<std::size_t>(k)];
                if (!row[12]) continue;
                int density = std::accumulate(row.begin() + 6, row.begin() + 18, 0);
                out.push_back({0, t0(in) + k * 120, 100, degPitch(in, density - 4), 70 + density * 3});
            }
            return out;
        });
    add(r, S("life_texture", "Game of Life texture", "automata", kPad, "Conway's Life on an 8x8 torus; each beat sounds the rows alive in the current column, reseeding extinct boards.", "Conway's Game of Life (1970)"),
        [](const StrategyInput& in, RandomStream& rng) -> R {
            std::vector<std::vector<int>> g(8, std::vector<int>(8));
            auto seed = [&] { for (auto& row : g) for (auto& c : row) c = rng.chance(0.35) ? 1 : 0; };
            auto sc = scaleInRange(in);
            if (sc.empty()) return noScalePitch();  // before the first draw, so seeded boards are unchanged
            seed();
            V out; int k = 0;
            for (Tick t = t0(in); t < t1(in); t += beatOf(in), ++k) {
                g = lifeSteps(g, 1);
                int alive = 0; for (auto& row : g) alive += std::accumulate(row.begin(), row.end(), 0);
                if (alive == 0) seed();
                for (int rr = 0; rr < 8; ++rr) if (g[static_cast<std::size_t>(rr)][static_cast<std::size_t>(k % 8)]) out.push_back({0, t, beatOf(in) - 20, sc[static_cast<std::size_t>(std::min<int>(rr * 2, static_cast<int>(sc.size()) - 1))], 55});
            }
            if (out.empty()) out.push_back({0, t0(in), beatOf(in), sc.front(), 55});
            return out;
        });
    // ---------------- chaotic systems (MG-055) ----------------
    auto chaosMelody = [&](const char* id, const char* name, const char* desc, const char* prov, std::function<Result<std::vector<double>>(const StrategyInput&)> series, Tick step) {
        add(r, S(id, name, "chaos", kLead, desc, prov), [series, step](const StrategyInput& in, RandomStream&) -> R {
            auto v = series(in);
            if (!v) return v.error();
            return fromPitches(in, mapToPitches(v.value(), in.low, in.high, in.ctx), step);
        });
    };
    chaosMelody("lorenz_melody", "Lorenz melody", "x-coordinate of the Lorenz attractor (RK4, sampled every 8 steps) normalized onto scale pitches.", "Lorenz (1963) attractor",
                [](const StrategyInput&) -> Result<std::vector<double>> { AttractorSpec a; a.steps = 1200; auto t = attractor(a); if (!t) return t.error(); std::vector<double> v; for (std::size_t i = 0; i < t.value().size(); i += 8) v.push_back(t.value()[i].x); return v; }, 240);
    add(r, S("lorenz_two_voice", "Lorenz two-voice", "chaos", kLead, "Lorenz x and z coordinates drive two simultaneous voices (upper and lower register) in quarter notes.", "Lorenz (1963) attractor"),
        [](const StrategyInput& in, RandomStream&) -> R {
            AttractorSpec a; a.steps = 1600; auto t = attractor(a); if (!t) return t.error();
            std::vector<double> xs, zs; for (std::size_t i = 0; i < t.value().size(); i += 12) { xs.push_back(t.value()[i].x); zs.push_back(t.value()[i].z); }
            int mid = (in.low + in.high) / 2;
            auto up = mapToPitches(xs, mid, in.high, in.ctx), lo = mapToPitches(zs, in.low, mid, in.ctx);
            V out = fromPitches(in, up, 480, 85), l2 = fromPitches(in, lo, 480, 70);
            out.insert(out.end(), l2.begin(), l2.end());
            return out;
        });
    chaosMelody("rossler_melody", "Rossler melody", "y-coordinate of the Rossler attractor (a=b=0.2, c=5.7) normalized onto scale pitches.", "Rossler (1976) attractor",
                [](const StrategyInput&) -> Result<std::vector<double>> { AttractorSpec a; a.system = "rossler"; a.a = 0.2; a.b = 0.2; a.c = 5.7; a.steps = 3000; auto t = attractor(a); if (!t) return t.error(); std::vector<double> v; for (std::size_t i = 0; i < t.value().size(); i += 20) v.push_back(t.value()[i].y); return v; }, 240);
    add(r, S("logistic_melody", "Logistic-map melody", "chaos", kLead, "Iterates of the logistic map x' = r x (1-x) choose scale pitches; r tunes from periodic to chaotic.", "May (1976), logistic map",
             {{"r", 3.4, 4.0, 3.9, "logistic growth parameter"}}),
        [](const StrategyInput& in, RandomStream&) -> R {
            auto v = discreteMap("logistic", in.param("r"), 0.31, 128); if (!v) return v.error();
            std::vector<double> x = v.value(); x.push_back(0.0); x.push_back(1.0);
            auto p = mapToPitches(x, in.low, in.high, in.ctx); p.resize(p.size() - 2);
            return fromPitches(in, p, 240);
        });
    add(r, S("tent_map_rhythm", "Tent-map rhythm", "chaos", kLead, "Tent-map iterates gate sixteenth onsets (x > 0.5) and set their pitch.", "Tent map (piecewise-linear chaotic map)"),
        [](const StrategyInput& in, RandomStream&) -> R {
            auto v = discreteMap("tent", 1.97, 0.123, 512); if (!v) return v.error();
            std::vector<bool> pat; for (double x : v.value()) pat.push_back(x > 0.5);
            auto sc = scaleInRange(in);
            if (sc.empty()) return noScalePitch();
            return fromPattern(in, pat, 120, [&](int k, Tick) { return sc[static_cast<std::size_t>(std::min<double>(v.value()[static_cast<std::size_t>(k) % v.value().size()], 0.999) * double(sc.size()))]; }, [](int) { return 85; });
        });
    chaosMelody("henon_melody", "Henon melody", "x iterates of the Henon map (a=1.4, b=0.3) normalized onto scale pitches.", "Henon (1976) map",
                [](const StrategyInput&) -> Result<std::vector<double>> { return discreteMap("henon", 1.4, 0.1, 128, 0.1); }, 240);
    // ---------------- L-systems (MG-056) ----------------
    auto lsys = [&](const char* id, const char* name, const char* desc, const char* prov, LSystem l, int depth, Tick unit, std::map<char, char> alias) {
        add(r, S(id, name, "lsystem", kLead, desc, prov), [l, depth, unit, alias](const StrategyInput& in, RandomStream&) -> R {
            auto s = expandLSystem(l, depth, 20000);
            if (!s) return s.error();
            std::string str = s.value();
            for (auto& c : str) { auto it = alias.find(c); if (it != alias.end()) c = it->second; }
            V out;
            for (Tick t = t0(in); t < t1(in);) {
                auto n = interpretLSystem(str, t, unit, t1(in), in.ctx, tonicIn(in), 4096);
                if (!n) return n;
                if (n.value().empty()) break;
                out.insert(out.end(), n.value().begin(), n.value().end());
                t = n.value().back().end();
            }
            return out;
        });
    };
    lsys("lsys_algae_rhythm", "L-system algae rhythm", "Lindenmayer's algae system A->AB, B->A; A sounds a note, B silently steps the next pitch up (a steady eighth line).", "Lindenmayer (1968) algae L-system",
         {"A", {{'A', "AB"}, {'B', "A"}}}, 7, 240, {{'A', 'F'}, {'B', '+'}});
    lsys("lsys_koch_melody", "L-system Koch melody", "Koch curve F->F+F-F-F+F interpreted as stepwise melodic turns.", "Koch snowflake (1904) as L-system (Prusinkiewicz & Lindenmayer)",
         {"F", {{'F', "F+F-F-F+F"}}}, 2, 240, {});
    lsys("lsys_dragon_turns", "L-system dragon curve", "Heighway dragon curve turn sequence (X->X+YF+, Y->-FX-Y) as melodic direction changes.", "Heighway dragon curve (1966)",
         {"FX", {{'X', "X+YF+"}, {'Y', "-FX-Y"}}}, 6, 240, {});
    lsys("lsys_plant_branching", "L-system branching plant", "Bracketed plant system X->F[+X]F[-X]+X, F->FF: branches return to earlier pitch states.", "Prusinkiewicz & Lindenmayer, The Algorithmic Beauty of Plants (1990)",
         {"X", {{'X', "F[+X]F[-X]+X"}, {'F', "FF"}}}, 3, 120, {});
    lsys("lsys_sierpinski_arrowhead", "L-system Sierpinski arrowhead", "Sierpinski arrowhead A->B-A-B, B->A+B+A with both symbols sounding.", "Sierpinski arrowhead curve L-system",
         {"A", {{'A', "B-A-B"}, {'B', "A+B+A"}}}, 4, 240, {{'A', 'F'}, {'B', 'F'}});
    // ---------------- fractal (MG-052) ----------------
    add(r, S("fractal_subdivision_rhythm", "Fractal subdivision rhythm", "fractal", kLead, "Recursive binary subdivision of each bar (stochastically pruned); deeper levels sound higher chord tones.", "Self-similar rhythmic subdivision; original implementation",
             {{"depth", 1, 4, 3, "recursion depth", true}}),
        [](const StrategyInput& in, RandomStream& rng) -> R {
            V out;
            FractalSpec fs; fs.depth = static_cast<int>(in.param("depth")); fs.keepProbability = 0.7;
            for (int b = in.startBar; b < in.startBar + in.bars; ++b) {
                auto segs = fractalSubdivide(in.ctx.barTick(b), in.ctx.timeMap.ticksPerBar(b), fs, rng);
                if (!segs) return segs.error();
                for (auto& g : segs.value()) out.push_back({0, g.start, g.duration, chordTonePitch(in, g.start, g.level, in.low + 5 + 4 * g.level), 70 + 8 * g.level});
            }
            return out;
        });
    add(r, S("fractal_self_similar_melody", "Self-similar melody", "fractal", kLead, "Degree of note i is the sum of a 4-note generator pattern over the base-4 digits of i (melodic fractal).", "Self-similar melodies (Dodge & Jerse); original implementation"),
        [](const StrategyInput& in, RandomStream& rng) -> R {
            std::vector<int> gen = {0, rng.range(1, 2), rng.range(-2, -1), rng.range(0, 2)};
            std::vector<int> d;
            for (int i = 0; i < 64; ++i) { int s = 0; for (int x = i; x; x /= 4) s += gen[static_cast<std::size_t>(x % 4)]; d.push_back(std::clamp(s, -7, 9)); }
            return fromDegrees(in, d, {240});
        });
    // ---------------- probability family (MG-057) ----------------
    add(r, S("random_walk_melody", "Constrained random walk", "stochastic", kLead, "Bounded random walk on scale degrees with step limit and repetition control.", "Random walk composition (Xenakis, Hiller); original implementation",
             {{"max_step", 1, 4, 2, "largest degree step", true}}),
        [](const StrategyInput& in, RandomStream& rng) -> R { auto w = constrainedWalk(0, 64, -6, 8, static_cast<int>(in.param("max_step")), 2, rng); return fromDegrees(in, w, {240}); });
    add(r, S("gaussian_brownian_melody", "Gaussian Brownian melody", "stochastic", kLead, "Brownian motion: each degree step is a rounded Gaussian sample, reflected at the register edges.", "Brownian motion (Voss & Clarke 1978); original implementation"),
        [](const StrategyInput& in, RandomStream& rng) -> R { std::vector<int> d = {0}; for (int i = 0; i < 63; ++i) { int x = d.back() + static_cast<int>(std::lround(rng.gaussian(0, 1.3))); if (x > 8 || x < -6) x = d.back() - (x - d.back()); d.push_back(std::clamp(x, -6, 8)); } return fromDegrees(in, d, {240, 240, 480}); });
    add(r, S("pink_noise_melody", "1/f melody", "stochastic", kLead, "Voss-McCartney 1/f (pink) noise mapped onto scale pitches.", "Voss & Clarke (1978), 1/f music"),
        [](const StrategyInput& in, RandomStream& rng) -> R { auto v = pinkNoise(64, 6, rng); v.push_back(0.0); v.push_back(1.0); auto p = mapToPitches(v, in.low, in.high, in.ctx); p.resize(64); return fromPitches(in, p, 240); });
    // MG-3787: opt-in rhythm choice (0 = the steady eighths every stored song was made with, so the default output is
    // unchanged; 1 = Zipf note values; 2 = long-short). Durations are drawn after the degrees, so the pitches stay the same.
    add(r, S("zipf_melody", "Zipf melody", "stochastic", kLead, "Scale degrees drawn by Zipf's law over a rank ordering (tonic, fifth, third, ...).", "Zipf's law in music (Manaris et al.); original implementation",
             {{"rhythm", 0, 2, 0,
               "rhythm choice: 0 = steady eighths (the default), 1 = note values drawn by Zipf's law (eighth, quarter, sixteenth, "
               "dotted quarter, half, most to least frequent), 2 = long-short (quarter, eighth)", true, true}}),
        [](const StrategyInput& in, RandomStream& rng) -> R {
            const int rank[] = {0, 4, 2, 5, 1, 3, 6, 7};
            std::vector<int> d;
            for (int i = 0; i < 64; ++i) d.push_back(rank[zipf(8, 1.0, rng) - 1]);
            const int rhythm = static_cast<int>(in.param("rhythm"));
            if (rhythm == 0) return fromDegrees(in, d, {240});
            const Tick beat = beatOf(in);
            if (rhythm == 2) return fromDegrees(in, d, {beat, beat / 2});
            const Tick values[] = {beat / 2, beat, beat / 4, 3 * beat / 2, 2 * beat};
            std::vector<Tick> durs;
            for (int i = 0; i < 64; ++i) durs.push_back(values[zipf(5, 1.0, rng) - 1]);
            return fromDegrees(in, d, durs);
        });
    add(r, S("poisson_onsets", "Poisson onsets", "stochastic", kLead, "Exponential inter-onset times (Poisson process) quantized to sixteenths, on chord tones; quantizing caps the rate near four onsets per beat.", "Poisson process (stochastic music, Xenakis); original implementation",
             {{"rate", 1.0, 8.0, 3.0, "mean onsets per beat"}}),
        [](const StrategyInput& in, RandomStream& rng) -> R {
            V out; double lambda = in.param("rate"); int k = 0;
            for (Tick t = t0(in); t < t1(in); ++k) {
                Tick gap = std::max<Tick>(120, static_cast<Tick>(std::lround(sampleDistribution("exponential", lambda, 0, rng) * double(beatOf(in)) / 120.0)) * 120);
                out.push_back({0, t, std::min<Tick>(gap, 480), chordTonePitch(in, t, k, in.low + 12), 80});
                t += gap;
            }
            return out;
        });
    add(r, S("levy_flight_melody", "Levy-flight melody", "stochastic", kLead, "Heavy-tailed (Pareto) step sizes give mostly small moves with occasional large leaps.", "Levy flight (Mandelbrot); original implementation"),
        [](const StrategyInput& in, RandomStream& rng) -> R { std::vector<int> d = {0}; for (int i = 0; i < 63; ++i) { double u = std::max(1e-9, rng.uniform()); int step = std::min(7, static_cast<int>(pmath::pow(u, -1.0 / 1.5))) * (rng.chance(0.5) ? 1 : -1); d.push_back(std::clamp(d.back() + step, -6, 9)); } return fromDegrees(in, d, {240}); });
    // MG-1477: the opt-in harmonicity dial is the chord-tone weight against other scale pitches (default 4, the 4:1 every
    // stored song was made with, so the default output is unchanged); higher settings raise the share of chord tones.
    add(r, S("chord_tone_weighted", "Chord-tone weighted melody", "stochastic", kLead, "Weighted choice favoring current chord tones (4:1) and pitches near the previous note.", "Weighted probability composition; original implementation",
             {{"harmonicity", 1.0, 16.0, 4.0,
               "chord-tone weight against other scale pitches: 1 = no preference, 4 = the default (4:1), 16 = nearly only chord tones; "
               "higher settings give more chord tones on the same seed", false, true}}),
        [](const StrategyInput& in, RandomStream& rng) -> R {
            auto sc = scaleInRange(in);
            if (sc.empty()) return noScalePitch();
            V out; int prev = sc[sc.size() / 2];
            const auto hp = in.params.find("harmonicity");
            const double chordWeight = hp == in.params.end() ? 4.0 : std::clamp(hp->second, 1.0, 16.0);
            for (Tick t = t0(in); t < t1(in); t += 240) {
                const ChordEvent* ch = in.ctx.chordAt(t); std::vector<double> w;
                for (int p : sc) { double x = (ch && std::find(ch->pitchClasses.begin(), ch->pitchClasses.end(), pc(p)) != ch->pitchClasses.end()) ? chordWeight : 1.0; w.push_back(x / (1.0 + std::abs(p - prev) / 2.0)); }
                prev = sc[static_cast<std::size_t>(rng.weighted(w))];
                out.push_back({0, t, 220, prev, 85});
            }
            return out;
        });
    add(r, S("brownian_bridge_melody", "Brownian bridge melody", "stochastic", kLead, "Random walk pinned to return to the tonic at the end of every two-bar phrase (16 quarter-length steps in 4/4).", "Brownian bridge process; original implementation"),
        [](const StrategyInput& in, RandomStream& rng) -> R {
            std::vector<int> d; int perPhrase = 16;
            for (int ph = 0; ph < 4; ++ph) { int x = 0; for (int i = 0; i < perPhrase; ++i) { int remaining = perPhrase - 1 - i; int drift = remaining == 0 ? -x : (x > remaining ? -1 : x < -remaining ? 1 : rng.range(-1, 1)); x += drift; d.push_back(x); } }
            return fromDegrees(in, d, {240});
        });
    // ---------------- serial, canonic and minimalist techniques ----------------
    add(r, S("twelve_tone_row", "Twelve-tone row", "serial", kLead, "A seeded twelve-tone row (prime form) stated repeatedly with a rotating rhythm palette.", "Schoenberg's twelve-tone method (1923); original implementation"),
        [](const StrategyInput& in, RandomStream& rng) -> R {
            std::vector<int> row(12); std::iota(row.begin(), row.end(), 0); rng.shuffle(row);
            std::vector<int> p; for (int x : row) p.push_back(in.low + 12 + x);
            V out; Tick t = t0(in); const Tick durs[] = {240, 240, 480, 120, 360};
            for (std::size_t i = 0; t < t1(in); ++i) { Tick d = durs[i % 5]; out.push_back({0, t, std::min(d, t1(in) - t), p[i % 12], 85}); t += d; }
            return out;
        });
    add(r, S("twelve_tone_retrograde_inversion", "Row with retrograde inversion", "serial", kLead, "Alternates a seeded row's prime form with its retrograde inversion in steady eighths.", "Twelve-tone row operations (P, RI)"),
        [](const StrategyInput& in, RandomStream& rng) -> R {
            std::vector<int> row(12); std::iota(row.begin(), row.end(), 0); rng.shuffle(row);
            std::vector<int> ri; for (auto it = row.rbegin(); it != row.rend(); ++it) ri.push_back(((2 * row[0] - *it) % 12 + 12) % 12);
            std::vector<int> p; for (int x : row) p.push_back(in.low + 12 + x); for (int x : ri) p.push_back(in.low + 12 + x);
            return fromPitches(in, p, 240);
        });
    add(r, S("isorhythm", "Isorhythm", "serial", kLead, "Medieval isorhythm: a 5-duration talea and a 7-pitch color cycle independently and realign slowly.", "Isorhythm (Philippe de Vitry, Machaut); original implementation"),
        [](const StrategyInput& in, RandomStream& rng) -> R {
            std::vector<Tick> talea = {480, 240, 240, 720, 240};
            std::vector<int> color; for (int i = 0; i < 7; ++i) color.push_back(rng.range(-3, 5));
            return fromDegrees(in, color, talea);
        });
    add(r, S("canon_at_octave", "Canon at the octave", "canon", kLead, "A leader phrase imitated one bar later an octave lower (two-voice canon in one part).", "Canon (strict imitation); original implementation"),
        [](const StrategyInput& in, RandomStream& rng) -> R {
            PhraseSpec s; s.startBar = in.startBar; s.bars = in.bars; s.low = in.low + 12; s.high = in.high; s.contour = Contour::Wave; s.restProbability = 0.1;
            auto lead = generatePhrase(s, in.ctx, rng); if (!lead) return lead;
            V out = lead.value(); Tick bar = in.ctx.timeMap.ticksPerBar(in.startBar);
            for (auto n : lead.value()) { n.start += bar; n.pitch -= 12; n.velocity = std::max(1, n.velocity - 15); if (n.start < t1(in)) out.push_back(n); }
            return out;
        });
    add(r, S("mirror_canon", "Mirror canon", "canon", kLead, "Follower imitates the leader in melodic inversion two beats later.", "Canon by inversion (Bach, The Art of Fugue); original implementation"),
        [](const StrategyInput& in, RandomStream& rng) -> R {
            PhraseSpec s; s.startBar = in.startBar; s.bars = in.bars; s.low = (in.low + in.high) / 2 - 6; s.high = (in.low + in.high) / 2 + 6; s.contour = Contour::Arch; s.restProbability = 0.15;
            auto lead = generatePhrase(s, in.ctx, rng); if (!lead) return lead;
            V out = lead.value(); int axis = lead.value().front().pitch;
            for (auto n : lead.value()) { n.start += 2 * beatOf(in); n.pitch = theory::snapToScale(2 * axis - n.pitch, in.ctx.key.tonic, in.ctx.scale()); if (n.start < t1(in)) out.push_back(n); }
            return out;
        });
    add(r, S("crab_canon", "Crab canon", "canon", kLead, "Leader and its exact retrograde sound simultaneously (cancrizans).", "Crab canon (Bach, Musical Offering); original implementation"),
        [](const StrategyInput& in, RandomStream& rng) -> R {
            PhraseSpec s; s.startBar = in.startBar; s.bars = in.bars; s.low = in.low; s.high = in.high; s.contour = Contour::Ascending; s.restProbability = 0;
            auto lead = generatePhrase(s, in.ctx, rng); if (!lead) return lead;
            V out = lead.value(); Tick a = t0(in), b = t1(in);
            for (auto n : lead.value()) { Tick ns = a + (b - n.end()); out.push_back({0, ns, n.duration, n.pitch, std::max(1, n.velocity - 20)}); }
            return out;
        });
    add(r, S("tintinnabuli", "Tintinnabuli", "technique", kLead, "Stepwise melodic M-voice paired with a T-voice sounding the nearest tonic-triad pitch above.", "Arvo Pärt's tintinnabuli technique (1976); original implementation, no imitation of specific works"),
        [](const StrategyInput& in, RandomStream& rng) -> R {
            V out; int deg = 0; int tonic = tonicIn(in) - 12;
            // MG-3612: the T-voice sounds the key's own tonic triad (scale degrees 1, 3, 5). It used tonic, +3, +7 in
            // every key, a minor triad against a major-key M-voice; minor keys (the catalogue fixture) are unchanged.
            std::vector<int> triad = {pc(theory::degreeToPitch(0, 60, in.ctx.scale()) - 60 + in.ctx.key.tonic),
                                      pc(theory::degreeToPitch(2, 60, in.ctx.scale()) - 60 + in.ctx.key.tonic),
                                      pc(theory::degreeToPitch(4, 60, in.ctx.scale()) - 60 + in.ctx.key.tonic)};
            for (Tick t = t0(in); t < t1(in); t += beatOf(in)) {
                deg = std::clamp(deg + (rng.chance(0.5) ? 1 : -1), -2, 7);
                int m = theory::degreeToPitch(deg, tonic + 12, in.ctx.scale());
                int tv = m + 1; while (std::find(triad.begin(), triad.end(), pc(tv)) == triad.end()) ++tv;
                out.push_back({0, t, beatOf(in) - 10, m, 80});
                out.push_back({0, t, beatOf(in) - 10, tv, 65});
            }
            return out;
        });
    add(r, S("additive_process", "Additive process", "minimalism", kLead, "A five-note cell grows one note per repetition (1, 1-2, 1-2-3, ...) then restarts.", "Additive process (minimalist technique); original implementation"),
        [](const StrategyInput& in, RandomStream& rng) -> R {
            std::vector<int> cell; for (int i = 0; i < 5; ++i) cell.push_back(rng.range(-2, 5));
            std::vector<int> d; for (int k = 1; static_cast<int>(d.size()) < 128; k = k % 5 + 1) for (int i = 0; i < k; ++i) d.push_back(cell[static_cast<std::size_t>(i)]);
            return fromDegrees(in, d, {240});
        });
    add(r, S("phasing_process", "Phasing process", "minimalism", kLead, "Two copies of a 12-step pattern; the second rotates one step later each bar (gradual phase shift).", "Phase music (process technique); original implementation"),
        [](const StrategyInput& in, RandomStream& rng) -> R {
            std::vector<int> pat; for (int i = 0; i < 12; ++i) pat.push_back(rng.range(0, 4));
            V out; int k = 0;
            for (Tick t = t0(in); t < t1(in); t += 120, ++k) {
                int bar = static_cast<int>((t - t0(in)) / in.ctx.timeMap.ticksPerBar(in.startBar));
                out.push_back({0, t, 100, degPitch(in, pat[static_cast<std::size_t>(k % 12)]), 80});
                out.push_back({0, t, 100, degPitch(in, pat[static_cast<std::size_t>((k + bar) % 12)]) + 12, 60});
            }
            return out;
        });
    add(r, S("hocket", "Hocket", "technique", kLead, "A random-walk melody split alternately between high and low registers (hocket within one part).", "Medieval hocket technique; original implementation"),
        [](const StrategyInput& in, RandomStream& rng) -> R { auto w = constrainedWalk(0, 64, -3, 5, 2, 2, rng); V out = fromDegrees(in, w, {240}); for (std::size_t i = 0; i < out.size(); ++i) out[i].pitch += i % 2 ? -12 : 12; return out; });
    add(r, S("harmonic_series_melody", "Harmonic-series melody", "spectral", kLead, "Partials 1-16 of the chord root, rounded to equal temperament, traversed in rising and falling arches.", "Harmonic series / spectral technique; original implementation"),
        [](const StrategyInput& in, RandomStream&) -> R {
            V out; int k = 0;
            for (Tick t = t0(in); t < t1(in); t += 240, ++k) {
                int partial = 1 + (k % 30 < 15 ? k % 15 : 15 - k % 15);
                int root = chordTonePitch(in, t, 0, in.low - 12);
                out.push_back({0, t, 220, root + static_cast<int>(std::lround(12.0 * pmath::log2(double(partial)))), 80});
            }
            return out;
        });
    add(r, S("xenakis_sieve", "Pitch sieve", "serial", kLead, "Pitch set from a union of residue classes (3n+1 | 4n+2 | 5n) walked stepwise up and down.", "Xenakis sieve theory (1965); original implementation"),
        [](const StrategyInput& in, RandomStream& rng) -> R {
            std::vector<int> set; for (int p = in.low; p <= in.high; ++p) if (p % 3 == 1 || p % 4 == 2 || p % 5 == 0) set.push_back(p);
            if (set.empty()) return R::fail("generator.register", "no sieve pitch lies inside the requested register");  // MG-3612
            std::vector<int> p; int idx = static_cast<int>(set.size()) / 2;
            // Sign drawn before the step size, as MSVC evaluated it (C53: two draws in one expression are unsequenced).
            for (int i = 0; i < 64; ++i) { const int sign = rng.chance(0.5) ? 1 : -1; idx = std::clamp(idx + sign * rng.range(1, 2), 0, static_cast<int>(set.size()) - 1); p.push_back(set[static_cast<std::size_t>(idx)]); }
            return fromPitches(in, p, 240);
        });
    add(r, S("shepard_ascent", "Shepard-style ascent", "spectral", kLead, "Octave-spaced ascending scale lines with bell-shaped velocity by register, suggesting endless rise.", "Shepard tones (1964) adapted to MIDI; original implementation"),
        [](const StrategyInput& in, RandomStream&) -> R {
            V out; int k = 0; double center = (in.low + in.high) / 2.0, width = (in.high - in.low) / 2.0;
            for (Tick t = t0(in); t < t1(in); t += 240, ++k)
                for (int oct = -2; oct <= 2; ++oct) {
                    int p = degPitch(in, k % 7) + 12 * oct;
                    if (p < in.low || p > in.high) continue;
                    double g = pmath::exp(-pmath::pow((p - center) / width, 2) * 2.0);
                    out.push_back({0, t, 220, p, std::max(1, static_cast<int>(25 + 90 * g))});
                }
            return out;
        });
    add(r, S("fourier_contour", "Fourier contour", "math", kLead, "Contour from a sum of three sinusoids with seeded phases, normalized onto scale pitches.", "Fourier synthesis applied to contour; original implementation"),
        [](const StrategyInput& in, RandomStream& rng) -> R {
            double p1 = rng.uniform(0, 6.28), p2 = rng.uniform(0, 6.28), p3 = rng.uniform(0, 6.28); std::vector<double> v;
            for (int i = 0; i < 64; ++i) { double x = i / 64.0 * 6.283; v.push_back(pmath::sin(x + p1) + 0.5 * pmath::sin(3 * x + p2) + 0.25 * pmath::sin(7 * x + p3)); }
            return fromPitches(in, mapToPitches(v, in.low, in.high, in.ctx), 240);
        });
    add(r, S("lissajous_two_voice", "Lissajous two-voice", "math", kLead, "Two voices follow sin(3t) and sin(2t + pi/4) (a Lissajous figure) in quarter notes.", "Lissajous curves applied to counterpoint; original implementation"),
        [](const StrategyInput& in, RandomStream&) -> R {
            std::vector<double> a, b; for (int i = 0; i < 32; ++i) { double t = i / 32.0 * 6.283; a.push_back(pmath::sin(3 * t)); b.push_back(pmath::sin(2 * t + 0.785)); }
            int mid = (in.low + in.high) / 2;
            V out = fromPitches(in, mapToPitches(a, mid, in.high, in.ctx), 480, 85), lo = fromPitches(in, mapToPitches(b, in.low, mid, in.ctx), 480, 70);
            out.insert(out.end(), lo.begin(), lo.end());
            return out;
        });
    add(r, S("mandelbrot_escape_melody", "Mandelbrot escape melody", "fractal", kLead, "Escape-time counts along a line through the Mandelbrot set become scale degrees.", "Mandelbrot set escape-time algorithm; original implementation",
             {{"imag", -1.0, 1.0, 0.1, "imaginary part of the sampling line"}}),
        [](const StrategyInput& in, RandomStream&) -> R {
            std::vector<int> d;
            for (int i = 0; i < 64; ++i) {
                std::complex<double> c(-2.0 + 2.5 * i / 63.0, in.param("imag")), z = 0;
                int it = 0; while (it < 48 && std::abs(z) <= 2.0) { z = z * z + c; ++it; }
                d.push_back(it % 12 - 4);
            }
            return fromDegrees(in, d, {240});
        });
    // ---------------- ambience and production idioms ----------------
    // MG-1108 (FB-028): version 2, the swell third follows the sounding chord, else the key scale, else is left out
    // (version 1 always stacked a major tenth); major chords and major keys give the same notes as version 1.
    StrategyInfo ambientInfo = S("ambient_texture", "Ambient texture", "ambient", kPad, "Drones, slow stochastic swells and sparse high sparkles under a per-bar density cap.", "Generative ambient practice; original implementation");
    ambientInfo.version = 2;
    add(r, std::move(ambientInfo),
        [](const StrategyInput& in, RandomStream& rng) -> R { AmbienceSpec s; s.startBar = in.startBar; s.bars = in.bars; s.low = in.low; s.high = in.high; return generateAmbience(s, in.ctx, rng); });
    add(r, S("drone_fifths", "Drone fifths", "ambient", kPad, "Tonic-fifth drone re-articulated every four bars with an octave doubling on alternate statements.", "Drone practice; original implementation"),
        [](const StrategyInput& in, RandomStream&) -> R {
            V out; int tonic = in.low + pc(in.ctx.key.tonic - in.low);
            for (int b = in.startBar, k = 0; b < in.startBar + in.bars; b += 4, ++k) {
                Tick s = in.ctx.barTick(b), d = in.ctx.barTick(std::min(b + 4, in.startBar + in.bars)) - s;
                out.push_back({0, s, d, tonic, 55}); out.push_back({0, s, d, tonic + 7, 48});
                if (k % 2) out.push_back({0, s, d, tonic + 12, 40});
            }
            return out;
        });
    add(r, S("riser_build", "Riser build", "transition", kLead, "A rising scale riser that accelerates and crescendos into every fourth bar line.", "Electronic production idiom (riser); original implementation"),
        [](const StrategyInput& in, RandomStream& rng) -> R {
            V out;
            for (int b = in.startBar + 4; b <= in.startBar + in.bars; b += 4) {
                TransitionSpec ts; ts.kind = "riser"; ts.boundaryBar = b; ts.windowBeats = 4;
                auto n = generateTransition(ts, in.ctx, in.ctx.key, rng); if (!n) return n;
                out.insert(out.end(), n.value().begin(), n.value().end());
            }
            return out;
        });
    add(r, S("groove_swing_riff", "Swung riff", "groove", kLead, "Eighth-note chord-tone riff on an E(5,8) pattern with 2:1 swing applied.", "Swing feel (jazz practice); original implementation", {{"swing", 0.0, 1.0, 1.0, "swing amount"}}),
        [](const StrategyInput& in, RandomStream&) -> R {
            auto pat = euclidean(5, 8);
            V notes = fromPattern(in, pat, 240, [&](int k, Tick t) { return chordTonePitch(in, t, k, in.low + 10); }, [](int k) { return k % 2 ? 75 : 100; }, 200);
            return applyGroove(notes, findGroove("swing_8th").value(), in.param("swing"), in.ctx);
        });
    // ---------------- round 2 strategies (appended after the 118 baseline entries) ----------------
    search::registerConstrainedSearchStrategies(r);  // MG-222
    motif::registerMotifTransformStrategies(r);      // MG-223
    phrase::registerPhraseArchitectureStrategies(r);  // MG-224
    expect::registerMelodicExpectationStrategies(r);  // MG-225
    voicelead::registerVoiceLeadingStrategies(r);     // MG-226
    prog::registerHarmonicProgressionStrategies(r);   // MG-227
    tonal::registerTonalMotionStrategies(r);          // MG-228
    cpx::registerCounterpointExpansionStrategies(r);  // MG-229
    canonic::registerCanonicFormStrategies(r);         // MG-230
    rgram::registerRhythmGrammarStrategies(r);         // MG-231
    groovealg::registerGrooveAlgorithmStrategies(r);   // MG-232
    perc::registerPercussionCompositionStrategies(r);  // MG-233
    bassint::registerBassInteractionStrategies(r);     // MG-234
    accomp::registerAccompanimentTextureStrategies(r); // MG-235
    arpx::registerArpeggioExtensionStrategies(r);      // MG-236
    intseq::registerIntegerSequenceStrategies(r);      // MG-237
    dyn::registerDynamicalSystemStrategies(r);         // MG-238
    ra::registerReactionAutomataStrategies(r);         // MG-239
    gc::registerGraphCompositionStrategies(r);         // MG-240
    sph::registerStochasticPhraseStrategies(r);        // MG-241
    sac::registerSpectralMappingStrategies(r);         // MG-242
    mph::registerMinimalismPhaseStrategies(r);         // MG-243
    af::registerAlgorithmicFormStrategies(r);          // MG-244
    ne::registerNarrativeEnergyStrategies(r);          // MG-245
    ot::registerOrchestrationTextureStrategies(r);     // MG-246
    ii::registerInstrumentIdiomStrategies(r);          // MG-247
    ex::registerExpressionStrategies(r);               // MG-248
    tr::registerTransitionStrategies(r);               // MG-249
    seqrec::registerSequenceRecurrenceStrategies(r);   // MG-3643
    fam::registerFamilyStrategies(r);                  // MG-1546
    applySeedPolicies(r);                              // MG-253 (metadata only; outputs unchanged)
    // MG-1544 (lead 2026-12-12 21:23): engines that hold pitches on purpose; the pad and bass guard leaves them alone.
    // ambient_texture holds tonic and fifth for 8 bars; drone_fifths re-articulates a tonic-fifth drone every 4 bars;
    // the pedal engines hold a pedal point by design.
    for (const char* id : {"ambient_texture", "drone_fifths", "bass_pedal", "hp_pedal_point", "bi_pedal_to_walking"})
        if (auto st = r.declareSustained(id); !st) throw std::logic_error("sustained: " + st.error().message);
}

std::optional<bool> measureSeedSensitivity(const GeneratorRegistry& reg, const std::string& id, const StrategyInput& input) {
    auto a = reg.run(id, input, RandomStream(1));
    auto b = reg.run(id, input, RandomStream(2));
    if (!a || !b) return std::nullopt;
    return catalogFingerprint(a.value()) != catalogFingerprint(b.value());
}

namespace {
// MG-1557: the pitches of all notes in (start, pitch) order; timing, length and velocity are left out.
std::vector<int> pitchSequence(std::vector<Note> notes) {
    std::stable_sort(notes.begin(), notes.end(), [](const Note& x, const Note& y) { return x.start != y.start ? x.start < y.start : x.pitch < y.pitch; });
    std::vector<int> out;
    out.reserve(notes.size());
    for (const Note& n : notes) out.push_back(n.pitch);
    return out;
}
}  // namespace

std::optional<bool> measurePitchSensitivity(const GeneratorRegistry& reg, const std::string& id, const StrategyInput& input) {
    auto a = reg.run(id, input, RandomStream(1));
    auto b = reg.run(id, input, RandomStream(2));
    if (!a || !b) return std::nullopt;
    return pitchSequence(a.value()) != pitchSequence(b.value());
}

// MG-1543: the seed note of an engine (display text; no engine is changed).
bool isPitchedEngine(const StrategyInfo& s) {
    return std::any_of(s.roles.begin(), s.roles.end(), [](TrackRole r) { return r != TrackRole::Drums && r != TrackRole::Percussion; });
}

std::string seedIndependenceNote(const GeneratorRegistry& reg, const StrategyInfo& s) {
    if (s.seedPolicy == SeedPolicy::Independent) return "seed-independent (declared): " + s.seedPolicyReason;
    const std::string limited = s.seedPolicy == SeedPolicy::Limited ? "; declared seed-limited: " + s.seedPolicyReason : std::string();
    // One pair of runs serves both measurements (MG-1262 whole notes, MG-1557 pitch sequence).
    const StrategyInput input = catalogFixtureInput(s);
    auto a = reg.run(s.id, input, RandomStream(1));
    auto b = reg.run(s.id, input, RandomStream(2));
    if (!a || !b) return "seed effect unknown (the engine refuses the catalogue fixture)" + limited;
    if (catalogFingerprint(a.value()) == catalogFingerprint(b.value()))
        return "seed-independent (measured: seeds 1 and 2 give the same notes on the catalogue fixture)" + limited;
    if (pitchSequence(a.value()) == pitchSequence(b.value()))  // MG-1557
        return "seed leaves the pitches unchanged (measured: seeds 1 and 2 give the same pitch sequence on the catalogue fixture)" + limited;
    return s.seedPolicy == SeedPolicy::Limited ? "seed-limited (declared): " + s.seedPolicyReason : std::string();
}

}  // namespace mg::gen
