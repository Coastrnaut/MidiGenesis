#pragma once
// MGL semantic validation (MG-150). Rules: specs/150-mg-150-semantic-validation/contracts/semantic-rules.md.
// Resolves names, references, registered engines and their parameter contracts (gen::GeneratorRegistry), keys,
// scales and chords (mg::theory), numeric ranges, contradictions and dependency cycles. Read-only, iterative,
// no I/O; never runs a generator. Part of mg_core: no Qt.
#include <cstddef>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/mgl/ast.h"
#include "midigenesis/mgl/diagnostic.h"

namespace mg::gen { class GeneratorRegistry; }

namespace mg::mgl {

struct SemanticOptions {
    const gen::GeneratorRegistry* registry = nullptr;  // null = gen::GeneratorRegistry::builtin()
};

struct SymbolTable {
    std::map<std::string, std::size_t> sections, harmonies, themes, tracks;  // first declaration wins
    std::map<std::string, std::size_t> phrases;  // MG-153
    std::vector<std::size_t> trackOrder;  // followed tracks before followers; members of cycles omitted
    std::vector<std::size_t> themeOrder;  // source themes before derived themes; members of cycles omitted
};

struct SemanticResult {
    std::vector<Diagnostic> diagnostics;
    SymbolTable symbols;
    bool ok() const { return !hasErrors(diagnostics); }
};

SemanticResult validateSemantics(const Document& doc, const SemanticOptions& options = {});

// MG-1959: compares the plan's GENRE and STYLE with the genre a brief asks for (`midigenesis mgl validate --brief`).
// briefGenre is the brief's genre text, or the preset id it names; nullopt = the brief states none (note
// mgl.sem.brief_no_genre). A plan with neither field gets the note mgl.sem.brief_unstated. A value matches when it equals
// the whole lower-case text (spaces and hyphens as _) or one of its words (split on spaces, hyphens and _); when the text
// is a preset id, GENRE must equal it. Mismatches are the errors mgl.sem.brief_genre_mismatch and
// mgl.sem.brief_style_mismatch.
std::vector<Diagnostic> checkPlanAgainstBrief(const Document& doc, const std::optional<std::string>& briefGenre);

// MG-1966: the values a brief states, for the pre-check of a plan before any note is made. A field without value is not
// stated by the brief.
struct BriefValues {
    std::optional<std::string> genre;                 // as for the genre-only overload
    std::optional<KeySpec> key;                        // tonic and mode, e.g. {"D", "minor"}
    std::optional<double> tempo;                       // BPM
    std::optional<std::pair<int, int>> metre;          // numerator, denominator
};
// The genre comparison of the overload above (unchanged), then KEY, the first TEMPO and the first METER against the
// brief: a stated brief value the plan contradicts is an error (mgl.sem.brief_key_mismatch, mgl.sem.brief_tempo_mismatch,
// mgl.sem.brief_metre_mismatch); a value the plan states and the brief does not is a note (mgl.sem.brief_no_key,
// mgl.sem.brief_no_tempo, mgl.sem.brief_no_metre). Keys are equal when the tonic pitch class and the mode family are equal
// (major = ionian, minor = aeolian); tempos within 0.5 BPM; the first METER exactly. A plan without the field is not
// compared. Contract: specs/1966-mg-1966-mgl-plan-and-diagnostics-system-guard-part-1-of-2/contracts.
std::vector<Diagnostic> checkPlanAgainstBrief(const Document& doc, const BriefValues& brief);
// The pitch class of a tonic name ("D", "F#", "Bb", any case); nullopt when it is not one.
std::optional<int> tonicPitchClass(std::string_view tonic);
// The mode family used for key equality: "major" for major and ionian, "minor" for minor and aeolian, else the mode
// in lower case.
std::string modeFamily(std::string_view mode);
// Whether two keys are equal by tonic pitch class and mode family.
bool sameKey(const KeySpec& a, const KeySpec& b);
// "D minor", "F# dorian", "d_minor" -> {tonic, mode}; a bare tonic is major. nullopt when it is not a key.
std::optional<KeySpec> keySpecFromText(std::string_view text);

// MG-1978 (contract specs/1978-mg-1978-mgl-plan-and-diagnostics-system-persist/contracts/length-fit.md): the plan's
// length against a brief's. Plan seconds: the pickup (when declared), then every bar of the sections in plan order,
// each as its METER's quarters x 60 / the TEMPO in force (a TEMPO change inside a bar starts where it is written;
// quarter-note BPM, 120 when the plan has no TEMPO). Tolerance: the larger of 10% of the brief's length and one bar of
// the plan's last bar. nullopt when briefSeconds <= 0 or the plan has no sections.
struct PlanLengthFit {
    double planSeconds = 0, briefSeconds = 0, toleranceSeconds = 0;
    bool fits = true;
};
std::optional<double> planLengthSeconds(const Document& doc);
std::optional<PlanLengthFit> planLengthFit(const Document& doc, double briefSeconds);
// m:ss, rounded to the nearest second ("1:00", "2:55", "0:07").
std::string formatMinSec(double seconds);
// "The plan lasts m:ss; your brief asked for m:ss (allowed m:ss to m:ss)."
std::string lengthFitText(const PlanLengthFit& fit);
// `mgl validate --brief`: the warning mgl.sem.brief_duration_mismatch at the first SECTION when the brief states a
// length and the plan is outside the tolerance; nothing otherwise.
inline constexpr const char* kBriefDurationMismatchCode = "mgl.sem.brief_duration_mismatch";
std::vector<Diagnostic> checkPlanDurationAgainstBrief(const Document& doc, std::optional<double> briefSeconds);

// Scientific pitch notation to MIDI number (C4 = 60); fails for invalid names or results outside 0..127.
Result<int> pitchToMidi(std::string_view name);
// Closest candidate by case-insensitive edit distance when within max(2, len/3); ties: lexicographically first.
std::optional<std::string> nearestName(std::string_view word, const std::vector<std::string>& candidates);

}  // namespace mg::mgl
