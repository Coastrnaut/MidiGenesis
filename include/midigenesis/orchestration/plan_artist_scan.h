#pragma once
// MG-1977 plan artist-name scan. Contract: specs/1977-mg-1977-mgl-plan-and-diagnostics-system-measure-part-2/contracts/
// plan-artist-scan.md. Before a model-written MGL plan is accepted (and so before anything is realised from it), its text
// is scanned for imitation phrases and for the entries of the owner's private deny list of artist, band and song names.
// Matching ignores ASCII letter case and only counts whole words (no letter or digit just before or after; MG-4149: a
// letter with an accent, a Greek and a Cyrillic letter count as letters); a space inside an entry matches any run of spaces or tabs. The deny list is caller data: it is never stored, and a hit reports
// only the plan's own text at the match. Part of mg_core: no Qt, no I/O.
#include <string>
#include <string_view>
#include <vector>

namespace mg::orch {

inline constexpr const char* kPlanArtistReferenceCode = "plan.artist_reference";
inline constexpr std::size_t kMaxArtistHitBytes = 80;

// The imitation phrases, lower case: "in the style of", "in the manner of", "sounds like", "like the band",
// "like the song", "a cover of".
const std::vector<std::string>& planImitationPhrases();

// The owner's list text: one entry per line, trimmed; blank lines and lines starting with '#' are skipped; entries
// shorter than 2 characters are dropped (they would match ordinary words).
std::vector<std::string> artistDenyListFromText(std::string_view text);

struct ArtistHit {
    int line = 0;          // 1-based line of the plan text
    std::string matched;   // the plan's own text at the match, at most kMaxArtistHitBytes
    bool phrase = false;   // true: an imitation phrase; false: a deny-list entry
};

// Every hit in line order, then position order within a line. Phrases are always scanned; entries when given.
std::vector<ArtistHit> scanPlanForArtists(std::string_view planText, const std::vector<std::string>& denyList);

}  // namespace mg::orch
