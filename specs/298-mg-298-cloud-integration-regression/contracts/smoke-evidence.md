# Contract: smoke evidence classification (MG-298)

```cpp
namespace mg::ai {
enum class SmokeKind { Real, Mock, Invalid };
enum class SmokeReach { Unknown, Local, Remote };
std::string smokeKindName(SmokeKind);            // real | mock | invalid
std::optional<SmokeKind> parseSmokeKind(std::string_view);
std::string smokeReachName(SmokeReach);          // unknown | local | remote

std::vector<std::string> smokeArmSelectors(const Json& evidence);   // "", "claude", "local", "runs[0]" ...
SmokeClassification classifySmokeArm(const Json& evidence, std::string_view selector);
std::vector<SmokeClassification> classifySmokeEvidence(const Json& evidence);

struct SmokeVerdict { std::string verdict; std::string code; std::string message; };  // ok | warning | refused
SmokeVerdict checkDeclaredKind(const SmokeClassification& c, SmokeKind declared);
// declared real + classified mock    -> refused, smoke.mock_labelled_real
// declared real + classified invalid -> refused, smoke.invalid_labelled_real
// declared mock/invalid + classified real -> warning, smoke.under_claimed
// self-declared smoke_kind disagreeing with the manifest -> refused, smoke.label_conflict

Result<std::vector<SmokeManifestEntry>> parseSmokeManifest(const Json&);  // smoke.manifest
using EvidenceReader = std::function<std::optional<std::string>(const std::string& path)>;
SmokeReport runSmokeManifest(const std::vector<SmokeManifestEntry>&, const EvidenceReader&);
}
```

Manifest file `tests/fixtures/cloud_regression/smoke_manifest.json`:

```json
{"format": "midigenesis.smoke-manifest", "version": 1,
 "entries": [{"path": ".autonomy/evidence/MG-128/real-run/20261130T190306Z/evidence.json", "arms": "*",
              "declared": "real", "required": true, "note": "..."}]}
```

Mock markers (case-insensitive substrings `mock`, `fake`, `stub`, `scripted`, `replay:` in provider, provider_kind,
model, response_model, request_id, plan_source; `is_mock`/`mock` true; non-empty `harness`; `smoke_kind: mock`;
Claude provider on a loopback endpoint). The classifier never contacts any endpoint it reads.
