// midigenesis memory: the persistent per-title controller memory and 9A rotation (MG-3609). Offline, Qt-free. The
// root is --root DIR, else MG_ROOT. Spec: specs/3609-mg-3609-title-memory/spec.md. Exit codes (core/exit_codes.h):
// 0 ok (check: allowed or resume), 2 usage, 3 file problem, 5 invalid input, 7 refused.
#include <initializer_list>
#include <iostream>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/core/exit_codes.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/workspace/title_memory.h"
#include "option_table.h"
#include "command_usage.h"

using namespace mg;

void writeMemoryUsage(std::ostream& os) {
    os << "usage (ROOT is --root DIR, else the MG_ROOT environment variable; digests are lower-case SHA-256):\n"
                 "  midigenesis memory check [TITLE] --question TEXT --parent-source SHA --parent-midi SHA [--evidence SHA] [--follow-up --observation TEXT] [--attempt NAME]\n"
                 "      (may this question run? allowed, resume or refused; writes nothing)\n"
                 "  midigenesis memory open [TITLE] --question TEXT --parent-source SHA --parent-midi SHA [--evidence SHA] [--follow-up --observation TEXT] [--attempt NAME]\n"
                 "      (check, then record the route when allowed)\n"
                 "  midigenesis memory complete TITLE --route ID [--note TEXT]   (completion work on an open route: a proof or repair, never a new trial)\n"
                 "  midigenesis memory close TITLE --route ID --outcome gain|zero_gain|ceiling|exhausted|evidence_failure --reason TEXT\n"
                 "  midigenesis memory original TITLE --source-sha256 SHA --midi-sha256 SHA [--label TEXT] [--supersede REASON]\n"
                 "  midigenesis memory step TITLE --source-sha256 SHA --midi-sha256 SHA --parent-source SHA --parent-midi SHA --status candidate|valid|strict_candidate|invalid [--attempt NAME] [--kind TEXT] [--note TEXT] [--rules STAMP]\n"
                 "      (--rules: the rules version of this verdict, e.g. 128-142+RG7; the same step under a new stamp adds a verdict)\n"
                 "  midigenesis memory revoke TITLE --source-sha256 SHA --midi-sha256 SHA --reason TEXT\n"
                 "  midigenesis memory show [TITLE] [--rules STAMP]   (the record replayed from the journal; --rules adds each step's credit:\n"
                 "      only a verdict stamped with exactly STAMP is credited, other stamps and unstamped verdicts are history only)\n"
                 "  midigenesis memory rebuild   (rewrite index.json from the journal)\n"
                 "  midigenesis memory import-steps DIR   (read Music's step ledger: steps.tsv, revoked.tsv, store/; never writes DIR)\n"
                 "  A private step never becomes the trusted original. After zero gain a title gets one follow-up question, then rotates\n"
                 "  until a new input digest (--evidence) reopens it; a closed question is never retried under a new name.\n";
}

namespace {

int memoryUsage() {
    writeMemoryUsage(std::cout);
    return exitcode::kUsage;
}

int fail(int code, const std::string& msg) {
    std::cerr << "error: " << msg << "\n";
    return code;
}
int fail(const Error& e) {
    const bool io = e.code.rfind("io.", 0) == 0 || e.code == "memory.lock";
    const bool usage = e.code == "memory.no_root";
    return fail(io ? exitcode::kIo : usage ? exitcode::kUsage : e.code == "memory.bad_digest" ? exitcode::kValidation : exitcode::kRefused,
                "[" + e.code + "] " + e.message);
}

std::string val(const cli::ParsedOptions& p, const std::string& k) {
    auto it = p.values.find(k);
    return it == p.values.end() ? std::string() : it->second;
}

int print(const Json& j) {
    std::cout << j.dump(1) << "\n";
    return exitcode::kOk;
}

memory::CheckRequest request(const cli::ParsedOptions& p) {
    memory::CheckRequest r;
    r.title = p.positional.empty() ? "" : p.positional[0];
    r.question = val(p, "question");
    r.parent = {val(p, "parent-source"), val(p, "parent-midi")};
    r.evidence = val(p, "evidence");
    r.followUp = p.flags.count("follow-up") > 0;
    r.observation = val(p, "observation");
    r.attempt = val(p, "attempt");
    return r;
}

int decisionExit(const memory::Decision& d) {
    std::cout << memory::decisionJson(d).dump(1) << "\n";
    return d.decision == "refused" ? exitcode::kRefused : exitcode::kOk;
}

}  // namespace

int runMemoryCommand(int argc, char** argv) {
    if (argc < 3) return memoryUsage();
    const std::string sub = argv[2];
    const std::set<std::string> checkOpts = {"root", "question", "parent-source", "parent-midi", "evidence", "observation", "attempt"};
    const std::map<std::string, cli::OptionTable> tables = {
        {"check", {checkOpts, {"follow-up"}}},
        {"open", {checkOpts, {"follow-up"}}},
        {"complete", {{"root", "route", "note"}, {}}},
        {"close", {{"root", "route", "outcome", "reason"}, {}}},
        {"original", {{"root", "source-sha256", "midi-sha256", "label", "supersede"}, {}}},
        {"step", {{"root", "source-sha256", "midi-sha256", "parent-source", "parent-midi", "status", "attempt", "kind", "note", "rules"}, {}}},
        {"revoke", {{"root", "source-sha256", "midi-sha256", "reason"}, {}}},
        {"show", {{"root", "rules"}, {}}},
        {"rebuild", {{"root"}, {}}},
        {"import-steps", {{"root"}, {}}},
    };
    const auto t = tables.find(sub);
    if (t == tables.end())
        return sub == "--help" || sub == "help" ? memoryUsage() : fail(exitcode::kUsage, "unknown memory subcommand '" + sub + "' (run midigenesis memory for the list)");
    const auto p = cli::parseOptions(std::vector<std::string>(argv, argv + argc), 3, t->second, "memory " + sub);
    if (!p.error.empty()) return fail(exitcode::kUsage, p.error + " (run midigenesis memory for the usage)");
    if (p.help) return memoryUsage();
    const std::size_t maxPositional = sub == "rebuild" ? 0 : 1;
    const bool needsTitle = sub != "check" && sub != "open" && sub != "show" && sub != "rebuild";
    if (p.positional.size() > maxPositional || (needsTitle && p.positional.empty())) return memoryUsage();
    auto root = memory::resolveRoot(val(p, "root"));
    if (!root.ok()) return fail(root.error());
    memory::Store store(root.value());
    const std::string title = p.positional.empty() ? "" : p.positional[0];
    auto need = [&](std::initializer_list<const char*> keys) -> std::string {
        for (const char* k : keys)
            if (val(p, k).empty()) return k;
        return {};
    };

    if (sub == "check") {
        if (auto m = need({"question", "parent-source", "parent-midi"}); !m.empty()) return fail(exitcode::kUsage, "memory check needs --" + m);
        auto s = store.load();
        if (!s.ok()) return fail(s.error());
        return decisionExit(memory::check(s.value(), request(p)));
    }
    if (sub == "open") {
        if (auto m = need({"question", "parent-source", "parent-midi"}); !m.empty()) return fail(exitcode::kUsage, "memory open needs --" + m);
        auto d = store.openRoute(request(p));
        if (!d.ok()) return fail(d.error());
        return decisionExit(d.value());
    }
    if (sub == "show" || sub == "rebuild") {
        auto s = sub == "show" ? store.load() : store.rebuild();
        if (!s.ok()) return fail(s.error());
        const std::string rules = val(p, "rules");
        if (title.empty()) return print(memory::indexJson(s.value(), rules));
        auto it = s.value().titles.find(title);
        if (it == s.value().titles.end()) return fail(exitcode::kRefused, "[memory.unknown_title] no record of title " + title);
        return print(memory::titleJson(it->second, rules));
    }
    if (sub == "import-steps") {
        auto c = store.importSteps(pathFromUtf8(title));
        if (!c.ok()) return fail(c.error());
        return print(c.value().json());
    }
    Result<Json> r = Json();
    if (sub == "original") {
        if (auto m = need({"source-sha256", "midi-sha256"}); !m.empty()) return fail(exitcode::kUsage, "memory original needs --" + m);
        r = store.setOriginal(title, {val(p, "source-sha256"), val(p, "midi-sha256")}, val(p, "label"), val(p, "supersede"));
    } else if (sub == "step") {
        if (auto m = need({"source-sha256", "midi-sha256", "parent-source", "parent-midi", "status"}); !m.empty()) return fail(exitcode::kUsage, "memory step needs --" + m);
        memory::Step st;
        st.digests = {val(p, "source-sha256"), val(p, "midi-sha256")};
        st.parent = {val(p, "parent-source"), val(p, "parent-midi")};
        st.status = val(p, "status");
        st.attempt = val(p, "attempt");
        st.kind = val(p, "kind");
        st.note = val(p, "note");
        st.rules = val(p, "rules");
        r = store.addStep(title, st);
    } else if (sub == "revoke") {
        if (auto m = need({"source-sha256", "midi-sha256", "reason"}); !m.empty()) return fail(exitcode::kUsage, "memory revoke needs --" + m);
        r = store.revokeStep(title, {val(p, "source-sha256"), val(p, "midi-sha256")}, val(p, "reason"));
    } else if (sub == "complete") {
        if (auto m = need({"route"}); !m.empty()) return fail(exitcode::kUsage, "memory complete needs --route");
        r = store.complete(title, val(p, "route"), val(p, "note"));
    } else {  // close
        if (auto m = need({"route", "outcome", "reason"}); !m.empty()) return fail(exitcode::kUsage, "memory close needs --" + m);
        r = store.close(title, val(p, "route"), val(p, "outcome"), val(p, "reason"));
    }
    if (!r.ok()) return fail(r.error());
    return print(r.value());
}
