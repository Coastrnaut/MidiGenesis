#pragma once
// MG-3589: helpers shared by verbs.cpp and verb_reply.cpp (not part of the public header).
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"
#include "midigenesis/mgl/chart.h"

namespace mg::ai::verbs::detail {

std::string lowerAscii(std::string_view s);
std::vector<std::string> words(std::string_view s);
std::string metaOf(const Composition& c, const char* key);
int barOf(const Composition& c, Tick t);  // from 1
std::string noteLine(const std::string& lane, const Composition& c, const Note& n);
std::optional<chart::Dialect> dialectOf(const Composition& c);
std::string laneCodeOf(chart::Dialect d, const std::string& trackName);
const Track* trackOfLane(const Composition& c, chart::Dialect d, const std::string& code);
std::pair<Tick, Tick> sectionTicks(const Composition& c, std::size_t k);
// MG-3795: the part of the song a sentence names. Sections by the first word of their label (singular or plural), lanes by
// a fixed list of instrument words; a word that matches nothing in the song is ignored. An empty set = not narrowed.
struct NamedPart {
    std::set<std::size_t> sections, tracks;  // positions in the song
    std::string text;                        // "chorus; bass"; "" when nothing is named
    bool contains(std::optional<std::size_t> section, std::size_t track) const {
        return (sections.empty() || (section && sections.count(*section))) && (tracks.empty() || tracks.count(track));
    }
};
NamedPart namedPart(std::string_view sentence, const Composition& song);
std::optional<std::size_t> occurrenceIndex(const Composition& c, std::string_view id);
// The chart text built as a song with the writer and build date of `like` (when given).
Result<Composition> expandText(std::string_view text, chart::Dialect dialect, const Composition* like);
bool sameTempos(const Composition& a, const Composition& b);
bool sameMetres(const Composition& a, const Composition& b);

}  // namespace mg::ai::verbs::detail
