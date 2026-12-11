// The brief overlap audit (MG-1110, research FB-076 / R14 D9): shared types of the `mg_evidence audit` commands.
// Rules: research's r14-audit-rules.md (rev 2026-12-09b) as encoded in an `mg.audit.rules/1` file that every command
// checks by sha256 before reading anything else. Text measures T1-T5 (audit_text.cpp), motif measures M2a/M2b/M2c and
// the corpus fingerprints (audit_melody.cpp), corpus readers (audit_readers.cpp), rules, key and HMAC
// (audit_rules.cpp), commands (audit_commands.cpp). Qt-free, offline, no process start; portable standard C++ only.
// The tool reports counts and exact fractions only, never brief text; keyed hashes use a custodian key that is read
// from a file outside every git working tree and never written anywhere.
#pragma once

#include "midigenesis/core/json.h"

#include <array>
#include <cstdint>
#include <filesystem>
#include <map>
#include <set>
#include <string>
#include <string_view>
#include <vector>

namespace mgevidence::audit {

inline constexpr const char* kAuditVersion = "audit/1 (MG-1110)";
inline constexpr std::int64_t kPpq = 480;  // the canonical tick unit (a whole note is 1920)

// An exact value i/u, or n/a (an empty set on either side; RULES section 1).
struct Frac {
    std::int64_t i = 0, u = 0;
    bool na = true;
    std::string str() const { return na ? "n/a" : std::to_string(i) + "/" + std::to_string(u); }
    bool atLeast(std::int64_t p, std::int64_t q) const { return !na && u > 0 && q * i >= p * u; }  // i/u >= p/q
};
bool fracGreater(const Frac& a, const Frac& b);  // a > b; n/a is below every value

struct Rules {
    std::string sha256, docSha256, version;
    std::int64_t lineP = 1, lineQ = 2, t5P = 1, t5Q = 2;
    std::int64_t t3HardMinWords = 20;
    bool t5Enabled = true;
    std::vector<std::string> maskSteps;
    int windowNotes = 6, m2aHardNotes = 8, m2aReviewNotes = 7, m2bReviewNotes = 10, m2bChainMin = 6, m2bChainMax = 9,
        m2cWindowNotes = 12, corpusRunNotes = 16;
    std::int64_t corpusBridgeTicks = 960;
    std::vector<std::vector<int>> e3Chords;  // pitch-class offsets from the root
};
// Checks the raw bytes against `expectedSha` first (exit 7 evidence.refused.rules_sha256), then the schema (exit 5
// evidence.validation.rules naming the field). Throws EvidenceError.
Rules loadRules(const std::filesystem::path& file, const std::string& expectedSha);

// The custodian key: 32 bytes, cleared on destruction. readKey refuses a file inside a git working tree before it
// opens it (exit 7 evidence.refused.key_in_tree) and a wrong form (exit 5 evidence.validation.key).
struct Key {
    std::array<unsigned char, 32> bytes{};
    Key() = default;
    Key(const Key&) = delete;
    Key& operator=(const Key&) = delete;
    ~Key();
};
void readKey(const std::filesystem::path& file, Key& key);
std::string hmacHex(const Key& key, std::string_view message);  // HMAC-SHA256, lowercase hex
std::string hmacHexRaw(std::string_view key, std::string_view message);
void hmacSelfTest();  // RFC 4231 test case 2; throws evidence.internal.hmac_kat on a mismatch

// ---- text (audit_text.cpp) ----
// NFKC by a fixed compatibility table, lower case, every character outside a-z0-9 a space, spaces collapsed and
// trimmed. Returns false on invalid UTF-8.
bool normaliseText(std::string_view utf8, std::string& out);
std::string maskText(const std::string& normalised, const std::vector<std::string>& steps);

struct TextFeatures {
    bool present = false;
    std::int64_t words = 0;
    std::string normalised;
    std::set<std::string> w5, c8, m5, mc8, w3;  // word 5-grams, char 8-grams, masked ones, word 3-grams
};
TextFeatures textFeatures(const std::string& normalised, const Rules& rules);

struct TextPair {
    Frac t1, t2, t3t1, t3t2, t5;
    std::int64_t wordsA = 0, wordsB = 0;
};
TextPair measureText(const TextFeatures& a, const TextFeatures& b);

// ---- melody (audit_melody.cpp) ----
struct Note {
    int pitch = 0;
    std::int64_t onset = 0, dur = 0;
};
using Chain = std::vector<Note>;

// The motif view of one item: its chains (rest bridging applied), and the pitches of every theme in declaration order
// with rests dropped (the M2c input).
struct Melody {
    std::vector<Chain> chains;
    std::vector<std::vector<int>> themePitches;
};
std::vector<Chain> splitChains(std::vector<Note> notes, std::int64_t bridgeTicks);  // sorted by onset first

bool windowExempt(const std::vector<int>& pitches, std::size_t start, std::size_t n, const Rules& rules);
// Canonical token strings: "m2a|<interval>:<num>/<den>,..." and "m2b|<interval>,..." for notes [s, s+n).
std::string m2aString(const Chain& c, std::size_t s, std::size_t n);
std::string m2bString(const Chain& c, std::size_t s, std::size_t n);
std::string noteListString(const std::vector<Note>& notes);  // "notes|p:o:d,..." (the item's canonical form)

struct MelodyFeatures {
    bool present = false;
    std::set<std::string> m2aLive8, m2aLive7, m2bLive10, m2aAll6, m2cLive, corpusLive;
    std::set<std::string> m2aWhole6;              // M2a strings of live chains of exactly 6 notes
    std::map<std::size_t, std::set<std::string>> m2bAllByLen;  // M2b strings of every window of 6..9 notes
    std::set<std::string> m2bWhole;               // M2b strings of live chains of 6..9 notes
    std::int64_t readList = 0, windows = 0, exemptWindows = 0;
};
MelodyFeatures melodyFeatures(const Melody& m, const Rules& rules);

struct MelodyPair {
    std::int64_t m2a8 = 0, m2a7 = 0, m2b10 = 0, m2c12 = 0;
    std::map<std::string, std::set<std::string>> shared;  // code -> shared canonical strings (custodian log only)
};
MelodyPair measureMelody(const MelodyFeatures& a, const MelodyFeatures& b);

// ---- readers (audit_readers.cpp) ----
// Each returns the canonical note list at 480 PPQ (sorted by onset), or throws EvidenceError (exit 5
// evidence.validation.input_format) on a malformed or unsupported file.
std::vector<Note> readNoteListText(std::string_view text);
std::vector<Note> readMusicXml(std::string_view xml);
std::vector<Note> readMidiSkyline(std::string_view bytes);

}  // namespace mgevidence::audit
