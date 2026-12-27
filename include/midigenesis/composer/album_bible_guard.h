// MG-1984 (CAP-0417): album bible guard with exactly one repair turn. A candidate (an album plan and the songs of its
// tracks) is checked against the album bible on four checks: key (each track key is a bible key and the track's song
// has that key; keys compared as keys: A# = Bb, major = ionian, minor = aeolian), motif (a motif a track names is a bible motif), register (every note
// of a pitched song part lies in its instrument's playable range, theory::instrumentForTrack), name (with a non-empty
// palette every song part name is a palette part, case ignored; every motif name a track references exists in the
// bible). Findings are ordered by track (album order), check, item. guardBible gives a candidate with findings one
// repair turn: the caller's repair step is called once, its candidate is checked again (against the original bible,
// with the same tracks and a song for every track that had one, else "repair" findings) and never repaired a second
// time. This feature calls no provider. Qt-free, deterministic.
#pragma once

#include <functional>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/composer/album.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/score.h"

namespace mg::album {

inline constexpr const char* kBibleGuardSchema = "mg.album.bible_guard/1";
inline constexpr int kBibleGuardRepairTurns = 1;

struct BibleCandidate {
    Album album;
    std::vector<std::optional<Composition>> songs;  // per track, album order; nullopt: no song yet
};

struct BibleFinding {
    std::string check;  // key | motif | register | name | repair
    std::string track;
    std::string item;
    std::string message;
    bool operator==(const BibleFinding&) const = default;
};

// The four checks, ordered by track (album order), check (key, motif, register, name), item.
std::vector<BibleFinding> checkBible(const BibleCandidate& c);

// The repair step: the candidate and its findings in, a new candidate out (nullopt: no repair offered).
using BibleRepair = std::function<std::optional<BibleCandidate>(const BibleCandidate&, const std::vector<BibleFinding>&)>;

struct BibleGuardResult {
    std::string outcome;  // passed | repaired | failed_after_repair
    int repairTurns = 0;  // 0 or 1
    std::vector<BibleFinding> firstFindings, findings;
    BibleCandidate candidate;  // the final candidate (the repaired one when a repair was returned)
};

BibleGuardResult guardBible(const BibleCandidate& c, const BibleRepair& repair);

Json bibleFindingsJson(const std::vector<BibleFinding>& f);
Json bibleGuardJson(const BibleGuardResult& r);

}  // namespace mg::album
