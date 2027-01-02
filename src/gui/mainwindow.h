#pragma once
// MidiGenesis Studio shell (MG-107) with session resilience (MG-122) and accessibility options (MG-119).
#include <QDateTime>
#include <QStringList>
#include <QMainWindow>
#include <QPointer>
#include <atomic>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <set>

#include "midigenesis/composer/song_text.h"
#include "midigenesis/export/package.h"
#include "midigenesis/generators/scoped_write.h"
#include "midigenesis/midi/song_open.h"
#include "midigenesis/qt/consent.h"
#include "midigenesis/qt/credentials.h"
#include "midigenesis/qt/extensions.h"
#include "midigenesis/qt/meters.h"
#include "midigenesis/qt/transport.h"
#include "midigenesis/orchestration/routing.h"
#include "midigenesis/pianoroll/palette.h"
#include "midigenesis/qt/provider_factory.h"

#include "composer_session.h"
#include "document.h"
#include "recovery_prompt.h"
#include "editors.h"
#include "mgl_editor.h"
#include "evaluation.h"
#include "generator_browser.h"

#include "composer_workbench.h"
#include "instrument_browser.h"
#include "instrument_preview.h"
#include "focus_traversal.h"
#include "keymap.h"
#include "panels.h"
#include "provider_studio.h"
#include "track_mixer.h"
#include "key_audition.h"
#include "compose_record.h"
#include "kept_plans.h"
#include "midi_devices_dialog.h"
#include "midi_recorder.h"
#include "take_review_dialog.h"
#include "export_assistant_dialog.h"
#include "transport_status.h"

#include "midigenesis/workspace/autosave.h"
#include "midigenesis/ai/api_verb_route.h"  // MG-5231: UnusedAnswer
#include "midigenesis/workspace/startup_recovery.h"
#include "midigenesis/workspace/transcripts.h"
#include "midigenesis/workspace/write_wait.h"
#include "shell_presentation.h"
#include "midigenesis/shell/theme.h"

class QLabel;
class QTimer;
class QElapsedTimer;

namespace mg::ai::apiroute {
struct OpenCallsRead;
}
namespace mg::qt {
struct SettingsDamage;
}

namespace mg::gui {

class StudioShell;
class RollSoundCues;  // MG-2218
class TextScaleController;
class AlertCenter;
class KeyboardReferenceDialog;
class CandidateDecisionsPanel;  // MG-507
class OpeningProgress;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    struct Options {
        QString settingsFile;   // empty = default QSettings location
        std::function<void(const QString&)> settingsDamageTeller;  // MG-4379: empty = a message box (launch only)
        QString journalPath;    // empty = AppLocalData/recovery.mgj
        QString libraryPath;    // empty = AppLocalData/library.sqlite
        QString extensionDir;   // empty = <app>/extensions
        int autosaveMs = 60000;
        bool audioDevice = true;  // false = transport logic without opening an output device (tests)
        std::shared_ptr<qt::CredentialStore> credentialStore;  // MG-172: empty = the platform store (MG-989)
        QString credentialTarget;                               // MG-172: empty = MG-169 default target
        QString workspaceDir;  // MG-327 migration flag: attach the document to this song workspace folder (empty = legacy)
        // MG-4856, ruling 298: workspaceDir must hold a song. launch(), the only way the program makes its window, sets it;
        // a window made in code without it (tests) may start with a new song in an empty folder.
        bool workspaceMustExist = false;
        // MG-521: MIDI input interface; empty = native WinMM. Tests inject qt::MockMidiInputPort (MOCK evidence).
        std::function<std::unique_ptr<qt::MidiInputPort>()> midiInputPortFactory;
        // MG-523: MIDI output interface; empty = native WinMM. Tests inject qt::MockMidiOutputPort (MOCK evidence).
        std::function<std::unique_ptr<qt::MidiOutputPort>()> midiOutputPortFactory;

        int autosaveDebounceMs = 500;  // MG-342: completed edits in a workspace are stored after this pause (0..2000)
        int checkpointIntervalMs = 10000;
        bool workspaceRecoveryPrompt = false;  // MG-346: ask Recover / Open read-only / Export (launch() sets it; tests: Recover); MG-5235: and before an older song is upgraded (else it isn't opened)  // MG-343: dirty drafts and session data are checkpointed this often (2000..60000)
        // MG-393 migration flag (autocreator.md section 7): "classic" (default, empty) keeps the classic studio;
        // "studio2" builds the Studio 2.0 shell (workspace tabs and pages) around the same document, docks and actions.
        // MG-406: the application picks the shell with shell::chooseShell (Studio 2.0 unless --shell=classic); a window
        // built in code without this option stays classic, so classic tests keep testing the classic studio.
        QString shell;
        std::optional<QDateTime> startedAt;  // the start time in the window's budget period; empty = now (tests: two windows at one time)
    };
    explicit MainWindow(QWidget* parent = nullptr);
    explicit MainWindow(const Options& opt, QWidget* parent = nullptr);
    ~MainWindow() override;

    // Production startup path (used by main.cpp): creates and shows the window and, unless smokeTest, queues the
    // recovery-journal check so the user is offered to restore an interrupted session. --smoke-test never prompts.
    static std::unique_ptr<MainWindow> launch(const Options& opt, bool smokeTest);

    StudioDocument* document() { return doc_; }
    // MG-3913: one classic autosave step (the timer calls it): writes the recovery journal when the song is dirty; a
    // failure shows one status message per failure streak and keeps autosaveStatusLabel at "Autosave failed" until the
    // next good write. Returns the autosave's status (ok when nothing was due).
    Status runAutosave();
    TimelineWidget* timeline() { return timeline_; }
    PianoRollWidget* pianoRoll() { return roll_; }
    // MG-4986: the track a track command works on: the roll in front in Studio 2.0, else the single-track roll's track.
    StableId activeTrackInFront() const;
    ChordEditor* chordEditor() { return chords_; }
    TrackPanel* trackPanel() { return tracks_; }
    QualityDashboard* quality() { return quality_; }
    VariationBrowser* variations() { return variations_; }
    JobManager* jobs() { return jobs_; }
    ModelManager* models() { return models_; }
    LibraryPanel* library() { return libraryPanel_; }
    MglEditorPanel* mglEditor() { return mgl_; }  // MG-162 "MGL plan" dock
    EvaluationPanel* evaluation() { return evaluation_; }  // MG-276
    GeneratorBrowserPanel* generatorBrowser() { return generators_; }  // MG-256 "Generators" dock

    ComposerSessionPanel* composerSession() { return session_; }  // MG-221 "Composer session" dock
    bool closesWhenRunEnds() const { return closesWhenRunEnds_; }  // the window waits for an AI run to end, then closes
    // MG-512: the studio's single transport (song, instrument preview and candidate audition share it).
    qt::TransportService* transport() { return transport_; }
    qt::PreviewPlayer* player() { return transport_->player(); }
    InstrumentPreviewPanel* instrumentPreview() { return instrumentPreview_; }  // MG-294
    InstrumentBrowserPanel* instrumentBrowser() { return instrumentBrowser_; }  // MG-515
    TrackMixerPanel* trackMixer() { return mixer_; }  // MG-516
    qt::MeterService* meters() { return meters_; }      // MG-517
    KeyAuditioner* keyAuditioner() { return keyAudition_; }       // MG-520
    RollSoundCues* rollSoundCues() { return rollCues_; }          // MG-2218
    KeyAuditionStrip* pianoKeyboard() { return keyboard_; }  // MG-520
    qt::MidiInputService* midiInput() { return midiInput_; }     // MG-521 (opens nothing until a device is chosen)
    MidiDevicesDialog* midiDevicesDialog();                       // MG-521 Transport > MIDI devices... (created on demand)
    MidiRecorder* midiRecorder() { return recorder_; }            // MG-522
    qt::MidiOutputService* midiOutput() { return midiOutput_; }   // MG-523 (opens nothing until a device is chosen)
    ExportAssistantDialog* exportAssistant();                     // MG-524 File > Export assistant... (created on demand)
    // MG-523: sends the current song to the external MIDI output (stops the in-app transport first).
    Status playExternal();
    TakeReviewDialog* takeReviewDialog() { return takeReview_; }  // MG-522 (created when a take is first stopped)
    // MG-517: measures per-track stems and the played audio of the loaded song (only when the transport holds it).
    Status measureMeters();
    ProviderStudio* providerStudio() { return providerStudio_; }  // MG-292 "Provider studio" dock
    // MG-482: the single provider factory every model request of this window goes through (tests install mocks here).
    qt::ProviderFactory& providerFactory() { return *providerFactory_; }
    // MG-833 (RP-178 F5-04/F5-05): the spend safety of a studio AI chain. Sets the person's limits (the stricter of the Provider
    // Studio and the parameters page, MG-4735; no automatic retry) and prices, and, with a song workspace attached, binds the chain's
    // persistent_budget layer to this window's record-only budget period in the song's provider ledger (every request
    // recorded before sending, settled after; shown in the Cost and tokens panel). Call after o.claude/o.local are set.
    void applySpendSafety(qt::ProviderChainOptions& o, const std::string& role) const;
    // MG-4207: binds the song's provider audit (one row per exchange) and keeps each exchange's redacted, encrypted
    // transcript when the song's transcripts are on. Called by applySpendSafety; nothing for a read-only or legacy song.
    void applySessionRecord(qt::ProviderChainOptions& o, const std::string& role) const;
    // Changes whenever applySpendSafety would build a different chain (limits, prices, attached workspace).
    QString spendSafetyKey() const;
    const QString& spendPeriod() const { return spendPeriod_; }
    // MG-4735: what all pages of this window used together since it opened, per way. Every request is held in it before it is
    // sent. Reset only by the person's Start a new count (startNewSongCount).
    const std::shared_ptr<mg::ai::SpendCount>& spendCount(mg::ai::ProviderKind way) const {
        return way == mg::ai::ProviderKind::Claude ? claudeSpend_ : localSpend_;
    }
    // MG-4650 (FR-016, ruling 481): the person's Start a new count, from either page: stored in the song open in this window (its
    // ledger, this window's period) and this window's own counts start again; another song is untouched. Returns the sentence the
    // page shows: the new count's time, or why nothing was changed. MG-5309: a song without a song folder shares its count with all such
    // songs; a missing or damaged record of them is replaced only after a Yes.
    QString startNewSongCount();
    // MG-484: per-role provider routing (offline / provider profile per role, per-task overrides), loaded from the
    // per-user settings at startup. Editing UI and coordinator dispatch arrive with the task DAG (MG-357+, MG-485+).
    const orch::RoutingTable& routingTable() const { return routing_; }
    // MG-483: the provider profiles registered on this computer (resolves the profile ids the routing table names).
    mg::ai::ProviderProfileRegistry providerProfiles() const { return models_->providerProfiles(); }

    ComposerWorkbench* composerWorkbench() { return workbench_; }  // MG-293 "Composer workbench" dock
    KeyActionMap* keyActionMap() { return keymap_; }  // MG-527 keyboard action map
    FocusNavigator* focusNavigator() { return nav_; }  // MG-528 focus regions, Tab order and F6
    // MG-392: the shared presentation model (revision-tagged song view, workspace/level view state) and the command
    // dispatcher every entry point uses. Undo and Redo run through it.
    ShellPresentation* presentation() { return presentation_; }
    // MG-393: the Studio 2.0 shell when started with shell "studio2", else null (classic studio).
    StudioShell* studioShell() { return shell_; }
    // MG-601: the per-user settings file of this window (empty = the default QSettings location).
    QString settingsFile() const { return opt_.settingsFile; }
    // MG-4716: shows the open (uncertain) Claude API calls of the song with this project id in one box, after the song has
    // opened; reads only, sends and writes nothing. Returns the number of open calls; openApiCallCount() keeps the last one
    // for MG-4666's indicator.
    // MG-4803: also names the answers of the song that were not kept, and marks them as told once the person closed the box.
    std::size_t showOpenApiCalls(const std::string& projectId);
    // MG-5228: after showOpenApiCalls: names the Claude Code calls of the song that were started and have no known end, once in a window
    // that asks and writes. Starts nothing.
    void showOpenCliCalls(const std::string& projectId);
    // MG-5231: after showOpenApiCalls: finds the song's stored answers that weren't used; reads only.
    void offerUnusedApiAnswers(const std::string& projectId);
    // The person deleted the records of this song's AI exchanges (Tools > Transcripts): its title and stored answers go too.
    void songAiExchangesDeleted(const std::string& projectId);
    void showComposeRecordAtStart();   // MG-5309: Compose requests that an ended studio left without a recorded end, or why the record can't be used
    void showNewSongAnswersNotKept();  // MG-4803: the answers not kept of calls made while the song had no folder; at the studio's start and for the New song with AI window
    std::size_t openApiCallCount() const { return openApiCalls_; }
    // MG-5231: the stored answers of this song's earlier Claude API requests that weren't used, as the last opening found them
    // (newest first); the newest is put back into every AI verbs panel, and the status line names them. Reads only.
    const std::vector<ai::apiroute::UnusedAnswer>& unusedApiAnswers() const { return unusedApiAnswers_; }
    // MG-4716: the project id the AI panel sends with: the workspace's id, "studio-song" when no workspace is attached.
    std::string verbApiProjectId() const;
    static std::string verbApiProjectIdFor(const std::string& workspaceId);  // "studio-song" when empty
    const std::string& lastOpenApiCallsProject() const { return lastOpenApiCallsProject_; }  // the key the last check read
    // MG-592: "Compose with AI" (the AI song creation flow) in the studio2 shell; false in the classic shell.
    bool composeWithAi();
    QString shellName() const { return shell_ ? QStringLiteral("studio2") : QStringLiteral("classic"); }
    void showPanel(const QString& dockName);         // MG-527: show, raise and focus a dock by object name
    // MG-598: the command palette (Ctrl+K), created on first use; MG-597/MG-601 install their routes on it.
    class CommandPalette* commandPalette();
    // MG-399: the Studio 2.0 shell redirects requests for consolidated docks to their merged dock and tab (classic: none).
    void setPanelRedirect(std::function<bool(const QString&)> r) { panelRedirect_ = std::move(r); }
    void togglePlayback();
    void stopPlayback();
    // MG-525 keyboard transport. The song is loaded paused when it does not hold the transport, so nothing sounds;
    // a bar step keeps playing when the song was playing. Errors: transport.empty (nothing to play).
    void returnToStart();
    Status stepBar(int delta);
    // MG-3589: a bar link of an AI answer moves the position to the start of `bar` (from 1); playing continues.
    Status goToBar(int bar);
    void announcePosition();
    TransportStatusLabel* transportStatus() { return transportStatus_; }

    void saveLayout();
    bool restoreLayout();
    void tellSettingsDamage(const qt::SettingsDamage& damage);  // MG-4379: a notice and the status bar
    // Deletes the dock-area tab bars the main window's layout has retired (see mainwindow.cpp); called after the
    // window is built and after every restoreState().
    void dropRetiredDockTabBars();
    void applyTheme(const QString& name);  // "light", "dark", "high-contrast" (an explicit choice, MG-533)
    QString theme() const { return theme_; }  // the resolved theme's name
    // MG-403: theme choice (Follow system theme by default), saved per user in ui/theme; the resolved token theme.
    void setThemeChoice(mg::shell::ThemeChoice choice, bool save = true);
    mg::shell::ThemeChoice themeChoice() const { return themeChoice_; }
    mg::roll::Theme resolvedTheme() const { return resolvedTheme_; }
    void refreshSystemTheme();  // re-reads the system setting (applies only while following the system)
    // Tests: replaces the system reading with (dark, high contrast); an empty function restores the real reading.
    static void setSystemThemeProbe(std::function<std::pair<bool, bool>()> probe);
    // MG-1558 tests: replaces the reading of the system high-contrast colour pairs. Without it the pairs are read from
    // the system (Windows), except while a system-theme probe is set: a simulated system has no colours of its own.
    static void setSystemContrastProbe(std::function<std::optional<mg::roll::SystemContrastPairs>()> probe);
    void setReducedMotion(bool on);
    bool reducedMotion() const { return reducedMotion_; }
    // MG-536: View > Follow playhead (shell shared playhead and layered rolls); stored at once.
    void setFollowPlayhead(bool on);
    bool followPlayhead() const { return followPlayhead_; }

    // Session resilience (MG-1632): the answer to the recovery offer. Default: askJournalOffer (Escape keeps the journal).
    void setRecoveryOfferDecider(std::function<JournalOffer()> f) { recoveryOffer_ = std::move(f); }
    // Answers from code (tests, tools): true restores, false discards without a second question (FR-009).
    void setRecoveryDecider(std::function<bool()> f) {
        recoveryOffer_ = [f = std::move(f)] { return f && f() ? JournalOffer::Restore : JournalOffer::Discard; };
    }
    // Unattached song: 0 save, 1 discard, 2 cancel. Song workspace whose final save failed (RP-178 F2-01): 0 retry save,
    // 1 close anyway and lose the unsaved changes, 2 cancel, 3 save a recovery copy first (then asked again).
    void setSessionEndWaitForTest(int ms) { sessionEndWaitMs_ = ms; }  // MG-4850: the minute after which closing asks again
    void setCloseDecider(std::function<int()> f) { closeDecider_ = std::move(f); }
    // MG-1672: File > New on an unsaved song outside a song workspace asks first: 0 save, 1 discard, 2 cancel (any other
    // value = cancel). Default: the message box newSongUnsavedBox (Save default, Escape = Cancel).
    void setNewSongDecider(std::function<int()> f) { newSongDecider_ = std::move(f); }
    // RP-178 F2-01 test seam: replaces the folder dialog of Save Recovery Copy (Edit menu and close prompt); an empty
    // answer is a cancelled dialog.
    void setRecoveryFolderChooser(std::function<QString()> f) { recoveryFolderChooser_ = std::move(f); }
    // Edit > Save Recovery Copy...: writes the music shown now (unsaved changes included) to a new project file in a
    // chosen folder outside the song workspace. False when nothing was written (cancelled or failed).
    // MG-4370: with `keptEditId`, the music of those edits instead of the music shown.
    bool saveRecoveryCopyInteractive(QString* written = nullptr, const QString& keptEditId = {});
    // MG-539 test seam: replaces only the "Save project" file dialog of File > Save and of the close prompt (an empty
    // answer is a cancelled dialog). The save command itself is unchanged.
    void setSavePathProvider(std::function<QString()> f) { savePathProvider_ = std::move(f); }
    // MG-1074: replaces the export folder dialog (File > Export production MIDI, Export bundle, Compose Export MIDI)
    // for automated runs; an empty answer is a cancelled choice.
    void setExportFolderProvider(std::function<QString()> f) { exportFolderProvider_ = std::move(f); }
    QString chooseExportFolder(const QString& caption);
    // MG-1075: File > Import MIDI. Reads a standard MIDI file into the song as one undoable change (MG-1657: title from the
    // name inside the file, else from the file name). Asks first when an unsaved legacy song would be replaced (Save /
    // Discard / Cancel). Refusals, in words with the file name only: import.cancelled (no file chosen or the question
    // cancelled), import.not_midi (no MIDI signature), import.refused (the MIDI reader's code and text, MG-3460), import.empty,
    // import.over_limit (with the actual value and the limit, MG-1601).
    // A song text (.txt, MG-3545) is read by importSongText.
    // `preview` (MG-2995): shows the parts with their roles first; the person may name the lead track, or cancel.
    Status importMidiFile(const QString& path, midi::OpenOptions options = {}, bool preview = false);
    bool setSongTuning(const std::string& id);  // MG-3549: drop_d | drop_c_sharp | drop_c | standard; one undo step
    // MG-3831: the bars selected in the timeline become the hook of the song (selected part); one undo step, no note changes.
    Status markSelectionAsHook();
    Status removeHookMark();
    // MG-3545: opens a song text as one undoable change; lines that could not be read are listed in songTextReport.
    Status importSongText(const QString& path);
    Status refuseMglPlan(const QString& path);  // MG-2238: fails, with the reason in the status line, when the file is an MGL plan
    Status importMidiFileCommand(midi::OpenOptions options = {});  // chooses the file (the provider or the dialog), then importMidiFile
    void setImportPathProvider(std::function<QString()> f) { importPathProvider_ = std::move(f); }
    void setImportPreviewShown(bool shown) { importPreviewShown_ = shown; }  // tests: also for a path from the provider
    // File > Save: attached song workspace = store pending edits now and report the committed version; unattached =
    // the document's file, or the path chosen in the save dialog. False when nothing was saved.
    bool saveCommand();
    QLabel* saveBadgeLabel() { return saveBadge_; }  // MG-342
    TextScaleController* textScale() const { return textScale_; }  // MG-535
    AlertCenter* alertCenter() const { return alerts_; }  // MG-537
    // MG-2430: an AI role's applied or refused change is announced (on by default). Off restores the MG-308 passed
    // wiring, where only the count of changes waiting is announced: test-only (planted variant of backlog.r8_157.ac01).
    void setAiChangeAnnouncements(bool on) { aiChangeAnnouncements_ = on; }
    KeyboardReferenceDialog* keyboardReference() const { return keyRef_; }  // MG-538 (null until first opened)

    QLabel* branchBadgeLabel() { return branchBadge_; }  // MG-382
    // MG-382: asks for the branch (accessible list dialog) and switches the document to it; `chosen` skips the dialog.
    bool switchBranchInteractive(const QString& chosen = {});
    // MG-4942, for the Brief tab: keeps an unreadable stored brief in a file and says where (empty: not kept); and a text typed before
    // the song was open, which gives way to the song's own.
    QString keepUnreadableBrief(const QString& text);
    void textGaveWay(const QString& key, const QString& text);
    // MG-386: list of versions -> preview summary -> restore; `chosen` (revision id or name) skips the dialogs.
    bool restoreVersionInteractive(const QString& chosen = {});
    // MG-388: list of assistants' candidates -> keep as named alternative (names) or stage into the active branch
    // (summary, confirm). `candidate` (revision id) and `mode` ("alternative" | "stage") skip the list and choice.
    bool promoteCandidateInteractive(const QString& candidate = {}, const QString& mode = {}, const QString& alternative = {});
    // MG-507..MG-510: opens (or raises) the candidate decisions window over the attached workspace; null in legacy mode.
    CandidateDecisionsPanel* openCandidateDecisions();
    QAction* retrySaveAction() { return retrySave_; }
    // MG-349: verifies `backupDir` completely and restores it into the new folder `target` (never over anything).
    // Returns one plain sentence (success with the number of versions, or the refusal reason). Used by File > Restore
    // Backup as New Workspace... after its two folder prompts.
    // `code`, when given, gets the code of a refusal (empty: restored).
    QString restoreBackup(const QString& backupDir, const QString& target, QString* code = nullptr);
    // MG-5385: the same with its message; a restore that is refused because the copy is damaged offers salvage beside the refusal.
    void restoreInteractive(const QString& backupDir, const QString& target);
    // MG-5385: after the person's yes, makes the new song folder `target` from the versions of the damaged song or copy in `folder` that
    // can still be read, and shows the report. `refusal` is what a restore said before. False: nothing was made.
    bool salvageInteractive(const QString& folder, const QString& target, const QString& refusal = {});
    // MG-5385: the report of the salvage that made the open song; false when there is none.
    bool showSalvageReport();
    QString takeMarksOfOriginal(const QString& target, const QString& source);
    // MG-1394: asks which copy to restore when the open song has copies from before a file upgrade; an empty folder means
    // that the person chooses a backup folder. False: cancelled.
    bool chooseUpgradeCopy(QString* folder);
    // MG-353: exports the open song workspace to the new .mgarchive file `target`; one plain sentence (no paths).
    QString exportArchive(const QString& target);
    // MG-354: checks the archive completely and imports it into the new folder `target`; one plain sentence (no paths).
    QString importArchive(const QString& archive, const QString& target);
    // MG-4128: when the open song's recorded provider is not set up here (or its record cannot be read), says so in a
    // notice and the status line; otherwise clears that notice. Contacts nothing and changes no setting.
    void announceSongProvider();
    bool checkRecovery();
    Status openProject(const QString& path);
    // MG-4049: opens the song folder `dir` the one way (progress, damage notice, restored drafts, autosave, backups);
    // doc.open.busy while another open runs.
    // MG-4856: it never makes a song: a folder without a finished one is refused and stays as it is.
    Status openSongWorkspace(const QString& dir, const QString& title);
    QString statusText() const;

    // File actions without dialogs (the menu actions call these after asking for a location).
    Status saveProjectAs(const QString& path);  // saves and adds/updates the library entry
    Status exportBundleTo(const QString& parentDir, const QString& name, const exporter::BundleOptions& bo = {});
    // MG-1533: the rows of the last bundle export's report view (one per export_report.json item, same order).
    const QStringList& exportReportView() const { return exportReportView_; }
    Status exportProductionMidiTo(const QString& parentDir, const QString& name);  // MG-295
    // MG-3591: File > Export MIDI file... writes the song through the channel plan (export/export_planned.h): every lane gets
    // a port and channel, compatible lanes share. `split` allows more than one port: then one file per used port is written
    // as "<name>-port<N>.mid" beside `path`; without it a song that needs more ports is refused (export.channels.needs_ports)
    // and nothing is written. `keepSourceRoutes` unset: on when a lane has a source route (an imported file). The report
    // lines (ports, every lane's route, shares, files) are kept in lastExportPlanReport() and shown in the status bar.
    // MG-4754: when a file to be written other than `path` exists, one question lists them all; without a yes nothing is
    // written and the status is export.cancelled. The files are replaced together or not at all.
    Status exportPlannedMidiTo(const QString& path, bool split, std::optional<bool> keepSourceRoutes = std::nullopt);
    const QStringList& lastExportPlanReport() const { return lastExportPlanReport_; }
    // Test seam: replaces the save dialog of File > Export MIDI file... and skips its choices (defaults: no split, source
    // routes on when the song has them); an empty answer is a cancelled choice.
    void setMidiFilePathProvider(std::function<QString()> f) { midiFilePathProvider_ = std::move(f); }
    // MG-4754 test seam: answers the question about existing port files (their names) in place of the message box.
    void setReplaceAnswer(std::function<bool(const QStringList&)> f) { replaceAnswer_ = std::move(f); }
    // MG-1077: export attempts made by this window (bundle, production MIDI incl. the Compose page, guided export);
    // each command counts once and a failure is never retried. The test hook makes the next export fail after writing
    // the named relative file (empty = off).
    int exportAttempts() const { return exportAttempts_; }
    void setNextExportFailAfterFile(const QString& relative) { nextExportFail_ = relative.toStdString(); }
    Status newSongCommand();  // RP-178 F7-03: File > New; new.cancelled when the person kept the song
    Status openLibraryEntry(const QString& path);  // .mgproj project or an exported bundle's composition.json

    // Generation actions (job-backed)
    int composeAsync(const gen::ComposeRequest& req);
    // Plans with the approved local LLM endpoint (fallback: offline planner) and composes; returns -1 and touches
    // no network when the Model manager has no approved loopback endpoint. The plan provenance is recorded.
    int composeWithLocalLlm(const QString& prompt, std::uint64_t seed, const QString& title = QString(), bool drumsFollowParts = false);
    void configureWizard(CompositionWizard& w) const;
    // MG-172: plans with the provider selected in the Models panel and composes. A provider that requires consent
    // (Claude) asks the consent prompter first (MG-171 dialog by default) unless a grant exists; without Allow, or
    // when the provider is unusable, returns -1 and creates no job and no network object.
    using ConsentPrompter = std::function<qt::ConsentScope(const qt::ConsentRequest&)>;
    void setConsentPrompter(ConsentPrompter p) { consentPrompter_ = std::move(p); }
    qt::ConsentStore& consentStore() { return *consent_; }
    int composeWithProvider(const QString& prompt, std::uint64_t seed, const QString& title = QString(), bool drumsFollowParts = false);
    // MG-3830: what Generate > Compose... does with an accepted dialog: offline, local model or cloud model, each with
    // the dialog's drums switch (applied to the song after planning; nothing sent to a model changes).
    int composeFromWizard(const CompositionWizard& w);
    // MG-3575: Ctrl+R makes a proposal on a copy for the exact selection; the song changes only on accept.
    Status regenerateSelection(std::uint64_t seed);
    // MG-3575: the pending selection proposal (Ctrl+R or an extension). Accept writes it as one step through the song's
    // approval path with the base it was made on (selection.stale when the song changed since; the proposal is then
    // dropped); discard drops it. A new proposal replaces a pending one.
    bool hasSelectionProposal() const { return selectionProposal_.has_value(); }
    QString selectionProposalText() const;
    // MG-4986: the track the pending selection proposal works on (0 without one).
    StableId selectionProposalTrack() const {
        return selectionProposal_ && !selectionProposal_->proposal.scope.tracks.empty() ? selectionProposal_->proposal.scope.tracks.front() : StableId{0};
    }
    Status acceptSelectionProposal();
    void discardSelectionProposal();
    Status makeVariations(std::uint64_t seed);  // fills the variation browser; the document is not changed

    // Extensions (MG-120)
    ExtensionsDialog* extensionsDialog();
    qt::ExtensionHost& extensionHost() { return extHost_; }
    Status generateFromExtension(const QString& id);  // MG-3575: a proposal beside the selected track's notes, accepted as one step
    // MG-1741: names Tools > Generate into selected track (extension) unavailable (text, status tip, tool tip) while every
    // enabled extension's worker process has stopped, and restores it otherwise. Run when the Tools menu opens.
    void refreshExtensionCommand();
    QStringList stoppedExtensionIds();  // MG-1741: enabled extensions whose worker process no longer runs

    // MG-492: the open workspace's transcript port (writer-queue path); null while no workspace project is open.
    void setTranscriptPort(std::shared_ptr<mg::ws::TranscriptPort> port) { transcriptPort_ = std::move(port); }
    // Tools > Transcripts: the controls dialog for the open song (read-only for a song opened read-only here; MG-4207),
    // or a status message when no song workspace is open.
    void openTranscriptControls();
    void openCliKeptReplies();  // MG-4903
    // MG-4207: removes the open song's expired transcripts now (also at song open and hourly, workspaceTranscriptExpiryTimer)
    // and says how many on the status line; returns the count. Nothing when no writable song is open.
    int expireWorkspaceTranscripts();
    // MG-4207: the last status-line message about what was or was not kept with the song (tests).
    QString sessionRecordNote() const { return sessionRecordNote_; }

    // MG-397: provider-backed compose jobs (Claude, local model) that are queued or running now (actual job states).
    int providerJobsActive() const;
    // MG-548: memory-limit notices shown so far (invalid settings, dropped undo steps, renders too large to keep).
    QStringList memoryNotices() const { return memoryNotices_; }
    // MG-1696 AC-1: per-section engine fallback lines of the last completed compose job (shell::fallbackNoticeLines);
    // empty when it had none, or when the last compose job failed or was cancelled.
    QStringList fallbackNotices() const { return fallbackNotices_; }
    // MG-3780: the class id of the last failed compose job ("" after a success or a cancel).
    QString lastGenerationFailure() const { return lastGenerationFailure_; }
    // The one path every studio compose job takes (dialog, Simple page, AI routes); public so the MG-3780 failure-class
    // test can end a job with a chosen failure code. MG-1696: `fallbacks`, when given, is filled by `fn` with the
    // compose report's fallback lines; the window announces them when the job completes.
    using FallbackLines = std::shared_ptr<std::vector<std::string>>;
    using PadBassRepairs = std::shared_ptr<std::vector<gen::PadBassRepair>>;  // MG-1544, filled the same way
    int startComposeJob(const QString& name, std::function<Result<Composition>(JobContext)> fn, FallbackLines fallbacks = {},
                        PadBassRepairs repairs = {}, std::vector<KeptPlan> plans = {});  // MG-4802: `plans`: the kept plan it is made from
    // MG-1544: what the pad and bass guard repaired in the last composed song, one line each.
    QStringList padBassRepairs() const { return padBassRepairs_; }
    // MG-3935: the last composed song that the song folder refused or could not store. It is kept in memory until it is used,
    // another song is composed or the window closes. Using it composes nothing and sends nothing. Error: compose.none_kept.
    // MG-4843: also one that was made for another song, branch or version than the one open when it was ready.
    Status useComposedSong(std::optional<int> job = {});  // which one, when more than one is kept (MG-4499); default: keptSongJob()
    // MG-4802: the answers of the paid Compose. showKeptPlans opens their window; composeFromKeptPlan makes the song and sends nothing.
    KeptPlansWindow* showKeptPlans();
    int composeFromKeptPlan(const KeptPlan& kept, const ai::SongPlan& plan);
    std::optional<int> keptSongJob() const { return keptSong_ ? std::optional<int>(keptSong_->job) : std::nullopt; }
    QString keptSongReason() const { return keptReason_; }  // why it is not in place, for the Compose page

signals:
    void providerJobsChanged();  // MG-397: a provider-backed job was started or finished
    void keptSongChanged();      // MG-3935

protected:
    void closeEvent(QCloseEvent* e) override;
    void changeEvent(QEvent* e) override;  // MG-403: a system theme change re-reads the system setting
    bool focusNextPrevChild(bool next) override;  // MG-528

private:
    // MG-3545, File > Open and File > Import MIDI. False when the person cancels; Save and Discard go on.
    Status askAboutUnsavedSong(const QString& title);
    // MG-4340: a file over a song with private parts: private as a whole (`song` gets the mark), or import.cancelled.
    Status askAboutPrivateParts(const QString& title, const QString& name, Composition& song);
    QString privateFileLine() const;  // " <the file holds private parts>", or empty
    // MG-4349: Save, Discard or Cancel before another song replaces an unsaved one that is in no song folder. Ok: go on.
    // doc.open.cancelled, doc.open.not_saved: the song stays; the message says so in one sentence, also on the status bar.
    Status askBeforeOtherSong(const QString& title, bool undoBringsItBack);
    QString untouchedNewSong_;  // MG-4349: token of the empty song that File > New put in place of a saved one; nothing to ask about
    static QString songTextLines(const std::vector<songtext::LineNote>& notes, int most);
    void showSongTextReport(const QString& name, const QString& lines, int leftOut);

    void applyMemoryBudget();                 // MG-548
    std::optional<bool> padBassGuardSetting() const;         // MG-1544
    void setPadBassGuard(bool on);
    static gen::ComposeRequest withPadBassGuard(gen::ComposeRequest req, bool guard);
    QStringList padBassRepairs_;
    void postMemoryNotice(const QString& text);
    QStringList memoryNotices_;
    QStringList fallbackNotices_;
    // MG-4051: a Compose plan that failed on a provider and fell back offline posts one notice; returns the status suffix.
    QString announcePlanFallback(const Composition& song);
    // MG-4049: a song opened read-only because its file is damaged: the status bar and one notice name it and the ways on.
    void announceSongDamage();
    void showRestoredTexts();  // MG-5220: applied text and older texts, after the editor holds the branch's draft
    void showUnreadableDrafts(bool opening);  // MG-4743: at the opening of a song, and when another branch is shown
    std::set<std::string> warnedDrafts_;      // the records that a warning of this opening has named
    std::set<std::string> warnedUnchecked_;   // the branches whose drafts a warning of this opening has called not checked
    // MG-4942: {draft key, text} of each typed text that no song has, and what happens to it.
    QList<std::pair<QString, QString>> textsOnlyHere() const;
    QString keepTextInFile(const QString& key, const QString& text, const QString& why);  // a new file in the song folder; its name, or empty
    QStringList keepTexts(const QList<std::pair<QString, QString>>& texts, QStringList& said);  // returns a sentence for each that has no file
    bool mayCloseWithTexts();
    QString textName(const QString& key) const;
    QMap<QStringList, QString> keptTextFiles_;  // {why, key, text} -> the path
    void announceExportFailure();  // MG-4350
    void announceReopenedDraft(bool typedTextStays = false);  // MG-1638; true: the editor kept a typed text instead of the draft
    void endReopenedDraftNotice();
    void leaveUnreadableDraft(const QString& branchId);  // the notice goes with its branch
    bool draftNotice_ = false;  // one that names the version shown is in the notice area
    std::vector<mg::ws::UnreadableDraftNote> unreadableDraft_;                        // the drafts it names
    std::map<QString, std::vector<mg::ws::UnreadableDraftNote>> unreadableDraftsOf_;  // of branches that were left before the person dismissed it, by id
    bool mayLoseSessionAnswer();   // MG-4399
    bool mayStopSessionRequest();
    bool askToStopRequests();      // MG-4443: that question alone; true: stop them and close
    struct StudioBatch;            // MG-4850: a batch window or a Run page that is making songs
    bool mayStopBatch();           // MG-4850: a batch of songs that is being made; false: not closed (yet)
    std::vector<StudioBatch> batchesGoing();
    bool closesWhenBatchEnds_ = false;
    bool closesAfterBatch_ = false;  // this close is that one: no person pressed anything
    void holdBatchesAtSessionEnd();
    int sessionEndWaitMs_ = 60000;
    QPointer<QObject> sessionEndWatch_;
    std::vector<std::pair<QString, bool>> heldAtSessionEnd_;  // MG-4850: folders kept for the next start; true: of the Run page
    bool sessionEnds_ = false;
    bool closesWhenRunEnds_ = false;  // MG-4399: the person stopped the run in order to close
    bool closesWhenSendEnds_ = false;  // MG-4936: the same for a Claude Code send in its own window
    void announceOpenRefused(const QString& status);  // MG-4049
    bool songCheckWait(std::unique_ptr<OpeningProgress>& progress, const QElapsedTimer& clock,
                       const std::function<void()>& show, bool cancellable);  // MG-4049
    Status openSongFolder(const QString& dir, const QString& title, bool mayCreate);  // MG-4856
    bool openingSong_ = false;  // MG-4049: an openSongWorkspace() runs
    std::size_t openApiCalls_ = 0;  // MG-4716
    std::vector<ai::apiroute::UnusedAnswer> unusedApiAnswers_;  // MG-5231
    QString openCallsStatus_;       // T075: the open-calls text added to the status line in a window that asks no questions
    void addToStatus(const QString& add);  // after the message already there
    void answersTold(const ai::apiroute::OpenCallsRead& read);  // MG-4803
    std::string lastOpenApiCallsProject_;  // MG-4716
    QString lastGenerationFailure_;
    QString lastHistoryNotice_;
    std::set<std::string> programMarks_;  // MG-4340: the marks that the program set itself, as last seen
    void sayNewPrivatePlaces();           // after an edit that copied private music: names the new private places
    std::size_t renderRefused_ = 0;
    // MG-171/MG-486: the user's affirmative answer for this exact destination and model (existing grant, or the consent
    // prompt). The only place this window writes consent grants; never called on reopen or resume.
    bool ensureConsent(const qt::ConsentRequest& request, bool needed = true);  // MG-1291: also asks on another recipient
    // MG-486: the consent request for the Models panel's local endpoint and model (destination and model as sent).
    qt::ConsentCheck consentOfJob(const qt::ConsentRequest& request) const;  // MG-4365; after the question was answered
    qt::ConsentRequest localConsentRequest(const qt::LlmEndpointConfig& cfg) const;
    Options opt_;
    std::shared_ptr<mg::ws::TranscriptPort> transcriptPort_;  // MG-492
    void noteSessionRecord(const QString& text);  // MG-4207: status line (GUI thread)
    void linkAcceptedScore();                     // MG-4207: on an approved composer-session AI change
    QString sessionRecordNote_;
    QTimer* workspaceTranscriptExpiryTimer_ = nullptr;
    mutable bool readOnlyRecordNoted_ = false;
    // MG-4650 (finding 12): whether the song shown is read-only in this window now; set on the window's thread whenever the
    // document changes, read by every paid connection before each request (any thread).
    std::shared_ptr<std::atomic<bool>> songReadOnlyNow_ = std::make_shared<std::atomic<bool>>(false);
    StudioDocument* doc_;
    TimelineWidget* timeline_;
    PianoRollWidget* roll_;
    ChordEditor* chords_;
    TrackPanel* tracks_;
    QualityDashboard* quality_;
    VariationBrowser* variations_;
    JobManager* jobs_;
    ModelManager* models_;
    EvaluationPanel* evaluation_ = nullptr;
    GeneratorBrowserPanel* generators_ = nullptr;

    ComposerSessionPanel* session_ = nullptr;
    std::unique_ptr<qt::LibraryDb> library_;
    LibraryPanel* libraryPanel_ = nullptr;
    MglEditorPanel* mgl_ = nullptr;
    QTimer* autosave_;
    QLabel* autosaveLabel_ = nullptr;  // MG-3913: "Autosave failed" during a failure streak, empty otherwise
    bool askingRecovery_ = false;      // MG-4877: the question about a recovery file is open
    bool autosaveFailing_ = false;     // MG-3913: inside a failure streak
    QPointer<QWidget> autosaveTooLarge_;  // MG-4922: says once that a song is too large for the journal
    bool autosaveTooLargeTold_ = false;
    QLabel* saveBadge_ = nullptr;  // MG-342: save status (pending / saving / saved version N / failed)
    QLabel* branchBadge_ = nullptr;  // MG-382: active branch as text (attached workspaces only)
    QAction* retrySave_ = nullptr;      // MG-342: explicit retry after a storage failure
    void updateSaveBadge();
    QLabel* backupLabel_ = nullptr;  // MG-348: backup status (last success, sticky failure, next due, space)
    QTimer* backupTimer_ = nullptr;        // MG-348: scheduled backup check every 60 s while a workspace is attached
    void updateBackupStatus();
    void startBackups();
    // MG-4350: the MG-346 recovery question, installed once so that every door asks it.
    void installRecoveryQuestion();
    void installUpgradeQuestion();  // MG-5235: asked before a song file of an older version is upgraded
    // MG-4350: plan text, composer session, autosave, recovery summary, storage warning, save badge and backups after an attach.
    void afterSongAttached();
    void offerKeptEdits();  // MG-4370: the last of these steps: edits that an earlier session could not save
    qt::TransportService* transport_ = nullptr;
    InstrumentPreviewPanel* instrumentPreview_ = nullptr;
    InstrumentBrowserPanel* instrumentBrowser_ = nullptr;  // MG-515
    TrackMixerPanel* mixer_ = nullptr;  // MG-516
    qt::MeterService* meters_ = nullptr;  // MG-517
    KeyAuditioner* keyAudition_ = nullptr;     // MG-520
    RollSoundCues* rollCues_ = nullptr;        // MG-2218
    KeyAuditionStrip* keyboard_ = nullptr;  // MG-520
    qt::MidiInputService* midiInput_ = nullptr;      // MG-521
    MidiDevicesDialog* midiDevicesDialog_ = nullptr;  // MG-521
    MidiRecorder* recorder_ = nullptr;                 // MG-522
    qt::MidiOutputService* midiOutput_ = nullptr;      // MG-523
    ExportAssistantDialog* exportAssistant_ = nullptr;  // MG-524
    int exportAttempts_ = 0;                              // MG-1077
    QStringList exportReportView_;                        // MG-1533: rows of the last bundle export report
    QStringList lastExportPlanReport_;                    // MG-3591
    std::function<QString()> midiFilePathProvider_;       // MG-3591
    std::function<bool(const QStringList&)> replaceAnswer_;  // MG-4754
    bool confirmReplace(const QString& folder, const QStringList& names);  // MG-4754: asks once; true replaces them
    std::string nextExportFail_;                          // MG-1077 test hook
    void showExportFailure(const Error& e, const QString& parentDir, const QString& name, bool putBack = false);  // MG-1077; putBack: MG-1041
    TransportStatusLabel* transportStatus_ = nullptr;   // MG-525
    Status loadSongPaused();                            // MG-525
    TakeReviewDialog* takeReview_ = nullptr;           // MG-522
    void toggleRecording();                            // MG-522
    ProviderStudio* providerStudio_ = nullptr;  // MG-292

    ComposerWorkbench* workbench_ = nullptr;
    KeyActionMap* keymap_ = nullptr;  // MG-527
    FocusNavigator* nav_ = nullptr;   // MG-528
    ShellPresentation* presentation_ = nullptr;  // MG-392
    StudioShell* shell_ = nullptr;               // MG-393 (studio2 only)
    friend class StudioShell;                    // the shell hosts the central editors and reads the options
    QString theme_ = "light";
    mg::shell::ThemeChoice themeChoice_ = mg::shell::kDefaultThemeChoice;  // MG-403
    mg::roll::Theme resolvedTheme_ = mg::roll::Theme::Light;
    void applyResolvedTheme(mg::roll::Theme t);
    QString loadThemeSetting() const;
    bool reducedMotion_ = false;
    bool followPlayhead_ = true;  // MG-536
    void applyReducedMotion(bool on);
    void applyFollowPlayhead(bool on);
    TextScaleController* textScale_ = nullptr;
    AlertCenter* alerts_ = nullptr;
    bool aiChangeAnnouncements_ = true;  // MG-2430
    QPointer<QWidget> candidateDecisions_;  // MG-507: window holding the candidate decisions panel
    KeyboardReferenceDialog* keyRef_ = nullptr;  // MG-538  // MG-537: save, provider and approval alerts (status text + announcements)  // MG-535: View > Text size, per-user preference
    std::function<JournalOffer()> recoveryOffer_;  // MG-1632
    std::function<int()> closeDecider_;
    std::function<int()> newSongDecider_;  // MG-1672
    std::function<QString()> recoveryFolderChooser_;  // RP-178 F2-01
    bool closed_ = false;                              // MG-4379: the window has begun its last write and shows nothing more
    std::string composeLock() const;                   // MG-4883: the lock that keeps a composed song out of the open one ("" = none)
    std::function<Status()> composeLockCheck() const;  // the same for the job's thread, right before each request
    std::shared_ptr<std::atomic<bool>> gone_ = std::make_shared<std::atomic<bool>>(false);  // MG-4883: set first in the destructor
    bool closing_ = false;                             // MG-3934: the close sequence is storing what waits
    ws::WriteWait closeWait_;                          // MG-5402: how long the writes of a close may still wait together
    QString closeFailureReason_;                       // RP-178 F2-01: why the last save on close failed
    QString closeRecoveryCopy_;                        // RP-178 F2-01: recovery copy written during this close, if any
    int askCloseAfterFailedSave();
    // MG-3935: every command that puts another song in place goes through here, so none reports success too early.
    // When the song is not replaced, the status bar says why, and the caller gets the reason.
    Status replaceSong(const Composition& song, const QString& command, std::shared_ptr<const midi::ImportReport> report = {});
    QString notReplacedText(const Error& why) const;
    // MG-4843: what was open when a Compose started. Its song is put in place only while all four are the same.
    struct ComposePlace {
        int song = 0;
        QString folder, branch, version;  // the song folder, the branch id and the exact version, after waiting edits were stored
        QString title, branchName;        // for the text
        QString project;                  // the project file, "" for a song folder; only for the text
    };
    ComposePlace composePlace() const;
    QString otherPlaceText(const ComposePlace& was) const;  // why the song is not put in place; empty when nothing changed
    struct ComposedSong {
        int job = 0;
        QString name;  // of the job
        Composition song;
        QStringList fallbacks, repairs;  // lines of the text of success
        QString planFallback;            // MG-4051: that the AI plan failed and the song was made offline, or empty
        std::vector<KeptPlan> plans;     // MG-4802: the kept answers of its job
        ComposePlace madeFor;            // MG-4843
        QString keptWhy;                 // MG-4499: the reason, for keptSongReason()
        QString keptAt;                  // MG-4499: a sentence that says where it is, when a recording kept it out of the song
    };
    // ---- MG-4802 ----
    QString plansFolder() const { return keptPlansFolder(opt_.libraryPath); }
    std::vector<KeptPlan> allKeptPlans() const;                   // the files and what only the window holds, newest first
    void plansUsed(const std::vector<KeptPlan>& plans);           // their song is in place
    void tellKeptPlans(const std::vector<KeptPlan>& plans, bool atStart);
    // MG-4461, MG-4499: closing and opening ask about a take neither kept nor discarded. Not ok (doc.open.cancelled): the person stays,
    // and the message says why; it is in the status bar already.
    enum class TakeAt { Closing, Opening };
    Status askAboutRecordedTake(TakeAt at);
    QString recordingText() const;                                // "a recording is running", "... waits for your decision", or empty
    QString composeRefusal() const;                               // why no second song may be composed now, or empty
    QString keepBeside(const ComposedSong& made);                 // stores it in its song folder; the sentence that says where it is
    std::set<int> composing_;                                     // the Compose jobs under way
    void showTakeReview();
    bool mayLosePlans();                                          // closing: asks about each answer that has no file
    std::vector<KeptPlan> unsavedPlans_;                          // not on disk: denied, or the write failed
    std::vector<KeptPlan> plansGivenUp_;                          // the ones that the last closing question let go
    QPointer<KeptPlansWindow> keptPlansWindow_;
    Status placeComposedSong(ComposedSong made);
    void keepComposedSong(ComposedSong made, const QString& why);
    void showComposedSongAction();  // on only while a song is kept
    std::optional<ComposedSong> keptSong_;
    // MG-4499: songs that ended while one was kept already and a recording ran or waited; each has its own notice.
    std::vector<ComposedSong> alsoKept_;
    void dropKeptSongs();  // a new song takes their place
    bool takeKeptOnTheWay_ = false;  // the last askAboutRecordedTake() put notes into the song
    QString keptReason_;
    std::function<QString()> savePathProvider_;  // MG-539
    std::function<QString()> exportFolderProvider_;  // MG-1074
    std::function<QString()> importPathProvider_;  // MG-1075
    bool importPreviewShown_ = false;  // MG-2995
    QString askSavePath();
    // MG-4434: the one way an unsaved song outside a song folder is saved, for Save, closing, File > New and the question
    // before another song. The file is chosen first; when the song shown is no longer the one of the token `asked`, nothing is
    // written (save.song_changed). The status bar says how it went.
    Status saveSongAskedAbout(const QString& asked);
    // Asks (0 Save, 1 Discard, else Cancel) and asks again when the song changed meanwhile: that answer was about another song.
    int askAboutShownSong(const std::function<int()>& question, QString& asked);
    QString notSavedText(const Error& why, const QString& then) const;  // "Not saved: <why>. <then>"
    qt::ExtensionHost extHost_;
    std::optional<edit::SelectionProposal> selectionProposal_;  // MG-3575
    QString selectionProposalLabel_;
    Status keepSelectionProposal(Result<edit::SelectionProposal> p, const QString& label);
    void showSelectionProposalBar();
    QPointer<QWidget> proposalBar_;
    ExtensionsDialog* extDialog_ = nullptr;
    std::unique_ptr<qt::ConsentStore> consent_;
    std::shared_ptr<qt::ProviderFactory> providerFactory_ = std::make_shared<qt::ProviderFactory>();  // MG-482
    QString spendPeriod_;  // MG-833: "studio <UTC start time>Z <12 random hex digits>", one budget period per window
    std::shared_ptr<ComposeRecord> composeRecord_;  // MG-5309: Compose with Claude for songs without a song folder; jobs hold it too
    QString startNewComposeCount();                 // MG-5309: startNewSongCount() without a song folder
    orch::RoutingTable routing_;  // MG-484
    ConsentPrompter consentPrompter_;
    std::shared_ptr<std::atomic<int>> consentEpoch_ = std::make_shared<std::atomic<int>>(0);
    // MG-4353: the providers that planning jobs are asking now, each with the consent it stands on; a withdrawal cancels them.
    struct AskedByJobs {
        std::mutex m;
        std::map<mg::ai::ModelProvider*, QString> providers;
    };
    std::shared_ptr<AskedByJobs> askedByJobs_ = std::make_shared<AskedByJobs>();
    std::shared_ptr<std::atomic<int>> providerRequests_ = std::make_shared<std::atomic<int>>(0);
    // MG-4280: Generate > Compose asks for one plan at a time per way; a second job waits for its turn.
    std::shared_ptr<std::timed_mutex> composeClaudeTurn_ = std::make_shared<std::timed_mutex>();
    std::shared_ptr<std::timed_mutex> composeLocalTurn_ = std::make_shared<std::timed_mutex>();
    std::shared_ptr<mg::ai::SpendCount> claudeSpend_ = std::make_shared<mg::ai::SpendCount>();
    // MG-4650 (ruling 480): Start a new count, from either page, starts this window's own counts again too.
    std::shared_ptr<mg::ai::SpendCount> localSpend_ = std::make_shared<mg::ai::SpendCount>();
    // MG-4287: the part of applySpendSafety that books a request: in the window's count (MG-4735) and in the open song's cost
    // record (nothing without a song workspace). Alone for the panels that read the limits themselves.
    void enterInSongRecord(qt::ProviderChainOptions& o, const std::string& role) const;
    void indexInLibrary(const QString& path, const QString& status);
    // MG-397: startComposeJob for a provider-backed job; the id is tracked for the header's provider job count.
    int startProviderComposeJob(const QString& name, std::function<Result<Composition>(JobContext)> fn, FallbackLines fallbacks = {},
                                PadBassRepairs repairs = {});
    std::set<int> providerJobs_;
    std::function<bool(const QString&)> panelRedirect_;  // MG-399
    class CommandPalette* palette_ = nullptr;             // MG-401 (created on first use)
    QStringList enabledExtensionIds();
    void build();
    void buildMenus();
    QString settingsPath() const;
};

}  // namespace mg::gui
