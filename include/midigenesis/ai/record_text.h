#pragma once
// MG-1080 (Round 8 F10): text written into paid-route records (wire lines, results, evidence, checkpoints, refusals,
// console echoes of provider text) and the Qt-free leak check of those records. Pure C++20, no Qt, no I/O.
#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/ai/privacy.h"

namespace mg::ai {

// Field bounds after redaction (bytes): failure messages, request ids, other record text.
inline constexpr std::size_t kRecordMessageBytes = 400;
inline constexpr std::size_t kRecordIdBytes = 128;
inline constexpr std::size_t kRecordTextBytes = 2000;

// Redacts first (redactText with the policy and the registered session secrets), then cuts at the last UTF-8 character
// boundary at or below maxBytes, so a secret straddling the bound is never left half visible and no character is split.
// The withheld marker of an over-long text is returned unchanged.
std::string boundedRedacted(std::string_view text, std::size_t maxBytes, const PrivacyPolicy& policy = {});

// One finding of the leak check: the 1-based line and the kind (secret, email or path); never the value.
struct LeakFinding {
    std::size_t line = 0;
    std::string kind;
};
// Scans text line by line with the boundary scanner's passes (secretscan::redactPatterns: key formats, credential
// fields, e-mails, paths, escaped and invisible-split forms) plus the listed session secrets (8 characters or more).
std::vector<LeakFinding> scanText(std::string_view text, const std::vector<std::string>& sessionSecrets);

}  // namespace mg::ai
