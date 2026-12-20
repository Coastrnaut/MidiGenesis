// MG-1707: the studio words (see the header).
#include "midigenesis/shell/studio_glossary.h"

namespace mg::shell {

const std::vector<StudioWord>& studioGlossary() {
    static const std::vector<StudioWord> words{
        {"Create", "The page where you describe a song in your own words and make it, with or without AI."},
        {"Edit", "The page where you change the notes and chords of the song."},
        {"Arrange", "The page where you shape the song's sections and tracks."},
        {"Review", "The page where you listen to the song, compare versions and check it before export."},
        {"Studio", "The view that shows the Create, Edit, Arrange and Review pages of the open song."},
        {"Panels", "The view that lists every panel of the studio by task, with what it is for."},
        {"Simple", "The level that shows only the panels needed to make a song."},
        {"Professional", "The level that also shows the detailed panels for editing, analysis and history."},
    };
    return words;
}

std::string_view glossaryDefinition(std::string_view term) {
    for (const auto& w : studioGlossary())
        if (w.term == term) return w.definition;
    return {};
}

std::string glossaryTooltip(std::string_view term, std::string_view hint) {
    std::string out(glossaryDefinition(term));
    if (!hint.empty()) {
        if (!out.empty()) out += ' ';
        out += hint;
    }
    return out;
}

}  // namespace mg::shell
