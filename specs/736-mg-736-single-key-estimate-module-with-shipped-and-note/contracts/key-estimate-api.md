# Contract: key-estimate module API (MG-736)

Header: include/midigenesis/analysis/key_estimate.h (namespace `mg::analysis`, Qt-free, no I/O). The reader-facing
contract with sources is docs/lab/engineering/rounds/round6/contracts/key-estimate.md (written by implement from this
file and section 12 of the frozen theory definitions).

```cpp
enum class KeyMode { Shipped, NotesOnly };
enum class KeyProfile { Kk, Temperley };
enum class KeyInput { Duration, Count };

struct KeyOptions {
    KeyMode mode = KeyMode::Shipped;
    KeyProfile profile = KeyProfile::Kk;
    KeyInput input = KeyInput::Duration;
    double bassWeight = 2.0;
    double finalRootBoost = 1.25;
};

struct KeyScore { KeySignature key; double score; };

struct KeyEstimateResult {
    std::optional<KeySignature> key; std::optional<double> score;   // D7; nullopt when undefined
    std::optional<KeyScore> runnerUp; std::optional<double> margin;
    bool tied; std::vector<KeySignature> tiedKeys;
    bool defined; std::string reason;          // "", "empty", "flat_distribution"
    KeySignature legacyKey; double legacyScore; // today's estimateKey result, bit-identical
    KeyOptions options;                         // as used
    std::string profileStatus;                  // "agreed_implementations"
    bool finalRootBoostApplied;
};

Result<KeyEstimateResult> estimateKeyWith(const Composition& c, const KeyOptions& o = {});
const std::array<double, 12>& keyProfileValues(KeyProfile p, bool minor);
struct KeyProfileInfo { std::string name, citation, doi, provenance, status; };
KeyProfileInfo keyProfileInfo(KeyProfile p);
Json toJson(const KeyEstimateResult& r);                 // canonical, sorted keys
Result<KeyOptions> keyOptionsFromJson(const Json& j);    // names as in the JSON below
```

Errors: `key.invalid_option` (bass_weight or final_root_boost non-finite or <= 0; message names the field),
`key.unknown_option` (unknown name or value in the JSON form, including profile `as` and any `match` other than
`pearson`).

Legacy equivalence (normative): for every composition c, `estimateKey(c, KeyEvidence::NotesAndFinalChord)` returns
`{legacyKey, legacyScore}` of `estimateKeyWith(c, {})` and `estimateKey(c, KeyEvidence::NotesOnly)` those of
`estimateKeyWith(c, {.mode = KeyMode::NotesOnly})`; both bit-identical to the code before MG-736 on the
windows-msvc-release and windows-msvc-core-release builds (/fp:precise, no contraction). `estimateKey` is implemented
by calling `estimateKeyWith`.

Key rule (normative, frozen definitions D7): `key` = first of `tiedKeys` (keys within 1e-9 of the best Pearson r,
ordered by tonic, major before minor); null with `reason` when the final weighted vector sums to 0 (`empty`) or has 12
equal entries greater than 0 (`flat_distribution`). Runner-up: first in D7 order among the best-scoring keys other than
`key`; margin 0 on a first-place tie. `key` and `legacyKey` can differ on ties (augmented triad C, E, G#, kk: C major
vs Ab major).

JSON form (`toJson`), example for `notes_only` defaults on worked example 12a:

```json
{"bass_weight":2,"defined":true,"final_root_boost":null,"final_root_boost_applied":false,"input":"duration",
 "key":{"mode":"major","tonic":0},"legacy_key":{"mode":"major","tonic":0},"legacy_score":0.906,"margin":0.192,
 "match":"pearson","mode":"notes_only","profile":"kk","profile_status":"agreed_implementations","reason":"",
 "runner_up":{"key":{"mode":"minor","tonic":9},"score":0.714},"score":0.906,"tied":false,
 "tied_keys":[{"mode":"major","tonic":0}]}
```

Undefined input: `"key":null,"score":null,"runner_up":null,"margin":null,"tied":false,"tied_keys":[],"defined":false,
"reason":"empty"|"flat_distribution"`, legacy fields C major and 0.

Documented differences from the frozen plain procedure (section 12): (1) `bass_weight` defaults to 2.0 in both modes
(plain procedure 1.0; pass 1.0 to get it), applied to Bass-role tracks only; a standard MIDI file gives a track the
Bass role only through a GM bass program change (32-39), so on the MG-725 `.mid` fixtures it is a no-op; (2)
`final_root_boost` in `shipped`, on the last chord in stored order; (3) the legacy fields keep today's argmax and C
major for undefined input. Output keys are major or minor only. The Albrecht-Shanahan 2013 profile is not implemented
(MG-876); when added, a whole-passage procedure with that profile and Euclidean matching is not the AS 2013
first/last-eight-measures model.

Invariant: in `notes_only`, `toJson(estimateKeyWith(c, o)).dump()` is identical for any two compositions that differ
only in their chord map.
