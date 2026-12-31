// MG-1205: fake `claude` executable for the Claude Code CLI backend tests. NOT a model and never evidence: it replays a
// recorded stream-json fixture and records how it was started, so tests can check the command line, working folder and
// environment a caller used. It opens no network connection, starts no program (except one copy of itself in
// hang_tree mode, MG-3668) and reads no file except its fixture (and, MG-3909, its sequence counter file).
// Contract: specs/1205-mg-1205-cli-fake-and-flags/contracts/fake-claude.md.
//
//   FAKE_CLAUDE_RECORD   file that receives the record (written before any output)
//   FAKE_CLAUDE_FIXTURE  stream-json lines replayed to stdout unchanged (missing file: exit 3)
//   FAKE_CLAUDE_MODE     replay (default) | hang | silent_hang | stderr_hang (MG-4200: one line on the error channel, then
//                        silent) | exit:N (0..255) | slow:D (0..60000 ms) |
//                        hang_tree (MG-3668: the one mode that starts a program: one silent_hang copy of this fake,
//                        its pid written to FAKE_CLAUDE_CHILD_PID, then hangs; tests see the whole tree ended)
//   FAKE_CLAUDE_SECOND_REPLY  MG-3912: after a line marked isSynthetic the fake waits 3 s and then appends a line to
//                        this file before it goes on, so a test can see whether it was ended in time
//   FAKE_CLAUDE_WAIT_FOR MG-4848: a file; the answer is written once it exists (at most two minutes later)
//   FAKE_CLAUDE_COUNT    MG-3908: file that gets one appended line per start (its arguments)
//   FAKE_CLAUDE_MODE=exit_now:N  MG-4698: exits with N (0..255) right after the FAKE_CLAUDE_COUNT line, before it reads
//                        standard input, and writes no record (a program that ended by itself; a usage read is answered
//                        as before; amendment 002 of specs/1205)
//   FAKE_CLAUDE_REQUESTS MG-4698: file that gets "start" for each start (before exit_now and before standard input is
//                        read) and "request <sha256>" each time standard input has been read to its end, before any
//                        record or reply, so a test sees whether a started program got a request (amendment 002 of specs/1205)
//   FAKE_CLAUDE_REPLAYED file created once every fixture line has been written and flushed (before a hang or the exit), so
//                        a test can act on that moment instead of a fixed wait (amendment 001 of specs/1205)
//   FAKE_CLAUDE_ONE_WRITE  MG-4745: any text: the fixture is written at once, so what follows the line at which the caller
//                        ends this program is already in the output
//   FAKE_CLAUDE_MODE=usage  MG-3662: prints FAKE_CLAUDE_FIXTURE as the usage report, exit FAKE_CLAUDE_USAGE_EXIT.
//                        MG-3773: FAKE_CLAUDE_USAGE_ONCE (first call only), FAKE_CLAUDE_USAGE_BUSY (a clash marker).
//                        MG-3929: FAKE_CLAUDE_USAGE_DELAY_MS delays the report ("MS@N": only the Nth start counted
//                        in FAKE_CLAUDE_COUNT, MG-4562).
//                        MG-5223: FAKE_CLAUDE_USAGE_WAIT_FILE=PATH@N: the Nth start counted in FAKE_CLAUDE_COUNT
//                        answers only when PATH exists; after 60 s without it: an error (exit 5), no report.
//   FAKE_CLAUDE_FIXTURE_SEQ  MG-3909: fixture paths separated by ';' with FAKE_CLAUDE_SEQ_COUNTER (a counter file): the
//                        Nth replay start replays the Nth fixture (the last one repeats); usage calls do not count.
//   MG_FAKE_CLAUDE_CASE  MG-3592 case mode: a captured-case folder (case.json, reply.txt, expected_request.txt). The
//                        fake refuses (exit 4, "fake.case_mismatch" on stderr) when MG_FAKE_CLAUDE_CASE_ID differs from
//                        case.json's id or the transmitted text (system prompt, blank line, standard input; just the
//                        standard input when there is no system prompt) differs from expected_request.txt byte for
//                        byte; otherwise it answers with reply.txt as one text reply (stream-json, model from --model).
#include <chrono>
#include <cstdio>
#include <algorithm>
#include <cstdlib>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

#include "cli_bridge/claude_stand_in.h"
#include "mg_test_main.h"
#include "midigenesis/ai/claude_cli.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"

#if defined(_WIN32)
#include <direct.h>
#include <fcntl.h>
#include <io.h>
#include <stdlib.h>
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#define MG_FAKE_ENVIRON _environ
#else
#include <unistd.h>
extern char** environ;
#define MG_FAKE_ENVIRON environ
#endif

namespace {

std::string envOr(const char* name, const std::string& def = {}) {
    const char* v = std::getenv(name);
    return v ? std::string(v) : def;
}

std::string upper(std::string s) {
    for (auto& c : s) c = static_cast<char>(c >= 'a' && c <= 'z' ? c - 32 : c);
    return s;
}

// Spec 1205 Clarifications: a credential-named variable's value is never recorded.
bool credentialNamed(const std::string& name) {
    const std::string u = upper(name);
    for (const char* part : {"API_KEY", "AUTH_TOKEN", "OAUTH_TOKEN", "SECRET", "PASSWORD"})
        if (u.find(part) != std::string::npos) return true;
    return u.rfind("ANTHROPIC_", 0) == 0;
}

std::string currentDir() {
    char buf[4096] = {};
#if defined(_WIN32)
    if (!_getcwd(buf, static_cast<int>(sizeof buf))) return {};
#else
    if (!getcwd(buf, sizeof buf)) return {};
#endif
    return buf;
}

// MG-3915: FAKE_CLAUDE_HELP plants a help listing: unset = as Claude Code 2.1.355 ("--effort <level>" and, on the next
// line, "(low, medium, high, xhigh, max)"); "no_effort" leaves the flag out; "no_level" lists (low, medium, high);
// "empty" prints nothing; "hang" never ends; "fail" prints nothing and exits 3. MG-4116: "no_flag:<name>" leaves that one flag out;
// "fail_once:<file>" fails as "fail" while <file> does not exist (and creates it), then answers as unset.
// MG-4369: FAKE_CLAUDE_HELP_FILE=<file>: while the file exists, its first line is the FAKE_CLAUDE_HELP value. The studio
// starts --help with the child environment of a send (the parent's variables are not passed), so a test that changes the
// help in mid-run (Claude Code updated itself) writes this file instead of its own environment.
std::string plantedHelp() {
    if (const std::string file = envOr("FAKE_CLAUDE_HELP_FILE"); !file.empty()) {
        std::ifstream in(file, std::ios::binary);
        std::string line;
        if (in && std::getline(in, line)) {
            while (!line.empty() && (line.back() == '\r' || line.back() == ' ')) line.pop_back();
            return line;
        }
    }
    return envOr("FAKE_CLAUDE_HELP");
}

// MG-4116: FAKE_CLAUDE_HELP=fail_once:<file>: true on the first --help (the file is created then), false afterwards.
bool gHelpFailed = false;
bool helpFailsOnce() {
    const std::string mode = plantedHelp();
    if (mode.rfind("fail_once:", 0) != 0) return false;
    const std::string marker = mode.substr(10);
    if (std::ifstream(marker).good()) return false;
    std::ofstream(marker) << "failed once\n";
    gHelpFailed = true;
    return true;
}
bool helpFailedThisTime() { return gHelpFailed; }

std::string helpText() {
    const std::string mode = plantedHelp();
    if (mode == "empty" || mode == "fail" || helpFailsOnce()) return {};
    const std::string leftOut = mode.rfind("no_flag:", 0) == 0 ? mode.substr(8) : std::string();
    std::string out =
        "Usage: claude [options] [command] [prompt]\n\n"
        "Fake Claude Code for MidiGenesis tests (not a model)\n\n"
        "Options:\n"
        "  -p, --print                           Print response and exit\n";
    for (const auto& f : mg::ai::cliBackendFlags()) {
        if (f.name == "--print" || f.name == leftOut) continue;
        if (f.name == "--effort") {
            if (mode == "no_effort") continue;
            out += "  --effort <level>                      Effort level for the current session\n"
                   "                                        (" +
                   std::string(mode == "no_level" ? "low, medium, high" : "low, medium, high, xhigh, max") + ")\n";
            continue;
        }
        out += "  " + f.name + " <value>    " + f.purpose + "\n";
    }
    out += "  -h, --help                            Display help for command\n"
           "  -v, --version                         Output the version number\n";
    return out;
}

int toInt(const std::string& s, int lo, int hi, int def) {
    char* end = nullptr;
    const long v = std::strtol(s.c_str(), &end, 10);
    if (end == s.c_str() || *end != '\0' || v < lo || v > hi) return def;
    return static_cast<int>(v);
}

// Byte-exact streams: no newline translation on stdin or stdout.
void binaryStdio() {
#if defined(_WIN32)
    _setmode(_fileno(stdin), _O_BINARY);
    _setmode(_fileno(stdout), _O_BINARY);
#endif
}

std::string readFile(const std::string& path, bool& ok) {
    std::ifstream in(path, std::ios::binary);
    ok = static_cast<bool>(in);
    return ok ? std::string((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>()) : std::string{};
}

std::string argAfter(const std::vector<std::string>& args, const std::string& flag) {
    for (std::size_t i = 0; i + 1 < args.size(); ++i)
        if (args[i] == flag) return args[i + 1];
    return {};
}

// MG-3592 case mode (see the header comment). Returns the exit code.
int caseMode(const std::string& dir, const std::vector<std::string>& args, const std::string& stdinText) {
    bool ok = false;
    const std::string caseText = readFile(dir + "/case.json", ok);
    auto cj = mg::Json::parse(caseText);
    if (!ok || !cj) {
        std::cerr << "fake.case_mismatch: case.json not found or unreadable in " << dir << "\n";
        return 4;
    }
    const std::string id = cj.value()["id"].asString();
    if (id.empty() || id != envOr("MG_FAKE_CLAUDE_CASE_ID")) {
        std::cerr << "fake.case_mismatch: case id " << envOr("MG_FAKE_CLAUDE_CASE_ID") << " does not match " << id << "\n";
        return 4;
    }
    const std::string system = argAfter(args, "--system-prompt");
    const std::string sent = system.empty() ? stdinText : system + "\n\n" + stdinText;
    const std::string expected = readFile(dir + "/expected_request.txt", ok);
    if (!ok || expected != sent) {
        std::size_t line = 1;
        for (std::size_t i = 0; i < std::min(expected.size(), sent.size()) && expected[i] == sent[i]; ++i)
            if (sent[i] == '\n') ++line;
        std::cerr << "fake.case_mismatch: the transmitted text differs from expected_request.txt at line " << line << "\n";
        return 4;
    }
    const std::string reply = readFile(dir + "/reply.txt", ok);
    if (!ok) {
        std::cerr << "fake.case_mismatch: reply.txt not found in " << dir << "\n";
        return 4;
    }
    const std::string model = argAfter(args, "--model");
    const mg::Json usage(mg::JsonObject{{"input_tokens", 100}, {"output_tokens", 10}, {"cache_creation_input_tokens", 0},
                                        {"cache_read_input_tokens", 0}});
    const mg::Json init(mg::JsonObject{{"type", "system"}, {"subtype", "init"}, {"session_id", "fake-case-" + id},
                                       {"model", model}, {"tools", mg::Json::array()}, {"mcp_servers", mg::Json::array()},
                                       {"plugins", mg::Json::array()}, {"apiKeySource", "none"},
                                       {"claude_code_version", "0.0.0-fake"}, {"permissionMode", "dontAsk"}, {"cwd", "fake"}});
    const mg::Json content(mg::JsonArray{mg::Json(mg::JsonObject{{"type", "text"}, {"text", reply}})});
    const mg::Json assistant(mg::JsonObject{
        {"type", "assistant"}, {"session_id", "fake-case-" + id}, {"parent_tool_use_id", nullptr},
        {"message", mg::Json(mg::JsonObject{{"id", "msg_fake_case"}, {"type", "message"}, {"role", "assistant"}, {"model", model},
                                            {"content", content}, {"stop_reason", "end_turn"}, {"usage", usage}})}});
    const mg::Json result(mg::JsonObject{{"type", "result"}, {"subtype", "success"}, {"is_error", false}, {"duration_ms", 10},
                                         {"num_turns", 1}, {"result", reply}, {"session_id", "fake-case-" + id},
                                         {"usage", usage}, {"permission_denials", mg::Json::array()}, {"stop_reason", "end_turn"}});
    std::cout << init.dump() << "\n" << assistant.dump() << "\n" << result.dump() << "\n" << std::flush;
    return 0;
}

void sleepForever() {
    for (;;) std::this_thread::sleep_for(std::chrono::seconds(1));
}

// MG-3668 hang_tree: one silent copy of this fake as a child (a grandchild of the caller), its pid written down.
void startSilentChild() {
    long long pid = 0;
#if defined(_WIN32)
    wchar_t self[32768];
    const DWORD n = GetModuleFileNameW(nullptr, self, 32768);
    if (n == 0 || n >= 32768) return;
    std::wstring cmd = L"\"" + std::wstring(self, n) + L"\" fake_claude_cli";
    SetEnvironmentVariableW(L"FAKE_CLAUDE_MODE", L"silent_hang");
    SetEnvironmentVariableW(L"FAKE_CLAUDE_RECORD", nullptr);
    STARTUPINFOW si{};
    si.cb = sizeof si;
    PROCESS_INFORMATION pi{};
    if (!CreateProcessW(nullptr, cmd.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr, nullptr, &si, &pi)) return;
    pid = static_cast<long long>(pi.dwProcessId);
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
#else
    const pid_t child = fork();
    if (child == 0) sleepForever();
    if (child < 0) return;
    pid = static_cast<long long>(child);
#endif
    if (const char* file = std::getenv("FAKE_CLAUDE_CHILD_PID"); file && *file) {
        std::ofstream out(file, std::ios::binary | std::ios::trunc);
        out << pid << "\n";
    }
}

}  // namespace

MG_TEST_MAIN_ARGS(fake_claude_cli, int argc, char** argv) {
    if (mg::clibridge::printsStandInMark(argc, argv)) return 0;
    binaryStdio();
    std::vector<std::string> args;
    for (int i = 1; i < argc; ++i) args.emplace_back(argv[i]);
    // MG-4816: FAKE_CLAUDE_FOLDERS names a file that gets one line per start: what was asked and the working folder.
    if (const std::string folders = envOr("FAKE_CLAUDE_FOLDERS"); !folders.empty()) {
        const auto asked = [&](const char* a) { return std::find(args.begin(), args.end(), a) != args.end(); };
        std::ofstream(folders, std::ios::binary | std::ios::app)
            << (asked("--version") ? "version" : asked("--help") ? "help" : asked("/usage") ? "usage" : "send") << "\t" << currentDir() << "\n";
    }
    // MG-4369: FAKE_CLAUDE_QUESTION_ENV names a file that gets one line per --version or --help start: the question, the
    // value of CLAUDE_CODE_MAX_RETRIES ("unset" when absent) and how many credential-named variables were set. These two
    // questions write no record (fakeHelpAndVersionWriteNoRecord), so this is how a test reads their environment.
    if (const std::string notes = envOr("FAKE_CLAUDE_QUESTION_ENV");
        !notes.empty() && args.size() == 1 && (args[0] == "--help" || args[0] == "--version")) {
        int credentials = 0;
        for (char** e = MG_FAKE_ENVIRON; e && *e; ++e) {
            const std::string kv(*e);
            const auto eq = kv.find('=');
            if (eq != std::string::npos && eq > 0 && credentialNamed(kv.substr(0, eq))) ++credentials;
        }
        const char* repeats = std::getenv("CLAUDE_CODE_MAX_RETRIES");
        std::ofstream(notes, std::ios::binary | std::ios::app)
            << args[0] << " " << (repeats ? std::string(repeats) : std::string("unset")) << " credentials=" << credentials << "\n";
    }
    if (args.size() == 1 && (args[0] == "--help" || args[0] == "-h")) {
        if (plantedHelp() == "hang_tree") startSilentChild();  // MG-4848
        if (plantedHelp().rfind("hang", 0) == 0) sleepForever();  // MG-4116
        std::cout << helpText() << std::flush;
        return plantedHelp() == "fail" || helpFailedThisTime() ? 3 : 0;
    }
    // MG-3929 test seam: `--hold-file PATH` holds PATH open (as an ordinary reader would, without delete sharing) for
    // FAKE_CLAUDE_HOLD_MS (default 3000) ms, printing "held" once it is open; a test writes the file meanwhile.
    if (args.size() == 2 && args[0] == "--hold-file") {
        std::ifstream held(args[1], std::ios::binary);
        if (!held) return 2;
        std::cout << "held\n" << std::flush;
        const char* ms = std::getenv("FAKE_CLAUDE_HOLD_MS");
        std::this_thread::sleep_for(std::chrono::milliseconds(ms ? std::atoi(ms) : 3000));
        return 0;
    }
    if (args.size() == 1 && (args[0] == "--version" || args[0] == "-v")) {
        // MG-4462: FAKE_CLAUDE_VERSION_MARK="<file>|<N>|<text>" writes <file> on the Nth --version start (counted in
        // <file>.versions); <text> "now" writes "<seconds since 1970> 0" (an extra-usage note), any other text is written as is.
        // So a file appears while the factory's check of the program runs, after its earlier look at the usage hold.
        if (const std::string mark = envOr("FAKE_CLAUDE_VERSION_MARK"); !mark.empty()) {
            const auto bar1 = mark.find('|'), bar2 = mark.find('|', bar1 == std::string::npos ? bar1 : bar1 + 1);
            if (bar1 != std::string::npos && bar2 != std::string::npos) {
                const std::string file = mark.substr(0, bar1), text = mark.substr(bar2 + 1);
                const int n = std::atoi(mark.substr(bar1 + 1, bar2 - bar1 - 1).c_str());
                int seen = 0;
                if (std::ifstream c(file + ".versions"); c) c >> seen;
                std::ofstream(file + ".versions", std::ios::binary | std::ios::trunc) << ++seen;
                if (seen == n)
                    std::ofstream(file, std::ios::binary | std::ios::trunc)
                        << (text == "now" ? std::to_string(static_cast<long long>(std::time(nullptr))) + " 0" : text);
            }
        }
        std::cout << "0.0.0-fake (Claude Code fake)\n" << std::flush;
        return 0;
    }

    // MG-3908: FAKE_CLAUDE_COUNT names a file that gets one line per start (the arguments joined by spaces), so a test
    // can count starts (the record file above is overwritten by each start).
    if (const std::string countPath = envOr("FAKE_CLAUDE_COUNT"); !countPath.empty()) {
        std::string line;
        for (const auto& a : args) line += (line.empty() ? "" : " ") + a;
        std::ofstream(countPath, std::ios::binary | std::ios::app) << line << "\n";
    }
    const std::string mode = envOr("FAKE_CLAUDE_MODE", "replay");
    const std::string requests = envOr("FAKE_CLAUDE_REQUESTS");  // MG-4698
    if (!requests.empty()) std::ofstream(requests, std::ios::binary | std::ios::app) << "start\n";
    // MG-4698: ends before reading the request (a usage read, `-p /usage`, is answered as before)
    if (mode.rfind("exit_now:", 0) == 0 && std::find(args.begin(), args.end(), "/usage") == args.end())
        return toInt(mode.substr(9), 0, 255, 0);
    const std::string fixture = envOr("FAKE_CLAUDE_FIXTURE");
    const std::string stdinText((std::istreambuf_iterator<char>(std::cin)), std::istreambuf_iterator<char>());
    if (!requests.empty())  // MG-4698: a request reached the fake
        std::ofstream(requests, std::ios::binary | std::ios::app) << "request " << mg::sha256Hex(stdinText) << "\n";

    // The record is written before any output, so a fake killed during a hang still leaves it.
    if (const std::string recordPath = envOr("FAKE_CLAUDE_RECORD"); !recordPath.empty()) {
        mg::JsonArray jargs;
        for (const auto& a : args) jargs.push_back(mg::Json(a));
        mg::JsonObject env;
        for (char** e = MG_FAKE_ENVIRON; e && *e; ++e) {
            const std::string kv(*e);
            const auto eq = kv.find('=');
            if (eq == std::string::npos || eq == 0) continue;  // Windows "=C:" drive entries
            const std::string name = kv.substr(0, eq);
            env[name] = mg::Json(credentialNamed(name) ? std::string("[redacted]") : kv.substr(eq + 1));
        }
        const mg::Json rec(mg::JsonObject{{"schema", "mg.fake_claude.record/1"},
                                          {"args", mg::Json(std::move(jargs))},
                                          {"cwd", currentDir()},
                                          {"env", mg::Json(std::move(env))},
                                          {"stdin_bytes", static_cast<std::int64_t>(stdinText.size())},
                                          {"stdin_sha256", mg::sha256Hex(stdinText)},
                                          {"case", envOr("MG_FAKE_CLAUDE_CASE_ID")},
                                          {"mode", mode},
                                          {"fixture", fixture}});
        std::ofstream out(recordPath, std::ios::binary | std::ios::trunc);
        out << rec.dump(2) << "\n";
    }

    if (mode == "silent_hang") sleepForever();
    if (mode == "stderr_hang") {
        std::cerr << "fake_claude_cli: a complaint\n" << std::flush;
        sleepForever();
    }
    if (mode == "hang_tree") {
        startSilentChild();
        sleepForever();
    }
    // MG-3662: the usage report. Prints the planted report named by FAKE_CLAUDE_FIXTURE and exits with
    // FAKE_CLAUDE_USAGE_EXIT (default 0); "usage_hang" never answers.
    if (mode == "usage_hang") {
        if (!envOr("FAKE_CLAUDE_CHILD_PID").empty()) startSilentChild();  // MG-4848
        sleepForever();
    }
    // In any mode, `-p /usage` with FAKE_CLAUDE_USAGE_FIXTURE set prints that report (a send and its reading in one rig).
    const bool usageCall = std::find(args.begin(), args.end(), "/usage") != args.end();
    if (mode == "usage" || (usageCall && !envOr("FAKE_CLAUDE_USAGE_FIXTURE").empty())) {
        std::string report = mode == "usage" ? fixture : envOr("FAKE_CLAUDE_USAGE_FIXTURE");
        // MG-3929: FAKE_CLAUDE_USAGE_DELAY_MS (0..600000) delays the answer, as a slow report would. MG-4562: "MS@N" delays only
        // the Nth usage start counted in FAKE_CLAUDE_COUNT (one slow reading among quick ones).
        std::string delay = envOr("FAKE_CLAUDE_USAGE_DELAY_MS");
        int onlyStart = 0;
        if (const auto at = delay.find('@'); at != std::string::npos) {
            onlyStart = toInt(delay.substr(at + 1), 1, 100000, 0);
            delay = delay.substr(0, at);
            std::ifstream counted(envOr("FAKE_CLAUDE_COUNT"), std::ios::binary);
            int starts = 0;
            for (std::string l; std::getline(counted, l);) ++starts;
            if (starts != onlyStart) delay.clear();
        }
        if (const int d = toInt(delay, 0, 600000, 0); d > 0)
            std::this_thread::sleep_for(std::chrono::milliseconds(d));
        // MG-5223: FAKE_CLAUDE_USAGE_WAIT_FILE=PATH@N: the Nth counted start answers when PATH exists, so a test decides by a
        // signal, not by a time, what happens during the reading. The limit of 60 s only ends a broken test.
        if (const std::string wait = envOr("FAKE_CLAUDE_USAGE_WAIT_FILE"); wait.rfind('@') != std::string::npos) {
            const auto at = wait.rfind('@');
            const std::filesystem::path signal = mg::pathFromUtf8(wait.substr(0, at));
            std::ifstream counted(envOr("FAKE_CLAUDE_COUNT"), std::ios::binary);
            int starts = 0;
            for (std::string l; std::getline(counted, l);) ++starts;
            if (starts == toInt(wait.substr(at + 1), 1, 100000, 0)) {
                const auto until = std::chrono::steady_clock::now() + std::chrono::seconds(60);
                std::error_code ec;
                while (!std::filesystem::exists(signal, ec)) {
                    if (std::chrono::steady_clock::now() >= until) {
                        std::cerr << "fake_claude_cli: the file of FAKE_CLAUDE_USAGE_WAIT_FILE did not come\n";
                        return 5;
                    }
                    std::this_thread::sleep_for(std::chrono::milliseconds(20));
                }
            }
        }
        // MG-3929: FAKE_CLAUDE_USAGE_HANG_FIRST=N: the first N starts counted in FAKE_CLAUDE_COUNT never answer.
        if (const int n = toInt(envOr("FAKE_CLAUDE_USAGE_HANG_FIRST"), 0, 1000, 0); n > 0) {
            std::ifstream counted(envOr("FAKE_CLAUDE_COUNT"), std::ios::binary);
            int starts = 0;
            for (std::string l; std::getline(counted, l);) ++starts;
            if (starts <= n) sleepForever();
        }
        // MG-3773: FAKE_CLAUDE_USAGE_ONCE names a report printed on the first call only (a `.used` file marks it).
        if (const std::string once = envOr("FAKE_CLAUDE_USAGE_ONCE"); !once.empty() && !std::filesystem::exists(once + ".used")) {
            std::ofstream(once + ".used") << "used\n";
            report = once;
        }
        // MG-3773: FAKE_CLAUDE_USAGE_BUSY names a marker file: a call that starts while another holds it prints a
        // garbled report (two reads clashing); otherwise it holds the marker for 300 ms while it answers.
        const std::string busy = envOr("FAKE_CLAUDE_USAGE_BUSY");
        bool clash = false;
        if (!busy.empty()) {
            std::error_code ec;
            if (std::filesystem::exists(busy)) {
                clash = true;
            } else {
                std::ofstream(busy) << "busy\n";
                std::this_thread::sleep_for(std::chrono::milliseconds(300));
            }
            if (!clash) {
                std::ifstream in(report, std::ios::binary);
                std::cout << std::string((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>()) << std::flush;
                std::filesystem::remove(busy, ec);
                return std::atoi(envOr("FAKE_CLAUDE_USAGE_EXIT", "0").c_str());
            }
            std::cout << "usage report busy: another read is in progress" << std::flush;
            return 0;
        }
        std::ifstream in(report, std::ios::binary);
        std::cout << std::string((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>()) << std::flush;
        return std::atoi(envOr("FAKE_CLAUDE_USAGE_EXIT", "0").c_str());
    }
    if (const std::string caseDir = envOr("MG_FAKE_CLAUDE_CASE"); !caseDir.empty() && mode != "hang") return caseMode(caseDir, args, stdinText);

    int delayMs = 0;
    int exitCode = 0;
    if (mode.rfind("slow:", 0) == 0) delayMs = toInt(mode.substr(5), 0, 60000, 0);
    if (mode.rfind("exit:", 0) == 0) exitCode = toInt(mode.substr(5), 0, 255, 0);

    // MG-4848: FAKE_CLAUDE_WAIT_FOR names a file; the answer comes once it exists (at most two minutes later). With
    // FAKE_CLAUDE_CHILD_PID it starts a silent copy of itself first, as hang_tree does.
    if (const std::string waitFor = envOr("FAKE_CLAUDE_WAIT_FOR"); !waitFor.empty()) {
        if (!envOr("FAKE_CLAUDE_CHILD_PID").empty() && !std::filesystem::exists(waitFor)) startSilentChild();
        for (int i = 0; i < 2400 && !std::filesystem::exists(waitFor); ++i) std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }

    std::string replay = fixture;
    if (const std::string seq = envOr("FAKE_CLAUDE_FIXTURE_SEQ"); !seq.empty()) {  // MG-3909: one fixture per start
        std::vector<std::string> list;
        std::stringstream ss(seq);
        for (std::string item; std::getline(ss, item, ';');)
            if (!item.empty()) list.push_back(item);
        const std::string counter = envOr("FAKE_CLAUDE_SEQ_COUNTER");
        long n = 0;
        if (!counter.empty()) {
            std::ifstream c(counter);
            c >> n;
        }
        if (!list.empty()) replay = list[static_cast<std::size_t>(std::min<long>(n, static_cast<long>(list.size()) - 1))];
        if (!counter.empty()) std::ofstream(counter, std::ios::trunc) << (n + 1) << "\n";
    }
    if (!replay.empty()) {
        std::ifstream in(replay, std::ios::binary);
        if (!in) {
            std::cerr << "fake_claude_cli: fixture not found: " << replay << "\n";
            return 3;
        }
        if (!envOr("FAKE_CLAUDE_ONE_WRITE").empty())  // MG-4745
            std::cout << std::string((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>()) << std::flush;
        std::string line;
        while (std::getline(in, line)) {
            if (delayMs > 0) std::this_thread::sleep_for(std::chrono::milliseconds(delayMs));
            std::cout << line << "\n" << std::flush;
            if (const std::string second = envOr("FAKE_CLAUDE_SECOND_REPLY"); !second.empty() && line.find("\"isSynthetic\":true") != std::string::npos) {
                std::this_thread::sleep_for(std::chrono::seconds(3));
                std::ofstream(second, std::ios::app) << "second reply started\n";
            }
        }
    }
    if (const std::string mark = envOr("FAKE_CLAUDE_REPLAYED"); !mark.empty()) std::ofstream(mark, std::ios::binary) << "replayed\n";
    if (mode == "hang") sleepForever();
    return exitCode;
}
