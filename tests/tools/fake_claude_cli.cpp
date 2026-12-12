// MG-1205: fake `claude` executable for the Claude Code CLI backend tests. NOT a model and never evidence: it replays a
// recorded stream-json fixture and records how it was started, so tests can check the command line, working folder and
// environment a caller used. It opens no network connection, starts no program and reads no file except its fixture.
// Contract: specs/1205-mg-1205-cli-fake-and-flags/contracts/fake-claude.md.
//
//   FAKE_CLAUDE_RECORD   file that receives the record (written before any output)
//   FAKE_CLAUDE_FIXTURE  stream-json lines replayed to stdout unchanged (missing file: exit 3)
//   FAKE_CLAUDE_MODE     replay (default) | hang | silent_hang | exit:N (0..255) | slow:D (0..60000 ms)
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <iterator>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

#include "mg_test_main.h"
#include "midigenesis/ai/claude_cli.h"
#include "midigenesis/core/json.h"

#if defined(_WIN32)
#include <direct.h>
#include <fcntl.h>
#include <io.h>
#include <stdlib.h>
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

std::string helpText() {
    std::string out =
        "Usage: claude [options] [command] [prompt]\n\n"
        "Fake Claude Code for MidiGenesis tests (not a model)\n\n"
        "Options:\n"
        "  -p, --print                           Print response and exit\n";
    for (const auto& f : mg::ai::cliBackendFlags()) {
        if (f.name == "--print") continue;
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

void sleepForever() {
    for (;;) std::this_thread::sleep_for(std::chrono::seconds(1));
}

}  // namespace

MG_TEST_MAIN_ARGS(fake_claude_cli, int argc, char** argv) {
    binaryStdio();
    std::vector<std::string> args;
    for (int i = 1; i < argc; ++i) args.emplace_back(argv[i]);
    if (args.size() == 1 && (args[0] == "--help" || args[0] == "-h")) {
        std::cout << helpText() << std::flush;
        return 0;
    }
    if (args.size() == 1 && (args[0] == "--version" || args[0] == "-v")) {
        std::cout << "0.0.0-fake (Claude Code fake)\n" << std::flush;
        return 0;
    }

    const std::string mode = envOr("FAKE_CLAUDE_MODE", "replay");
    const std::string fixture = envOr("FAKE_CLAUDE_FIXTURE");
    const std::string stdinText((std::istreambuf_iterator<char>(std::cin)), std::istreambuf_iterator<char>());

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
                                          {"mode", mode},
                                          {"fixture", fixture}});
        std::ofstream out(recordPath, std::ios::binary | std::ios::trunc);
        out << rec.dump(2) << "\n";
    }

    if (mode == "silent_hang") sleepForever();

    int delayMs = 0;
    int exitCode = 0;
    if (mode.rfind("slow:", 0) == 0) delayMs = toInt(mode.substr(5), 0, 60000, 0);
    if (mode.rfind("exit:", 0) == 0) exitCode = toInt(mode.substr(5), 0, 255, 0);

    if (!fixture.empty()) {
        std::ifstream in(fixture, std::ios::binary);
        if (!in) {
            std::cerr << "fake_claude_cli: fixture not found: " << fixture << "\n";
            return 3;
        }
        std::string line;
        while (std::getline(in, line)) {
            if (delayMs > 0) std::this_thread::sleep_for(std::chrono::milliseconds(delayMs));
            std::cout << line << "\n" << std::flush;
        }
    }
    if (mode == "hang") sleepForever();
    return exitCode;
}
