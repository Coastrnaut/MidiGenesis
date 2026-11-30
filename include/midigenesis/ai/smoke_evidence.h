#pragma once
// Provider smoke evidence classification (MG-298). Pure C++20 in the composition core: no Qt, no network, no file
// I/O (files are read through a caller-supplied reader). Tells evidence of an actual, owner-authorized provider run
// (MG-128 local Qwen, MG-181 Claude and local) apart from evidence produced by mocks, scripted providers, replays or
// loopback fake servers, and refuses any record declared real that is not. The classifier only reads the record; it
// never contacts an endpoint it names. Rules: specs/298-mg-298-cloud-integration-regression/spec.md (Clarifications).
#include <cstddef>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"

namespace mg::ai {

enum class SmokeKind { Real, Mock, Invalid };
enum class SmokeReach { Unknown, Local, Remote };
std::string smokeKindName(SmokeKind k);    // real | mock | invalid
std::optional<SmokeKind> parseSmokeKind(std::string_view s);
std::string smokeReachName(SmokeReach r);  // unknown | local | remote

inline constexpr std::size_t kMaxSmokeEvidenceBytes = 4u * 1024u * 1024u;
inline constexpr std::size_t kMaxSmokeArms = 64;
// Hosts whose HTTPS endpoint counts as a known remote provider.
const std::vector<std::string>& knownRemoteProviderHosts();  // api.anthropic.com

struct SmokeClassification {
    std::string selector;              // "" (flat record) | "claude" | "local" | "runs[0]" ...
    SmokeKind kind = SmokeKind::Invalid;
    SmokeReach reach = SmokeReach::Unknown;
    std::vector<std::string> reasons;  // failed structural rules (kind invalid) or the satisfied summary (kind real)
    std::vector<std::string> markers;  // mock markers found (kind mock)
    std::string model;
    std::string endpoint;
    std::optional<SmokeKind> selfDeclared;  // top-level smoke_kind, when present
};

// Arms of a record: "runs[i]" for every element of a top-level runs array, "claude"/"local" for top-level objects
// with an endpoint, otherwise the record itself (""). At most kMaxSmokeArms.
std::vector<std::string> smokeArmSelectors(const Json& evidence);
SmokeClassification classifySmokeArm(const Json& evidence, std::string_view selector);
std::vector<SmokeClassification> classifySmokeEvidence(const Json& evidence);
// Parses the text (bounded) and classifies every arm; a parse failure or a non-object yields one invalid entry.
std::vector<SmokeClassification> classifySmokeEvidenceText(std::string_view text);

struct SmokeVerdict {
    std::string verdict;  // ok | warning | refused
    std::string code;     // smoke.ok | smoke.mock_labelled_real | smoke.invalid_labelled_real | smoke.under_claimed |
                          // smoke.label_conflict | smoke.kind_mismatch
    std::string message;
};
SmokeVerdict checkDeclaredKind(const SmokeClassification& c, SmokeKind declared);

struct SmokeManifestEntry {
    std::string path;      // repository-relative, forward slashes
    std::string arms = "*";
    SmokeKind declared = SmokeKind::Real;
    bool required = true;
    std::string note;
};
Result<std::vector<SmokeManifestEntry>> parseSmokeManifest(const Json& manifest);  // code smoke.manifest

struct SmokeReportLine {
    std::string path;
    std::string selector;
    std::string declared;
    std::string classified;  // real | mock | invalid | absent | missing
    std::string reach;
    std::string verdict;     // ok | warning | refused | absent | missing
    std::string code;
    std::string detail;
};
struct SmokeReport {
    std::vector<SmokeReportLine> lines;
    int real = 0, mock = 0, invalid = 0, refused = 0, warnings = 0, missingRequired = 0, absentOptional = 0;
    bool ok() const { return refused == 0 && missingRequired == 0; }
    std::string text() const;  // one line per record arm, then a summary line
};
using EvidenceReader = std::function<std::optional<std::string>(const std::string& path)>;
SmokeReport runSmokeManifest(const std::vector<SmokeManifestEntry>& entries, const EvidenceReader& read);

}  // namespace mg::ai
