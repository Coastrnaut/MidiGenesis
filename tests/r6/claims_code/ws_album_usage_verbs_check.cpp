// MG-755 (R6-248): cli.r6_ws_album_usage_verbs (RP-168 N9). The album line of the top-level `midigenesis_ws` usage must
// list exactly the verbs of the album usage (`midigenesis_ws album`), and every verb the album usage lists must be
// accepted by the command (`album <verb> --help` exits 0). The comparison is self-checked on a doctored top-level line
// without `metrics`. Runs the real CLI; offline, no workspace, 0 USD.
// Usage: r6_ws_album_usage_verbs_check <midigenesis_ws>.
#include "mg_test_main.h"

#include <cstdio>
#ifndef _WIN32
#include <sys/wait.h>
#endif
#include <set>
#include <sstream>
#include <string>

namespace {

struct Run {
    int exit = -1;
    std::string out;
};

Run run(const std::string& command) {
    Run r;
#ifdef _WIN32
    FILE* p = _popen(("\"" + command + " 2>&1\"").c_str(), "r");
#else
    FILE* p = popen((command + " 2>&1").c_str(), "r");
#endif
    if (!p) return r;
    char buf[4096];
    while (std::fgets(buf, sizeof buf, p)) r.out += buf;
#ifdef _WIN32
    r.exit = _pclose(p);
#else
    const int waitStatus = pclose(p);  // POSIX wait status: decode the exit code
    r.exit = WIFEXITED(waitStatus) ? WEXITSTATUS(waitStatus) : -1;
#endif
    return r;
}

const std::string kPrefix = "midigenesis_ws album ";

// Top-level usage: the line `midigenesis_ws album a|b|c DIR ...`; the verbs are the '|'-separated first word.
std::set<std::string> topLevelVerbs(const std::string& text) {
    std::set<std::string> out;
    std::istringstream in(text);
    std::string line;
    while (std::getline(in, line)) {
        const auto at = line.find(kPrefix);
        if (at == std::string::npos) continue;
        std::string word = line.substr(at + kPrefix.size());
        word = word.substr(0, word.find(' '));
        if (word.find('|') == std::string::npos) continue;  // not the verb-list line
        std::size_t start = 0;
        while (start <= word.size()) {
            const auto bar = word.find('|', start);
            const std::string v = word.substr(start, bar == std::string::npos ? std::string::npos : bar - start);
            if (!v.empty()) out.insert(v);
            if (bar == std::string::npos) break;
            start = bar + 1;
        }
    }
    return out;
}

// Album usage: one `midigenesis_ws album <verb> ...` line per verb.
std::set<std::string> albumUsageVerbs(const std::string& text) {
    std::set<std::string> out;
    std::istringstream in(text);
    std::string line;
    while (std::getline(in, line)) {
        const auto at = line.find(kPrefix);
        if (at == std::string::npos) continue;
        std::string word = line.substr(at + kPrefix.size());
        word = word.substr(0, word.find(' '));
        if (!word.empty() && word.find('|') == std::string::npos) out.insert(word);
    }
    return out;
}

std::string join(const std::set<std::string>& s) {
    std::string o;
    for (const auto& v : s) o += (o.empty() ? "" : ",") + v;
    return o;
}

// Empty when equal and non-empty; otherwise the reason (names the missing and extra verbs).
std::string compare(const std::set<std::string>& top, const std::set<std::string>& album) {
    if (top.empty()) return "no verbs parsed from the top-level usage";
    if (album.empty()) return "no verbs parsed from the album usage";
    std::string missing, extra;
    for (const auto& v : album)
        if (!top.count(v)) missing += (missing.empty() ? "" : ",") + v;
    for (const auto& v : top)
        if (!album.count(v)) extra += (extra.empty() ? "" : ",") + v;
    if (missing.empty() && extra.empty()) return {};
    return "top-level usage misses [" + missing + "] and has extra [" + extra + "]";
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_ws_album_usage_verbs_check, int argc, char** argv) {
    if (argc < 2) {
        std::printf("r6_ws_album_usage_verbs_check: FAIL usage: <midigenesis_ws>\n");
        return 1;
    }
    const std::string ws = std::string("\"") + argv[1] + "\"";

    // Self-check: a doctored top-level line without `metrics` must be reported by name.
    {
        const std::string doctored = "  midigenesis_ws album show|set|add-track|sequence|check|history|export DIR ...\n";
        const std::string album = "  midigenesis_ws album show DIR\n  midigenesis_ws album metrics DIR\n  midigenesis_ws album check DIR\n"
                                  "  midigenesis_ws album set DIR\n  midigenesis_ws album add-track DIR\n  midigenesis_ws album sequence DIR\n"
                                  "  midigenesis_ws album history DIR\n  midigenesis_ws album export DIR\n";
        const std::string why = compare(topLevelVerbs(doctored), albumUsageVerbs(album));
        if (why.find("misses [metrics]") == std::string::npos) {
            std::printf("r6_ws_album_usage_verbs_check: FAIL self-check did not report the missing verb (%s)\n", why.c_str());
            return 1;
        }
        if (compare({}, albumUsageVerbs(album)).empty()) {
            std::printf("r6_ws_album_usage_verbs_check: FAIL self-check accepted an empty verb set\n");
            return 1;
        }
        std::printf("self-check: doctored line reported (%s)\n", why.c_str());
    }

    const Run top = run(ws);
    const Run album = run(ws + " album");
    const auto topVerbs = topLevelVerbs(top.out);
    const auto albumVerbs = albumUsageVerbs(album.out);
    std::printf("top-level album verbs: %s\n", join(topVerbs).c_str());
    std::printf("album usage verbs:     %s\n", join(albumVerbs).c_str());
    if (const std::string why = compare(topVerbs, albumVerbs); !why.empty()) {
        std::printf("r6_ws_album_usage_verbs_check: FAIL %s\n", why.c_str());
        return 1;
    }
    for (const auto& v : albumVerbs) {
        const Run h = run(ws + " album " + v + " --help");
        std::printf("album %s --help: exit %d\n", v.c_str(), h.exit);
        if (h.exit != 0) {
            std::printf("r6_ws_album_usage_verbs_check: FAIL album %s --help exited %d\n", v.c_str(), h.exit);
            return 1;
        }
    }
    std::printf("r6_ws_album_usage_verbs_check: OK (%zu verbs)\n", albumVerbs.size());
    return 0;
}
