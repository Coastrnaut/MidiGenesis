#pragma once
// MG-244 algorithmic form: six seeded, bounded form strategies with exact theme return and exact duration (every voice
// covers the span legato and ends at its last bar line): rondo, variation set, arch form, sonata-inspired
// exposition/development/recapitulation, passacaglia (ground with a voice of rising density) and ground-bass
// development (progressive division of the ground). The unit of form is one bar; themes are seeded, original one-bar
// lines. Pure C++20, no Qt. See specs/244-mg-244-algorithmic-form.
#include <string>
#include <vector>

#include "midigenesis/generators/math.h"

namespace mg::gen::af {

inline constexpr int kMinBars = 5;
inline constexpr int kMinSpan = 12;       // high - low
inline constexpr int kMinPositions = 8;   // scale pitches in the register
inline constexpr int kMaxSteps = 8192;    // half-beat steps per run

// A one-bar line: events in half beats (slot, length) covering the bar legato, each at a scale rank.
struct Event { int slot; int len; int rank; };
using Line = std::vector<Event>;

// Lowest rank of the theme band: (P - 8) / 2; the theme band is [b0, b0 + 3], the contrast band [b0 + 4, b0 + 7].
int bandBase(int scalePositions);
// Duration-preserving transformations (exact):
Line transpose(const Line& l, int k);           // rank + k
Line invert(const Line& l, int b0);             // rank -> 2 b0 + 3 - rank (mirror of the theme band)
Line retrograde(const Line& l);                 // events in reverse order, slots recomputed
Line ornament(const Line& l);                   // len >= 2 -> (1, rank + 1), (len - 1, rank); len 1 unchanged
Line firstHalfTwice(const Line& l, int n);      // the first n / 2 half beats (cut at n / 2), played twice
Line divide(const Line& l, int level);          // each event -> min(len, level + 1) parts, ranks r, r + 1, r, ...
// The plan of section labels (one per bar) for a form id and bar count, e.g. rondo "ABACABAA".
std::string formPlan(const std::string& id, int bars);

// The notes strategy `id` renders from the same stream the registered strategy receives.
Result<std::vector<Note>> algorithmicFormStrategy(const std::string& id, const StrategyInput& in, RandomStream& rng);

// MG-1464 sonata plan: the sections of a sonata form realised from one theme pair (see
// specs/1464-mg-1464-evaluation-form-and-tension-musician-create-part-2). The registered af_sonata strategy is unchanged;
// song generation uses this entry point when the song's sections form a sonata form.
struct SonataSpan {
    std::string label;
    int bars = 0;
};
// True when the labels theme1, theme2, development, recap_theme1 and recap_theme2 are all present.
bool isSonataForm(const std::vector<std::string>& labels);
// The role a section label plays: introduction, theme1, transition, theme2, closing, exposition_repeat, development,
// retransition, recap_theme1, recap_theme2 or coda; any other label is "development".
std::string sonataRole(const std::string& label);
// Notes of the whole span [in.startBar, in.startBar + in.bars) with each section playing its role (spec FR-002):
// theme 1 and theme 2 are drawn once from `rng` (the engine's first two lines); the dominant is four scale steps up.
// Errors: form.infeasible (engine limits, or section bars not summing to in.bars), form.budget (step budget).
Result<std::vector<Note>> sonataFormNotes(const std::vector<SonataSpan>& sections, const StrategyInput& in, RandomStream& rng);

// Appends the six MG-244 strategies (af_*). Called at the end of registerBuiltinStrategies.
void registerAlgorithmicFormStrategies(GeneratorRegistry& r);

}  // namespace mg::gen::af
