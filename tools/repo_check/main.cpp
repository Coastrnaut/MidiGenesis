// mg_repo_check entry point (MG-836, R6-260).
//   mg_repo_check list
//   mg_repo_check self-test [--root DIR]
//   mg_repo_check <subcommand> [--root DIR] [--files FILE] [--self-test] [subcommand arguments]
// Exit 0 passed, 1 defects or failed self-test cases, 2 usage or input errors.
#include <iostream>
#include <string>
#include <system_error>
#include <vector>

#include "repo_check.h"

namespace rc = mg::repo_check;

namespace {

void usage() {
    std::cout << "usage: mg_repo_check list | self-test [--root DIR] | <subcommand> [--root DIR] [--files FILE] "
                 "[--self-test] [args]\nsubcommands:";
    for (const auto& c : rc::checks()) std::cout << " " << c.name;
    std::cout << "\n";
}

int runSelfTests(const rc::Check* only, const rc::Context& ctx) {
    int total = 0, failed = 0;
    if (!only) {
        rc::Cases helpers("helpers");
        rc::helperSelfTest(helpers);
        total += helpers.total();
        failed += helpers.failed();
    }
    for (const auto& c : rc::checks()) {
        if (only && &c != only) continue;
        if (!c.selfTest) continue;
        rc::Cases cases(c.name);
        c.selfTest(cases, ctx);
        total += cases.total();
        failed += cases.failed();
    }
    const std::string label = only ? only->name : std::string("repo_check");
    if (failed) {
        std::cout << label << " self-test: " << failed << " of " << total << " cases failed\n";
        return rc::kExitDefects;
    }
    std::cout << label << " self-test: OK (" << total << " cases)\n";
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
    if (args.empty() || args[0] == "--help" || args[0] == "-h") {
        usage();
        return args.empty() ? rc::kExitError : rc::kExitOk;
    }
    const std::string sub = args[0];
    if (sub == "list") {
        for (const auto& c : rc::checks()) std::cout << c.name << "\t" << c.summary << "\n";
        return rc::kExitOk;
    }
    rc::Context ctx;
    bool selfTest = false;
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
    if (sub == "self-test") return runSelfTests(nullptr, ctx);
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
