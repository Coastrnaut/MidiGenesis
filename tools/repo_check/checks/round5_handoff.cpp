// round5-handoff (CTest docs.round5_handoff, docs.round5_handoff_negative): MG-643 Round 5 handoff against the live
// ledger. Port of scripts/round5_handoff_check.py (MG-851, R6-275) with the same rules, lines and exit codes; its
// self-test cases (a synthetic 32-ID Round 5 repository) are the planted cases below.
//   mg_repo_check round5-handoff [--root DIR] [--ledger PATH] [--self-test] [--plant DIR]
// Once the ledger declares Round 5 (`round5` block), docs/lab/engineering/rounds/round5/handoff.md must have:
//   R5H1 the sections; Status names the research preview, the release HOLD and a source revision
//   R5H2 every Round 5 ID exactly once in "## Round 5 features", no other ID, every ID in the ledger
//   R5H3 every status one of the allowed set
//   R5H4 no fabricated claims ("pass" only when the ledger says pass; "pass"/"merged, record pending" need the spec
//        directory; a blocked or failed record shown as "blocked" or "owner hold")
//   R5H5 owner holds OD-4, MG-642 (with a USD amount on its line), MG-621, MG-609 and every Round 5 owner check key
//   R5H6 resume block commands; one-shot prompt names and no attribution text
//   R5H7 every backticked repository path exists
//   R5H8 no e-mail address and no user-profile path
// Rows behind the ledger are 'info' lines. Exit 0 OK, 1 violations ('ERROR R5H<n> ...'), 2 missing or unreadable input.
#include <algorithm>
#include <cstdio>
#include <iostream>
#include <map>
#include <regex>
#include <set>

#include "checks/handoff_text.h"

namespace mg::repo_check {
namespace {

namespace ho = handoff;

constexpr const char* kHandoff5 = "docs/lab/engineering/rounds/round5/handoff.md";
constexpr const char* kLedger = ".autonomy/ledger.json";
const char* const kSections[] = {"## Status",          "## What changed in Round 5",
                                 "## Round 5 features", "## Owner holds",
                                 "## Known follow-ups", "## Resume",
                                 "## One-shot prompt for the next session", "## Future backlog"};
const std::vector<std::string> kAllowed = {"pass",       "merged, record pending", "pending merge",
                                           "owner hold", "blocked",                "in progress"};
const char* const kHoldNames[] = {"OD-4", "MG-642", "MG-621", "MG-609"};
// MG-867: the final reconciliation command is no longer required (retired; docs/lab/engineering/rounds/round6/
// retired-checks.md).
const char* const kResume[] = {"git pull --ff-only origin main", "python scripts/ledger.py validate",
                               "mg_repo_check round5-handoff"};
const char* const kPromptNames[] = {"CLAUDE.md", ".autonomy/ledger.json",
                                    "docs/lab/engineering/rounds/round5/round5-plan.md"};
// ROUND5_OWNER_CHECKS keys of the retired final reconciliation (verbatim copy, in order; MG-867).
const char* const kRound5OwnerChecks[] = {"REAL-SONG-R5", "BLIND-LISTENING-R5", "PROMPT-AB-R5"};

struct Missing {
    std::string what;
};

struct Result {
    std::vector<std::string> errs, info;
    std::vector<std::pair<std::string, int>> counts;  // insertion order
    bool skipped = false;
};

void bump(std::vector<std::pair<std::string, int>>& counts, const std::string& k) {
    for (auto& [key, v] : counts)
        if (key == k) {
            ++v;
            return;
        }
    counts.emplace_back(k, 1);
}

std::string id3(long long n) {
    char b[16];
    std::snprintf(b, sizeof b, "%03lld", n);
    return b;
}

bool specDir(const fs::path& root, long long n) {
    const fs::path d = root / "specs";
    std::error_code ec;
    if (!fs::is_directory(d, ec)) return false;
    const std::string prefix = py::lowerAscii(id3(n) + "-mg-" + id3(n) + "-");
    for (fs::directory_iterator it(d, ec), end; !ec && it != end; it.increment(ec)) {
        std::error_code e2;
        if (it->is_directory(e2) && py::lowerAscii(utf8(it->path().filename())).rfind(prefix, 0) == 0) return true;
    }
    return false;
}

Result check(const fs::path& root, const std::optional<fs::path>& ledger) {
    Result res;
    auto& errs = res.errs;
    auto& info = res.info;
    std::error_code ec;
    const fs::path lp = ledger ? *ledger : root / pathFromUtf8(kLedger);
    if (!fs::is_regular_file(lp, ec)) throw Missing{kLedger};
    std::string err;
    const auto ltext = py::readText(lp);
    std::optional<py::Value> parsed = ltext ? py::loads(*ltext, &err) : std::nullopt;
    if (!parsed) throw Missing{std::string(kLedger) + " unreadable: " + err};
    const py::Value data = *parsed;
    if (!data.isObj() || !data.find("features")) throw Missing{std::string(kLedger) + " unreadable: 'features'"};
    const py::Value* r5 = data.find("round5");
    const auto isIntVal = [](const py::Value* v) { return v && (v->isInt() || v->isBool()); };
    if (!(r5 && r5->isObj() && isIntVal(r5->find("baseline_count")) && isIntVal(r5->find("new_count")))) {
        res.skipped = true;
        return res;
    }
    const long long first = r5->find("baseline_count")->integer() + 1;
    const long long last = r5->find("baseline_count")->integer() + r5->find("new_count")->integer();
    std::vector<std::string> span;
    for (long long n = first; n <= last; ++n) span.push_back("MG-" + id3(n));
    std::map<std::string, const py::Value*> byId;
    for (const auto& f : data["features"].items())
        if (f.isObj()) byId[ho::pyStr(f.find("id"))] = &f;
    const fs::path hp = root / pathFromUtf8(kHandoff5);
    if (!fs::is_regular_file(hp, ec)) {
        errs.push_back(std::string("ERROR R5H1 ") + kHandoff5 + " missing while the ledger declares Round 5");
        return res;
    }
    const std::string text = py::readText(hp).value_or(std::string());
    std::map<std::string, std::optional<std::string>> secs;
    for (const char* h : kSections) secs[h] = ho::section(text, h);
    for (const char* h : kSections)
        if (!secs[h]) errs.push_back(std::string("ERROR R5H1 ") + kHandoff5 + ": missing section '" + h + "'");
    const auto body = [&](const std::string& h) { return secs[h].value_or(std::string()); };
    const std::string st = body("## Status");
    if (!ho::hasResearchPreview(st)) errs.push_back("ERROR R5H1 status does not state the research preview");
    if (st.find("HOLD") == std::string::npos) errs.push_back("ERROR R5H1 status does not state the release HOLD");
    if (!ho::hasRevision(st)) errs.push_back("ERROR R5H1 status names no source revision");

    // R5H2..R5H4: the features table against the ledger and the tree
    const std::string table = body("## Round 5 features");
    static const std::regex idInRow(R"(^\|\s*(MG-\d{3})\s*\|)");
    static const std::regex rowRe(R"(^\|\s*(MG-\d{3})\s*\|([^|]*)\|([^|]*)\|(.*)\|\s*$)");
    std::vector<std::string> rowOrder;
    std::map<std::string, std::optional<std::string>> rows;
    const auto lines = splitLines(table);
    for (const auto& ln : lines) {
        std::smatch m;
        if (!std::regex_search(ln, m, idInRow)) continue;
        const std::string fid = m[1].str();
        if (rows.count(fid)) {
            errs.push_back("ERROR R5H2 " + fid + " appears more than once in the Round 5 features table");
            continue;
        }
        rows[fid] = std::nullopt;
        rowOrder.push_back(fid);
    }
    for (const auto& ln : lines) {
        std::smatch m;
        if (!std::regex_search(ln, m, rowRe)) continue;
        const std::string fid = m[1].str();
        if (!rows.count(fid)) rowOrder.push_back(fid);
        if (!rows[fid]) rows[fid] = py::strip(m[3].str());
    }
    for (const auto& fid : rowOrder)
        if (std::find(span.begin(), span.end(), fid) == span.end())
            errs.push_back("ERROR R5H2 " + fid + " is not a Round 5 ID (" + span.front() + ".." + span.back() + ")");
    res.counts.emplace_back("IDs", 0);
    for (const auto& fid : span) {
        if (!byId.count(fid))
            errs.push_back("ERROR R5H2 " + fid + " is not in the ledger although the ledger declares Round 5");
        if (!rows.count(fid)) {
            errs.push_back("ERROR R5H2 " + fid + " has no row in the Round 5 features table");
            continue;
        }
        res.counts[0].second++;
        const std::optional<std::string> status = rows[fid];
        if (!status || std::find(kAllowed.begin(), kAllowed.end(), *status) == kAllowed.end()) {
            std::string allowed;
            for (std::size_t i = 0; i < kAllowed.size(); ++i) allowed += (i ? ", " : "") + kAllowed[i];
            errs.push_back("ERROR R5H3 " + fid + " status '" + status.value_or("None") + "' is not one of: " + allowed);
            continue;
        }
        bump(res.counts, *status);
        const auto it = byId.find(fid);
        const std::string state = ho::pyStr(it != byId.end() ? it->second->find("state") : nullptr);
        const bool hasSpec = specDir(root, *ho::idNumber(fid));
        const std::string num = fid.substr(3);
        if (*status == "pass" && state != "pass")
            errs.push_back("ERROR R5H4 " + fid + " claims pass but the ledger state is " + state);
        if ((*status == "pass" || *status == "merged, record pending") && !hasSpec)
            errs.push_back("ERROR R5H4 " + fid + " claims '" + *status + "' but no specs/" + num + "-mg-" + num +
                           "-* directory is on this tree");
        if ((state == "blocked" || state == "failed") && *status != "blocked" && *status != "owner hold")
            errs.push_back("ERROR R5H4 " + fid + " is " + state + " in the ledger but the handoff says '" + *status + "'");
        if (state == "pass" && *status != "pass")
            info.push_back("info: " + fid + " has passed in the ledger since the handoff was written (handoff: '" +
                           *status + "')");
        if (*status == "pending merge" && hasSpec)
            info.push_back("info: " + fid + " has a spec directory on this tree now (handoff: 'pending merge'); merged since?");
    }

    // R5H5 owner holds
    const std::string holds = body("## Owner holds");
    for (const char* n : kHoldNames)
        if (holds.find(n) == std::string::npos) errs.push_back(std::string("ERROR R5H5 '## Owner holds' does not name ") + n);
    if (holds.find("MG-642") != std::string::npos) {
        static const std::regex usd(R"(\d+(?:\.\d+)?\s*USD)");
        bool any = false;
        for (const auto& ln : splitLines(holds))
            if (ln.find("MG-642") != std::string::npos && std::regex_search(ln, usd)) any = true;
        if (!any) errs.push_back("ERROR R5H5 the MG-642 owner-hold line states no USD spend cap");
    }
    for (const char* key : kRound5OwnerChecks)
        if (holds.find(key) == std::string::npos)
            errs.push_back(std::string("ERROR R5H5 owner check ") + key + " is not listed under '## Owner holds'");

    // R5H6 resume and one-shot prompt
    const std::string resume = ho::fencedBlocks(body("## Resume"));
    for (const char* c : kResume)
        if (resume.find(c) == std::string::npos) errs.push_back(std::string("ERROR R5H6 resume block lacks '") + c + "'");
    const std::string prompt = ho::fencedBlocks(body("## One-shot prompt for the next session"));
    if (py::strip(prompt).empty()) {
        errs.push_back("ERROR R5H6 no fenced one-shot prompt");
    } else {
        for (const char* n : kPromptNames)
            if (prompt.find(n) == std::string::npos) errs.push_back(std::string("ERROR R5H6 one-shot prompt does not name ") + n);
    }
    if (ho::hasAttribution(prompt)) errs.push_back("ERROR R5H6 one-shot prompt carries attribution text");

    // R5H7 cited paths, R5H8 privacy
    static const std::regex pathRe(R"(`((?:docs|scripts|specs|tests|\.autonomy|\.github)/[^`\s*<>{}]+)`)");
    std::set<std::string> cited;
    for (auto it = std::sregex_iterator(text.begin(), text.end(), pathRe); it != std::sregex_iterator(); ++it)
        cited.insert((*it)[1].str());
    for (const auto& p : cited) {
        std::string q = p;
        while (!q.empty() && std::string("/.,;:").find(q.back()) != std::string::npos) q.pop_back();
        // Owner 2026-12-05: evidence and checkpoints are local only (not in git); checked where present.
        if (q.rfind(".autonomy/evidence/", 0) == 0 || q.rfind(".autonomy/checkpoints", 0) == 0) continue;
        if (!fs::exists(root / pathFromUtf8(q), ec)) errs.push_back("ERROR R5H7 cited path " + p + " does not exist");
    }
    int i = 0;
    for (const auto& ln : splitLines(text)) {
        ++i;
        if (ho::hasEmail(ln)) errs.push_back(std::string("ERROR R5H8 ") + kHandoff5 + ":" + std::to_string(i) + " e-mail address");
        if (ho::hasProfile(ln))
            errs.push_back(std::string("ERROR R5H8 ") + kHandoff5 + ":" + std::to_string(i) + " user-profile path");
    }
    return res;
}

std::optional<fs::path> ledgerArg(const Context& ctx) {
    for (std::size_t k = 0; k + 1 < ctx.args.size(); ++k)
        if (ctx.args[k] == "--ledger") {
            std::error_code ec;
            return fs::absolute(pathFromUtf8(ctx.args[k + 1]), ec);
        }
    return std::nullopt;
}

int run(const Context& ctx);

// ---- planted cases (the self-test of the former scripts/round5_handoff_check.py) ----

constexpr long long kFixFirst = 612, kFixNew = 32;

std::string fixtureHandoff(const std::map<long long, std::string>& statuses) {
    std::string rows, keys, resume;
    for (long long n = kFixFirst; n < kFixFirst + kFixNew; ++n)
        rows += (rows.empty() ? "" : "\n") + std::string("| MG-") + id3(n) + " | Feature " + std::to_string(n) + " | " +
                statuses.at(n) + " | summary " + std::to_string(n) + " |";
    for (const char* k : kRound5OwnerChecks) keys += (keys.empty() ? "" : "\n") + std::string("| ") + k + " | owner check |";
    for (const char* c : kResume) resume += (resume.empty() ? "" : "\n") + std::string(c);
    return "# Round 5 handoff\n\n## Status\n\n- MidiGenesis is a research preview. Written on source revision `0123abcd`.\n"
           "- Release: HOLD (OD-4).\n\n## What changed in Round 5\n\n- Songs and albums; see "
           "`docs/lab/engineering/rounds/round5/round5-plan.md`.\n\n## Round 5 features\n\n| ID | Name | Status | Summary |\n"
           "|---|---|---|---|\n" +
           rows +
           "\n\n## Owner holds\n\n| Item | Action |\n|---|---|\n| OD-4 | release hold |\n"
           "| MG-642 | real run under the 91.711733 USD hard cap |\n| MG-621 | held until the redesign is merged |\n"
           "| MG-609 | visual review |\n" +
           keys +
           "\n\n## Known follow-ups\n\n1. Something in `tools/repo_check/checks/round5_handoff.cpp`.\n\n## Resume\n\n```powershell\n" +
           resume +
           "\n```\n\n## One-shot prompt for the next session\n\n```text\nRead CLAUDE.md, .autonomy/ledger.json and "
           "docs/lab/engineering/rounds/round5/round5-plan.md.\n```\n\n## Future backlog\n\n1. Next round.\n";
}

void buildFixture(const fs::path& root) {
    py::Value feats = py::Value::array();
    std::map<long long, std::string> statuses;
    std::error_code ec;
    for (long long n = kFixFirst; n < kFixFirst + kFixNew; ++n) {
        py::Value f = py::Value::object();
        f.set("id", py::Value::string("MG-" + id3(n)));
        f.set("name", py::Value::string("Feature " + std::to_string(n)));
        f.set("state", py::Value::string(n == kFixFirst ? "pass" : "pending"));
        feats.push(f);
        statuses[n] = n == kFixFirst ? "pass"
                      : n == 633     ? "pending merge"
                      : n == 621     ? "owner hold"
                      : n == 643     ? "in progress"
                                     : "merged, record pending";
        if (n != 633) fs::create_directories(root / "specs" / (id3(n) + "-mg-" + id3(n) + "-feature"), ec);
    }
    py::Value doc = py::Value::object();
    doc.set("features", feats);
    py::Value r5 = py::Value::object();
    r5.set("baseline_count", py::Value::integer(kFixFirst - 1));
    r5.set("new_count", py::Value::integer(kFixNew));
    doc.set("round5", r5);
    ho::writeLedger(root / pathFromUtf8(kLedger), doc);
    for (const char* rel : {"docs/lab/engineering/rounds/round5/round5-plan.md", "tools/repo_check/checks/round5_handoff.cpp"})
        py::writeText(root / pathFromUtf8(rel), "x\n");
    py::writeText(root / pathFromUtf8(kHandoff5), fixtureHandoff(statuses));
}

void ledgerEdit(const fs::path& root, const std::function<void(py::Value&)>& fn) {
    const fs::path p = root / pathFromUtf8(kLedger);
    auto d = ho::readLedger(p);
    if (!d) return;
    fn(*d);
    ho::writeLedger(p, *d);
}

std::function<void(py::Value&)> setState(std::string fid, std::string state) {
    return [=](py::Value& d) {
        if (auto* f = ho::featureById(d, fid)) f->set("state", py::Value::string(state));
    };
}

std::vector<gov::Plant> plants() {
    using Mutate = std::function<void(const fs::path&)>;
    const auto edit = [](std::string from, std::string to) -> Mutate {
        return [=](const fs::path& r) { ho::editFile(r, kHandoff5, from, to); };
    };
    const std::string mail = std::string("owner") + "@" + "example.invalid";
    const std::string profile = std::string("C:") + "\\" + "Users" + "\\" + "someone";
    struct C {
        std::string name, rule;
        Mutate mutate;
    };
    const std::vector<C> cases = {
        {"section_missing", "R5H1", edit("## Known follow-ups", "## Follow-ups")},
        {"status_without_HOLD", "R5H1", edit("Release: HOLD (OD-4).", "Release: on ice.")},
        {"id_dropped", "R5H2", edit("| MG-620 | Feature 620 | merged, record pending | summary 620 |\n", "")},
        {"id_duplicated", "R5H2", edit("| MG-620 |", "| MG-619 |")},
        {"foreign_id_in_table", "R5H2", edit("| MG-620 |", "| MG-700 |")},
        {"ledger_lacks_a_Round_5_id", "R5H2",
         [](const fs::path& r) {
             ledgerEdit(r, [](py::Value& d) {
                 auto& items = d["features"].items();
                 items.erase(std::remove_if(items.begin(), items.end(),
                                            [](const py::Value& f) { return ho::pyStr(f.find("id")) == "MG-630"; }),
                             items.end());
             });
         }},
        {"status_outside_the_allowed_set", "R5H3", edit("| merged, record pending | summary 615 |", "| done | summary 615 |")},
        {"pass_claimed_ahead_of_the_ledger", "R5H4",
         edit("| merged, record pending | summary 615 |", "| pass | summary 615 |")},
        {"merged_claimed_without_spec_directory", "R5H4",
         edit("| pending merge | summary 633 |", "| merged, record pending | summary 633 |")},
        {"blocked_ledger_record_hidden", "R5H4", [](const fs::path& r) { ledgerEdit(r, setState("MG-616", "blocked")); }},
        {"owner_hold_OD-4_dropped", "R5H5", edit("| OD-4 | release hold |\n", "")},
        {"MG-642_cap_amount_dropped", "R5H5", edit("91.711733 USD hard cap", "hard cap")},
        {"owner_check_key_dropped", "R5H5", edit(std::string("| ") + kRound5OwnerChecks[1] + " |", "| other |")},
        {"resume_command_dropped", "R5H6", edit("mg_repo_check round5-handoff\n", "")},
        {"prompt_attribution", "R5H6",
         edit("docs/lab/engineering/rounds/round5/round5-plan.md.\n```",
              std::string("docs/lab/engineering/rounds/round5/round5-plan.md.\n") + "Co-" + "Authored-" + "By: x\n```")},
        {"missing_cited_path", "R5H7", edit("`tools/repo_check/checks/round5_handoff.cpp`", "`scripts/nope.py`")},
        {"e-mail_address", "R5H8", edit("## Future backlog\n", "## Future backlog\n\nWrite to " + mail + ".\n")},
        {"user-profile_path", "R5H8", edit("## Future backlog\n", "## Future backlog\n\nSee " + profile + "\\notes.\n")},
    };
    std::vector<gov::Plant> p;
    p.push_back({"clean", [](const fs::path& d, const fs::path&) { buildFixture(d); }, 0, {"round5 handoff: OK (IDs: 32"}});
    for (const auto& c : cases)
        p.push_back({c.name,
                     [m = c.mutate](const fs::path& d, const fs::path&) {
                         buildFixture(d);
                         m(d);
                     },
                     1, {"ERROR " + c.rule + " "}});
    // information lines, never errors: the ledger moved ahead of the handoff
    p.push_back({"stale",
                 [](const fs::path& d, const fs::path&) {
                     buildFixture(d);
                     ledgerEdit(d, setState("MG-615", "pass"));
                     std::error_code ec;
                     fs::create_directories(d / "specs" / "633-mg-633-feature", ec);
                 },
                 0, {"info: MG-615 ", "info: MG-633 ", "round5 handoff: OK"}});
    // no Round 5 declaration: not checked, OK
    p.push_back({"pre",
                 [](const fs::path& d, const fs::path&) {
                     buildFixture(d);
                     ledgerEdit(d, [](py::Value& doc) { doc.erase("round5"); });
                 },
                 0, {"round5 handoff: OK (not checked"}});
    return p;
}

constexpr std::size_t kDefectCases = 18;

int run(const Context& ctx) {
    if (const auto dir = gov::plantDir(ctx)) return gov::writePlants(plants(), *dir, ctx.root, "round5-handoff");
    Result r;
    try {
        r = check(ctx.root, ledgerArg(ctx));
    } catch (const Missing& m) {
        std::cout << "round5 handoff: missing input " << m.what << "\n";
        return kExitError;
    }
    for (const auto& l : r.info) std::cout << l << "\n";
    for (const auto& l : r.errs) std::cout << l << "\n";
    if (!r.errs.empty()) {
        std::cout << "round5 handoff: " << r.errs.size() << " violation(s)\n";
        return kExitDefects;
    }
    if (r.skipped) {
        std::cout << "round5 handoff: OK (not checked: the ledger does not declare Round 5)\n";
    } else {
        std::string s;
        for (const auto& [k, v] : r.counts) s += (s.empty() ? "" : "; ") + k + ": " + std::to_string(v);
        std::cout << "round5 handoff: OK (" << s << ")\n";
    }
    return kExitOk;
}

void selfTest(Cases& c, const Context& ctx) {
    const int before = c.failed();
    gov::runPlants(c, plants(), ctx.root, &run);
    if (c.failed() == before) std::cout << "round5 handoff selftest: all " << kDefectCases << " defects detected\n";
}

}  // namespace

MG_REPO_CHECK(round5_handoff, "round5-handoff", "MG-643 Round 5 handoff against the ledger", run, selfTest);

}  // namespace mg::repo_check
