#pragma once
// Studio document model (MG-107, MG-122, MG-327): the studio's view of the open song. Widgets observe it through the
// changed() signal and mutate it through apply().
// Two modes (migration flag, autocreator.md section 7):
// - legacy (default): owns the composition, undo history, file path, dirty state and the recovery journal (.mgproj);
// - attached (MG-327, attachWorkspace): the song workspace is the only authority. comp() is the committed head version
//   observed through mg::ws::DocumentBridge; every successful gesture is exactly one committed version prepared against
//   the observed revision token (stale requests refused, locks checked by the workspace service); undo/redo append
//   versions; .mgproj save/open are export/import of the head, never a second master.
// approve() is the single path for results prepared elsewhere (composer session, workbench): it names the revision
// token the result was prepared against and is refused when the song changed since (both modes).
#include <QDateTime>
#include <QElapsedTimer>
#include <QList>
#include <QObject>
#include <QString>
#include <QStringList>
#include <atomic>
#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <set>
#include <utility>

#include "midigenesis/core/memory_budget.h"
#include "midigenesis/core/private_marks.h"
#include "midigenesis/core/project.h"
#include "midigenesis/generators/engine_swap.h"
#include "midigenesis/generators/song.h"
#include "midigenesis/workspace/autosave.h"
#include "midigenesis/workspace/open_progress.h"
#include "midigenesis/workspace/archive.h"
#include "midigenesis/workspace/backup_schedule.h"
#include "midigenesis/workspace/disk_fault.h"
#include "midigenesis/workspace/kept_edits.h"

#include "midigenesis/workspace/candidate_promotion.h"
#include "midigenesis/workspace/merge_conflicts.h"
#include "midigenesis/workspace/private_present.h"
#include "midigenesis/workspace/unreadable_drafts.h"
#include "midigenesis/workspace/salvage_restore.h"
#include "midigenesis/pianoroll/scoped_undo.h"

class QTimer;

namespace mg::midi {
struct ImportReport;
}

namespace mg::tl {
class SharedSelection;
struct CarriedSelection;
}

namespace mg::ws {
class DocumentBridge;
struct AutosaveOptions;
struct SaveBadge;
struct SaveView;
struct CheckpointView;
struct MaintenanceReport;
struct RecoveryScan;
enum class RecoveryAction;
class WorkspaceService;
struct DraftReopenReport;
class WorkspaceStore;  // MG-611
struct WorkbenchPreview;
}

namespace mg::gui {

// MG-3931: only the comparison panel can make this key, so nothing else can load a song past the lock check by mistake.
class TimelineComparisonPanel;
class CompareLoadKey {
    friend class TimelineComparisonPanel;
    CompareLoadKey() = default;
};

class StudioDocument : public QObject {
    Q_OBJECT
public:
    explicit StudioDocument(QObject* parent = nullptr);
    ~StudioDocument() override;
    const Composition& comp() const;
    // Applies a mutation as one undoable step; returns false (and leaves the document unchanged) on failure.
    // MG-3931: refused with ws.service.locked or ws.service.lock_change_content when it touches locked music, in both
    // modes by the same rule (workspace/lock_rule.h); the message names the locks.
    bool apply(const QString& label, const std::function<Status(Composition&)>& op, QString* error = nullptr);
    // MG-2213: asked by apply() before it commits a change whose tempo, metre or key reaches locked sections, region locks
    // or locked tracks (orch::tempoKeyLockWarning), with the warning text. MG-3931: a change that the locks forbid is
    // refused before, without the question, so in practice it is asked for locked tracks. false cancels: apply() returns false with
    // doc.lock_warning.cancelled and nothing changes. Unset (the default, agents and tests): never asked.
    using LockWarningConfirm = std::function<bool(const QString& warning)>;
    void setLockWarningConfirm(LockWarningConfirm confirm) { lockWarningConfirm_ = std::move(confirm); }
    // MG-4349: load() and attachWorkspace() end the Undo history, so both ask here before they change anything. The window knows what
    // there is to ask: an unsaved song in no song folder, a recording that waits (MG-4499, in a song folder too). Not ok: nothing is changed and the caller gets that error. The window
    // sets the question (Save, Discard, Cancel). Unset (a document without a window): not asked.
    using OtherSongQuestion = std::function<Status()>;
    void setOtherSongQuestion(OtherSongQuestion question) { otherSongQuestion_ = std::move(question); }
    // MG-4349: makes the song workspace `title` in the existing folder `dir`, lets `write` store its first version and closes
    // it again; no document is involved. The studio opens workspaces only here and in attachWorkspace.
    // MG-5284 (N4): `look` gets the closed song in `dir`, opened read-only: without its lock, without an upgrade, nothing is written.
    static bool holdsSong(const QString& dir);
    static Status lookIntoSong(const QString& dir, const std::function<void(ws::WorkspaceService&)>& look);
    static Status writeSongFolder(const QString& dir, const QString& title, const std::function<Status(ws::WorkspaceService&)>& write);
    // MG-4499: stores `song` in the open song folder on a new branch named `stem` (or `stem (2)`), which it gives back. The song shown,
    // its branch and its Undo stay.
    Result<QString> storeBeside(const Composition& song, const QString& stem, const QString& label);
    // Replaces the whole song as one step, checked against the locks like apply(); false when refused.
    bool setComposition(const Composition& c, const QString& label);
    // For the private copies of the comparison panel only (legacy mode): shows `c` whatever is locked in the copy shown
    // before. Opening a song for the person is loadSong() or load().
    void loadForComparisonWithoutLockCheck(const Composition& c, CompareLoadKey key);
    // MG-1562: the same, and the song is another one. MG-3794: `report` = the details of its MIDI import, kept with the
    // song for this session (undo back to the song finds them again); they are not saved with the project.
    // MG-3935 (contract: specs/3935-mg-3935-load-song-reports-refusal/contracts/song-not-replaced.md): a song folder answers
    // before the song changes. Not ok = the song shown, its version and its import report are the ones from before.
    Status loadSong(const Composition& c, const QString& label, std::shared_ptr<const midi::ImportReport> report = {});
    std::shared_ptr<const midi::ImportReport> importReport() const;  // of the song shown now; null when it has none
    bool canUndo() const;
    bool canRedo() const;
    void undo();
    void redo();
    // MG-1576: undo the latest change (at or before the undo point) that touched `scope`, inside the scope only, keeping
    // every later change; the result is one new undo step. Refusals: pianoroll.undo_* (conflicts list the notes),
    // pianoroll.{track,note}_locked, doc.ws.scoped_undo_unsupported while attached to a workspace. `message` gets the
    // step label or the refusal text.
    bool undoScoped(const roll::UndoScope& scope, QString* message = nullptr);
    bool dirty() const;
    QString path() const { return path_; }
    // Forgets the file path so the next Save asks for a location. MG-4457: loadSong(), and undo() and redo() to another song,
    // do it themselves. MG-4465: it also remembers the shown undo step as the file boundary: an undo or redo that crosses it
    // forgets the file again, and the file never comes back by itself (only Save As or Open set it).
    void detachPath();
    // The compose request that generated the composition (stored like the CLI in metadata["request"], so it
    // survives save/load and undo). Empty for hand-made or imported material.
    std::optional<gen::ComposeRequest> composeRequest() const;
    Status save(const QString& path);
    Status load(const QString& path);
    // Recovery journal (autosave, legacy mode). Cleared on successful save and on clean shutdown.
    // MG-4496 (ruling 511): the window also marks the path as in use (this process and, by a named lock, the others), so that no other
    // start offers a file that a running window writes. Returns whether the mark was got (third reading, B1): no other window of this
    // process has it, and the lock is held or couldn't be created at all. The path is set either way.
    // MG-4877, MG-5305: a window that doesn't get the mark of the usual file goes to a name of its own (keepJournalForLater).
    bool setJournalPath(const QString& p);
    static std::string journalLockNameFor(const QString& path);  // the named lock of a journal path (tests)
    // Tests only (fourth reading, T2): called with the path right before its mark is taken, the gap between looking and taking.
    static void setBeforeMarkForTest(std::function<void(const QString&)> hook);
    QString journalPath() const { return journalPath_; }
    Status autosave();
    bool hasRecovery() const;
    // MG-4496: what the start finds in one recovery file, read once (second reading, F1). CantOpenNow: an io.* error (another program has
    // it open, or the right is missing): never moved. Newer: written by a newer version (N3): never moved. Damaged: no song for any other
    // reason (journal.empty, json.*, schema.*): moved aside.
    struct RecoveryLook {
        enum class Kind { Missing, Song, CantOpenNow, Damaged, Newer };
        Kind kind = Kind::Missing;
        QString path;
        QString reason;
        QDateTime written;
        std::optional<Composition> song;
    };
    static RecoveryLook lookAtRecovery(const QString& path);
    // MG-4496 (ruling 511): the files `<stem>-N<ext>` beside the usual journal that no running window uses, N from 2 to 99.
    QStringList besideJournals() const;
    // MG-4496 (ruling 510, R1; N1, N2): moves a damaged file aside, bytes unchanged, under a name no file has
    // ("recovery.unreadable-<UTC>.mgj"). Returns the new path; empty when it couldn't be moved, with `gone` true when the file isn't there
    // any more (another window moved it first).
    static QString setAsideUnreadableJournal(const QString& path, bool* gone);
    // MG-4496: this window takes over the file it offers, and restores from what was read at the start. B1: false, and the path
    // stays as it was, when another window got the file's mark first.
    bool useJournal(const QString& path);
    Status recoverFrom(const Composition& song);
    Status recover();
    // MG-345: the journal path is shared by studio windows of the same user, so a window clears it only when it wrote
    // (or recovered) it itself during this run, unless `force` (the person explicitly declined the recovery offer).
    void clearJournal(bool force = false);
    bool journalWrittenByThisWindow() const { return journalWritten_; }
    // MG-1632: the person kept the found journal for later. This window's own autosaves go to the first free
    // `<stem>-N<ext>` (N 2..99) beside it, so the kept journal is never written; false (and autosave off) when no name
    // is free.
    bool keepJournalForLater();

    // ---- MG-327 workspace attachment ----
    // MG-4856, ruling 298: openWorkspace() is the way for every song that should exist already (start screen, --workspace, a
    // song just stored or imported): a folder without a finished song is refused (ws.open.*) before anything is asked,
    // made or locked. attachWorkspace() is New Song's way only.
    Status openWorkspace(const QString& dir, const QString& title = QStringLiteral("Untitled"), ws::OpenObserver observer = {});
    // Opens (or creates, when the directory holds no workspace) the song workspace in `dir` and attaches to its main
    // branch. When another instance holds the project lock the workspace is opened read-only. Errors: ws.lock.*,
    // ws.store.*, ws.schema.*, ws.service.*; the document is unchanged on error.
    // MG-550: `observer` (optional) is called before each open phase (Lock, Database, Head, RecoveryScan, [Recovery],
    // SessionStart, Services) and with Done; returning false during a phase before Recovery cancels the open:
    // doc.open.cancelled, the project lock released, nothing written, the document not attached.
    Status attachWorkspace(const QString& dir, const QString& title = QStringLiteral("Untitled"), ws::OpenObserver observer = {});
    bool attached() const;
    bool workspaceReadOnly() const;
    // MG-4049: the integrity report of the song file, taken at the open before anything is stored. With problems (or when
    // the report could not run) the song is opened read-only and nothing is stored into it in this session.
    struct SongDamage {
        QStringList problems;               // the report's lines (or the error that stopped the report); empty when clean
        bool checkRan = false;              // the report ran to its end
        bool checkedOffWindowThread = false;  // it ran on a thread other than the window's
        bool damagedNewest = false;         // the newest version did not read; `shownRevision` is shown instead
        QString shownRevision;
        // The file still needed its schema upgrade (or had no tables yet): only the checks that need no schema ran, and
        // the whole report runs again after the upgrade, before anything else is stored.
        bool beforeUpgrade = false;
        int olderVersion = 0;  // MG-5235: the older version of a song file that needs the upgrade; 0: present version or no tables yet
        std::optional<Error> unreadable;  // MG-4909: busy or not readable now: not damaged, the open is refused
        std::vector<ws::UnreadableDraftNote> drafts;  // MG-4743: every damaged draft of the song
        bool cancelRequested = false;  // Cancel was pressed while the check ran (the open then ends, nothing stored)
    };
    const SongDamage& songDamage() const { return damage_; }
    // MG-5385: the stored report of the salvage that made the open song; none for any other song or without one. Reads only.
    Result<std::optional<ws::SalvageReport>> salvageReport() const;
    // MG-4049 (FR-007): called about every 20 ms while the open's integrity check runs; the window shows its progress
    // ("Checking the song file", Cancel) and handles input there. Returning true asks to cancel: the open ends after the
    // check as doc.open.cancelled, nothing stored. The open phases are still reported once each (MG-550).
    using OpenWait = std::function<bool(bool cancellable)>;  // cancellable: false for the check after an upgrade
    void setOpenWait(OpenWait wait) { openWait_ = std::move(wait); }
    // MG-4049: false once the open in progress has upgraded the song file (the window then offers no Cancel).
    bool openCancelAllowed() const { return !upgradedInOpen_; }
    // Test seam: runs on the check's own thread before the check (a test holds the check open with it).
    static void setSongCheckHoldForTest(std::function<void()> hold);
    // Exact revision token of what comp() shows: "w1-<sequence>-<hash>" attached, "legacy-<n>" otherwise.
    QString revisionToken() const;
    // Token of what comp() shows WITHOUT storing pending edits (MG-342 x MG-392): the committed token, plus
    // "+pending-<n>" while autosave still holds unsaved edits. For display/presentation only; approvals and compiles
    // must use revisionToken(), which stores pending edits first.
    QString displayToken() const;
    // MG-397: the committed head token observed now, WITHOUT storing pending edits first (a read for status displays;
    // pending edits are not part of it). Legacy: the same as revisionToken().
    // MG-406: displayToken() and committedRevisionToken() are the two non-flushing reads and answer different
    // questions (what the view shows, including unsaved edits, versus the stored head); displayToken() is derived
    // from committedRevisionToken(), so there is one source.
    QString committedRevisionToken() const;
    // Installs `c` (a result prepared against `baseToken`) as one step by the person. Refused with ws.service.stale when
    // the song changed since, ws.service.locked when it alters locked material or sets or clears a lock (both modes,
    // MG-3931), ws.bridge.token when the token is malformed.
    // MG-382: `originBranch` (branch id the result was prepared for, "" = unknown) is refused with ws.bridge.branch
    // when another branch is active, before anything is written. MG-378: `providerProfile` and `providerModel` (the
    // agent's provider labels, "" = none) are recorded with the approval.
    bool approve(const Composition& c, const QString& baseToken, const QString& label, QString* error = nullptr,
                 const QString& originBranch = {}, const QString& providerProfile = {}, const QString& providerModel = {},
                 const QString& draftRevision = {});  // MG-4147: the stored draft the music came from ("" = none)
    // Follow-up F6 (MG-555 journey): another front end over the same song workspace service (the Approvals tab, the
    // candidate decisions window, a session promotion) committed on the active branch. Stores pending edits first, then
    // re-reads the committed head, and observers re-read the song (changed()) and the save state, also when this
    // document's own bridge made that commit. The other writer's version becomes the next undo step. Legacy mode:
    // nothing to follow (true). Errors: the pending-edit save error codes, ws.service.*/ws.store.* of the read.
    bool followCommittedHead(QString* error = nullptr);
    // MG-5308: main as this window last showed it: the version shown now, or, while another branch is shown, the one it showed before
    // (main at the opening when it showed none). Empty: not known. sawMain: the person made this version from another branch.
    std::optional<ws::RevisionId> mainSeen() const;
    void sawMain(const ws::RevisionId& version);
    // MG-5350: false when the song folder holds another version as the head of the active branch (when it can't be read: true).
    bool activeBranchIsAt(const ws::RevisionId& version) const;
    // Code of the last refusal ("" after a success).
    QString lastErrorCode() const { return lastErrorCode_; }
    // The bridge while attached (MG-328..MG-331 reuse it), else null.
    ws::DocumentBridge* bridge();
    ws::WorkspaceService* workspaceService();  // MG-329: attached only, else null
    // MG-611: opens, on the calling thread, a store of the attached writable workspace (SQLite stores are bound to the
    // thread that opened them; the document stays the only host that opens workspace files). Empty when detached or
    // read-only. `waitMs`: how long it waits while another program writes.
    using WorkerStoreFactory = std::function<Result<std::unique_ptr<ws::WorkspaceStore>>()>;
    WorkerStoreFactory workerStoreFactory(int waitMs = 5000) const;
    // MG-4207: a read-only connection per call to the open song's database (also for a song opened read-only here);
    // empty when no song workspace is open.
    WorkerStoreFactory readStoreFactory() const;
    // MG-4303: the private marks that hold for this song now, on every branch of its folder. Never fails: what can't be read is
    // private.
    PrivateMarks presentPrivateMarks() const;
    // Another number for every song folder that is opened, also when the same one is opened again; 0 without a folder.
    std::uint64_t openedSongNumber() const;
    // The same question for later and for any thread, about the song that is shown now, also after another one is opened.
    std::function<PrivateMarks()> privateMarksSource() const;
    // MG-4341, MG-5354: the recorded sends of this song from every place (ws::earlierSends). A song without a folder has no record.
    ws::EarlierSends earlierSends() const;
    // MG-5354: the folder that holds claude-cli and claude-api, set by the window; empty: not known.
    void setStudioDataFolder(const QString& folder) { studioDataFolder_ = folder; }
    void setLastLocalSend(std::function<std::optional<ws::EarlierSend>()> source) { lastLocalSend_ = std::move(source); }  // MG-4878
    QString studioDataFolder() const { return studioDataFolder_; }
    // The person sets one mark, removes marks, or settles marks that can't be read or lost their place, or opens a restored copy to AI. `present`: the marks
    // that hold afterwards. Pending edits are stored first. Errors: those of WorkspaceService::changePrivateMarks.
    bool changePrivateMarks(ws::PrivateMarksChange change, QString* error = nullptr);

    // MG-329: commits exactly the stored workbench candidate (hash-verified) as the person's approval, prepared against
    // the preview's base token. Refusals: ws.workbench.*, ws.service.{stale,locked,read_only}; doc.ws.no_workspace.
    bool acceptWorkbenchPreview(const ws::WorkbenchPreview& preview, const QString& label, QString* error = nullptr);
    // MG-329/330/331: commits a stored candidate revision (workbench, composer session or assistant) exactly, verified
    // against `hash`, as the person's approval prepared against `baseToken`. Same refusals as above.
    bool acceptStoredCandidate(const QString& revision, const QString& hash, const QString& baseToken, const QString& label,
                               QString* error = nullptr, const QString& originBranch = {});

    // ---- MG-382 branch switch (attached mode) ----
    // Makes another branch (name or id) the active one: the transient preview is cancelled, the pending edit is stored on
    // the leaving branch (a failed save refuses the switch), dirty drafts are checkpointed with the leaving branch, then
    // the document, autosave and periodic checkpoints follow the target's head and drafts. The switch itself writes no
    // version, head, name or work record. With `selection`, the shared selection is carried by stable identity
    // (lastCarry() reports what was dropped). Refusals: ws.switch.unknown, ws.switch.archived, the MG-342 save error
    // code, doc.ws.no_workspace. Switching to the active branch is a no-op.
    bool switchBranch(const QString& branch, mg::tl::SharedSelection* selection = nullptr, QString* error = nullptr);
    QString activeBranch() const;    // name ("" in legacy mode)
    // MG-4044: true while changed() tells of another song and songLoaded() or projectOpened() has not said so yet.
    bool otherSongComing() const;
    bool loadingSong() const { return loadingSong_; }  // songLoaded() or projectOpened() follows for certain
    // MG-4749: which of this session's songs is shown, by its content; an edit keeps the number. A version that Undo, Redo, Restore or
    // another program brings, and that this session has not shown before, may be of another song: it gets a number of its own.
    int shownSong() const;
    // MG-5279: tells tracks apart that got the same number: Undo takes a new track out, and the next one gets its number. 0: no such
    // track. An edit keeps the mark of each track that stays; a version seen before brings its marks back; in a version that this
    // session has not seen and did not make, every track gets a new one.
    int trackMark(StableId track) const;
    // MG-4749: for a run's thread, which may not read the song. `change` grows with every change of the song, version or branch shown;
    // `underWay` is above 0 while something that can show another song goes on.
    struct ShownMark {
        std::atomic<std::uint64_t> change{1};
        std::atomic<int> underWay{0};
    };
    std::shared_ptr<const ShownMark> shownMark() const { return shownMark_; }
    bool sureOfSong(int number) const;  // false: a number of that kind
    int lastSong() const { return songs_; }  // a sure number above it belongs to a song that was opened later
    QString activeBranchId() const;  // "brn_..." ("" in legacy mode)
    QStringList branchNames() const; // non-archived branches in creation order ("" list in legacy mode)
    const mg::tl::CarriedSelection* lastCarry() const { return lastCarry_.get(); }

    // ---- MG-384/MG-385 merge into the active branch ----
    // Stages a merge from `source` (branch name or id, revision id or named version) into the active branch; reads only.
    // Refusals: ws.merge.*, ws.blob.*, doc.ws.no_workspace.
    std::optional<ws::StagedMerge> stageMerge(const QString& source, const ws::MergeScope& scope, QString* error = nullptr);
    // Applies one resolution per conflict (MG-385; none needed when clean) and commits the merge as the person: the
    // pending edit is stored first; the staged target must be the active branch (ws.bridge.branch). Refusals:
    // ws.merge.*, ws.bridge.*, ws.service.{stale,locked,read_only}.
    // `newNumbers`: what got a new number in the stored version, for the person (MG-5351); empty when nothing did.
    // MG-4773: `approvedFindings` holds the findings (ws::semanticFindings) that the person accepted; one of the stored song that is not
    // among them with the same key and the same sentence is ws.merge.semantic (the key of a chord fit drop does not hold its amount).
    struct ApprovedFinding {
        std::string key, sentence;  // SemanticFinding::key, semanticFindingText
    };
    bool commitMerge(const ws::StagedMerge& staged, const std::vector<ws::ConflictResolution>& resolutions, const QString& label,
                     QString* error = nullptr, QString* newNumbers = nullptr, const std::vector<ApprovedFinding>& approvedFindings = {});
    QStringList versionNames() const;  // MG-380 named versions in naming order

    // ---- MG-386 restore ----
    // What restoring `target` (revision id, branch or named version) would change (MG-383 summary); writes nothing.
    bool previewRestore(const QString& target, QString* summary, QString* error = nullptr);
    // Appends the target's exact content as a new version of the active branch (pending edit stored first; restore
    // decision recorded). Refusals: ws.restore.{unknown,nothing}, ws.service.{stale,read_only}, doc.ws.no_workspace.
    bool restoreVersion(const QString& target, QString* error = nullptr);
    struct HistoryEntry {
        QString revision;  // "rev_..."
        QString text;      // "Version <sequence>: <reason> (<named versions>)"; at most 80 characters of the reason
        qulonglong number = 0;  // <sequence>
    };
    // Active branch, newest first. MG-2255: limit 0 (the default) lists every version, paged 1,000 at a time; n >= 1
    // lists the newest min(n, 1000).
    QList<HistoryEntry> historyEntries(int limit = 0) const;

    // ---- MG-388 candidate promotion ----
    struct CandidateEntry {
        QString revision;  // "rev_..."
        QString hash;      // content hash shown to the person (promotion is refused if it changed)
        QString text;      // "Version <n> by <role> via <profile> (<model>) on <branch>: <label>"
    };
    QList<CandidateEntry> candidateEntries() const;  // assistants' saved candidates, newest first
    // Keeps a candidate as a new named alternative (one save; nothing else changes). Refusals: ws.promote.*,
    // ws.service.{name,read_only}, ws.version.*, doc.ws.no_workspace.
    bool promoteToAlternative(const QString& revision, const QString& hash, const QString& alternative, const QString& versionName,
                              QString* error = nullptr);
    // Stages a candidate as a patch against the active branch; writes nothing. Refusals: ws.promote.*, ws.merge.*.
    std::optional<ws::StagedPromotion> stagePromotion(const QString& revision, const QString& hash, QString* error = nullptr);
    // The person's acceptance of a clean staged promotion on the active branch (pending edit stored first).
    // Refusals: ws.merge.conflicts, ws.bridge.*, ws.service.{stale,locked,read_only}.
    bool acceptPromotion(const ws::StagedPromotion& staged, const QString& label, QString* error = nullptr);
    // MG-4112 (reader K): after an accepted promotion, a sentence for the person when the proposal's accepted record could
    // not be written (the music is stored; the version itself names the proposal, MG-2901); empty when it was written.
    QString lastPromotionNote() const { return promotionNote_; }
    // Test seam: the next accepted records fail to be written while set.
    static void setAcceptedRecordFailsForTest(bool fails);
    // Test seam (MG-1835): the wall clock (Unix milliseconds) that notes when a save was confirmed; empty = the real one.
    static void setWallClockForTest(std::function<qint64()> now);

    // ---- MG-328 plan semantics ----
    struct PlanStatus {
        QString state;         // none | attached | detached (workspace), legacy (plan text stored with the piece) | ""
        QString planText;      // accepted (attached), reference (detached) or stored (legacy) plan text
        QString detachReason;  // detached only
    };
    PlanStatus planStatus() const;
    // Explicit compile of `source` prepared against `baseToken` (attached mode only): one mgl_compile version with the
    // plan attached. Refusals: ws.plan.*, ws.bridge.*, ws.service.{stale,locked,read_only}; doc.ws.no_workspace in legacy.
    // MG-4378: `personAccepts` is given by the plan editor's Apply only (ws::CompileRequest::personAccepts).
    bool commitPlan(const QString& source, std::uint64_t seed, const QString& baseToken, const QString& label, QString* error = nullptr,
                    bool personAccepts = false);
    // Unsaved drafts kept in the workspace checkpoint (never the accepted plan). doc.ws.no_workspace in legacy mode.
    // MG-343: written at once through the periodic checkpoint scheduler, reason manual, or stage when `stage` is true
    // (composer session stage transitions). Reserved AI-outcome keys are refused (ws.checkpoint.kind).
    Status saveDraft(const QString& key, const QString& text, bool stage = false);
    Status saveDraftOn(const QString& branchId, const QString& key, const QString& text);  // MG-4749: as a stage; also on a branch not shown
    std::optional<QString> draft(const QString& key) const;  // the current (possibly not yet checkpointed) draft
    // MG-5220: what the song says about the drafts that were read when it was opened or the branch was changed.
    bool restoredPlanApplied() const;      // a version of the branch was made from the restored song text
    QString olderTextsBroughtBack() const;  // the sentence about texts that an earlier opening did not show; else empty
    // MG-4743: the drafts that can't be read, newest first: at the opening every damaged one of the song and those of the branch
    // shown; after a change of the branch those of that branch. The text for `drafts` names the version shown.
    std::vector<ws::UnreadableDraftNote> unreadableDrafts() const;
    QString unreadableDraftsText(const std::vector<ws::UnreadableDraftNote>& drafts) const;
    // The saved text of the branch shown could not be checked: the sentence about it; else empty. draft() gives nothing of it then.
    QString uncheckedDraftsText() const;
    // MG-343: marks a draft changed; the periodic checkpoint (default every 10 s) keeps it. Nothing is written now.
    Status setDraftDirty(const QString& key, const QString& text);
    Status setCheckpointInterval(qint64 intervalMs);  // 2000..60000 (ws.checkpoint.options)
    qint64 checkpointInterval() const;                // MG-4387: ms between two attempts; 0 without a song folder
    Status checkpointStage();                         // writes a stage checkpoint now
    Status checkpointClose();                         // writes the close checkpoint now (MG-345 orders it after the flush)
    // MG-4387: stores typed text that no checkpoint holds yet, before a run writes its own record. Nothing to store, a
    // read-only song or no song folder: ok, nothing is written. After a failure the text stays marked and the timer tries again.
    Status keepDraftsNow();
    const ws::CheckpointView* checkpointView() const;  // attached only, else null

    // ---- MG-344 journal maintenance (writable attached workspace only) ----
    // Asks the maintenance worker (own thread and connection) to fold the write-ahead journal; returns at once. False
    // when no maintainer runs (legacy, read-only, fallback). The studio requests it every 30 s.
    bool requestJournalMaintenance();
    std::optional<ws::MaintenanceReport> journalReport() const;  // last finished report

    // ---- MG-345 graceful shutdown ----
    // Stops new dispatch (the hook), stores the pending edit, marks running tasks interrupted/uncertain and writes the
    // close checkpoint - only after everything before it succeeded. Ok when the close was recorded (or nothing had to be
    // written: legacy mode, read-only view). On failure nothing is deleted and recovery stays available. `summary`
    // receives one plain sentence.
    // MG-4370: without it nobody is asked (the end of the Windows session): a refused edit isn't taken back; it is kept in a
    // file and offered when the song is opened again.
    // MG-3934: with `stayOpenWhenTakenBack` a close that finds the waiting edits refused stops with
    // "ws.shutdown.taken_back" after editsTakenBack; the next call finds nothing waiting and closes.
    // MG-5402: with `wait` its writes share that waiting time; the wait for a store on its way counts too.
    Status shutdown(const std::function<void()>& stopDispatch = {}, QString* summary = nullptr, bool stayOpenWhenTakenBack = false,
                    ws::WriteWait* wait = nullptr);
    // MG-5402: true while the window closes. An automatic save runs then only beside an open question. Returns the value before.
    // When the window stays, a save that was put off runs at once.
    bool setClosing(bool closing);
    // MG-5402: writes the edits that wait for their save into the file of the MG-4370 kept edits, before they have failed. The
    // window calls it when a question of the close opens. The file goes when the edits are stored.
    void keepWaitingEdits();
    // Asked by an automatic save that is due. True: the window closes and another program holds the song, so the save comes later;
    // it has not failed and nothing is told. Waits a quarter of a second at most, once in 5 s, so that the question answers.
    bool heldWhileClosing();

    // ---- MG-4370 edits that could not be saved (contract: specs/4370-.../contracts/kept-edits.md) ----
    // While a refused or failed save leaves edits in the window, they also lie in a file of the song folder, or of the second
    // folder when that can't be written. The file goes when they are stored or taken out. What is left of an earlier session
    // is read when the song is opened to write, and stays until the person decides.
    struct KeptEditOffer {
        QString id, names, reason;
        QDateTime when;
        bool onShownVersion = false;  // put back as the next version of the branch shown; otherwise on a new branch
    };
    void setSecondKeptEditsFolder(const QString& folder) { keptSecondFolder_ = folder; }
    QList<KeptEditOffer> keptEdits() const;  // oldest first
    const QStringList& unreadableKeptEdits() const { return unreadableKept_; }  // file names
    // True when the edits are stored; `message` says where they are, or why they were not put back.
    bool putBackKeptEdit(const QString& id, QString* message);
    // Writes the music with these edits as a new .mgproj, as saveRecoveryCopy does.
    Status saveKeptEditCopy(const QString& id, const QString& folder, QString* writtenPath = nullptr);
    bool discardKeptEdit(const QString& id);
    void giveUpUnsavedEdits();                 // "Close anyway (discard)": the file of this window's unsaved edits goes
    bool unsavedEditsKeptAtSessionEnd() const { return keptAtSessionEnd_ && hasPendingEdits(); }  // until the next edit

    // ---- MG-346 startup recovery ----
    // attachWorkspace scans the previous session (read-only, no provider) before it writes the new session-start
    // marker. When the scan needs attention the decider chooses; without a decider the choice is Recover, which only
    // records recovery marks (no destructive default). Export writes the stored version to a new .mgproj (an existing
    // file is never overwritten) and, like Open read-only, then opens the song read-only (nothing written in the song).
    struct RecoveryChoice {
        ws::RecoveryAction action;
        QString exportPath;  // Export only
    };
    using RecoveryDecider = std::function<RecoveryChoice(const ws::RecoveryScan&)>;
    void setRecoveryDecider(RecoveryDecider d) { recoveryDecider_ = std::move(d); }
    // MG-5235: asked before a song file of an older version is upgraded, because older programs can't open the song afterwards.
    // It gets the folder that will hold the copy. True upgrades; false, or no decider, leaves the file as it is and unopened.
    using UpgradeDecider = std::function<bool(const QString& copyFolder)>;
    void setUpgradeDecider(UpgradeDecider d) { upgradeDecider_ = std::move(d); }
    const ws::RecoveryScan* recoveryScan() const;  // the scan of this attach (null in legacy mode or when not scanned)
    // MG-1638: the saved song text as it was before this session (or this switch of branch) wrote anything; null once another
    // version than the one it names is shown, and without a song folder.
    const ws::DraftReopenReport* reopenedDraft() const;
    // MG-1624: what stays only in the song folder when the version shown is written to one file; empty without a song folder.
    QString rescueNoteText() const;
    const QString& recoveryExportNote() const { return recoveryExportNote_; }  // the same for the file Export in the recovery question wrote
    QString recoverySummary() const;               // plain sentences: condition, last approved take, next task, pending proposals
    // MG-3816: the last approved take and what changed since, and one line per changed note. Set before the decider is
    // asked; empty when no recovery question was due.
    const QString& recoveryTakeText() const { return recoveryTake_; }
    const QString& recoveryTakeDetails() const { return recoveryTakeNotes_; }
    const QString& recoveryExportFailure() const { return recoveryExportFailure_; }  // MG-4350: why the chosen Export wrote nothing

    // ---- MG-342 manual edit autosave (attached mode) ----
    // Completed gestures become pending steps stored after the debounce (default 0 = at once, the MG-327 behaviour;
    // the studio window uses 500 ms). Owner decision 2026-12-01, "Separate undo steps": every person edit is its own
    // undo step, even inside the autosave pause; durable saves still batch - each apply()/setComposition() is stored
    // as its own version, all pending steps in order in one store transaction. Undo, redo, approvals, plan compiles,
    // export and revisionToken() store any pending steps first. Errors: ws.autosave.options; doc.ws.no_workspace in
    // legacy mode.
    Status setAutosaveOptions(const ws::AutosaveOptions& options);
    bool hasPendingEdits() const;
    // Stores the pending copy now. False (with lastErrorCode) when the store failed or was refused; the edits then stay
    // in the window (MG-4132).
    bool flushAutosave(QString* error = nullptr);
    // MG-4132 FR-007: the one step every action of the person outside the editor runs before it writes the song (kept
    // candidates, AI verbs and the brief editor, approvals, compare, Run controls Promote, candidate decisions): stores
    // the pending edits; returns why they could not be stored ("" when stored, none pending, or not on a workspace).
    QString storePendingEdits();
    // MG-547 (fix of the MG-545 drag-release measurement): with a debounce > 0 on a writable durable workspace, due
    // edits are stored on the workspace writer thread (own connection); the UI thread only hands the copy over and
    // applies the answer. Actions that need the stored head (undo, approvals, export, token) wait for it. The badge says
    // "Saving..." while a store is in flight and never "Saved" before the commit.
    bool storesOffUiThread() const;
    bool storeInFlight() const;
    // Measurement hook (default true): false keeps every store on the calling thread (the pre-MG-547 behaviour).
    void setOffThreadStoreAllowed(bool allowed);

    // ---- MG-548 memory budget ----
    // The legacy undo history keeps at most budget.undoHistoryBytes of song copies (oldest steps dropped); a song
    // workspace keeps no copies per version (durable history), so the cap does not apply there. Errors: memory.options.
    Status setMemoryBudget(const MemoryBudget& budget);
    const MemoryBudget& memoryBudget() const { return budget_; }
    std::uint64_t historyBytes() const { return history_.bytes(); }  // legacy history, estimated
    // Plain sentence when the cap dropped undo steps ("Undo keeps the last N steps ..."), else empty.
    QString memoryNotice() const;
    // MG-1544: the window's pad and bass guard switch, read by every panel that makes notes. Unset: the setting stored
    // with the song holds (off for a song that never switched it on). True or false: used, and stored with the next song.
    std::optional<bool> padBassGuard() const { return padBassGuard_; }
    void setPadBassGuard(std::optional<bool> on) { padBassGuard_ = on; }
    // Amendment 005: a new song gets the guard unless the person switched it off. newSongGuard: for a song made from
    // nothing; stepGuard: for a plan compiled into the open song, which is new only while it has no note.
    void setGuardNewSongs(bool on) { guardNewSongs_ = on; }
    bool newSongGuard() const { return padBassGuard_.value_or(guardNewSongs_); }
    std::optional<bool> stepGuard() const;
    // One line for every repair of the last plan this document compiled (empty without the guard).
    const std::vector<gen::PadBassRepair>& padBassRepairs() const { return padBassRepairs_; }
    const std::string& tuningKept() const { return tuningKept_; }  // MG-4818: said by the last commitPlan; empty when no tuning was kept
    // MG-4278: the parts of the last plan this document compiled that another engine wrote, or that are silent.
    const std::vector<gen::EngineSwap>& engineSwaps() const { return engineSwaps_; }
    bool retrySave(QString* error = nullptr);
    // Save status badge: attached = the MG-337 tracker view (saved names the stored head); legacy = unsaved/no unsaved
    // changes, never a version.
    ws::SaveBadge saveBadge() const;
    // MG-1835: when this window last stored a version on the branch shown (Unix milliseconds, wall clock): the moment at which
    // the automatic save was confirmed, or the time of a version stored past it (Undo, accept, restore, merge). A failed or
    // running save changes nothing here, nor does another program's version (ruling 584). Empty: nothing on this branch since
    // the opening, or a classic song.
    std::optional<qint64> lastSavedAtMs() const;
    bool savedSinceOpening() const;  // on any branch
    // MG-397: the MG-337 tracker view (attached); legacy: a default (clean) view - legacy mode has no tracker.
    ws::SaveView saveView() const;


    // ---- MG-348 backups (attached workspace only; doc.ws.no_workspace in legacy mode) ----
    // The scheduler is created at attach with the default policy (root <workspace>/backups; scheduled backups off for a
    // read-only opener). An empty root in `policy` means the default. Backups never write the live song.
    Status configureBackups(ws::BackupPolicy policy);
    Result<std::optional<ws::BackupInfo>> tickBackups();  // a scheduled backup when due (the studio calls it every 60 s)
    Result<ws::BackupInfo> backupNow(ws::BackupReason reason, const QString& label);
    std::optional<ws::BackupStatus> backupStatus() const;
    QString backupStatusText() const;  // plain sentence, no paths; empty in legacy mode
    // MG-3813: re-reads the backup folder (number, size, unreadable copies) into backupStatus(); writes nothing.
    Status refreshBackups();
    QString workspaceFolder() const;   // attached only
    int openedSong() const { return song_; }  // MG-4843: counts the songs opened, made or imported in this session; unlike shownSong(),
                                              // the same song opened again gets a new number
    // MG-353: stores pending edits, then writes one verified portable archive of the song to the new file `target`
    // (never over an existing file; transcripts excluded). Errors: doc.ws.no_workspace, ws.archive.*, ws.backup.*.
    Result<ws::ArchiveReport> exportArchive(const QString& target);
    // MG-1629: how large that archive would be and what takes the most room, for people; nothing is written.
    Result<QString> archiveSizeText() const;

    // ---- MG-350 disk failures ----
    // The unresolved save failure of the attached workspace, classified (kind, plain message, action); nullopt otherwise.
    std::optional<ws::DiskFault> saveFault() const;
    // Writes the music shown now (including an unsaved change) as a new .mgproj in `folder` (never the song folder,
    // never over an existing file). Works in both modes; changes nothing in the workspace. Errors: ws.recovery.*.
    Status saveRecoveryCopy(const QString& folder, QString* writtenPath = nullptr);
    bool criticalPersistenceAvailable() const;  // false while a storage failure is unresolved (pauses paid work)
    // MG-4707: why paid work must wait now (owner wording), or nullopt. Nothing attached: nullopt. Attached: a save
    // failure that is not resolved, or a workspace open read-only (an answer could not be stored there, FR-009).
    std::optional<QString> paidWorkPause() const { return paidWorkPauseText(saveNote_->now()); }
    // MG-4707: the same for any thread, also while another song is opened or the window closes.
    class SaveNote {
    public:
        struct Now {
            bool hasFolder = false, readOnly = false, failing = false;
            bool noPermission = false;  // it fails because the folder can't be written
        };
        Now now() const;
        void follow(const ws::SaveTracker* tracker, bool readOnly);  // null: no song folder

    private:
        mutable std::mutex mutex_;
        const ws::SaveTracker* tracker_ = nullptr;
        bool readOnly_ = false;
    };
    std::shared_ptr<const SaveNote> saveNote() const { return saveNote_; }
    static std::optional<QString> paidWorkPauseText(const SaveNote::Now& now);
    bool mayStartPaidWork() const { return !paidWorkPause(); }
    // MG-4707: the save status of the attached workspace (null when not attached); request journals refuse new paid
    // intents while it reports a failure (FR-003), and tests plant a failure through it.
    ws::SaveTracker* saveTracker();
    // Transient previews (drag/resize): shown by comp(), never stored. Attached mode only; no-ops in legacy mode.
    void beginPreview(const Composition& preview);
    void cancelPreview();
    bool previewing() const;

signals:
    void changed();
    void classicMarksChanged();  // MG-4303: the person changed the private marks of a song without a song folder
    void saveStateChanged();  // MG-342: the save badge may have changed
    void projectOpened();     // MG-404: a song workspace was attached or a .mgproj file was opened (legacy)
    // MG-1562: another song took the place of the one shown (new, composed, imported, library; also by undo, redo or an
    // earlier version). Follows changed(). projectOpened() stands for the same when a project is opened.
    void songLoaded();
    void journalLarge(qint64 bytes);  // MG-344: the journal stayed at or above the warning size after maintenance
    void backupStatusChanged();       // MG-348
    // MG-3934: the song folder refused edits that waited, and took them back. Once per refused store; `text` names every edit
    // and the reason. Not for an edit whose refusal goes back to its caller, nor for a failed save (the edits keep waiting).
    // MG-4132: also when Undo took back only the last edit; `text` then names the edits that are still unsaved, too.
    void editsTakenBack(const QString& text);
    void undoRefused(const QString& text);  // the song folder refused the undo or redo itself
    // MG-4350: a song folder was attached through attachWorkspace (any door: a start with the song, a recent song, a New
    // Song way), after the recovery question; once per successful attach, never for a refused or cancelled one.
    void workspaceAttached();

private:
    Composition songForCopy(const Composition& song) const;  // MG-4340: for a file outside the song folder, with the present private marks
    QString studioDataFolder_;
    std::function<std::optional<ws::EarlierSend>()> lastLocalSend_;
    LockWarningConfirm lockWarningConfirm_;  // MG-2213
    OtherSongQuestion otherSongQuestion_;    // MG-4349
    std::optional<bool> padBassGuard_;  // MG-1544
    bool guardNewSongs_ = true;
    std::vector<gen::PadBassRepair> padBassRepairs_;
    std::string tuningKept_;
    OpenWait openWait_;  // MG-4049
    bool opening_ = false;         // MG-4049: an open runs (a second one is refused, doc.open.busy)
    bool upgradedInOpen_ = false;  // MG-4049: this open upgraded the song file; Cancel is no longer offered
    QString promotionNote_;        // MG-4112: the last promotion's unwritten accepted record, said to the person
    std::vector<gen::EngineSwap> engineSwaps_;
    struct WorkspaceLink;
    bool fail(const QString& code, const QString& message, QString* error);
    void ok();
    bool commitEdit(const Composition& next, const QString& label, QString* error);
    bool locksAllow(const Composition& next, QString* error);  // MG-3931
    void takeClassic(Composition c, const QString& label);     // legacy mode: `c` is the song now, one undo step
    SongDamage checkSongFile(const std::string& dbPath, const ws::OpenObserver& observer, bool cancellable = true,
                             bool leaveFolderAsItIs = false) const;  // MG-4049; MG-2278: a declined recovery writes nothing
    Status recheckAfterUpgrade(WorkspaceLink& link, const ws::OpenObserver& observer);  // MG-4049
    static Status oldDamagedRefusal(const SongDamage& damage);                                    // MG-4049
    Status mayUpgrade(const QString& dir) const;                                                  // MG-5235
    Status recordProposalAccepted(const std::string& candidate, const std::string& acceptedRevision);  // MG-4112
    std::optional<Error> damageRefusal() const;                                                   // MG-4049
    Status attachOnce(const QString& dir, const QString& title, bool mayCreate, const ws::OpenObserver& observer);
    Status requireSongIn(const QString& dir);  // MG-4856: ws::requireSong off the window's thread
    Status attachImpl(const QString& dir, const QString& title, bool forceReadOnly, bool mayCreate, const ws::OpenObserver& observer);  // MG-346, MG-550
    Result<bool> askForOtherSong();  // MG-4349: true = the person gave the unsaved changes up
    bool flushPending(QString* error);  // MG-342: stores pending edits before an action that needs the head
    // MG-4132 FR-007: flushPending for everything the person clicks: refused or failed edits stay pending and shown, and `error`
    // names them and the ways out (notSavedWords). Only Undo uses flushPending itself, to take edits out, and load() for the
    // song it just read.
    bool flushKeeping(QString* error);
    QString notSavedWords(const QString& why) const;
    void tellTakenBack(const ws::FlushResult& refused);  // MG-3934
    Status storeSong(const Composition& c, const QString& label);  // MG-3935: loadSong in a song folder
    void stepHistory(bool redo);                         // undo or redo in a song folder
    void takeBackLastEdit(const QString& why);           // MG-4132: Undo as the first click after a version of another writer
    void followUnsavedEdits();    // MG-4370: after each change of the save state
    Status keepUnsavedEdits();    // MG-4370: writes the file now; ok when nothing is unsaved
    void removeUnsavedEditsFile();
    void readKeptEdits(WorkspaceLink& link, const QString& folder);
    void removeStoredKeptEdits();  // those that the newest version holds already
    void armSaveTimer();
    void onSaveTimer();
    void pumpStore();                              // MG-547: hands a due copy to the writer thread
    bool putOffDueSave();  // MG-5402: heldWhileClosing() for edits that are due; they are then in the file of the kept edits
    void startStore(ws::AsyncStoreJob job);
    void onStoreFinished(std::uint64_t ticket);    // queued from the writer thread
    ws::FlushResult settleStore(bool fromFlush);   // waits for the store in flight and applies its answer
    void onCheckpointTimer();  // MG-343
    void startSong();          // MG-1562: what is shown now is a song of its own
    void tellStored();         // the same for edits made here that are stored now
    void tellReadAgain();      // changed() for a version that was read, not made here
    void tellChanged();        // the same, and songLoaded() when the version shown now belongs to another song
    void tellWhenOtherSong();  // MG-1562: after a step to another version: songLoaded() when it belongs to another song

    // MG-4303: the song with every private mark it had, for the views at once; a song folder does the same when it stores it.
    Composition keepingMarks(Composition next) const;
    void rememberMarks();
    void stepClassic(const Composition& stored);  // undo or redo without a song folder
    int highestClassicMark_ = 0;                  // a number of a mark is used once
    struct ClassicMarks;  // of one song without a folder, readable from any thread
    std::map<int, std::shared_ptr<ClassicMarks>> classicMarks_;  // by song_
    Composition comp_;
    UndoHistory history_{200};
    std::optional<std::uint64_t> fileBoundary_;  // MG-4465: history position of a composer session's first approval
    void dropFileAtBoundary(std::uint64_t before);
    QString path_, journalPath_;
    bool dirty_ = false;
    bool offThreadAllowed_ = true;  // MG-547
    MemoryBudget budget_;           // MG-548
    bool journalWritten_ = false;  // MG-345: this window wrote or recovered the legacy recovery journal
    struct JournalClaim;
    std::shared_ptr<JournalClaim> journalClaim_;  // MG-4496 (ruling 511): the journal path in use by this window
    bool journalRestored_ = false;                // MG-4877: the file at journalPath_ is the one the song was restored from
    QString restoredPath_;                        // MG-4877: that file, when it couldn't be written and the window went on beside it
    std::shared_ptr<JournalClaim> restoredClaim_;
    Status autosaveBesideRestored(const Status& refused);
    std::uint64_t legacySeq_ = 1;
    std::string importMark_;  // MG-4036: the current import's mark (memory only)
    // MG-4036 (reader finding 2026-12-22): set while an edit of the song shown is applied (apply, setComposition, an
    // accepted preview, stored candidate or plan: the AI action's own result included); every other change (opening,
    // Undo, Redo, restore, a branch switch, a merge, another program's version) reaches a version that is not an edit.
    bool editing_ = false;
    void markImport(const Composition& imported);
    void followImportMark();
    std::uint64_t displaySeq_ = 0;  // counts changed() emissions; distinguishes successive pending states
    QString lastErrorCode_;
    // MG-1562: which song each version seen in this session belongs to, by a number made from its tracks and notes.
    std::map<std::uint64_t, int> songOf_;
    std::map<std::uint64_t, int> numberOf_;  // MG-4749: see shownSong()
    std::set<int> unsure_;
    int number_ = 0;
    using TrackMarks = std::map<StableId, int>;
    void markTracks(std::uint64_t version, bool fromElsewhere);
    std::map<std::uint64_t, std::shared_ptr<const TrackMarks>> marksOf_;  // by version, with the names of its tracks
    std::shared_ptr<const TrackMarks> trackMarks_ = std::make_shared<TrackMarks>();
    int lastTrackMark_ = 0;
    bool readAgain_ = false;  // the version shown now was read from the history, not made here
    int song_ = 0, songs_ = 0;  // the song shown; how many there were
    bool loadingSong_ = false;  // MG-4044: see otherSongComing()
    std::shared_ptr<ShownMark> shownMark_ = std::make_shared<ShownMark>();
    std::shared_ptr<SaveNote> saveNote_ = std::make_shared<SaveNote>();  // MG-4707
    struct ShowsSong;
    std::map<int, std::shared_ptr<const midi::ImportReport>> importReports_;  // MG-3794: by song number
    std::unique_ptr<WorkspaceLink> ws_;
    std::function<std::int64_t()> saveClock(WorkspaceLink& link);  // MG-1835
    SongDamage damage_;  // MG-4049: the integrity report of the attached song
    RecoveryDecider recoveryDecider_;                 // MG-346
    UpgradeDecider upgradeDecider_;                   // MG-5235
    QString recoveryTake_, recoveryTakeNotes_;        // MG-3816
    QString recoveryExportFailure_;                   // MG-4350
    QString recoveryExportNote_;                      // MG-1624
    std::shared_ptr<const ws::RecoveryScan> scan_;    // MG-346: the last startup scan
    std::shared_ptr<const mg::tl::CarriedSelection> lastCarry_;  // MG-382: selection carried by the last switch
    QElapsedTimer clock_;           // MG-342: monotonic milliseconds for the autosave deadline
    struct KeptFile {
        std::string folder;
        ws::KeptEdit edit;
    };
    std::vector<KeptFile> keptEdits_;    // MG-4370: of earlier sessions
    QStringList unreadableKept_;
    std::optional<KeptFile> unsavedFile_;  // of this session, without the song
    std::uint64_t unsavedFileSeq_ = 0;     // displaySeq_ when it was written
    std::optional<std::uint64_t> givenUpSeq_;
    std::optional<std::string> waitingOn_;  // MG-5402: the stored version that the edits of keepWaitingEdits() follow
    bool keptAtSessionEnd_ = false;
    QString keptSecondFolder_;
    QTimer* keepTimer_ = nullptr;
    bool closing_ = false;  // MG-5402
    qint64 askHeldAgainAt_ = 0;  // on clock_
    QTimer* saveTimer_ = nullptr;
    QTimer* checkpointTimer_ = nullptr;  // MG-343: 1 s wake-up; the scheduler decides due-ness
    QTimer* journalTimer_ = nullptr;     // MG-344: 30 s maintenance request
};

}  // namespace mg::gui
