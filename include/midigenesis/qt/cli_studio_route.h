#pragma once
// MG-3588: the studio's opt-in, announced Claude Code CLI route (owner amendment 2026-12-13, CLAUDE.md: "The studio may
// use Claude Code CLI headless mode as an opt-in backend that is always announced"). It owns the route settings, the
// per-project consent (CLI version + model), the personal call counter, the session's weekly stop and the durable proof
// budget (proof-budget.jsonl), and runs one send at a time through the provider factory's studio_claude_cli entry with
// the MG-1208 provider. Every send is prepared first (the exact outbound text is shown to the person), checked by the
// Qt-free guard (midigenesis/ai/cli_send_guard.h) at Send and again immediately before the program starts, and recorded
// (schema mg.studio_cli_call/1, names and hashes only) in the project's provider folder. The raw reply is kept in that
// folder (never in the workspace database, so never in a portable archive) and never in the repository. Nothing here
// falls back to the API, another provider or offline generation, retries or resends. Never reads Claude Code's stored
// credentials or any variable value.
#include <QDir>
#include <QString>
#include <QStringList>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/ai/claude_cli.h"
#include "midigenesis/ai/cli_send_guard.h"
#include "midigenesis/ai/cli_usage_reader.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/qt/offline_watch.h"

class QSettings;
namespace mg::ws {
class ConsentWithdrawals;
struct ConsentSubject;
}

namespace mg::qt {

// The announcement wherever the connected AI is named (FR-002).
inline constexpr const char* kCliRouteLabel = "Claude Code (subscription)";
// Shown when the program is missing (FR-002 / US1 scenario 4).
inline constexpr const char* kCliNotConnectedText =
    "No AI connected. Connect Claude Code or choose local generation using recognized settings.";

// Which program the route runs. Production: the person's `claude` (found or given in the AI settings, never chosen by
// itself). Tests: the fake claude (fake = true, every response and record a mock; never writes the proof budget).
struct CliProgram {
    QString program;
    QStringList prefixArgs;         // test seam (the fake's runner name)
    std::string cliVersion;         // `claude --version` text, shown and recorded
    bool fake = false;
    mg::ai::EnvMap extraEnv;        // test seam (fake replay settings); never credential-named
    std::function<mg::ai::EnvMap()> environmentSource;  // test seam; default: this process
    QString workRoot;               // parent of the cell folder; empty = the private place of private_work_folder.h (MG-4816)
    mg::ai::CliOptionalSupport support;
    bool helpRead = false;          // MG-3915: `--help` answered (exit 0, some text); support.effort comes from it
    // MG-4116 (lead ruling 2026-12-23): where each help read in full is stored under the program file's SHA-256 and
    // version, so a later unreadable help (read twice) is confirmed by it; empty = claude-help in the user's data folder, MG-4858 (test seam).
    QString helpStoreDir;
    bool helpProbed = false;        // MG-4116: probeHelp ran for this program (confirmProgram runs it when not)
    int questionMs = 20000;         // how long --version and each --help may take (test seam)
    int timeoutMs = 600000;
    // MG-4999 (ruling 359): as long as the wall limit. An answer may come as one piece at its end, and a call that is stopped for its
    // silence has used up the allowance. A test may set less.
    int idleTimeoutMs = 600000;
    int noOutputMs = 300000;  // MG-4999: after this long without output CliSendPreview::onSilence is told; 0 = never
    int maxOutputTokens = 8192;
};

// MG-1303 (CAP-0017 AC-3): what turning the route on allows: the program, its version, the folder and the command line of a send, as it is
// built for the settings of now. The person's texts stand as <rules> (the system prompt) and <text> (standard input). Nothing is started or
// written to make it. `sha256` is the hash of `text`; both are empty while no program was found.
struct CliSetupSummary {
    QString workFolder, program;
    std::string cliVersion;
    std::vector<std::string> args;
    std::string text, sha256;
};

struct CliConsentEntry {
    std::string cliVersion, model, acceptedAt, wordingSha256;
    bool withdrawn = false;
    std::int64_t after = 0;  // MG-4365: the last withdrawal known when it was given; stored only when above 0
};

struct CliRouteState {
    bool chosen = false;                       // opt-in; never set by detection
    QString programPath;                       // the program the person found or gave (empty: the PATH)
    mg::ai::CliRouteSettings settings;         // model, effort, limits, personal cap, proof run
    std::int64_t personalCallsStarted = 0;
    std::string setupSha256, setupAt;          // MG-1303: the summary the person last turned the route on with; stored only when set
    std::map<std::string, CliConsentEntry> consents;  // project id -> consent
};

// One prepared send: what the preview shows. The outbound text is exactly what the program receives (system prompt as
// --system-prompt, user text on standard input).
inline constexpr const char* kCliStoppedBeforeStart = "cli.stopped";  // MG-4805: Stop came before Claude Code was started

struct CliSendPreview {
    std::string projectId;
    QString projectDir;
    std::string verb;                  // e.g. create | ask | section_edit | global_change (free text, recorded)
    std::string system, user;
    mg::ai::SongContent content;       // MG-4338: what the text holds of a song; asked at the preview and again at the send
    std::int64_t bytes = 0;            // system + user
    std::string outboundSha256;        // sha256 of transmittedText()
    std::string model, cliVersion;
    mg::ai::CallsLeft callsLeft;
    mg::ai::ProofRun proofRun = mg::ai::ProofRun::None;
    // Ruling 488: a send for a new song that has no folder yet (the new-song window). Its answer is kept in `projectDir`, so it asks
    // whether saving works and whether that place can be written; any other send wants a song with a folder (ruling 369).
    bool answerKeptBesideSongs = false;
    // MG-4999: called on the send's thread with false when nothing has come for CliProgram::noOutputMs, and with true when output comes
    // after that. It only tells: the call goes on and nothing is sent again.
    std::function<void(bool outputCame)> onSilence;
    std::function<Status()> lastCheck;  // MG-4805: the sender's last look, asked directly before the call is counted and started
    std::string proofRecordProblem;    // MG-4775: why the proof sends left are not known (the record can't be read)
    bool networkModeChosen = true;     // MG-4110: false while the studio has no stored network mode (the send goes online)
    // The transmitted text as one byte string, the form shown in the preview and stored in captured cases: the system
    // prompt, a blank line, then the user text (just the user text when there is no system prompt).
    std::string transmittedText() const { return mg::ai::cliTransmittedText(system, user); }  // MG-3719
};

struct CliSendOutcome {
    mg::ai::GuardDecision decision;    // the last guard decision (allow when the program ran)
    bool started = false;
    std::int64_t callNumber = 0;       // 0 when nothing started
    mg::ai::StructuredResponse response;
    Json callRecord;                   // mg.studio_cli_call/1, null when nothing started
    // MG-1329 FR-012: set for an ok answer of another model than the one asked for; "" = the run named no model. The answer
    // is kept and used; the call record holds model_served and model_pinned.
    std::optional<std::string> servedModel;
    QString replyPath;                 // the raw reply file in the project's provider folder (empty when none)
    bool stoppedWithReply = false;     // MG-4046: the reply was complete when the person stopped the send; it is not used
    std::string keptReply;             // MG-4260: the text of that reply, for showing it only
    QString streamPath;                // MG-4067: the raw stream of a send without a usable reply (empty when none)
    bool callRecordLost = false;       // MG-4774: the send ran, but its line in calls.jsonl could not be written
};

// MG-5228: a Claude Code call that was started and has no end in the records: the studio stopped while it ran, or its record was lost.
struct CliOpenCall {
    std::string startFile;  // the started.jsonl it is in (UTF-8 path)
    std::string id, verb, model, at;
    std::int64_t callNumber = 0;
    bool mock = false;
    bool newSong = false;  // sent for a song that had no folder yet
};
struct CliOpenCalls {
    std::vector<CliOpenCall> calls;  // oldest first
    bool unreadable = false;         // a record can't be read: there may be more
};
// The open calls of the song `projectId` under `dataDir`, and those of songs without a folder. A call that still runs, here or in
// another window, is not among them. Reads only.
CliOpenCalls openCliCalls(const QString& dataDir, const std::string& projectId);
// The person closed the notice that named them: they are not named again. A line that can't be written names a call once more.
void cliCallsTold(const CliOpenCalls& read);
// MG-5354: the calls recorded under `dataDir` for the New song window's own number belong to the song `storedSong` from now on (one line
// with that number, no title and no path). Nothing is written when that window called nothing. False: the line couldn't be written.
bool cliCallsStoredAs(const QString& dataDir, const std::string& projectId, const std::string& storedSong);
// The notice (its first line is the title); empty when there is nothing to show. `onlyOnce`: the window notes that they were told.
std::string cliOpenCallsText(const CliOpenCalls& read, bool onlyOnce);

class CliStudioRoute {
public:
    // settingsFile: the route state (JSON). dataDir: the per-user studio data folder holding proof-budget.jsonl.
    CliStudioRoute(QString settingsFile, QString dataDir);
    ~CliStudioRoute();

    Status load();  // a file that was never there is the default state (not chosen); one that is gone is a problem (MG-4833)
    // MG-4833: the person's decision to go on without the old settings: it is recorded beside the file, an unreadable file is kept
    // under another name, and default settings are saved (Claude Code off, no cap, 0 calls). Nothing is replaced when the file can be
    // read after all (cli.settings.read_again).
    Status startNewSettings();
    // MG-4793: why the settings file cannot be read (cli.settings.unreadable: a newer version wrote it, damaged, cannot be opened, a
    // value that is not allowed; MG-4833: gone, although other records show that it was there). While it is set the route is off, choose(true), setSettings, recordConsent and the sends are refused
    // with it, and nothing writes the file. Each of these actions reads the file again first, so a repaired file counts at once. A send
    // reads it again right before the start and counts from there; the stored count of calls never goes down.
    const std::optional<Error>& settingsProblem() const { return problem_; }
    // Chosen, or perhaps chosen: the file cannot be read and does not say "off". Then no other AI takes its place (no silent switch).
    bool chosenOrUnknown() const { return state_.chosen || (problem_ && !problemSaysOff_); }
    Status save() const;
    const CliRouteState& state() const { return state_; }
    QString proofBudgetFile() const;
    QString proofCountFile() const;  // MG-4775: beside the settings; empty without a settings file
    QString settingsFile() const { return settingsFile_; }

    // ---- choice and settings (the AI settings) ----
    Status choose(bool on);                                 // the person's own choice; saved. The window turns the route on with turnOn
    CliSetupSummary setupSummary() const;                   // MG-1303
    // MG-1303: turns the route on when `shownSha256` is the summary of now; it is saved with the time and logged. Otherwise
    // cli.route.setup_not_shown and nothing changes. A route that is on already stays on, also without a stored summary.
    Status turnOn(const std::string& shownSha256);
    Status setSettings(const mg::ai::CliRouteSettings& s);  // validated (cli.settings.*); cap changes are logged; saved
    QStringList settingsLog() const { return settingsLog_; }
    // nullopt: not installed / not found, or `whyNone` says why it could not be asked (MG-4816); path saved.
    void setProgram(std::optional<CliProgram> p, std::string whyNone = {});
    // Looks for the program (the given path, else `claude` on the PATH) and asks it for its version only (`--version`:
    // no prompt, nothing sent to a model). nullopt when it is missing or does not answer.
    static std::optional<CliProgram> findProgram(const QString& givenPath);
    // MG-4816: the same, with the reason. cli.private_folder: it was found, but not started, because no private working folder
    // could be made; cli.not_connected: every other reason (kCliNotConnectedText).
    static Result<CliProgram> lookForProgram(const QString& givenPath);
    // MG-3915: asks the program for its option listing (`--help`: a local listing, no prompt, nothing sent to a model),
    // under the same live-call refusal and time limits as the version probe, and fills support.effort and
    // support.effortLevels and helpRead. support.maxTurns is left as it is. Returns helpRead.
    static bool probeHelp(CliProgram& prog);
    // MG-4116: the one check before Claude Code is used, for every caller (the studio's prepare and send, and the song
    // factory's qt::makeCheckedFactoryCliRoute on the command line and on both studio pages). It gives a refusal, or nothing
    // when every flag a call passes is confirmed by the help of exactly the program file that will be started:
    //   - not asked yet: asks for the help;
    //   - the file changed (path, size and time first, then its SHA-256), or a launcher script answers with another version:
    //     asks for the version and the help again and puts both into `prog`;
    //   - the help could not be read before: asks again.
    // Codes: cli.flags_missing (names the flags), cli.binary_unreadable, cli.version_unreadable, provider.live_refused.
    // Starts --version and --help only: no prompt, nothing sent to a model. May wait for them: at most 4 * questionMs.
    static std::optional<Error> confirmProgram(CliProgram& prog, bool usesTools);
    // When the route is chosen and has no program yet: findProgram(saved path). Never chooses the route.
    bool ensureProgram();
    const std::optional<CliProgram>& program() const { return program_; }
    bool connected() const { return state_.chosen && program_.has_value(); }
    // MG-4104, MG-4279: the studio's stored network mode. The check says whether it is Offline or "Local only"; both keep
    // Claude Code from running. Unset (the command line and tests without a studio): not checked; a studio with no stored mode
    // holds nothing back: the old route.
    void setOfflineCheck(NetworkCheck check) { offline_ = std::move(check); }
    const NetworkCheck& offlineCheck() const { return offline_; }
    NetworkHold networkHold() const { return offline_ ? offline_() : NetworkHold(); }
    // MG-4110: answers false while the studio has no stored network mode; unset counts as chosen (no note).
    void setModeChosenCheck(std::function<bool()> chosen) { modeChosen_ = std::move(chosen); }
    // "Claude Code (subscription) <version>" when chosen and connected; the not-connected text when chosen without a
    // program; empty when not chosen; the settings problem while there is one (MG-4793).
    QString announcement() const;

    // ---- consent (per project, CLI version + model; FR-003, FR-015; MG-4374: a changed wording asks again) ----
    // MG-4398: the end of consentWording, as the owner approved it on 2026-12-23.
    static constexpr const char* kAnswersKeptText =
        "MidiGenesis stores each answer as readable text in its own data folder on this computer; it stays there when you delete "
        "the song. The song itself can also contain parts of an answer, such as the chart, even before you accept them.";
    static QString consentWording(const QString& cliVersion, const QString& model);
    // MG-4365: the shared consent file (consent-store.json) whose record of withdrawals this route obeys. Default: beside its
    // own settings file. The studio sets its window's consent place.
    void setConsentPlace(std::filesystem::path consentStoreFile);
    const std::filesystem::path& consentPlace() const { return consentPlace_; }
    // For the current program version, model and consentWording, and nothing took it back since. The record of withdrawals is
    // read at every call. When this window's own entry no longer counts, the song's entry in the file is looked at: another
    // window may have asked anew.
    bool hasConsent(const std::string& projectId) const;
    Status recordConsent(const std::string& projectId);   // after the person accepted the wording; saved
    // MG-4440: the song `from` of the New song window was stored as the song `to`: its consent becomes that of `to`, unchanged, and `from`
    // has none any more. A consent that was taken back isn't moved. When it can't be read or saved, neither song has one: both ask.
    Status moveConsent(const std::string& from, const std::string& to);
    // MG-4365: `stored` is the entry in the record of withdrawals (for every song and batch over Claude Code), `cleared` the old
    // entries of the settings file. withdrawAllConsent() gives the first error of the two.
    struct ConsentWithdrawal {
        Status stored = okStatus();
        Status cleared = okStatus();
        bool hadConsent = false;
        bool stopped = false;  // MG-4353: a running send was ended (stopForWithdrawal)
    };
    ConsentWithdrawal withdrawConsents();
    // MG-4353: after a withdrawal of everything that somebody else put into the record ("Revoke all"): the old entries of the
    // settings file, and the running send. `cleared` and `stopped` are set.
    ConsentWithdrawal obeyWithdrawal();
    Status withdrawAllConsent();                          // one action in the AI settings; saved
    // The songs whose stored consent nothing took back.
    int countConsents() const;

    // ---- sends ----
    // Refuses route.not_chosen, cli.not_connected, what confirmProgram refuses (MG-4116), cli.request_too_large (before the
    // preview). Not const: a program updated since the last look is asked again and its new version is kept.
    Result<CliSendPreview> prepare(const std::string& projectId, const QString& projectDir, const std::string& verb,
                                   const std::string& system, const std::string& user, const mg::ai::SongContent& content);
    // The guard at the time of the check (Send pressed). Reads the proof budget; starts nothing.
    mg::ai::GuardDecision check(const CliSendPreview& p, const std::optional<mg::ai::UsageReading>& reading) const;
    // Send: the guard again; on allow, the provider through the factory (studio_claude_cli), whose last step before the
    // start runs the guard a third time and writes the proof budget row. One attempt; never resent. Blocking: run it off
    // the GUI thread; cancel() may be called from another thread.
    CliSendOutcome send(const CliSendPreview& p, const std::optional<mg::ai::UsageReading>& reading);
    void cancel();
    // MG-4805: cancel() counts from here on. The window calls it when the person presses Send; a Stop between that press and the start
    // of Claude Code then refuses with kCliStoppedBeforeStart: nothing is started or counted.
    void forgetStop() { stopAsked_ = false; }
    // MG-4227, MG-4279: Offline or "Local only" (`by`) ends the running send. A complete answer that arrived is kept as the
    // result (cancel(), the person's own Stop, leaves it unused); otherwise the send reports net.offline or net.local_only and
    // that it may be charged. send() calls it itself when the check says so while Claude Code runs; the Models panel at once.
    void stopForOffline(NetworkHold by);
    // MG-4353: the person took the consent back in this window: the running send ends in the same way, with its own reason
    // (consent.revoked). False: none was running.
    bool stopForWithdrawal();
    bool sending() const { return sending_.load(); }
    // MG-4707 FR-004: true after a call record could not be written to calls.jsonl, until a later write of it succeeds
    // (tried again at the next send); send refuses with persistence.paused meanwhile (and while the studio's paid-work
    // check says the song cannot be saved).
    bool callRecordFailed() const { return recordFailed_.load(); }
    // MG-5228: writes the kept call record now; its file when that still fails (empty while another thread is writing it), else nothing.
    std::optional<QString> saveKeptRecord(std::chrono::milliseconds wait);

    // ---- MG-3662: automatic usage reader ----
    // Runs Claude Code's own usage report (exactly `-p /usage`, MG-3908; the route's child environment,
    // closed input, stopped at kUsageReadTimeoutSeconds) and returns the two figures as a reading (source
    // "claude /usage"). Refuses cli.usage.api_key_set before starting when an API-key variable is set; any other failure
    // is cli.usage.reader_failed with a plain reason, or cli.usage.reader_model_reply_suspected (MG-3908: model-like text,
    // logged with possible_send; never retried). Each attempt appends one line to usageLogFile(); a line that cannot
    // be written is cli.usage.log_unwritable. The report text is never kept. Blocking: call it on the person's action.
    // MG-4439: when a person sets `*stop`, the reading ends (a running program within about 250 ms) with cli.usage.read_stopped; it is
    // logged, and it is no failed reading of the login. One reading at a time per route; a second caller waits for the first.
    // MG-4858: `pastLimit`: the person asked to read past a refused limit, so figures from before this call are not used while it holds.
    // `fullNotBefore`: see readUsageFull().
    Result<mg::ai::UsageReading> readUsage(std::optional<std::int64_t> delivered = std::nullopt, const std::atomic<bool>* stop = nullptr,
                                           bool pastLimit = false, std::optional<std::int64_t> fullNotBefore = std::nullopt);
    // MG-4573 (ruling 356): readUsage() for one reading in which a shared reading without a five-hour figure, or one read
    // before `notBefore` (seconds), counts as none, so a usage report is started (the factory's full reading).
    Result<mg::ai::UsageReading> readUsageFull(std::int64_t notBefore);
    QString usageLogFile() const;  // <dataDir>/usage-log.jsonl
    void setUsageReadTimeoutMs(int ms) { usageTimeoutMs_ = ms; }  // test seam
    // MG-3773: the factory reader keeps the masked text of a report that cannot be read (exit 0) as
    // <dataDir>/usage-raw-<at>.txt, named in its usage-log line (`raw_file`); off by default (the studio keeps none).
    // lastUsageRawFile() is that file's name after a readUsage() that kept one, else empty. Reads of the report on one
    // machine take turns (a lock file in the temporary folder, waited for up to 120 s).
    void setKeepRawUsageReport(bool keep) { keepRawUsage_ = keep; }
    std::string lastUsageRawFile() const { return lastUsageRawFile_; }
    // MG-3910: after a readUsage() that gave no reading because of the folder limit (MG-4108), when the next read can start; else 0.
    std::int64_t nextUsageReadDue() const { return nextUsageReadDue_; }
    // MG-3929: runs of one login share the newest valid reading (ai::SharedUsage) in <share folder>/
    // midigenesis-claude-usage-state-v4-<login hash>.json (MG-4198: one file per login; the MG-4108 file
    // midigenesis-claude-usage-shared-v3.json is taken over once by the login it names), beside the turn lock; readUsage() uses it while it is at most 300 s from
    // its source time, and holds every run from a new read for 60 s after a report without figures.
    // shareReplyReading() takes a finished reply's rate-limit event as the after-send reading and writes it to the
    // shared file (no /usage read); nullopt when the reply has no usable event. The folder lies in the user's own
    // data (MG-4858) unless set (test seam). A write that still fails after 2 s of retries is logged, and the shared file is removed
    // or marked untrusted (<file>.invalid, honoured for 300 s), so no lane sends on the older reading it holds.
    std::optional<mg::ai::UsageReading> shareReplyReading(const std::string& rawStream);
    // MG-4858 (ruling 332): only the limits that refused this reply go into the login's record (a batch without the usage reader).
    void keepRefusedLimits(const std::string& rawStream);
    // MG-3929 amendment 001: the login's stored hold, looked at before every studio send whatever the source of the
    // figures (no usage read starts): cli.usage.extra_usage for 24 h after extra usage was reported, or the unreadable-state
    // refusal when the file cannot be read. MG-4858: a record of an earlier version in the temporary folder is taken over first;
    // cli.usage.state_missing when the login's record was lost, until a reading succeeds. nullopt: no hold.
    std::optional<Error> storedUsageHold() const;
    // MG-4858: the last look before a paid start, for every way to start Claude Code (the send window, the factory on the command line,
    // the Run page, the Ask view): the stored hold once more, then, under the write lock, the used mark and the record. A refusal starts nothing.
    std::optional<Error> recordStart() const;
    // MG-4858: the folder of the usage holds: in the user's own data (`dataRoot`; "" when the system names none), and the temporary folder
    // only while no live call is allowed.
    static QString usageHoldsFolder(bool liveCallsAllowed, const QString& dataRoot);
    void setUsageShareFolder(const QString& dir) { shareDir_ = dir; }
    // MG-5236: called once per readUsage() that has waited 5 s for another usage reading of this computer, with one line that says so.
    void setUsageWaitNote(std::function<void(const std::string&)> f) { usageWaitNote_ = std::move(f); }
    void setOldUsageFolder(const QString& dir) { oldShareDir_ = dir; }  // test seam (MG-4858), beside setUsageShareFolder only
    // Test seam (MG-3908 FR-003): the environment whose API-key variable names are checked when no program is found;
    // default: this process. Names only; no value is read.
    void setNoProgramEnvironmentSource(std::function<mg::ai::EnvMap()> f) { noProgramEnv_ = std::move(f); }
    void setUsageFailureHoldSeconds(int s) { holdSeconds_ = s; }  // test seam (default kUsageFailureHoldSeconds)
    // MG-3929: takes the login's failed-read number now as this run's start (readUsage() does so at its first look);
    // a run is charged one try for each failed read of the login after it.
    void beginUsageRun();
    // MG-4108: `midigenesis_ws factory usage --clear-suspected`: removes the folder stop that a suspected model reply set
    // for this login (its share folder and settings folder); the failure count stays; nothing is started or sent.
    Result<bool> clearSuspectedStop();
    QString usageShareFolder() const;

    bool sessionStopped() const { return sessionStopped_; }
    std::optional<std::int64_t> lastSendStartedAt() const { return lastSendStartedAt_; }
    // Test seams.
    void setClock(std::function<std::int64_t()> clock) { clock_ = std::move(clock); }
    std::int64_t clockNow() const { return now(); }  // the time the guard goes by
    int programStarts() const { return programStarts_; }  // starts allowed by the last check (this route object)
    // Lines of the project's refusal log (refusals: code, auth mode, variable names only).
    static QString providerFolder(const QString& projectDir);  // <projectDir>/provider/claude-cli

    // A send the person pressed that the guard refused (the send preview's Send): the refusal is written to
    // <project>/provider/claude-cli/refusals.jsonl and a weekly stop holds for the session, as in send(). Nothing starts.
    void recordRefusal(const CliSendPreview& p, const mg::ai::GuardDecision& d);

private:
    struct Stored {
        CliRouteState state;
        QStringList log;
        bool saysOff = false;  // of an unreadable file of this version: its text still holds "chosen": false
        bool missing = false;
    };
    std::optional<Error> readStored(Stored& out) const;
    std::optional<Error> storedNow(Stored& out) const;  // the file as it is now, or this window's settings when there is none
    bool usedBefore() const;  // MG-4833: other records, or this window, show that there was a settings file
    Status write(const CliRouteState& state, const QStringList& settingsLog) const;
    std::int64_t now() const;
    mg::ws::ConsentWithdrawals& withdrawals() const;
    static mg::ws::ConsentSubject subjectOf(const std::string& projectId);
    CliRouteState stateNow() const;
    static std::int64_t highestNote(const CliRouteState& state);
    bool stillStands(const CliRouteState& state, const std::string& projectId, const CliConsentEntry& c) const;
    Status clearConsents();
    mg::ai::SendFacts facts(const CliRouteState& state, const CliSendPreview& p, const std::optional<mg::ai::UsageReading>& reading,
                            const std::vector<std::string>& args, const std::vector<std::string>& apiKeyNames) const;
    void applyDecision(const mg::ai::GuardDecision& d);
    void logShareWriteFailure(const std::string& error, std::int64_t at) const;  // MG-3929
    void logReadStart(const std::optional<mg::ai::SharedUsage>& seen, const std::string& reason) const;  // MG-3929, MG-4108
    void logRefusal(const CliSendPreview& p, const mg::ai::GuardDecision& d, const std::string& authMode,
                    const std::vector<std::string>& names) const;

    QString settingsFile_, dataDir_;
    std::filesystem::path consentPlace_;
    CliRouteState state_;
    std::optional<CliProgram> program_;
    std::string whyNoProgram_ = kCliNotConnectedText;  // shown while program_ is empty
    QStringList settingsLog_;
    std::optional<Error> problem_;  // MG-4793; set on the window's thread only
    mutable std::atomic<bool> seen_{false};  // MG-4833: this route has seen or written the settings file
    mutable std::mutex stateMutex_;  // MG-4793: a send reads state_ and problem_, and counts, beside the window's thread
    mutable std::mutex endedMutex_;
    std::set<std::string> ended_;    // MG-4440: songs whose consent was moved away, whatever the file still says; a new yes ends it
    bool problemSaysOff_ = false;
    bool shownIsOld_ = false;        // MG-4793: the settings page may still show values from while the file could not be read
    bool sessionStopped_ = false;
    std::optional<std::int64_t> lastSendStartedAt_;
    std::function<std::int64_t()> clock_;
    int programStarts_ = 0;
    int usageTimeoutMs_ = static_cast<int>(mg::ai::kUsageReadTimeoutSeconds) * 1000;  // MG-3929
    QString shareDir_;                   // MG-3929 (empty: the user's own data, MG-4858)
    QString oldShareDir_;                // MG-4858
    std::function<void(const std::string&)> usageWaitNote_;  // MG-5236
    int holdSeconds_ = static_cast<int>(mg::ai::kUsageFailureHoldSeconds);  // MG-3929
    // MG-3929: the login's failed-read number this route is charged up to (-1: not begun; set at its first look).
    std::int64_t chargedFailures_ = -1;
    static int nextLaneId();
    int laneId_ = nextLaneId();  // MG-3929: names this route in the share folder's start log
    std::string usageLoginKeyNow() const;
    QString usageStatePath() const;                     // MG-4198: <share folder>/midigenesis-claude-usage-state-v4-<hash>.json
    std::optional<Error> prepareUsageState() const;     // MG-4858: takeOverOldUsage, then prepareOwnState
    std::optional<Error> prepareOwnState() const;       // MG-4198: takeover of the v3 file; refusal for an unreadable state
    // ---- MG-4858: the record outlives the temporary folder, and a lost one is not "no hold" ----
    QString oldUsageFolder() const;                     // where earlier versions kept it: the temporary folder ("": none)
    // Takes that record and its notes over when they are new to this folder; of each field the stricter value counts.
    // A refusal when it cannot be read or stored.
    std::optional<Error> takeOverOldUsage() const;
    std::optional<Error> takeOver(const QString& from, const std::string& fromKey) const;  // one place and one key of it
    std::string loginFolderNamed() const;  // MG-4944: CLAUDE_CONFIG_DIR as the program would get it
    bool makeShareFolder() const;
    QString usedMark() const;                           // beside the share folder: this login had a record
    bool noteUsed() const;                              // false: it could not be written
    mg::Error unreadableState(const QString& file, const std::string& why) const;  // notes the login as used: removing the file is not "no hold"
    bool loginUsedBefore() const;                       // any sign of earlier calls of this login; true when it can't be told
    mg::ai::SharedUsage newRecord() const;              // readAnew when loginUsedBefore()
    Error lostRecord() const;
    std::optional<Error> holdInRecord() const;          // storedUsageHold without the takeover
    // Limits of a reply are kept in this program first, so one that cannot be written holds its next send too. True: there are some.
    bool rememberRefusedLimits(const std::string& rawStream) const;
    void storeRefusedLimits();
    std::optional<Error> testFolderRefusal() const;
    bool usageSharing() const;
    bool keepRawUsage_ = false;          // MG-3773
    std::string lastUsageRawFile_;       // MG-3773
    std::int64_t nextUsageReadDue_ = 0;  // MG-3910
    std::timed_mutex usageReads_;        // MG-4439: held while a reading runs
    std::function<mg::ai::EnvMap()> noProgramEnv_;  // test seam, see setNoProgramEnvironmentSource
    std::optional<Error> selfStop_;      // MG-4108: this run stopped its own reads (its folder stop could not be written)
    std::atomic<bool> sending_{false};
    std::atomic<bool> recordFailed_{false};  // MG-4707 FR-004
    std::timed_mutex recordMutex_;            // MG-5228: the two below; the window saves the record too
    QString pendingRecordFile_;               // MG-4707: the call record not written yet, tried again before the next send
    std::string pendingRecord_;
    std::atomic<NetworkHold::Reason> stoppedBy_{NetworkHold::None};  // MG-4227: the mode that stopped the running send
    std::atomic<bool> stoppedByWithdrawal_{false};                   // MG-4353
    std::mutex m_;
    std::shared_ptr<mg::ai::ModelProvider> current_;
    std::atomic<bool> stopAsked_{false};  // MG-4805: cancel() since the last send ended or forgetStop()
    NetworkCheck offline_;  // MG-4104
    std::function<bool()> modeChosen_;  // MG-4110
};

// MG-4104, MG-4279: the refusal while the network mode keeps Claude Code from running: net.offline, or net.local_only as for
// every other remote provider; nothing prepared and no program started; the message says which mode allows it. Empty when
// `check` is unset or holds nothing back.
std::optional<Error> offlineRefusal(const NetworkCheck& check);
// MG-4944: the text that names a Claude Code login: the real path of its settings folder, one for every spelling; empty for the default
// folder. `named` is CLAUDE_CONFIG_DIR (empty: not set).
QString claudeLoginFolder(const QString& named, const QString& home = QDir::homePath());
// The login keys that earlier versions made from the text itself, for the spellings that can be told from `named`; not the key of today.
std::vector<std::string> usageEarlierLoginKeys(const QString& named, const QString& home = QDir::homePath());
// MG-4104, MG-4279, MG-4379: what the stored network mode says about Claude Code. Offline and Local only hold it back, and so
// does a mode that is lost or cannot be read. Only a window whose person never chose a mode keeps the old route (MG-4110).
NetworkHold networkHoldFrom(QSettings& s);
// MG-4227, MG-4279: the failure of a call that Offline or "Local only" (`by`) stopped before its whole answer came. `started`:
// Claude Code had started, so the call may be charged (one text for the factory's calls and the single sends).
mg::ai::ProviderFailure offlineStopped(bool started, NetworkHold by);

// MG-4707, ruling 488: why a Claude Code send must wait now (nothing is sent), or nothing. Any thread.
std::optional<Error> cliAnswerHold(const QString& projectDir, bool answerKeptBesideSongs);
// MG-4373: saves what call `callNumber` brought as a new file replies/call-N<ending> below `folder` and returns its path, "" when
// it could not be saved. A file that is there is never replaced or renamed: the number comes from the user's settings and the
// files lie in the song's folder below the data folder, so a number can come again (lost settings, two studio programs). The name is then call-N-2,
// call-N-3 and so on.
QString keepNewCallFile(const QString& folder, std::int64_t callNumber, const QString& ending, const std::string& bytes);

// The call record of one started attempt (schema mg.studio_cli_call/1, data-model.md). Names and hashes only.
Json studioCliCallRecord(const CliSendPreview& p, std::int64_t callNumber, const mg::ai::UsageReading& reading,
                         const Json& cellRecord, const std::string& replySha256, const std::string& failureCode,
                         const std::string& effort, std::int64_t startedAt);

}  // namespace mg::qt
