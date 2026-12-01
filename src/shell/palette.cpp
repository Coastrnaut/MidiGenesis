// Studio 2.0 command palette search (MG-401). See include/midigenesis/shell/palette.h.
#include "midigenesis/shell/palette.h"

#include <algorithm>
#include <cctype>

namespace mg::shell {

std::string_view matchFieldId(MatchField f) {
    switch (f) {
        case MatchField::All: return "all";
        case MatchField::Label: return "label";
        case MatchField::Alias: return "alias";
        case MatchField::Menu: return "menu";
        case MatchField::Letters: return "letters";
    }
    return "all";
}

namespace {

std::string lower(std::string_view s) {
    std::string out(s);
    for (char& c : out) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return out;
}

std::string trim(std::string_view s) {
    std::size_t a = 0, b = s.size();
    while (a < b && std::isspace(static_cast<unsigned char>(s[a]))) ++a;
    while (b > a && std::isspace(static_cast<unsigned char>(s[b - 1]))) --b;
    return std::string(s.substr(a, b - a));
}

bool isWordChar(char c) { return std::isalnum(static_cast<unsigned char>(c)) != 0; }

// True when some word of `text` (start of text or after a non-alphanumeric character) starts with `q`.
bool wordPrefix(const std::string& text, const std::string& q) {
    for (std::size_t i = 0; i + q.size() <= text.size(); ++i) {
        if (i > 0 && isWordChar(text[i - 1])) continue;
        if (text.compare(i, q.size(), q) == 0) return true;
    }
    return false;
}

// Smallest span of `text` containing the letters of `q` in order; npos when absent.
std::size_t letterSpan(const std::string& text, const std::string& q) {
    std::size_t best = std::string::npos;
    for (std::size_t start = 0; start < text.size(); ++start) {
        if (text[start] != q[0]) continue;
        std::size_t qi = 1, i = start + 1;
        for (; i < text.size() && qi < q.size(); ++i)
            if (text[i] == q[qi]) ++qi;
        if (qi == q.size()) best = std::min(best, i - start);
    }
    return best;
}

}  // namespace

std::string cleanMenuText(std::string_view text) {
    std::string out;
    for (std::size_t i = 0; i < text.size(); ++i) {
        if (text[i] == '&') {
            if (i + 1 < text.size() && text[i + 1] == '&') {
                out += '&';
                ++i;
            }
            continue;
        }
        out += text[i];
    }
    while (!out.empty() && (out.back() == '.' || out.back() == ' ')) out.pop_back();
    return out;
}

PaletteMatch scoreEntry(const PaletteEntry& e, std::string_view rawQuery) {
    PaletteMatch m;
    const std::string q = lower(trim(rawQuery));
    if (q.empty()) {
        m.score = 1;
        m.field = MatchField::All;
        return m;
    }
    const std::string label = lower(e.label);
    if (label == q) return {0, kScoreExact, MatchField::Label};
    if (label.rfind(q, 0) == 0) return {0, kScoreLabelPrefix, MatchField::Label};
    if (wordPrefix(label, q)) return {0, kScoreWordPrefix, MatchField::Label};
    bool aliasPrefix = false;
    for (const std::string& a : e.aliases) {
        const std::string al = lower(a);
        if (al == q) return {0, kScoreAliasExact, MatchField::Alias};
        if (al.rfind(q, 0) == 0 || wordPrefix(al, q)) aliasPrefix = true;
    }
    if (aliasPrefix) return {0, kScoreAliasPrefix, MatchField::Alias};
    if (wordPrefix(lower(e.menuPath), q)) return {0, kScoreMenuWord, MatchField::Menu};
    const std::size_t span = letterSpan(label, q);
    if (span != std::string::npos) {
        const std::size_t extra = std::min<std::size_t>(99, span - q.size());
        return {0, kScoreLetters + static_cast<int>(99 - extra), MatchField::Letters};
    }
    return m;
}

std::vector<PaletteMatch> searchPalette(const std::vector<PaletteEntry>& entries, std::string_view query) {
    std::vector<PaletteMatch> out;
    for (std::size_t i = 0; i < entries.size(); ++i) {
        PaletteMatch m = scoreEntry(entries[i], query);
        if (m.score <= 0) continue;
        m.index = i;
        out.push_back(m);
    }
    std::stable_sort(out.begin(), out.end(), [&](const PaletteMatch& a, const PaletteMatch& b) {
        const PaletteEntry& ea = entries[a.index];
        const PaletteEntry& eb = entries[b.index];
        if (ea.available != eb.available) return ea.available;
        if (a.score != b.score) return a.score > b.score;
        return ea.order < eb.order;
    });
    return out;
}

const std::map<std::string, std::vector<std::string>, std::less<>>& paletteAliases() {
    static const std::map<std::string, std::vector<std::string>, std::less<>> k{
        {"actionNew", {"new song", "blank song", "start over"}},
        {"actionOpen", {"load song", "open song", "import project"}},
        {"actionSave", {"store", "keep"}},
        {"actionExportBundle", {"share", "stems", "package"}},
        {"actionExportProductionMidi", {"bounce", "render", "daw export", "midi file"}},
        {"actionExportAssistant", {"export wizard", "bounce midi"}},
        {"actionUndo", {"revert", "take back"}},
        {"actionRedo", {"repeat"}},
        {"actionRetrySave", {"save again"}},
        {"actionCompose", {"generate", "create song", "write song", "new piece"}},
        {"actionRegenerate", {"regen", "reroll", "redo selection", "rewrite bars"}},
        {"actionMakeVariations", {"alternatives", "variants", "ideas"}},
        {"actionPlay", {"start", "playback", "listen", "pause"}},
        {"actionStop", {"halt"}},
        {"actionReturnToStart", {"rewind", "home", "beginning"}},
        {"actionPreviousBar", {"back one bar", "previous measure"}},
        {"actionNextBar", {"forward one bar", "next measure"}},
        {"actionAnnouncePosition", {"where am i", "speak position"}},
        {"actionRecordArm", {"arm", "arm track"}},
        {"actionRecord", {"capture", "take", "record midi"}},
        {"actionMidiPanic", {"all notes off", "stuck notes"}},
        {"actionMidiDevices", {"keyboard controller", "midi input", "midi output"}},
        {"actionPlayExternal", {"external synth", "hardware synth"}},
        {"actionTrackMixer", {"mixer", "volume", "pan", "levels"}},
        {"actionInstrumentBrowser", {"sounds", "patches", "presets", "program change"}},
        {"actionInstrumentPreview", {"audition sound", "soundfont"}},
        {"actionShowTracks", {"parts", "instruments"}},
        {"actionShowChords", {"harmony", "chord progression"}},
        {"actionShowQuality", {"metrics", "analysis", "score check"}},
        {"actionShowMgl", {"plan", "song plan"}},
        {"actionShowGenerators", {"algorithms", "strategies"}},
        {"actionShowModels", {"claude", "qwen", "local model", "llm"}},
        {"actionShowProviderStudio", {"consent", "budget", "api key"}},
        {"actionKeyboardShortcuts", {"hotkeys", "key bindings", "shortcuts"}},
        {"actionThemeDark", {"night mode"}},
        {"actionTransportLoop", {"cycle", "repeat bars", "loop region"}},
        {"actionToggleLevel", {"professional mode", "simple mode", "advanced"}},
        {"actionWorkspaceEdit", {"piano roll", "note editor"}},
        {"actionWorkspaceArrange", {"arrangement", "timeline", "sections"}},
        {"actionWorkspaceHistory", {"versions", "revisions"}},
    };
    return k;
}

std::size_t paletteAliasTermCount() {
    std::size_t n = 0;
    for (const auto& [id, terms] : paletteAliases()) n += terms.size();
    return n;
}

std::vector<std::string> aliasesFor(std::string_view id) {
    const auto& k = paletteAliases();
    auto it = k.find(id);
    return it == k.end() ? std::vector<std::string>{} : it->second;
}

}  // namespace mg::shell
