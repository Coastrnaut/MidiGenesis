# Contract: key-estimate module API (MG-736)

Header: include/midigenesis/analysis/key_estimate.h (namespace `mg::analysis`, Qt-free, no I/O). The reader-facing
contract with sources is docs/lab/engineering/rounds/round6/contracts/key-estimate.md (written by implement from this
file and section 12 of the frozen theory definitions).

```cpp
enum class KeyMode { Shipped, NotesOnly };
enum class KeyProfile { Kk, Temperley, As };
enum class KeyMatch { Default, Pearson, Euclidean };
enum class KeyInput { Duration, Count };

struct KeyOptions {
    KeyMode mode = KeyMode::Shipped;
    KeyProfile profile = KeyProfile::Kk;
    KeyMatch match = KeyMatch::Default;
    KeyInput input = KeyInput::Duration;
    double bassWeight = 2.0;
    double finalRootBoost = 1.25;
};

struct KeyScore { KeySignature key; double score; };

struct KeyEstimateResult {
    KeySignature key; double score;
    KeyScore runnerUp; double margin;
    bool tied; std::vector<KeySignature> tiedKeys;
    bool defined; std::string reason;          // "", "empty", "flat_distribution"
    KeyOptions options;                         // as used (match resolved)
    std::string profileStatus;                  // "agreed_implementations" | "unverified"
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
`key.unknown_option` (unknown name or value in the JSON form).

Equivalence (normative): for every composition c,
`estimateKey(c, KeyEvidence::NotesAndFinalChord)` has the same key and bit-identical correlation as
`estimateKeyWith(c, {})`; `estimateKey(c, KeyEvidence::NotesOnly)` the same as
`estimateKeyWith(c, {.mode = KeyMode::NotesOnly})`. `estimateKey` is implemented by calling `estimateKeyWith`.

JSON form (`toJson`), example for `notes_only` defaults:

```json
{"bass_weight":2,"defined":true,"final_root_boost":null,"final_root_boost_applied":false,"input":"duration",
 "key":{"mode":"major","tonic":0},"margin":0.19,"match":"pearson","mode":"notes_only","profile":"kk",
 "profile_status":"agreed_implementations","reason":"","runner_up":{"key":{"mode":"minor","tonic":9},"score":0.71},
 "score":0.90,"tied":false,"tied_keys":[{"mode":"major","tonic":0}]}
```

Documented differences from the frozen theory definitions, section 12 (plain procedure): (1) `bass_weight` defaults
to 2.0 in both modes (plain procedure 1.0; pass 1.0 to get it); (2) the reported key follows the first strictly better
score in tonic order, major before minor, while `tied_keys` follows D7 (1e-9, lowest tonic, major first); they differ
only when a later key beats an earlier one by less than 1e-9; (3) undefined input reports C major, score 0 with
`defined` false and a reason instead of key null.

Invariant: in `notes_only`, `toJson(estimateKeyWith(c, o)).dump()` is identical for any two compositions that differ
only in their chord map.
