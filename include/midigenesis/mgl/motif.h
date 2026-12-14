#pragma once
// MGL motif language (MG-153). Contract: specs/153-mg-153-motif-language/contracts/motif-language.md and
// mgl-ast-v1.md §9.2. Resolves themes (pitch or interval motifs, FROM derivation, ordered exact transforms) and
// phrases (references, transformed references, rests) to exact notes with a versioned content identity, lineage and
// recurrence lists; refuses cycles and over-limit expansions. Part of mg_core: no Qt, no I/O.
#include <cstddef>
#include <map>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"
#include "midigenesis/core/time.h"
#include "midigenesis/mgl/ast.h"
#include "midigenesis/mgl/diagnostic.h"

namespace mg::mgl {

inline constexpr int kMaxMotifDepth = 64;
inline constexpr std::size_t kMaxMotifItems = 10000;
inline constexpr std::size_t kMaxTotalMotifItems = 1000000;  // MG-166: all themes and phrases of one plan together

struct MotifNote {
    std::optional<int> pitch;  // MIDI 0..127; nullopt = rest
    Rational length{1, 4};     // fraction of a whole note, > 0
    bool operator==(const MotifNote& o) const { return pitch == o.pitch && length == o.length; }
};

// Canonical content string "mot1|<midi>:<n>/<d>;r:<n>/<d>;..." and its identity "mot1-<16 hex>" (FNV-1a 64).
std::string motifContent(const std::vector<MotifNote>& notes);
std::string motifIdentity(const std::vector<MotifNote>& notes);
Rational totalLength(const std::vector<MotifNote>& notes);

// Applies one transform exactly. Errors: mgl.motif.argument, mgl.motif.range, mgl.motif.factor, mgl.motif.fragment_range.
// `key`: the key whose scale steps DIATONIC counts (MG-1409); none means C major, the key of a song without KEY.
Result<std::vector<MotifNote>> applyTransform(const std::vector<MotifNote>& notes, const MotifTransform& t, const KeySignature* key = nullptr);
std::string describeTransform(const MotifTransform& t);  // lineage label, e.g. "invert(D5)", "augment(3/2)"

struct ResolvedMotif {
    std::string name;
    std::vector<MotifNote> notes;
    std::string identity;
    std::vector<std::string> lineage;  // FROM source name (if any) followed by transform labels
    std::size_t upbeatItems = 0;       // MG-1478: how many of the first notes and rests are the upbeat
};

struct Recurrence {
    std::string ref;             // referenced theme or phrase
    std::string sourceIdentity;  // identity of the referenced material before the item's transforms
    std::string identity;        // identity after the item's transforms
    Rational offset;             // whole notes from the start of the phrase
    std::size_t item = 0;        // index of the top-level phrase item
    int depth = 0;               // 0 = direct item; nested phrase recurrences add 1 per level
};

struct ResolvedPhrase {
    std::string name;
    std::vector<MotifNote> notes;
    std::string identity;
    std::vector<Recurrence> recurrences;
};

struct MotifOptions {
    // false: theme FROM cycles and unknown FROM targets are left to the semantic pass (mgl.sem.cycle /
    // mgl.sem.unknown_reference) so they are not reported twice.
    bool reportThemeGraph = true;
    // MG-1409: warn (mgl.motif.out_of_key) when TRANSPOSE takes notes out of every key the plan states.
    bool warnOutOfKey = false;
};

struct MotifResolution {
    std::map<std::string, ResolvedMotif> motifs;    // successfully resolved themes
    std::map<std::string, ResolvedPhrase> phrases;  // successfully resolved phrases
    std::vector<Diagnostic> diagnostics;
    bool ok() const { return !hasErrors(diagnostics); }
};

MotifResolution resolveMotifs(const Document& doc, const MotifOptions& options = {});

}  // namespace mg::mgl
