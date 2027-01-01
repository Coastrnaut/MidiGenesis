// Studio 2.0 command palette search (MG-401). See include/midigenesis/shell/palette.h.
#include "midigenesis/shell/palette.h"

#include <algorithm>
#include <cctype>
#include <set>

#include "midigenesis/shell/ia_catalogue.h"

namespace mg::shell {

std::string_view matchFieldId(MatchField f) {
    switch (f) {
        case MatchField::All: return "all";
        case MatchField::Label: return "label";
        case MatchField::Alias: return "alias";
        case MatchField::Menu: return "menu";
        case MatchField::Letters: return "letters";
        case MatchField::Description: return "description";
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
    if (wordPrefix(lower(e.menuPath), q) || (!e.category.empty() && wordPrefix(lower(e.category), q))) return {0, kScoreMenuWord, MatchField::Menu};
    if (!e.description.empty() && wordPrefix(lower(e.description), q)) return {0, kScoreDescription, MatchField::Description};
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

bool isPaletteHistoryId(std::string_view id) {
    if (id.empty() || id.size() > 200) return false;
    for (const char c : id) {
        const bool ok = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' || c == ':' ||
                        c == '/' || c == '.' || c == '-';
        if (!ok) return false;
    }
    return true;
}

namespace {
void capUses(PaletteHistory& h) {
    while (h.uses.size() > kPaletteUseIdCap) {
        auto low = h.uses.begin();
        for (auto it = h.uses.begin(); it != h.uses.end(); ++it)
            if (it->second < low->second) low = it;  // ties: the first (smallest) id
        h.uses.erase(low);
    }
}

std::vector<std::string_view> split(std::string_view s, char sep) {
    std::vector<std::string_view> out;
    std::size_t start = 0;
    for (;;) {
        const std::size_t at = s.find(sep, start);
        out.push_back(s.substr(start, at == std::string_view::npos ? std::string_view::npos : at - start));
        if (at == std::string_view::npos) break;
        start = at + 1;
    }
    return out;
}
}  // namespace

void recordPaletteUse(PaletteHistory& h, std::string_view id) {
    if (!isPaletteHistoryId(id)) return;
    std::erase(h.recent, std::string(id));
    h.recent.insert(h.recent.begin(), std::string(id));
    if (h.recent.size() > kPaletteRecentCap) h.recent.resize(kPaletteRecentCap);
    auto it = h.uses.find(id);
    if (it == h.uses.end()) it = h.uses.emplace(std::string(id), 0).first;
    it->second = std::min(kPaletteUseCap, it->second + 1);
    capUses(h);
    // a capped-away id that is still recent keeps a count of one
    for (const auto& r : h.recent)
        if (h.uses.find(r) == h.uses.end()) h.uses.emplace(r, 1);
}

std::string encodePaletteHistory(const PaletteHistory& h) {
    std::string out = "v1;r=";
    for (std::size_t i = 0; i < h.recent.size(); ++i) out += (i ? "," : "") + h.recent[i];
    out += ";u=";
    bool first = true;
    for (const auto& [id, n] : h.uses) {
        out += (first ? "" : ",") + id + ":" + std::to_string(n);
        first = false;
    }
    return out;
}

PaletteHistory decodePaletteHistory(std::string_view text) {
    PaletteHistory h;
    const auto parts = split(text, ';');
    if (parts.size() != 3 || parts[0] != "v1" || parts[1].substr(0, 2) != "r=" || parts[2].substr(0, 2) != "u=") return {};
    const std::string_view r = parts[1].substr(2);
    const std::string_view u = parts[2].substr(2);
    if (!r.empty())
        for (const auto id : split(r, ',')) {
            if (!isPaletteHistoryId(id) || std::find(h.recent.begin(), h.recent.end(), id) != h.recent.end()) return {};
            h.recent.emplace_back(id);
        }
    if (h.recent.size() > kPaletteRecentCap) return {};
    if (!u.empty())
        for (const auto pair : split(u, ',')) {
            const std::size_t colon = pair.rfind(':');
            if (colon == std::string_view::npos) return {};
            const std::string_view id = pair.substr(0, colon);
            const std::string_view num = pair.substr(colon + 1);
            if (!isPaletteHistoryId(id) || num.empty() || num.size() > 4 || h.uses.find(id) != h.uses.end()) return {};
            int n = 0;
            for (const char c : num) {
                if (c < '0' || c > '9') return {};
                n = n * 10 + (c - '0');
            }
            if (n < 1 || n > kPaletteUseCap) return {};
            h.uses.emplace(std::string(id), n);
        }
    if (h.uses.size() > kPaletteUseIdCap) return {};
    return h;
}

std::vector<PaletteMatch> searchPalette(const std::vector<PaletteEntry>& entries, std::string_view query, const PaletteHistory& history) {
    std::vector<PaletteMatch> out = searchPalette(entries, query);
    if (history.recent.empty() && history.uses.empty()) return out;
    const bool empty = trim(query).empty();
    auto recentRank = [&](const std::string& id) {
        const auto it = std::find(history.recent.begin(), history.recent.end(), id);
        return it == history.recent.end() ? history.recent.size() : static_cast<std::size_t>(it - history.recent.begin());
    };
    auto usesOf = [&](const std::string& id) {
        const auto it = history.uses.find(id);
        return it == history.uses.end() ? 0 : it->second;
    };
    std::stable_sort(out.begin(), out.end(), [&](const PaletteMatch& a, const PaletteMatch& b) {
        const PaletteEntry& ea = entries[a.index];
        const PaletteEntry& eb = entries[b.index];
        if (ea.available != eb.available) return ea.available;
        if (empty) {
            const std::size_t ra = recentRank(ea.id), rb = recentRank(eb.id);
            if (ra != rb) return ra < rb;
        } else if (a.score != b.score) {
            return a.score > b.score;
        }
        const int ua = usesOf(ea.id), ub = usesOf(eb.id);
        if (ua != ub) return ua > ub;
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
        {"actionViewBack", {"go back", "earlier view", "view history"}},
        {"actionViewForward", {"go forward", "later view"}},
        {"actionWorkspaceEdit", {"piano roll", "note editor"}},
        {"actionWorkspaceArrange", {"arrangement", "timeline", "sections"}},
        {"actionWorkspaceHistory", {"versions", "revisions"}},
        // MG-1650: song-structure and musical-view terms.
        {"actionShowMotifLane", {"motif", "hook", "riff", "figure"}},
        {"actionShowHarmonyLane", {"chord lane", "changes", "progression"}},
        {"actionShowEnergyCurve", {"dynamics", "intensity", "build up"}},
        {"actionShowFindingAudition", {"hanging note", "before and after", "hear a repair"}},  // MG-3794
        {"actionShowSectionEdit", {"verse", "chorus", "bridge", "form", "song structure"}},
        {"actionImportMidi", {"import midi", "load midi", "smf"}},
        {"actionSongTuning", {"temperament", "concert pitch", "a440"}},
        {"actionMarkHook", {"catchy part", "main riff"}},
        {"actionPrivateParts", {"hide from ai", "confidential", "privacy"}},
        {"actionCliKeptReplies", {"earlier answers", "claude answers", "lost answer"}},
        {"actionPadBassGuard", {"stuck note", "held note repair"}},
        {"actionKeptPlans", {"lost ai answer", "paid plan"}},  // MG-4802
        {"actionUseComposedSong", {"place kept song", "song not in place"}},  // MG-4843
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

std::string paletteTargetText(const PaletteEntry& e) {
    std::string t = e.label;
    if (!e.menuPath.empty()) t += " (" + e.menuPath + ")";
    t += e.keyPath.empty() ? std::string(", no keys") : ", keys " + e.keyPath;
    t += ": ";
    switch (e.kind) {
        case PaletteKind::Command: t += "runs the command " + e.id; break;
        case PaletteKind::Panel: t += "opens the panel " + (e.catalogueId.empty() ? e.id : e.catalogueId); break;
        case PaletteKind::Setting:
            t += "opens the setting " + (e.section.empty() ? std::string("place") : e.section) + " (" +
                 (e.catalogueId.empty() ? e.id : e.catalogueId) + ")";
            break;
    }
    if (!e.available) t += "; unavailable: " + (e.reason.empty() ? std::string("not available now") : e.reason);
    return t;
}

std::string_view paletteKindId(PaletteKind k) {
    switch (k) {
        case PaletteKind::Command: return "command";
        case PaletteKind::Panel: return "panel";
        case PaletteKind::Setting: return "setting";
    }
    return "command";
}

bool isTransientDialog(const IaItem& item) {
    if (item.kind != "dialog") return false;
    const std::string_view id(item.id);
    return id.rfind("dialog:QFileDialog", 0) == 0 || id.rfind("dialog:QMessageBox", 0) == 0 || id.rfind("dialog:QInputDialog", 0) == 0;
}

CataloguePalette buildCataloguePalette(const IaCatalogue& catalogue, std::string_view shell, const std::vector<LiveCommand>& live,
                                       const PanelReason& panelReason) {
    CataloguePalette out;
    // Panel entries first (commands covered by a panel are absorbed into its entry).
    std::vector<PaletteEntry> panels;
    std::map<std::string, std::size_t, std::less<>> panelIndex;
    for (const IaItem* p : catalogue.panels(shell)) {
        PaletteEntry e;
        e.kind = p->inSettings() ? PaletteKind::Setting : PaletteKind::Panel;
        e.id = p->id;
        e.label = p->name;
        e.category = std::string(p->inSettings() ? kCategorySettings : kCategoryPanel);
        e.section = p->inSettings() ? p->homeTarget : std::string();
        e.menuPath = e.category + " > " + e.label;
        e.description = p->help;
        e.catalogueId = p->id;
        const std::string why = panelReason ? panelReason(*p) : std::string();
        e.available = why.empty();
        e.reason = why;
        panelIndex.emplace(p->id, panels.size());
        panels.push_back(std::move(e));
    }
    std::vector<PaletteEntry> commands;
    for (const LiveCommand& l : live) {
        const std::string full = "action:" + l.id;
        const IaItem* o = catalogue.owner(full, shell);
        if (o && o->isPanel()) {
            auto it = panelIndex.find(o->id);
            if (it != panelIndex.end()) {
                PaletteEntry& pe = panels[it->second];
                pe.commandIds.push_back(l.id);
                pe.aliases.push_back(l.label);
                for (auto& a : aliasesFor(l.id)) pe.aliases.push_back(std::move(a));
                if (pe.keyPath.empty()) pe.keyPath = l.keyPath;
                continue;
            }
        }
        PaletteEntry e;
        e.id = l.id;
        e.label = l.label;
        e.menuPath = l.menuPath;
        e.keyPath = l.keyPath;
        e.aliases = aliasesFor(l.id);
        e.available = l.available;
        e.reason = l.reason;
        e.commandIds = {l.id};
        e.category = l.topMenu;
        if (!o) o = catalogue.find(full);  // a retired or other-shell item still describes its command
        if (o) {
            e.description = o->help;
            e.catalogueId = o->id;
            if (o->inSettings() && !o->retired()) {
                e.kind = PaletteKind::Setting;
                e.category = std::string(kCategorySettings);
                e.section = o->homeTarget;
            }
        } else {
            out.uncatalogued.push_back(l.id);
        }
        commands.push_back(std::move(e));
    }
    std::vector<PaletteEntry> settings;
    for (const IaItem& i : catalogue.items) {
        if (!i.inShell(shell) || i.retired() || !i.inSettings() || i.kind != "dialog" || isTransientDialog(i)) continue;
        PaletteEntry e;
        e.kind = PaletteKind::Setting;
        e.id = i.id;
        e.label = i.name;
        e.category = std::string(kCategorySettings);
        e.section = i.homeTarget;
        e.menuPath = e.category + " > " + e.label;
        e.description = i.help;
        e.catalogueId = i.id;
        settings.push_back(std::move(e));
    }
    for (auto* part : {&commands, &panels, &settings})
        for (auto& e : *part) out.entries.push_back(std::move(e));
    std::set<std::string, std::less<>> reached;
    for (std::size_t i = 0; i < out.entries.size(); ++i) {
        out.entries[i].order = i;
        for (const auto& c : out.entries[i].commandIds) reached.insert(c);
    }
    for (const auto& c : catalogue.inventoryCommands(shell))
        if (!reached.count(c)) out.missing.push_back(c);
    return out;
}

std::optional<PaletteRunRefusal> paletteRunCheck(std::string_view builtAt, std::string_view current) {
    if (builtAt.empty() || builtAt == current) return std::nullopt;
    PaletteRunRefusal r;
    r.code = std::string(kPaletteStaleCode);
    r.reason = "the song changed since this list was built (built at " + std::string(builtAt) + ", now " +
               (current.empty() ? std::string("none") : std::string(current)) + "); the list was refreshed, choose again";
    return r;
}

}  // namespace mg::shell
