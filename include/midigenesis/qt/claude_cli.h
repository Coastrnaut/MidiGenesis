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
#include <string>
#include <vector>

#include "midigenesis/ai/claude_cli.h"
#include "midigenesis/ai/provider.h"

namespace mg::qt {

struct ClaudeCliConfig {
    QString program;                  // the claude executable (or the fake's test runner)
    QStringList programPrefixArgs;    // test seam: e.g. {"fake_claude_cli"} for `mg_core_tests fake_claude_cli ...`
    QString workRoot;                 // parent of the cell folder; empty = the system temporary folder
    int timeoutMs = 600000;           // wall clock per run
    int idleTimeoutMs = 120000;       // no output for this long stops the run
    int maxOutputTokens = 0;          // > 0: CLAUDE_CODE_MAX_OUTPUT_TOKENS
    mg::ai::EnvMap extraEnv;          // added to the child unless credential-named or an isolation name
    QString transcriptDir;            // Q7: when set, the raw output is saved here (a run folder under out/)
    QString transcriptName;           // file name inside transcriptDir (default "cli-stream.jsonl")
    std::function<mg::ai::EnvMap()> environmentSource;  // test seam: the parent environment (default: this process)
};

enum class CliRunEnd { Exited, Timeout, IdleTimeout, Cancelled, OutputTooLarge, StartFailed, Refused };
std::string cliRunEndName(CliRunEnd e);  // exited | timeout | idle_timeout | cancelled | output_too_large | start_failed | refused

struct CliRunResult {
    bool started = false;
    int exitCode = -1;
    CliRunEnd end = CliRunEnd::Refused;
    mg::ai::ProviderFailure failure;      // kind None when the child exited by itself
    std::string out;                      // everything the child wrote to standard output
    qint64 elapsedMs = 0;
    std::vector<std::string> args;        // the command line after the program name (prefix arguments excluded)
    std::vector<std::string> envNames;    // names of the child's variables (never values)
    QString cellFolder;                   // removed after the run
    std::string maxTurnsControl;          // passed | not_controlled_by_cli | not_requested
    std::string effortControl;
    std::string stdoutSha256;             // of `out`
    QString transcriptPath;               // empty unless saved
    std::string transcriptSha256;
};

inline constexpr qint64 kCliMaxOutputBytes = qint64{64} << 20;

// The process environment as a name -> value map (used as the default environmentSource).
mg::ai::EnvMap processEnvironmentMap();

// One bounded run. `cancel` may be null; it is polled every 50 ms. Never throws; the child is stopped before return.
CliRunResult runClaudeCli(const ClaudeCliConfig& cfg, const mg::ai::CliInvocation& inv, const std::string& stdinText,
                          const std::atomic<bool>* cancel = nullptr);

}  // namespace mg::qt
