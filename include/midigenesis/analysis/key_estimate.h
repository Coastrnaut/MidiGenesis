#pragma once
// MG-736 (R6-177): the single key-estimate module. Krumhansl-Schmuckler style Pearson matching of a weighted
// pitch-class histogram against a rotated profile, with two modes:
//   KeyMode::Shipped    the historical estimate (== KeyEvidence::NotesAndFinalChord): also multiplies the bin of the
//                       last stored chord's root by finalRootBoost, so it partly reads the declared chord map;
//   KeyMode::NotesOnly  (== KeyEvidence::NotesOnly) never reads the chord map.
// Profiles kk and temperley (frozen theory definitions section 12.1); the Albrecht-Shanahan profile is not
// implemented (MG-876). The reported `key` follows definitions decision D7 (ties within 1e-9, lowest tonic, major
// first; null on empty or flat input); `legacyKey`/`legacyScore` keep today's argmax bit-for-bit and are what
// analysis::estimateKey returns. Reader-facing contract: docs/lab/engineering/rounds/round6/contracts/key-estimate.md.
// Qt-free, no I/O, deterministic.
#include <array>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"

namespace mg::analysis {

enum class KeyMode { Shipped, NotesOnly };
enum class KeyProfile { Kk, Temperley };
enum class KeyInput { Duration, Count };

struct KeyOptions {
    KeyMode mode = KeyMode::Shipped;
    KeyProfile profile = KeyProfile::Kk;
    KeyInput input = KeyInput::Duration;
    double bassWeight = 2.0;       // multiplies notes of Bass-role tracks only
    double finalRootBoost = 1.25;  // Shipped only: multiplies pc(root of the last stored chord)
};

struct KeyScore {
    KeySignature key;
    double score = 0.0;
};

struct KeyEstimateResult {
    std::optional<KeySignature> key;  // D7; nullopt when the input is undefined
    std::optional<double> score;
    std::optional<KeyScore> runnerUp;
    std::optional<double> margin;
    bool tied = false;
    std::vector<KeySignature> tiedKeys;  // tonic ascending, major before minor; empty when undefined
    bool defined = false;
    std::string reason;                    // "", "empty", "flat_distribution"
    KeySignature legacyKey{0, "major"};    // today's estimateKey result, bit-identical
    double legacyScore = 0.0;
    KeyOptions options;                    // as used
    std::string profileStatus;             // "agreed_implementations"
    bool finalRootBoostApplied = false;
    std::vector<KeyScore> scores;          // MG-2696: all 24 keys, tonic ascending, major before minor; not in the JSON
};

// Errors: key.invalid_option (bassWeight or finalRootBoost not finite or <= 0; the message names the field).
Result<KeyEstimateResult> estimateKeyWith(const Composition& c, const KeyOptions& o = {});

// Profile values, index 0 = tonic (definitions section 12.1).
const std::array<double, 12>& keyProfileValues(KeyProfile p, bool minor);

struct KeyProfileInfo {
    std::string name, citation, doi, provenance, status;
};
KeyProfileInfo keyProfileInfo(KeyProfile p);

std::string keyModeName(KeyMode m);        // shipped | notes_only
std::string keyProfileName(KeyProfile p);  // kk | temperley
std::string keyInputName(KeyInput i);      // duration | count
// MG-3519: the words reports use for an undefined estimate: "cannot be estimated (no pitched note sounds)" for reason
// "empty" (and any other reason), "cannot be estimated (flat pitch-class distribution)" for "flat_distribution".
std::string keyNotEstimableText(const std::string& reason);

// Canonical JSON form (sorted keys), fields of specs/736-*/data-model.md.
Json toJson(const KeyEstimateResult& r);
// Options from their JSON form: mode, profile, input, match, bass_weight, final_root_boost. Errors:
// key.unknown_option (unknown name or value, including profile "as" and match other than "pearson"),
// key.invalid_option (numeric value not finite or <= 0).
Result<KeyOptions> keyOptionsFromJson(const Json& j);

}  // namespace mg::analysis
