// mg_repo_check entry point (MG-836).
//   mg_repo_check list
//   mg_repo_check self-test [--root DIR] [--shard K/N]
//     --shard K/N (MAC-TT-1): run only shard K of N. The units (the helper cases, named "helpers", and each subcommand's
//     self-test) are sorted by name and dealt out in turn, so every platform splits them the same way and the N shards
//     together run every case exactly once.
//   mg_repo_check <subcommand> [--root DIR] [--files FILE] [--self-test] [subcommand arguments]
// Exit 0 passed, 1 defects or failed self-test cases, 2 usage or input errors.
#include <algorithm>
#include <exception>
#include <iostream>
#include <string>
#include <system_error>
#include <vector>

#include "repo_check.h"
#include "midigenesis/core/help_request.h"

namespace rc = mg::repo_check;

namespace {

void usage() {
    std::cout << "usage: mg_repo_check list | self-test [--root DIR] | <subcommand> [--root DIR] [--files FILE] "
                 "[--self-test] [args]\nsubcommands:";
    for (const auto& c : rc::checks()) std::cout << " " << c.name;
    std::cout << "\n";
}

struct Shard {
    int k = 1, n = 1;  // shard k of n (1-based)
};

int runSelfTests(const rc::Check* only, const rc::Context& ctx, Shard shard = {}) {
    int total = 0, failed = 0;
    // Units in name order; unit i belongs to shard (i % n) + 1.
    std::vector<std::string> units;
    if (!only) units.push_back("helpers");
    for (const auto& c : rc::checks())
        if ((!only || &c == only) && c.selfTest) units.push_back(c.name);
    std::sort(units.begin(), units.end());
    auto mine = [&](const std::string& name) {
        const auto pos = std::find(units.begin(), units.end(), name) - units.begin();
        return static_cast<int>(pos % shard.n) + 1 == shard.k;
    };
    if (!only && mine("helpers")) {
        rc::Cases helpers("helpers");
        rc::helperSelfTest(helpers);
        total += helpers.total();
        failed += helpers.failed();
    }
    for (const auto& c : rc::checks()) {
        if (only && &c != only) continue;
        if (!c.selfTest || !mine(c.name)) continue;
        rc::Cases cases(c.name);
        // An exception escaping a self-test is a failed case with its message, not an abort (0xc0000409 on Windows
        // with no output); the remaining units still run.
        try {
            c.selfTest(cases, ctx);
        } catch (const std::exception& e) {
            cases.expect("internal-error", false, e.what());
        }
        total += cases.total();
        failed += cases.failed();
    }
    const std::string label = only ? only->name : std::string("repo_check");
    const std::string part =
        shard.n > 1 ? ", shard " + std::to_string(shard.k) + " of " + std::to_string(shard.n) : std::string();
    if (failed) {
        std::cout << label << " self-test: " << failed << " of " << total << " cases failed" << part << "\n";
        return rc::kExitDefects;
    }
    std::cout << label << " self-test: OK (" << total << " cases" << part << ")\n";
    return rc::kExitOk;
}

}  // namespace

int main(int argc, char** argv) {
    std::vector<std::string> args(argv + 1, argv + argc);
    const auto dups = rc::duplicateNames();
    if (!dups.empty()) {
        for (const auto& d : dups) std::cout << "duplicate subcommand registration: " << d << "\n";
        return rc::kExitError;
    }
    // MG-4144: help never runs a check. Words after "--" belong to the program that a check starts.
    std::vector<std::string> own(args.begin(), std::find(args.begin(), args.end(), "--"));
    const bool help = mg::takeHelp(own, 0);
    if (args.empty() || help) {
        usage();
        return help ? rc::kExitOk : rc::kExitError;
    }
    const std::string sub = args[0];
    if (sub == "list") {
        for (const auto& c : rc::checks()) std::cout << c.name << "\t" << c.summary << "\n";
        return rc::kExitOk;
    }
    rc::Context ctx;
    bool selfTest = false;
    Shard shard;
    for (std::size_t i = 1; i < args.size(); ++i) {
        const std::string& a = args[i];
        if ((a == "--root" || a == "--files") && i + 1 < args.size()) {
            const rc::fs::path p = rc::pathFromUtf8(args[++i]);
            if (a == "--root") {
                std::error_code ec;
                ctx.root = rc::fs::absolute(p, ec).lexically_normal();
            } else {
                ctx.files = p;
            }
        } else if (a == "--root" || a == "--files") {
            std::cout << a << " needs a value\n";
            return rc::kExitError;
        } else if (a == "--self-test") {
            selfTest = true;
        } else if (a == "--shard" && sub == "self-test") {
            const std::string v = i + 1 < args.size() ? args[++i] : std::string();
            const auto slash = v.find('/');
            int k = 0, n = 0;
            try {
                if (slash != std::string::npos) {
                    k = std::stoi(v.substr(0, slash));
                    n = std::stoi(v.substr(slash + 1));
                }
            } catch (const std::exception&) {
                k = n = 0;
            }
            if (n < 1 || k < 1 || k > n) {
                std::cout << "--shard needs K/N with 1 <= K <= N\n";
                return rc::kExitError;
            }
            shard = {k, n};
        } else {
            ctx.args.push_back(a);
        }
    }
    if (ctx.root.empty()) {
        std::error_code ec;
        const auto found = rc::findRoot(rc::fs::current_path(ec));
        if (!found) {
            std::cout << "no repository root (CMakePresets.json) above the current folder; pass --root\n";
            return rc::kExitError;
        }
        ctx.root = *found;
    }
    if (sub == "self-test") return runSelfTests(nullptr, ctx, shard);
    const rc::Check* check = rc::findCheck(sub);
    if (!check) {
        std::cout << "unknown subcommand: " << sub << "\n";
        usage();
        return rc::kExitError;
    }
    if (selfTest) return runSelfTests(check, ctx);
    try {
        return check->run(ctx);
    } catch (const std::exception& e) {
        std::cout << sub << ": internal error: " << e.what() << "\n";
        return rc::kExitError;
    }
}
