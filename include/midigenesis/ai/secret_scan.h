#pragma once
// MG-1031 boundary secret scanner (Round 8 F10-a): the redaction passes of redactText and the key masking of the
// Claude connection flow and the credential store, written as linear left-to-right scans instead of regular
// expressions. Pure C++20 in the composition core: no Qt, no network, no I/O, no recursion, never throws (allocation
// aside). The free-text passes reproduce the retired regular expressions exactly (leftmost, greedy, non-overlapping,
// each pass over the previous pass's output) and add the Unicode and escaped forms of MG-1031 FR-006..FR-008; the
// grammar of every pass is in specs/1031-mg-1031-boundary-secret-scanner-replacing-regex/contracts/secret-scan.md.
#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

namespace mg::ai {
struct RedactionReport;  // midigenesis/ai/privacy.h
}

namespace mg::ai::secretscan {

inline constexpr std::size_t kMaxRedactBytes = 8388608;  // 8 MiB: longer text is withheld as a whole
inline constexpr std::size_t kMaxRun = 256;              // longer unbroken runs become [long token]

// Replaces every occurrence of each value (values shorter than minLen are skipped), left to right and
// non-overlapping, by placeholder; one count per replacement.
std::string replaceListed(std::string_view text, const std::vector<std::string>& values, std::size_t minLen,
                          std::string_view placeholder, int* count);

// Replaces each unbroken run longer than kMaxRun (separators: ASCII whitespace, '"', '\'', '<', '>', '|', ',', ';')
// by "[long token]"; one count per run.
std::string replaceLongRuns(std::string_view text, int* count);

// The ten free-text passes (JSON credential fields, sk-ant-, third-party keys, Bearer, api-key forms, e-mail, file
// URL, UNC, drive, home and absolute Unix paths), in that order; one count per replacement (passes 1-5: secrets,
// 6: emails, 7-10: paths). `ownTexts`: texts of the program that look like a network path; the UNC pass leaves each whole
// occurrence alone (MG-5320 FR-004).
std::string redactPatterns(std::string_view text, RedactionReport& report, const std::vector<std::string>* ownTexts = nullptr);

// MG-5320: a text may be JSON, or JSON inside JSON, where a line break is written \n, a control character \u0001 and a quote mark \".
// True when such an escape (\n \t \r \b \f or \u with four hex digits) ends directly before i: a word or a value can begin at i.
bool escapeEndsAt(std::string_view s, std::size_t i);
// Where the replacement of a value found at `from` begins: a value whose first letter can be read as the letter of an escape
// (\nina), or which begins with '/', takes the backslashes directly before it along, so that no half of an escape stays. Never
// before `low`.
std::size_t replacementStart(std::string_view s, std::size_t from, std::size_t low);
// The same for a value that is taken out before the path passes run (a track name, a listed secret): the backslashes stay, the word
// before them stays a word, and the letter of an escape, n, stands before the replacement when `escape` is true: \\server\\n[secret].
struct EscapedStart {
    std::size_t from;
    bool escape;
};
EscapedStart escapedStart(std::string_view s, std::size_t from, std::size_t low);

// Key masking of the Claude connection flow (Connect: redactKey) and the credential store's error details
// (Credential: redactSecrets). Each non-empty value and every registered session secret becomes the marker
// "[REDACTED]", then the profile's token rules run (data-model.md of MG-1031). Text over kMaxRedactBytes becomes the
// marker alone.
enum class MaskProfile { Connect, Credential };
std::string maskKeys(std::string_view text, MaskProfile profile, const std::vector<std::string>& values);

// UTF-8 helpers: the byte length of the sequence at i, 0 when there is none.
std::size_t invisibleAt(std::string_view s, std::size_t i);     // U+00AD, U+200B..U+200D, U+2060, U+FEFF
std::size_t unicodeSpaceAt(std::string_view s, std::size_t i);  // U+00A0, U+1680, U+2000..U+200A, U+202F, U+205F, U+3000

}  // namespace mg::ai::secretscan
