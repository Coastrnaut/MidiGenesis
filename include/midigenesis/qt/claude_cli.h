#pragma once
// Claude Code CLI experiment backend, service-layer part (MG-1206 invoker). Starts `claude -p` as one bounded child
// process per cell: the command line and child environment come from the Qt-free builders in
// midigenesis/ai/claude_cli.h; the child runs in a new empty cell folder outside any git repository, gets the prompt on
// standard input, and is stopped (own PID only) on a wall-clock limit, an idle limit, an output size limit or a cancel.
// Owner rulings 2026-12-11 ~17:40 EST via the PM: only experiment lanes started with --backend cli use this (Q2); no
// dollar cap, turn and time caps per cell (Q3); Claude Code's stored credentials are never read, copied or logged (Q6);
// transcripts only to a caller-given run folder under out/, hashes recorded (Q7). Tests run the fake claude only.
#include <QString>
#include <QStringList>
#include <atomic>
#include <functional>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/ai/claude_cli.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/qt/netpolicy.h"

namespace mg::qt {

struct ClaudeCliConfig {
    std::string cliVersion;           // MG-1209: `claude --version` text from the lane (recorded, never run here)
    QString program;                  // the claude executable (or the fake's test runner)
    QStringList programPrefixArgs;    // test seam: e.g. {"fake_claude_cli"} for `mg_core_tests fake_claude_cli ...`
    QString workRoot;                 // parent of the cell folder; empty = the private place of private_work_folder.h (MG-4816)
    int timeoutMs = 600000;           // wall clock per run
    int idleTimeoutMs = 120000;       // no output for this long stops the run
    // MG-3668: when true, a stop (time limit, idle limit, output limit, cancel) ends the child and every process it
    // started: on Windows the child joins a job object right after its start (kill on close); on Linux and macOS it
    // starts in its own process group, ended as a group. False keeps the MG-1206 behaviour (own child only).
    bool endProcessTree = false;
    // MG-3912: end the run (as a stop does, end `continued`, code cli.continued) as soon as Claude Code writes a user message
    // by itself (it continues a reply that reached the output limit). Set by the factory route only.
    bool endAtContinuation = false;
    std::function<void(int number)> onContinuation;  // MG-3930: called when such a message is read, with its number from 1
    // MG-4200: > 0: when standard output has brought nothing for this long since the start, onNoOutput(false) is called once, and
    // onNoOutput(true) once when output comes after that. It only tells: the run goes on as before.
    int noOutputMs = 0;
    std::function<void(bool outputCame)> onNoOutput;
    // MG-4999: the time counts from the last output, not only from the start, and each such silence is told. Claude Code writes its
    // first line at once and may then be silent until its whole answer is there.
    bool everySilence = false;
    int maxOutputTokens = 0;          // > 0: CLAUDE_CODE_MAX_OUTPUT_TOKENS
    mg::ai::EnvMap extraEnv;          // added to the child unless credential-named or an isolation name
    QString transcriptDir;            // Q7: when set, the raw output is saved here while it arrives (a run folder under out/)
    QString transcriptName;           // file name inside transcriptDir (default "cli-stream.jsonl")
    std::function<mg::ai::EnvMap()> environmentSource;  // test seam: the parent environment (default: this process)
    // MG-3588: called once immediately before the program is started (after the argument checks, the auth preflight and
    // the cell folder). A failure of any kind but None refuses the run and nothing is started. The studio route re-runs
    // its send guard here and writes the proof budget row (FR-005, FR-018).
    std::function<mg::ai::ProviderFailure(const std::vector<std::string>& args, const std::string& authMode)> beforeStart;
    // MG-3592 SC-003: called with the exact bytes about to reach the program (the --system-prompt value, a blank line,
    // then standard input; standard input alone without a system prompt), before beforeStart. A failure refuses the run.
    std::function<mg::ai::ProviderFailure(const std::string& transmitted)> checkTransmitted;
    // MG-4574 test seam: appended to the built command line (the factory sets it only for its fake program).
    std::vector<std::string> testExtraArgs;
    // MG-4698 test seam (the factory sets it only for its fake program): 0 none, 1 the job step reports failure while the
    // program runs, 2 the runner first waits up to 5 s for the program to end by itself, then the job step reports failure.
    int testJobFail = 0;
};

enum class CliRunEnd { Exited, Timeout, IdleTimeout, Cancelled, OutputTooLarge, StartFailed, Refused, Continued };
std::string cliRunEndName(CliRunEnd e);  // exited | timeout | idle_timeout | cancelled | output_too_large | start_failed | refused | continued

struct CliRunResult {
    bool started = false;
    int exitCode = -1;
    CliRunEnd end = CliRunEnd::Refused;
    mg::ai::ProviderFailure failure;      // kind None when the child exited by itself
    std::string out;                      // everything the child wrote to standard output
    qint64 elapsedMs = 0;
    std::vector<std::string> args;        // the command line after the program name (prefix arguments excluded)
    std::vector<std::string> envNames;    // names of the child's variables (never values)
    std::vector<std::string> repeatNotPassed;  // MG-4369: reserved repeat variables of the parent or extra not passed (names)
    QString cellFolder;                   // removed after the run
    std::string maxTurnsControl;          // passed | not_controlled_by_cli | not_requested
    std::string effortControl;
    std::string stdoutSha256;             // of `out`
    QString transcriptPath;               // empty unless saved
    std::string transcriptSha256;
    // MG-1209: the auth preflight (run after the argument checks, before the cell folder and the start)
    std::string authMode;                 // "subscription (no API-key variables set)" when it passed
    std::string binarySha256;             // SHA-256 of the program file
    std::string preflightLog;             // the preflight log line (names only, never values)
};

// MG-1209: SHA-256 (lowercase hex) of a program file, cached by absolute path, size and modification time; empty when
// the file cannot be read.
std::string cliBinarySha256(const QString& program);
// MG-3774: true when the program file (found as cliBinarySha256 finds it) carries the planted stand-in marker
// (mg::ai::plantedStandInMarker; only the test runners do). Cached by path, size and time.
bool cliProgramIsPlantedStandIn(const QString& program);
// MG-3774: the live-call guard of a Claude Code program start: with MG_NO_LIVE_CALLS=1 and a program that is not a
// planted stand-in, the refusal (provider.live_refused, one stderr line); otherwise nullopt.
std::optional<mg::Error> cliLiveCallRefusal(const QString& program);
// MG-5149: true when no file is at `program` (links resolved; a folder counts as present). Checked before the live-call
// guard, so a program that is gone for a moment (an update) is reported as unreadable, never as a live-call refusal.
bool cliProgramMissing(const QString& program);
inline constexpr const char* kCliProgramMissingText =
    "the Claude Code program wasn't found; it may be updating. Nothing was started. Try again in a moment, or choose the program again";

inline constexpr qint64 kCliMaxOutputBytes = qint64{64} << 20;

// The process environment as a name -> value map (used as the default environmentSource).
mg::ai::EnvMap processEnvironmentMap();

// One bounded run. `cancel` may be null; it is polled every 50 ms. Never throws; the child is stopped before return.
CliRunResult runClaudeCli(const ClaudeCliConfig& cfg, const mg::ai::CliInvocation& inv, const std::string& stdinText,
                          const std::atomic<bool>* cancel = nullptr);
// MG-4279: how many such runs of this process have started Claude Code and not ended yet (a send, a factory song).
int claudeCliRunsNow();

// ---------------- MG-1208: the CLI model provider ----------------

// Configuration of one CLI provider (spec 1208 data-model.md). Built only by experiment lanes started with
// --backend cli, through the provider factory's experiment_cli entry point (owner Q2).
struct ClaudeCodeCliConfig {
    ClaudeCliConfig run;                  // MG-1206 run settings (program, limits, transcript folder)
    QString model;                        // pinned full id, claude-...
    int maxTokens = 4096;                 // > 0: passed as CLAUDE_CODE_MAX_OUTPUT_TOKENS
    int maxTurns = 0;                     // per-cell turn cap (owner Q3); 0 = none
    QString effort;                       // "" or low | medium | high | xhigh | max
    mg::ai::CliOptionalSupport support;   // from the MG-1205 flag report
    ConsentCheck consent;                 // empty or false -> consent.required, nothing started
    bool fake = false;                    // the fake claude: every response and record is a mock
    // MG-1329 FR-012: an answer from another model than `model` is kept as an ok answer (lastStreamModel() names the model
    // that wrote it) instead of failing with cli.model_swap. The studio sets it; experiments and the factory do not.
    bool keepOtherModel = false;
    std::string authMode;                 // MG-1209 preflight label, e.g. "subscription (no API-key variables set)"
    std::string cliVersion;               // `claude --version` text, recorded per cell (owner Q5)
    std::string binarySha256;             // SHA-256 of the claude executable (MG-1209)
    // MG-3909: the factory CLI route only: `model` may be the alias opus, sonnet or haiku; the stream must then answer
    // with one model of that family. Every other caller keeps the full-id rule.
    bool allowModelAlias = false;
};

class ClaudeCodeCliProvider : public mg::ai::ModelProvider {
public:
    explicit ClaudeCodeCliProvider(ClaudeCodeCliConfig cfg);
    std::string name() const override { return "claude-code-cli"; }
    bool isMock() const override { return cfg_.fake; }
    mg::ai::ProviderCapabilities capabilities() const override;
    // Single-turn only; checks shape, model, consent and a pending cancel before starting (spec 1208 FR-013); one bounded
    // run; never retries or resends. Never throws.
    mg::ai::StructuredResponse send(const mg::ai::StructuredRequest& req) override;
    // The person's own Cancel: a complete reply that arrived is saved and left unused (MG-4067).
    void cancel() override { personCancel_ = true; cancel_ = true; }
    // MG-4227: Offline ends the program the same way, but the person did not give up the answer: a complete reply that
    // arrived is the result of the send ("complete_after_offline"). A Cancel by the person in the same send still counts.
    void stopForOffline() { cancel_ = true; }
    void resetCancel() override { cancel_ = false; personCancel_ = false; }
    // Schema mg.claude_cli.cell_record/1 of the last started run; null Json before any run.
    const Json& lastCellRecord() const { return lastRecord_; }
    // MG-3719: whether the last send started the program (CliRunResult::started), and the model its stream reported
    // ("" when it did not start or reported none; never filled in with the pinned model). With keepOtherModel it is the first
    // model of the stream that is not the pinned one, when there is one. Reset at the start of every send.
    bool lastStarted() const { return lastStarted_; }
    const std::string& lastStreamModel() const { return lastStreamModel_; }
    // MG-4067: the raw standard output of the last started run, and the text of a complete reply that a Cancel after its
    // result line left unused ("" otherwise). The studio route saves them in the song's provider folder.
    const std::string& lastRawStream() const { return lastRawStream_; }
    const std::string& lastKeptReply() const { return lastKeptReply_; }
    // MG-3930: everything that the last started run wrote, and whether its transcript file could not be stored.
    const std::string& lastOutput() const { return lastOutput_; }
    bool lastTranscriptUnsaved() const { return lastTranscriptUnsaved_; }
    const ClaudeCodeCliConfig& config() const { return cfg_; }

private:
    ClaudeCodeCliConfig cfg_;
    std::atomic<bool> cancel_{false};        // ends the run
    std::atomic<bool> personCancel_{false};  // MG-4227: the person asked for it, not Offline
    Json lastRecord_;
    bool lastStarted_ = false;
    std::string lastStreamModel_;
    std::string lastRawStream_, lastKeptReply_;  // MG-4067
    std::string lastOutput_;
    bool lastTranscriptUnsaved_ = false;
};

// The cell record of one run (spec 1208 FR-007). No prompt, reply or credential text.
Json cliCellRecordJson(const ClaudeCodeCliConfig& cfg, const CliRunResult& run, const mg::ai::CliStreamRecord& stream);

}  // namespace mg::qt
