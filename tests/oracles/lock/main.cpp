// mg_oracle_lock (MG-1102): the independent locked-material (O2) and edit-cost (O3) oracle. See PROTOCOL.md and
// specs/1102-mg-1102-lock-edit-cost-oracle-fixtures/contracts/oracle-lock-cli.md. Standard C++20 only.
//
//   mg_oracle_lock score --base BASE.mid [--output OUT.mid] --case CASES.json --id ID [--theory-notes FILE]
//                        [--plant lifo|overlap|set|reduce|index]   (plant: test only)
//   mg_oracle_lock compare RESULT.json CASES.json ID [--planted] [--theory-result THEORY.json]
//
// Exit codes: 0 ok, 1 internal error or compare mismatches, 2 usage, 3 io, 5 case validation.
#include "lock.h"

#include <cstdio>
#include <iostream>
#include <string>
#include <vector>

#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif

namespace {

const char* const kUsage =
    "usage: mg_oracle_lock score --base BASE.mid [--output OUT.mid] --case CASES.json --id ID [--theory-notes FILE]\n"
    "       mg_oracle_lock compare RESULT.json CASES.json ID [--planted] [--theory-result THEORY.json]\n";

int usage(const std::string& message) {
    std::cerr << kUsage << "usage error: " << message << "\n";
    return 2;
}

int run(const std::vector<std::string>& args) {
    if (args.empty()) return usage("no command");
    if (args[0] == "score") {
        lockor::ScoreArgs a;
        for (std::size_t i = 1; i < args.size(); ++i) {
            auto value = [&](std::string& dst) {
                if (i + 1 >= args.size()) return false;
                dst = args[++i];
                return true;
            };
            const std::string& k = args[i];
            bool ok = true;
            if (k == "--base") ok = value(a.base);
            else if (k == "--output") ok = value(a.output);
            else if (k == "--case") ok = value(a.cases);
            else if (k == "--id") ok = value(a.id);
            else if (k == "--theory-notes") ok = value(a.theoryNotes);
            else if (k == "--plant") ok = value(a.plant);
            else return usage("unknown argument " + k);
            if (!ok) return usage(k + ": expected one argument");
        }
        if (a.base.empty() || a.cases.empty() || a.id.empty()) return usage("score needs --base, --case and --id");
        std::cout << lockor::score(a);
        return 0;
    }
    if (args[0] == "compare") {
        std::vector<std::string> pos;
        bool planted = false;
        std::string theory;
        for (std::size_t i = 1; i < args.size(); ++i) {
            if (args[i] == "--planted") planted = true;
            else if (args[i] == "--theory-result") {
                if (i + 1 >= args.size()) return usage("--theory-result: expected one argument");
                theory = args[++i];
            } else if (args[i].rfind("--", 0) == 0) return usage("unknown argument " + args[i]);
            else pos.push_back(args[i]);
        }
        if (pos.size() != 3) return usage("compare needs RESULT CASES ID");
        return lockor::compare(pos[0], pos[1], pos[2], planted, theory) == 0 ? 0 : 1;
    }
    return usage("unknown command " + args[0]);
}

}  // namespace

int main(int argc, char** argv) {
#ifdef _WIN32
    _setmode(_fileno(stdout), _O_BINARY);  // LF line ends on every platform
    _setmode(_fileno(stderr), _O_BINARY);
#endif
    std::vector<std::string> args(argv + 1, argv + argc);
    try {
        return run(args);
    } catch (const lockor::CaseError& e) {
        std::cerr << "validation error: " << e.what() << "\n";
        return 5;
    } catch (const lockor::IoError& e) {
        std::cerr << "io error: " << e.what() << "\n";
        return 3;
    } catch (const std::exception& e) {
        std::cerr << "internal error: " << e.what() << "\n";
        return 1;
    }
}
