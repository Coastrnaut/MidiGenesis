// MG-966 (Round 7 HA): run a program or retained script as a subprocess from a converted C++ test (T4), batch or
// interactive. Win32: CreateProcessW with pipes read on threads and a job object (timeout kill, no orphans). POSIX:
// posix_spawn in its own process group. A Windows start failure that printed nothing (0xC0000142 / 0xC000012D, seen
// under machine load) is retried, at most 3 starts, as the journeys runner does. Product-free: standard library and
// the OS process API only.
#pragma once

#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace mgh {

struct RunSpec {
    std::string program;                                   // path of the executable (UTF-8)
    std::vector<std::string> args;                         // arguments after the program
    std::vector<std::pair<std::string, std::string>> env;  // entries added to (or replacing in) the inherited env
    std::string workingDir;                                // empty: inherit
    double timeoutSeconds = 120.0;
    std::string stdinText;                                 // batch run only: written, then stdin is closed
    bool closeStdout = false;  // Session only (MG-1953): the parent closes its end of the child's stdout at start
};

struct RunResult {
    int exitCode = -1;
    std::string out;
    std::string err;
    bool timedOut = false;
    bool startFailed = false;
    int starts = 0;
    double cpuSeconds = -1.0;  // user + kernel CPU of the child (Windows: its job, grandchildren included); -1 unknown
};

RunResult run(const RunSpec& spec);

// An interactive child kept running with open pipes (MCP stdio checks, lock holders).
class Session {
public:
    explicit Session(const RunSpec& spec);  // spec.stdinText is ignored; check started()
    ~Session();                             // kills a child still running, joins the readers
    Session(const Session&) = delete;
    Session& operator=(const Session&) = delete;

    bool started() const;
    bool writeLine(const std::string& text);  // appends '\n'
    bool write(const std::string& bytes);     // raw bytes
    std::optional<std::string> readLine(double timeoutSeconds);  // stdout line without LF/CR, nullopt on timeout/EOF
    void closeStdin();
    // Exit code; on timeout the child is killed, timedOut() turns true and -1 is returned.
    int wait(double timeoutSeconds);
    bool timedOut() const;
    // After wait(): user + kernel CPU seconds the child used (Windows: every process of its job), or -1 when unknown.
    double cpuSeconds() const;
    std::string stdoutRest();  // stdout not yet consumed by readLine
    std::string stderrText();

    struct Impl;

private:
    std::unique_ptr<Impl> impl_;
};

}  // namespace mgh
