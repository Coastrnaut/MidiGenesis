// Qt-free command palette search check (MG-401): links only mg_core; runs in every preset.
// Acceptance: no unavailable command presented as executable; keyboard tests (studio half: test_command_palette).
// - ranking table (exact, label prefix, word prefix, alias exact/prefix, menu word, in-order letters);
// - available entries always before unavailable ones, then score, then menu order; empty query lists everything;
// - alias table: >= 30 terms, every key a known window command id (fixed list of the MG-527 map plus shell commands);
// - 20 music-term queries find their intended command in the first 3 results over the full command list.
#include "mg_test_main.h"
#include <cstdio>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/shell/palette.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg::shell;

namespace {
// Window commands of tools/repo_check/data/ux/keyboard.md (MG-527) and the studio2 shell (MG-393..MG-396), menu order.
const std::vector<std::pair<const char*, const char*>> kCommands = {
    {"actionNew", "File > New"}, {"actionOpen", "File > Open..."}, {"actionSave", "File > Save"},
    {"actionExportBundle", "File > Export bundle..."}, {"actionExportProductionMidi", "File > Export production MIDI..."},
    {"actionExportAssistant", "File > Guided export..."}, {"actionQuit", "File > Quit"},
    {"actionUndo", "Edit > Undo"}, {"actionRedo", "Edit > Redo"}, {"actionRetrySave", "Edit > Retry save"},
    {"actionCompose", "Generate > Compose..."}, {"actionRegenerate", "Generate > Regenerate selection"},
    {"actionMakeVariations", "Generate > Make variations"}, {"actionExtensions", "Tools > Extensions..."},
    {"actionGenerateExtension", "Tools > Generate into selected track (extension)"},
    {"actionTranscriptControls", "Tools > Transcripts..."}, {"actionCliKeptReplies", "Tools > Claude Code replies..."},  // MG-4903
    {"actionKeyboardShortcuts", "Tools > Keyboard shortcuts..."},
    {"actionPlay", "Transport > Play/Pause"}, {"actionStop", "Transport > Stop"},
    {"actionReturnToStart", "Transport > Return to start"}, {"actionPreviousBar", "Transport > Previous bar"},
    {"actionNextBar", "Transport > Next bar"}, {"actionAnnouncePosition", "Transport > Announce position"},
    {"actionRecordArm", "Transport > Record arm active track"}, {"actionRecord", "Transport > Record"},
    {"actionPlayExternal", "Transport > Play on external MIDI device"}, {"actionMidiPanic", "Transport > MIDI panic (all notes off)"},
    {"actionMidiDevices", "Transport > MIDI devices..."}, {"actionThemeLight", "View > Light theme"},
    {"actionThemeDark", "View > Dark theme"}, {"actionThemeHighContrast", "View > High contrast"},
    {"actionReducedMotion", "View > Reduce motion"}, {"actionInstrumentPreview", "View > Instrument preview"},
    {"actionInstrumentBrowser", "View > Instrument browser"}, {"actionTrackMixer", "View > Track mixer"},
    {"actionComposerWorkbench", "View > Composer workbench"}, {"actionSaveLayout", "View > Save layout"},
    {"actionNextPanel", "View > Next panel"}, {"actionPreviousPanel", "View > Previous panel"},
    {"actionShowTracks", "View > Panels > Tracks"}, {"actionShowChords", "View > Panels > Chords"},
    {"actionShowQuality", "View > Panels > Quality"}, {"actionShowVariations", "View > Panels > Variations"},
    {"actionShowModels", "View > Panels > Models"}, {"actionShowEvaluation", "View > Panels > Evaluation"},
    {"actionShowMgl", "View > Panels > MGL plan"}, {"actionShowGenerators", "View > Panels > Generators"},
    {"actionShowComposerSession", "View > Panels > Composer session"}, {"actionShowProviderStudio", "View > Panels > Provider studio"},
    {"actionShowJobs", "View > Panels > Jobs"}, {"actionShowLibrary", "View > Panels > Library"}, {"actionAbout", "Help > About"},
    {"actionTransportLoop", "Transport > Loop"}, {"actionToggleLevel", "View > Professional level"},
    {"actionViewBack", "View > Go > Previous view"}, {"actionViewForward", "View > Go > Next view"},
    {"actionWorkspaceCompose", "View > Workspaces > Compose"}, {"actionWorkspaceEdit", "View > Workspaces > Edit"},
    {"actionWorkspaceArrange", "View > Workspaces > Arrange"}, {"actionWorkspaceAnalyze", "View > Workspaces > Analyze"},
    {"actionWorkspaceHistory", "View > Workspaces > History"},
    // MG-1650: commands that gained music-term synonyms.
    {"actionShowMotifLane", "View > Panels > Motif lane"}, {"actionShowHarmonyLane", "View > Panels > Harmony lane"},
    {"actionShowEnergyCurve", "View > Panels > Energy curve"}, {"actionShowSectionEdit", "View > Panels > Section inspector"},
    {"actionShowFindingAudition", "View > Panels > Finding audition"},
    {"actionImportMidi", "File > Import MIDI..."}, {"actionSongTuning", "Edit > Tuning..."},
    {"actionMarkHook", "Edit > Mark selection as hook"}, {"actionPrivateParts", "Edit > Private parts..."}, {"actionPadBassGuard", "Generate > Pad and bass guard"},
    {"actionKeptPlans", "Generate > Kept AI plans..."}, {"actionUseComposedSong", "Generate > Use the composed song"},
};

std::vector<PaletteEntry> entries() {
    std::vector<PaletteEntry> out;
    for (std::size_t i = 0; i < kCommands.size(); ++i) {
        PaletteEntry e;
        e.id = kCommands[i].first;
        e.menuPath = cleanMenuText(kCommands[i].second);
        const std::string path = e.menuPath;
        e.label = path.substr(path.rfind(" > ") + 3);
        e.aliases = aliasesFor(e.id);
        e.order = i;
        out.push_back(e);
    }
    return out;
}

int ranking() {
    PaletteEntry a{"a", "Undo", "Edit > Undo", "Ctrl+Z", {"revert"}, true, "", 0};
    CHECK(scoreEntry(a, "undo").score == kScoreExact);
    CHECK(scoreEntry(a, "  UND ").score == kScoreLabelPrefix);
    PaletteEntry b{"b", "Regenerate selection", "Generate > Regenerate selection", "", {"regen", "reroll"}, true, "", 1};
    CHECK(scoreEntry(b, "sel").score == kScoreWordPrefix);
    CHECK(scoreEntry(b, "regen").score == kScoreLabelPrefix);  // label prefix outranks the equal alias
    CHECK(scoreEntry(b, "reroll").score == kScoreAliasExact);
    CHECK(scoreEntry(b, "rer").score == kScoreAliasPrefix);
    CHECK(scoreEntry(b, "generate").score == kScoreWordPrefix || scoreEntry(b, "generate").score == kScoreMenuWord);
    PaletteEntry c{"c", "Next panel", "View > Next panel", "", {}, true, "", 2};
    CHECK(scoreEntry(c, "view").score == kScoreMenuWord);
    const int tight = scoreEntry(c, "nxp").score;
    const int loose = scoreEntry(c, "nl").score;
    CHECK(tight >= kScoreLetters && tight < kScoreWordPrefix);
    CHECK(loose >= kScoreLetters);
    CHECK(scoreEntry(c, "zzz").score == 0);
    CHECK(scoreEntry(c, "").score == 1);
    CHECK(cleanMenuText("&Open...") == "Open" && cleanMenuText("Save && quit") == "Save & quit");
    static_assert(kScoreExact > kScoreLabelPrefix && kScoreLabelPrefix > kScoreWordPrefix &&
                  kScoreWordPrefix > kScoreAliasExact && kScoreAliasExact > kScoreAliasPrefix &&
                  kScoreAliasPrefix > kScoreMenuWord && kScoreMenuWord > kScoreLetters + 99);
    return 0;
}

int availabilityOrder() {
    std::vector<PaletteEntry> e = entries();
    // Undo unavailable: listed after every available match, never first.
    for (auto& x : e)
        if (x.id == "actionUndo") {
            x.available = false;
            x.reason = "Nothing to undo";
        }
    const auto r = searchPalette(e, "undo");
    CHECK(!r.empty());
    bool seenUnavailable = false;
    for (const auto& m : r) {
        if (!e[m.index].available) seenUnavailable = true;
        else CHECK(!seenUnavailable);  // no available entry after an unavailable one
    }
    CHECK(!e[r.front().index].available || e[r.front().index].id != "actionUndo");
    // empty query: everything, available in menu order, then unavailable
    const auto all = searchPalette(e, "");
    CHECK(all.size() == e.size());
    CHECK(e[all.back().index].id == "actionUndo");
    for (std::size_t i = 1; i + 1 < all.size(); ++i) CHECK(e[all[i - 1].index].order < e[all[i].index].order);
    CHECK(searchPalette(e, "qqqqzz").empty());
    return 0;
}

int aliases() {
    std::set<std::string> known;
    for (const auto& [id, path] : kCommands) known.insert(id);
    CHECK(paletteAliasTermCount() >= 30);
    for (const auto& [id, terms] : paletteAliases()) {
        if (!known.count(id)) {
            std::fprintf(stderr, "alias key %s is not a known command\n", id.c_str());
            return 1;
        }
        CHECK(!terms.empty());
        for (const auto& t : terms) {
            CHECK(!t.empty());
            for (char ch : t) CHECK(!(ch >= 'A' && ch <= 'Z'));
        }
    }
    CHECK(aliasesFor("nonexistent").empty());
    return 0;
}

int musicQueries() {
    const std::vector<PaletteEntry> e = entries();
    const std::vector<std::pair<const char*, const char*>> q = {
        {"bounce", "actionExportProductionMidi"}, {"render", "actionExportProductionMidi"}, {"regen", "actionRegenerate"},
        {"reroll", "actionRegenerate"}, {"new song", "actionNew"}, {"create song", "actionCompose"},
        {"variants", "actionMakeVariations"}, {"rewind", "actionReturnToStart"}, {"loop", "actionTransportLoop"},
        {"cycle", "actionTransportLoop"}, {"mixer", "actionTrackMixer"}, {"all notes off", "actionMidiPanic"},
        {"capture", "actionRecord"}, {"harmony", "actionShowChords"}, {"piano roll", "actionWorkspaceEdit"},
        {"versions", "actionWorkspaceHistory"}, {"hotkeys", "actionKeyboardShortcuts"}, {"revert", "actionUndo"},
        {"patches", "actionInstrumentBrowser"}, {"next measure", "actionNextBar"}, {"stems", "actionExportBundle"},
        {"metrics", "actionShowQuality"},
        // MG-1650 synonyms.
        {"motif", "actionShowMotifLane"}, {"riff", "actionShowMotifLane"}, {"hook", "actionShowMotifLane"},
        {"figure", "actionShowMotifLane"}, {"chord lane", "actionShowHarmonyLane"}, {"changes", "actionShowHarmonyLane"},
        {"progression", "actionShowHarmonyLane"}, {"dynamics", "actionShowEnergyCurve"}, {"intensity", "actionShowEnergyCurve"},
        {"build up", "actionShowEnergyCurve"}, {"hanging note", "actionShowFindingAudition"}, {"hear a repair", "actionShowFindingAudition"}, {"verse", "actionShowSectionEdit"}, {"chorus", "actionShowSectionEdit"},
        {"bridge", "actionShowSectionEdit"}, {"form", "actionShowSectionEdit"}, {"song structure", "actionShowSectionEdit"},
        {"import midi", "actionImportMidi"}, {"load midi", "actionImportMidi"}, {"smf", "actionImportMidi"},
        {"temperament", "actionSongTuning"}, {"concert pitch", "actionSongTuning"}, {"a440", "actionSongTuning"},
    };
    int found = 0;
    for (const auto& [query, want] : q) {
        const auto r = searchPalette(e, query);
        bool ok = false;
        for (std::size_t i = 0; i < r.size() && i < 3; ++i) ok |= e[r[i].index].id == want;
        if (!ok) std::fprintf(stderr, "query '%s' did not find %s in the top 3\n", query, want);
        found += ok ? 1 : 0;
    }
    CHECK(found == static_cast<int>(q.size()));
    CHECK(found >= 20);
    std::printf("music-term queries: %d of %zu in the top 3\n", found, q.size());
    return 0;
}
// MG-1650: the selection line names the exact target of every kind of entry.
int targetText() {
    PaletteEntry c{"actionTransportLoop", "Loop", "Transport > Loop", "L", {"cycle"}, true, "", 0};
    CHECK(paletteTargetText(c) == "Loop (Transport > Loop), keys L: runs the command actionTransportLoop");
    PaletteEntry n{"actionShowMotifLane", "Motif lane", "View > Panels > Motif lane", "", {}, true, "", 1};
    CHECK(paletteTargetText(n) == "Motif lane (View > Panels > Motif lane), no keys: runs the command actionShowMotifLane");
    PaletteEntry p{"tab:dockComposer/approvals", "Approvals", "Open panel > Approvals", "", {}, false, "no song open", 2};
    p.kind = PaletteKind::Panel;
    p.catalogueId = "tab:dockComposer/approvals";
    CHECK(paletteTargetText(p) == "Approvals (Open panel > Approvals), no keys: opens the panel tab:dockComposer/approvals; unavailable: no song open");
    PaletteEntry s{"dialog:settings/theme", "Theme", "Settings > Theme", "", {}, true, "", 3};
    s.kind = PaletteKind::Setting;
    s.section = "appearance";
    s.catalogueId = "dialog:settings/theme";
    CHECK(paletteTargetText(s) == "Theme (Settings > Theme), no keys: opens the setting appearance (dialog:settings/theme)");
    return 0;
}
}  // namespace

MG_TEST_MAIN(shell_palette_check) {
    if (ranking() || availabilityOrder() || aliases() || musicQueries() || targetText()) return 1;
    std::printf("shell_palette_check: OK\n");
    return 0;
}
