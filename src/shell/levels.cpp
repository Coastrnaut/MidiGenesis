// Round 4 Simple and Professional levels (MG-602). See include/midigenesis/shell/levels.h.
#include "midigenesis/shell/levels.h"

#include <algorithm>

namespace mg::shell::levels {

const std::vector<Override>& overrides() {
    static const std::vector<Override> o = {
        {"area:levelToggle", Level::Simple, "the switch itself must be visible at both levels, or Simple could not be left"},
        {"dock:instrumentPreviewDock", Level::Simple,
         "the MG-395 Simple Arrange layout shows it: hearing the instrument while editing is core editing"},
    };
    return o;
}

Level minimumLevel(const ItemFacts& f) {
    for (const auto& o : overrides())
        if (o.id == f.id) return o.level;
    if (f.homeType == "settings") return Level::Simple;  // settings are never hidden by the level
    if (f.primary || f.newUser) return Level::Simple;
    return Level::Professional;
}

bool visibleAt(const ItemFacts& f, Level l) { return l == Level::Professional || minimumLevel(f) == Level::Simple; }

// Generated from resources/ux/ia-catalogue.json by the rule above (retired items left out); core.shell_levels
// compares both tables with the catalogue, so a catalogue change fails CTest until they are updated.
const std::vector<std::string_view>& simpleItems() {
    static const std::vector<std::string_view> s = {
        "page:start", "page:compose", "page:edit", "page:arrange", "area:header", "area:pageTabs",
        "area:studioPanelsTabs", "area:transport", "area:levelToggle", "dock:dockTracks", "dock:dockQuality",
        "dock:instrumentPreviewDock", "dock:instrumentBrowserDock", "dock:dockLibrary", "dock:dockCompare",
        "dock:dockComposer", "dock:dockNotifications", "dock:dockProviders", "tab:dockProviders/setup",
        "tab:dockProviders/providerStudio", "tab:dockComposer/workbench", "tab:dockComposer/brief",
        "tab:dockComposer/templates", "tab:dockComposer/plan_card", "tab:dockComposer/approvals",
        "tab:dockComposer/run_controls", "tab:dockComposer/next_step", "tab:dockComposer/offline_fallback",
        "tab:dockComposer/ai_verbs", "tab:dockComposer/kept_candidates", "tab:dockCompare/browser", "tab:dockRoles/settings", "menu:File", "menu:Edit", "menu:Generate", "menu:Tools",
        "menu:Transport", "menu:View", "menu:Help", "menu:View/Text size", "menu:View/Undocked views",
        "menu:View/Panel areas", "action:actionNew", "action:actionNewSong", "action:actionOpen",
        "action:actionSave", "action:actionImportMidi", "action:actionExportAssistant", "action:actionQuit", "action:actionUndo",
        "action:actionRedo", "action:actionRetrySave", "action:actionSaveRecoveryCopy", "action:actionExtensions",
        "action:actionTranscriptControls", "action:actionStorageCleanup", "action:actionCommandPalette",
        "action:actionKeyboardShortcuts", "action:actionPlay", "action:actionStop", "action:actionReturnToStart",
        "action:actionAnnouncePosition", "action:actionPlayExternal", "action:actionMidiDevices",
        "action:actionThemeSystem", "action:actionThemeLight", "action:actionThemeDark",
        "action:actionThemeHighContrast", "action:actionReducedMotion", "action:actionNextPanel",
        "action:actionPreviousPanel", "action:actionKeyboardReference", "action:actionGuidedTour", "action:actionAbout", "dialog:ConsentDialog",
        "dialog:ExportAssistantDialog", "dialog:ExtensionsDialog", "dialog:KeyboardReferenceDialog", "dialog:GuidedTourDialog", "dialog:ImportPreviewDialog",
        "dialog:KeyboardShortcutsDialog", "dialog:MidiDevicesDialog", "dialog:PayloadInspectorDialog",
        "dialog:QFileDialog:Export into", "dialog:QFileDialog:Export song", "dialog:QFileDialog:FluidSynth library",
        "dialog:QFileDialog:Folder for the new song", "dialog:QFileDialog:Folder for the recovery copy",
        "dialog:QFileDialog:Import MIDI", "dialog:QFileDialog:Load key file", "dialog:QFileDialog:Open project",
        "dialog:QFileDialog:Save project",
        "dialog:QFileDialog:Save the AI's answer", "dialog:QFileDialog:SoundFont", "dialog:QMessageBox", "dialog:QMessageBox:About MidiGenesis",
        "dialog:QMessageBox:Cancel run", "dialog:QMessageBox:Consent needed",
        "dialog:QMessageBox:Delete composition", "dialog:QMessageBox:Delete transcripts",
        "dialog:QMessageBox:Promote draft", "dialog:QMessageBox:Recover", "dialog:QMessageBox:Remove candidates",
        "dialog:QMessageBox:Replace the brief?", "dialog:QMessageBox:Settings file damaged", "dialog:QMessageBox:Unsaved changes", "dialog:ResumeChoiceDialog", "dialog:StorageDialog",
        "dialog:TranscriptControlsDialog", "dialog:QuickStartWizard", "dialog:CommandPalette",
        "action:actionStartScreen", "action:actionComposeWithAi", "action:actionConnectAi",
        "tab:dockComposer/ai_song", "action:actionSettings", "dialog:SettingsWindow", "dialog:CliSendPreviewDialog",
    };
    return s;
}

const std::vector<std::string_view>& catalogueItems() {
    static const std::vector<std::string_view> v = {
        "page:start", "page:compose", "page:edit", "page:arrange", "page:analyze", "page:history", "area:header",
        "area:pageTabs", "area:studioPanelsTabs", "area:transport", "area:levelToggle", "area:classicCentral",
        "area:taskStrip", "dock:dockTracks", "dock:dockChords", "dock:dockQuality", "dock:dockVariations",
        "dock:dockEvaluation", "dock:dockMgl", "dock:dockGenerators", "dock:instrumentPreviewDock",
        "dock:instrumentBrowserDock", "dock:trackMixerDock", "dock:dockJobs", "dock:dockAiActivity",
        "dock:dockLibrary", "dock:dockCompare", "dock:dockComposer", "dock:dockEnergyCurve", "dock:dockHarmonyLane",
        // MG-1414 (G027): dock:dockAlbum added beside the Motif lane (Professional level).
        // MG-3030: dock:dockBoundaryCadences (Arrange) and dock:dockPunchJoins (Edit), Professional level.
        "dock:dockMotifLane", "dock:dockAlbum", "dock:dockBoundaryCadences", "dock:dockPunchJoins", "dock:dockInspector", "dock:dockFindingAudition", "dock:dockNotifications", "dock:dockProviders", "dock:dockRoles",
        "dock:dockSectionEdit", "dock:dockTrackManager", "tab:dockProviders/setup",
        "tab:dockProviders/providerStudio", "tab:dockComposer/session", "tab:dockComposer/workbench",
        "tab:dockComposer/brief", "tab:dockComposer/templates", "tab:dockComposer/history",
        "tab:dockComposer/plan_card", "tab:dockComposer/plan_editor", "tab:dockComposer/regions",
        "tab:dockComposer/approvals", "tab:dockComposer/proposal", "tab:dockComposer/correction",
        "tab:dockComposer/variants", "tab:dockComposer/run_policy", "tab:dockComposer/run_controls",
        "tab:dockComposer/next_step", "tab:dockComposer/offline_fallback", "tab:dockComposer/cost_tokens",
        "tab:dockComposer/ai_verbs", "tab:dockComposer/kept_candidates", "tab:dockComposer/song_factory",
        "tab:dockCompare/browser", "tab:dockCompare/diff", "tab:dockCompare/side_by_side", "tab:dockCompare/ab",
        "tab:dockCompare/metrics", "tab:dockCompare/notes", "tab:dockCompare/preferences",
        "tab:dockCompare/revision", "tab:dockCompare/ranking", "tab:dockRoles/catalog", "tab:dockRoles/cards",
        "tab:dockRoles/progress", "tab:dockRoles/filters", "tab:dockRoles/settings", "tab:dockRoles/coverage",
        "tab:dockRoles/queue", "tab:dockRoles/findings", "tab:dockRoles/handoffs", "tab:dockRoles/conflicts",
        "tab:dockRoles/results", "tab:dockRoles/stages", "tab:dockRoles/album_loop" /* MG-1596 */, "panel:RegionLockPanel", "panel:ArrangementTemplatePanel",
        "panel:TimelineComparePanel", "panel:AgentOverlayPanel", "menu:File", "menu:Edit", "menu:Generate",
        "menu:Tools", "menu:Transport", "menu:Transport/Count-in" /* MG-1573 */, "menu:View", "menu:Help", "menu:View/Text size", "menu:View/Undocked views",
        "menu:View/Panel areas", "menu:View/Go", "action:actionNew", "action:actionNewSong", "action:actionOpen",
        "action:actionSave", "action:actionExportAssistant", "action:actionExportProductionMidi", "action:actionExportPlannedMidi",
        "action:actionExportBundle", "action:actionBackupNow", "action:actionBackupNamed",
        "action:actionRestoreBackup", "action:actionSalvageSong", "action:actionSalvageReport", "action:actionExportArchive", "action:actionImportArchive", "action:actionImportMidi",
        "action:actionBackupStatus", "action:actionQuit", "action:actionUndo", "action:actionRedo",
        "action:actionRetrySave", "action:actionSaveRecoveryCopy", "action:actionSwitchBranch",
        "action:actionRestoreVersion", "action:actionMergeFromBranch", "action:actionPromoteCandidate",
        "action:actionCandidateDecisions", "action:actionSearchHistory", "action:actionSongTuning", "action:actionMarkHook",
        "action:actionRemoveHookMark", "action:actionFitLyric", "action:actionPrivateParts", "action:actionPadBassGuard", "action:actionKeptPlans", "action:actionUseComposedSong", "action:actionCompose",
        "action:actionRegenerate", "action:actionMakeVariations", "action:actionExtensions",
        "action:actionTranscriptControls", "action:actionCliKeptReplies", "action:actionGenerateExtension", "action:actionStorageCleanup",
        "action:actionRegisterPlanner",
        "action:actionCommandPalette", "action:actionKeyboardShortcuts", "action:actionPlay", "action:actionStop",
        "action:actionReturnToStart", "action:actionPreviousBar", "action:actionNextBar",
        "action:actionAnnouncePosition", "action:actionRecordArm", "action:actionRecord",
        "action:actionPlayExternal", "action:actionMidiPanic", "action:actionMidiDevices",
        "action:actionTransportLoop", "action:actionThemeSystem", "action:actionThemeLight",
        "action:actionThemeDark", "action:actionThemeHighContrast", "action:actionReducedMotion",
        "action:actionFollowPlayhead", "action:actionRollSoundCues", "action:actionSaveLayout", "action:actionResetLayout", "action:actionViewBack",
        "action:actionViewForward",
        "action:actionNextPanel", "action:actionPreviousPanel", "action:actionFoldLeft", "action:actionFoldRight",
        "action:actionFoldBottom", "action:actionFocusEditor", "action:actionOpenEditorWindow",
        "action:actionOpenAnalysisWindow", "action:actionKeyboardReference", "action:actionGuidedTour", "action:actionAbout",
        "dialog:CompositionWizard", "dialog:ConsentDialog", "dialog:ExportAssistantDialog", "dialog:QDialog",
        "dialog:ExtensionsDialog", "dialog:HistorySearchDialog", "dialog:KeyboardReferenceDialog", "dialog:GuidedTourDialog", "dialog:ImportPreviewDialog",
        "dialog:KeyboardShortcutsDialog", "dialog:KeptPlansWindow", "dialog:LyricFitDialog", "dialog:MergeDialog", "dialog:MidiDevicesDialog",
        "dialog:PayloadInspectorDialog", "dialog:PrivateMarksDialog", "dialog:QFileDialog:Add reference file", "dialog:QFileDialog:Choose a backup folder",
        "dialog:QFileDialog:Choose a portable archive", "dialog:QFileDialog:Export evaluation",
        "dialog:QFileDialog:Export into", "dialog:QFileDialog:Export MIDI file", "dialog:QFileDialog:Export portable archive",
        "dialog:QFileDialog:Export preview as MIDI", "dialog:QFileDialog:Export production MIDI into",
        "dialog:QFileDialog:Export production bundle into", "dialog:QFileDialog:Export song",
        "dialog:QFileDialog:FluidSynth library", "dialog:QFileDialog:Folder for the new song",
        "dialog:QFileDialog:Folder for the recovery copy", "dialog:QFileDialog:Import MIDI", "dialog:QFileDialog:Load key file",
        "dialog:QFileDialog:New song workspace folder", "dialog:QFileDialog:Open project",
        "dialog:QFileDialog:Save alternative as new song", "dialog:QFileDialog:Save project",
        "dialog:QFileDialog:Save the AI's answer", "dialog:QFileDialog:SoundFont", "dialog:QInputDialog:Generate with extension",
        "dialog:QInputDialog:Named backup", "dialog:QInputDialog:Tuning", "dialog:QFileDialog:Run folder",
        "dialog:QInputDialog:Add a drum row",
        "dialog:QInputDialog:Set velocity", "dialog:QInputDialog:Promote candidate",
        "dialog:QInputDialog:Restore backup", "dialog:QInputDialog:Restore version", "dialog:QInputDialog:Switch branch", "dialog:QMessageBox",
        "dialog:QMessageBox:About MidiGenesis", "dialog:QMessageBox:Backup status", "dialog:QMessageBox:Cancel run",
        "dialog:QMessageBox:Consent needed", "dialog:QMessageBox:Delete composition",
        "dialog:QMessageBox:Delete this request?", "dialog:QMessageBox:Delete transcripts",
        "dialog:QMessageBox:Export portable archive", "dialog:QMessageBox:Import portable archive",
        "dialog:QMessageBox:Promote candidate", "dialog:QMessageBox:Promote draft", "dialog:QMessageBox:Recover",
        "dialog:QMessageBox:Remove candidates", "dialog:QMessageBox:Replace the brief?",
        "dialog:QMessageBox:Reset choices", "dialog:QMessageBox:Restore backup",
        "dialog:QMessageBox:Restore version", "dialog:QMessageBox:Send again",
        "dialog:QMessageBox:Start a new composer session", "dialog:QMessageBox:Settings file damaged", "dialog:QMessageBox:Unsaved changes",
        "dialog:ResumeChoiceDialog", "dialog:StorageDialog", "dialog:RegisterPlannerDialog", "dialog:TranscriptControlsDialog", "dialog:CliKeptRepliesDialog",
        "dialog:QuickStartWizard",
        "dialog:TakeReviewDialog", "dialog:CommandPalette", "dialog:ProviderHandoffDialog",
        "action:actionStartScreen", "action:actionComposeWithAi", "action:actionConnectAi",
        "tab:dockComposer/ai_song", "area:aiActionKeys", "action:actionSettings", "dialog:SettingsWindow",
        "dialog:CliSendPreviewDialog", "dialog:FactoryAskView",
    };
    return v;
}

bool itemVisibleAt(std::string_view id, Level l) {
    if (l == Level::Professional) return true;
    const auto& all = catalogueItems();
    if (std::find(all.begin(), all.end(), id) == all.end()) return true;  // not catalogued: shown at both levels
    const auto& simple = simpleItems();
    return std::find(simple.begin(), simple.end(), id) != simple.end();
}

}  // namespace mg::shell::levels
