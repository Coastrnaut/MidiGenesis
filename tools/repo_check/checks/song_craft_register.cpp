// round5-research (CTest docs.round5_research_mg613, docs.round5_research_negative): checks the song craft research
// register and its note (MG-613), with fixed rules, ERROR lines, summary and exit codes. Provenance: MG-850.
//   mg_repo_check round5-research [--root DIR] [--note PATH] [--register PATH] [--self-test]
//   mg_repo_check round5-research --plant DIR      (writes every planted case for the parity run)
//   mg_repo_check round5-research --dump-register  (canonical JSON of the loaded register; reader parity only)
// Checks docs/lab/engineering/research/studio-research-notes.md against the source register:
//   structure, coverage (MG-612..MG-643 exactly once), row, evidence, range (S1100..S1149), lab-index, limits,
//   fabrication, hygiene. Exit 0 ok, 1 violations, 2 unreadable input. Never touches the network.
#include <algorithm>
#include <iostream>
#include <map>
#include <regex>
#include <set>

#include "checks/note_text.h"

namespace mg::repo_check {
namespace {

using notetext::contains;
using notetext::startsWith;

const char* kNote = "docs/lab/engineering/research/studio-research-notes.md";
const char* kRegister = "tools/repo_check/data/research";
constexpr long long kLo = 1100, kHi = 1149;
constexpr int kMinNew = 20, kMinLab = 10, kMinLimits = 3;
const std::vector<std::string> kHeadings = {"Scope and method", "No listening or user research", "Lab evidence index",
                                            "Traceability matrix", "Sources added", "Limits",
                                            "Conflicts and open questions"};
const std::vector<std::string> kPathRoots = {"docs/", ".autonomy/evidence/", "scripts/", "tests/", "src/"};
const std::vector<std::string> kFabrication = {
    "we listened", "i listened", "our listening test", "our listeners", "listeners preferred our", "our participants",
    "participants told", "users told us", "in our study", "we interviewed", "we surveyed", "our survey",
    "our usability test", "we observed users"};

std::vector<std::string> round5Ids() {
    std::vector<std::string> out;
    for (int n = 612; n < 644; ++n) out.push_back("MG-" + std::to_string(n));
    return out;
}

const std::regex& sidRe() {
    static const std::regex re(R"(\bS(\d{3,4})\b)");
    return re;
}
const std::regex& pathRe() {
    static const std::regex re(R"(`([^`\s]+)`)");
    return re;
}

bool allDigits(std::string_view s) {
    if (s.empty()) return false;
    for (char c : s)
        if (c < '0' || c > '9') return false;
    return true;
}
long long toInt(std::string_view s) {
    long long n = 0;
    for (char c : s) n = n * 10 + (c - '0');
    return n;
}

// table(): rows of the first Markdown table in lines, without header and separator rows.
std::vector<std::vector<std::string>> table(const std::vector<std::string>& lines) {
    static const std::regex sep(R"(:?-{3,}:?)");
    std::vector<std::vector<std::string>> rows;
    bool started = false;
    for (const auto& ln : lines) {
        if (startsWith(py::strip(ln), "|")) {
            auto c = notetext::cells(ln);
            if (!started) {
                started = true;
                continue;
            }
            bool allSep = true;
            for (const auto& x : c)
                if (!x.empty() && !notetext::fullmatch(sep, x)) allSep = false;
            if (allSep) continue;
            rows.push_back(std::move(c));
        } else if (started) {
            break;
        }
    }
    return rows;
}

bool pathExists(const fs::path& root, std::string p) {
    p = notetext::rstripChars(p, "/");
    if (p.empty()) return false;
    for (const auto& part : notetext::splitNl(notetext::replaceAll(p, "/", "\n")))
        if (part == "..") return false;
    std::error_code ec;
    return fs::exists(notetext::joinPath(root, p), ec);
}

// Lab files that MG-1099 took out of the repository: the first column of its removed-files table. Their text stays in
// the git history (CTest governance.removed_pages_in_history compares each blob) and on research/paper at 4dfaf356b, so
// a note row that cites one still points at real, unchanged evidence.
const char* kRemovedLabFiles = "specs/1099-mg-1099-documentation-consolidation-below-40-docs/removed-lab-files.tsv";

std::set<std::string> removedLabFiles(const fs::path& root) {
    std::set<std::string> out;
    std::string err;
    const auto text = notetext::readUtf8(root / pathFromUtf8(kRemovedLabFiles), &err);
    if (!text) return out;
    for (const auto& line : notetext::splitNl(notetext::replaceAll(*text, "\r", ""))) {
        const auto tab = line.find('\t');
        if (tab == std::string::npos || line.rfind("path\t", 0) == 0 || line.rfind("#", 0) == 0) continue;
        out.insert(line.substr(0, tab));
    }
    return out;
}

bool startsWithAny(std::string_view s, const std::vector<std::string>& prefixes) {
    for (const auto& p : prefixes)
        if (startsWith(s, p)) return true;
    return false;
}

struct Stats {
    int rows = 0, features = 0, newCited = 0, cited = 0, lab = 0;
};

std::vector<std::string> check(const std::string& text, const py::Value& reg, const fs::path& root, Stats* st) {
    std::vector<std::string> errs;
    const auto secs = notetext::sectionMap(text);
    for (const auto& h : kHeadings)
        if (!secs.count(h)) errs.push_back("ERROR structure: missing section '## " + h + "'");
    // sources = {s.get("id"): s ...}: insertion order of first occurrence, last value wins.
    std::vector<std::string> order;
    std::map<std::string, const py::Value*> sources;
    if (const py::Value* list = reg.find("sources"); list && list->isArr())
        for (const auto& s : list->items()) {
            if (!s.isObj()) continue;
            const py::Value* id = s.find("id");
            if (!id || !id->isStr()) continue;
            if (!sources.count(id->str())) order.push_back(id->str());
            sources[id->str()] = &s;
        }
    const py::Value* fmapV = reg.find("feature_map");
    const bool fmapOk = fmapV && fmapV->isObj();
    const auto planIds = round5Ids();
    const std::set<std::string> planIdSet(planIds.begin(), planIds.end());
    const std::set<std::string> removed = removedLabFiles(root);

    const auto rows = table(notetext::sectionOr(secs, "Traceability matrix"));
    std::map<std::string, int> seen;
    std::map<std::string, std::set<std::string>> citedBy;
    std::set<std::string> allCited;
    for (const auto& r : rows) {
        if (r.size() < 6) {
            errs.push_back("ERROR row: '" + (r.empty() ? std::string("?") : r[0]) + "' has " + std::to_string(r.size()) +
                           " cells, 6 required");
            continue;
        }
        const std::string& fid = r[0];
        if (!planIdSet.count(fid)) {
            errs.push_back("ERROR row: feature '" + fid + "' is not a Round 5 ID (MG-612..MG-643)");
            continue;
        }
        seen[fid] += 1;
        const std::pair<const char*, const std::string*> vals[] = {
            {"decision", &r[1]}, {"claim", &r[3]}, {"limit", &r[4]}, {"test", &r[5]}};
        for (const auto& [name, val] : vals)
            if (val->empty() || *val == "-" || *val == "n/a" || *val == "N/A")
                errs.push_back("ERROR row: " + fid + " has an empty " + name + " cell");
        std::set<std::string> sids;
        for (const auto& m : notetext::findall(sidRe(), r[2])) sids.insert("S" + m);
        const auto paths = notetext::findall(pathRe(), r[2]);
        if (sids.empty() && paths.empty()) errs.push_back("ERROR evidence: " + fid + " cites no source ID and no repository path");
        bool anyRegistered = false;
        for (const auto& sid : sids) {
            if (!sources.count(sid)) {
                errs.push_back("ERROR evidence: " + fid + " cites " + sid + ", which is not in the source register");
            } else {
                anyRegistered = true;
                allCited.insert(sid);
                citedBy[sid].insert(fid);
            }
        }
        bool lab = false;
        // Owner 2026-12-05: .autonomy/evidence/ is local only (not in git); a path there need not exist in this checkout.
        // A lab file recorded as removed by MG-1099 need not exist either (see removedLabFiles).
        for (const auto& p : paths) {
            if (!startsWithAny(p, kPathRoots))
                errs.push_back("ERROR evidence: " + fid + " path '" + p + "' is outside the allowed roots");
            else if (!pathExists(root, p) && !startsWith(p, ".autonomy/evidence/") && !removed.count(p))
                errs.push_back("ERROR evidence: " + fid + " path '" + p + "' does not exist");
            else if (startsWith(p, "docs/lab/") && !startsWith(p, "docs/lab/engineering/"))
                lab = true;
        }
        if (!lab && !anyRegistered)
            errs.push_back("ERROR evidence: " + fid + " cites neither a docs/lab path nor a registered source");
    }
    for (const auto& fid : planIds) {
        const int n = seen.count(fid) ? seen[fid] : 0;
        if (n == 0) errs.push_back("ERROR coverage: " + fid + " has no traceability row");
        else if (n > 1) errs.push_back("ERROR coverage: " + fid + " has " + std::to_string(n) + " traceability rows");
    }

    std::vector<std::string> newIds;
    for (const auto& sid : order)
        if (!sid.empty() && allDigits(std::string_view(sid).substr(1)) && kLo <= toInt(sid.substr(1)) && toInt(sid.substr(1)) <= kHi)
            newIds.push_back(sid);
    std::stable_sort(newIds.begin(), newIds.end(),
                     [](const std::string& a, const std::string& b) { return toInt(a.substr(1)) < toInt(b.substr(1)); });
    if (static_cast<int>(newIds.size()) < kMinNew)
        errs.push_back("ERROR range: " + std::to_string(newIds.size()) + " sources in S" + std::to_string(kLo) + "..S" +
                       std::to_string(kHi) + ", at least " + std::to_string(kMinNew) + " required");
    for (const auto& sid : newIds) {
        if (!citedBy.count(sid)) {
            errs.push_back("ERROR range: " + sid + " is registered but cited by no traceability row");
            continue;
        }
        std::set<std::string> informs;
        if (const py::Value* inf = sources[sid]->find("informs"); inf && inf->truthy() && inf->isArr())
            for (const auto& x : inf->items())
                if (x.isStr()) informs.insert(x.str());
        for (const auto& fid : citedBy[sid]) {
            if (!informs.count(fid))
                errs.push_back("ERROR range: " + sid + " is cited by " + fid + " but its informs list lacks " + fid);
            bool listed = false;
            if (fmapOk)
                if (const py::Value* e = fmapV->find(fid); e && e->isObj())
                    if (const py::Value* ss = e->find("sources"); ss && ss->truthy() && ss->isArr())
                        for (const auto& x : ss->items())
                            if (x.isStr() && x.str() == sid) listed = true;
            if (!listed) errs.push_back("ERROR range: feature_map." + fid + " does not list " + sid);
        }
    }

    int nlab = 0;
    for (const auto& r : table(notetext::sectionOr(secs, "Lab evidence index"))) {
        const auto ps = r.empty() ? std::vector<std::string>{} : notetext::findall(pathRe(), r[0]);
        if (ps.empty()) {
            errs.push_back("ERROR lab-index: row '" + (r.empty() ? std::string("?") : r[0]) + "' names no backticked path");
            continue;
        }
        // A lab file recorded as removed by MG-1099 still counts (see removedLabFiles).
        for (const auto& p : ps) {
            if (!startsWith(p, "docs/lab/") || (!pathExists(root, p) && !removed.count(p)))
                errs.push_back("ERROR lab-index: '" + p + "' does not exist under docs/lab/");
            else
                ++nlab;
        }
        if (r.size() < 3 || r[2].empty()) errs.push_back("ERROR lab-index: '" + ps[0] + "' has no limits cell");
    }
    if (nlab < kMinLab)
        errs.push_back("ERROR lab-index: " + std::to_string(nlab) + " lab documents indexed, at least " +
                       std::to_string(kMinLab) + " required");

    int bullets = 0;
    for (const auto& ln : notetext::sectionOr(secs, "Limits"))
        if (startsWith(notetext::lstrip(ln), "- ")) ++bullets;
    if (bullets < kMinLimits)
        errs.push_back("ERROR limits: " + std::to_string(bullets) + " bullets in '## Limits', at least " +
                       std::to_string(kMinLimits) + " required");

    const std::string low = py::lowerAscii(text);
    for (const auto& p : kFabrication)
        if (contains(low, p))
            errs.push_back("ERROR fabrication: phrase '" + p + "' claims listening or human research by this project");
    static const std::regex profile(R"([A-Za-z]:[\\/]+Users[\\/])", std::regex::icase);
    static const std::regex key(R"(sk-ant-[A-Za-z0-9_-]{8,})");
    if (notetext::search(profile, text)) errs.push_back("ERROR hygiene: user-profile path found");
    if (notetext::search(key, text)) errs.push_back("ERROR hygiene: key-shaped string found");
    if (st) {
        st->rows = static_cast<int>(rows.size());
        st->features = 0;
        for (const auto& f : planIds)
            if (seen.count(f) && seen[f] == 1) ++st->features;
        st->newCited = 0;
        for (const auto& s : newIds)
            if (citedBy.count(s)) ++st->newCited;
        st->cited = static_cast<int>(allCited.size());
        st->lab = nlab;
    }
    return errs;
}

// ---- planted mutations (the former --self-test of the Python script) ----

std::string rowOf(const std::string& text, const std::string& fid) {
    for (const auto& ln : notetext::splitNl(text))
        if (startsWith(ln, "| " + fid + " |")) return ln;
    return {};
}
std::string dropRow(const std::string& text, const std::string& fid) {
    std::vector<std::string> kept;
    for (const auto& ln : notetext::splitNl(text))
        if (!startsWith(ln, "| " + fid + " |")) kept.push_back(ln);
    return notetext::join(kept, "\n");
}
std::string setCell(const std::string& text, const std::string& fid, std::size_t idx, const std::string& value) {
    const std::string ln = rowOf(text, fid);
    auto c = notetext::cells(ln);
    if (idx < c.size()) c[idx] = value;
    return notetext::replaceAll(text, ln, "| " + notetext::join(c, " | ") + " |");
}
std::string stripBullets(const std::string& text, const std::string& heading) {
    std::vector<std::string> out;
    bool inside = false;
    for (const auto& ln : notetext::splitNl(text)) {
        if (startsWith(ln, "## ")) inside = py::strip(ln) == "## " + heading;
        if (inside && startsWith(notetext::lstrip(ln), "- ")) continue;
        out.push_back(ln);
    }
    return notetext::join(out, "\n");
}

bool inNewRange(const std::string& id) {
    return id.size() > 1 && allDigits(std::string_view(id).substr(1)) && kLo <= toInt(id.substr(1)) && toInt(id.substr(1)) <= kHi;
}

struct Mutation {
    std::string rule, name, text;
    py::Value reg;
};

std::vector<Mutation> mutations(const std::string& text, const py::Value& reg) {
    std::string newCited;
    for (const auto& s : reg["sources"].items()) {
        const std::string& id = s["id"].str();
        if (startsWith(id, "S11") && inNewRange(id)) {
            newCited = id;
            break;
        }
    }
    const std::string row612 = rowOf(text, "MG-612");
    py::Value noInforms = reg;
    for (auto& s : noInforms["sources"].items())
        if (s["id"].str() == newCited) {
            bool has643 = false;
            for (const auto& x : s["informs"].items()) has643 = has643 || (x.isStr() && x.str() == "MG-643");
            s.set("informs", py::Value::array({py::Value::string(has643 ? "MG-612" : "MG-643")}));
        }
    py::Value noFmap = reg;
    for (auto& e : noFmap["feature_map"].values()) {
        if (!e.isObj()) continue;
        py::Value* ss = e.find("sources");
        if (!ss || !ss->truthy() || !ss->isArr()) continue;
        bool has = false;
        for (const auto& x : ss->items()) has = has || (x.isStr() && x.str() == newCited);
        if (!has) continue;
        py::Value kept = py::Value::array();
        for (const auto& x : ss->items())
            if (!(x.isStr() && x.str() == newCited)) kept.push(x);
        e.set("sources", kept);
    }
    py::Value extra = reg;
    {
        py::Value last = extra["sources"].at(-1);
        last.set("id", py::Value::string("S1149"));
        last.set("informs", py::Value::array({py::Value::string("MG-643")}));
        extra["sources"].push(last);
    }
    py::Value few = reg;
    {
        py::Value kept = py::Value::array();
        for (const auto& s : few["sources"].items())
            if (!inNewRange(s["id"].str())) kept.push(s);
        few.set("sources", kept);
    }
    const std::string row612dup = row612 + "\n" + row612;
    return {
        {"coverage", "drop MG-620 row", dropRow(text, "MG-620"), reg},
        {"coverage", "duplicate MG-612 row", notetext::replaceAll(text, row612, row612dup), reg},
        {"row", "empty limit", setCell(text, "MG-625", 4, ""), reg},
        {"row", "empty test", setCell(text, "MG-630", 5, "-"), reg},
        {"row", "non-Round-5 feature",
         notetext::replaceAll(text, row612, row612 + "\n" + notetext::replaceAll(row612, "MG-612", "MG-611")), reg},
        {"evidence", "unregistered source", setCell(text, "MG-631", 2, "S1148"), reg},
        {"evidence", "missing path", setCell(text, "MG-616", 2, "`docs/lab/no-such-file.md`"), reg},
        {"evidence", "no evidence", setCell(text, "MG-617", 2, "lab notes"), reg},
        {"evidence", "plan path only", setCell(text, "MG-641", 2, "`docs/lab/engineering/rounds/round5/round5-plan.md`"),
         reg},
        {"range", "informs mismatch", text, noInforms},
        {"range", "feature map missing", text, noFmap},
        {"range", "uncited new source", text, extra},
        {"range", "too few new sources", text, few},
        {"lab-index", "stale lab path",
         notetext::replaceAll(text, "| `docs/lab/mcp-trial.md` |", "| `docs/lab/mcp-trial-old.md` |"), reg},
        {"limits", "limits removed", stripBullets(text, "Limits"), reg},
        {"structure", "no-listening section dropped",
         notetext::replaceAll(text, "## No listening or user research", "## Listening"), reg},
        {"fabrication", "listening claim", text + "\nWe listened to every song and preferred H.\n", reg},
        {"fabrication", "participants claim", text + "\nOur participants rated the hooks.\n", reg},
        {"hygiene", "profile path", text + "\nSee " + "C:" + "\\Users\\someone\\x.txt\n", reg},
        {"hygiene", "key string", text + "\n" + "sk-" + "ant-" + "abcdefghijklmnop\n", reg},
    };
}

struct Inputs {
    fs::path root, note, reg;
};

Inputs inputs(const Context& ctx) {
    Inputs in{ctx.root, pathFromUtf8(kNote), pathFromUtf8(kRegister)};
    if (auto v = notetext::option(ctx.args, "--note")) in.note = pathFromUtf8(*v);
    if (auto v = notetext::option(ctx.args, "--register")) in.reg = pathFromUtf8(*v);
    return in;
}

bool load(const Inputs& in, std::string* text, py::Value* reg, std::string* err) {
    auto t = notetext::readUtf8(in.root / in.note, err);
    if (!t) return false;
    auto r = sreg::loadRegister(in.root / in.reg, err);
    if (!r) return false;
    *text = notetext::notePart(*t, "MG-613");
    *reg = std::move(*r);
    return true;
}

int selfTestRun(const Inputs& in, int* total) {
    std::string text, err;
    py::Value reg;
    if (!load(in, &text, &reg, &err)) {
        std::cout << "ERROR cannot read input: " << err << "\n";
        return kExitError;
    }
    const auto base = check(text, reg, in.root, nullptr);
    if (!base.empty()) {
        std::cout << notetext::join(base, "\n") << "\n";
        std::cout << "round5 research negative: baseline is not clean, 0 mutations run, 1 failures\n";
        return kExitDefects;
    }
    const auto muts = mutations(text, reg);
    int failures = 0;
    for (const auto& m : muts) {
        const auto errs = check(m.text, m.reg, in.root, nullptr);
        bool hit = false;
        for (const auto& e : errs) hit = hit || startsWith(e, "ERROR " + m.rule + ":");
        if (!hit) {
            ++failures;
            std::cout << "NOT REJECTED: " << m.name << " (expected rule '" << m.rule << "'); got " << errs.size()
                      << " errors\n";
        }
    }
    if (total) *total = static_cast<int>(muts.size());
    std::cout << "round5 research negative: " << (muts.size() - failures) << "/" << muts.size()
              << " mutations rejected, " << failures << " failures\n";
    return failures == 0 ? kExitOk : kExitDefects;
}

int plant(const Inputs& in, const fs::path& out) {
    std::string text, err;
    py::Value reg;
    if (!load(in, &text, &reg, &err)) {
        std::cout << "ERROR cannot read input: " << err << "\n";
        return kExitError;
    }
    int n = 0;
    auto write = [&](const std::string& name, const std::string& t, const py::Value& r) {
        const fs::path dir = out / notetext::caseDir(name);
        py::writeText(dir / "note.md", t);
        py::writeText(dir / "sources.json", sreg::legacyText(r));
        ++n;
    };
    write("clean copy", text, reg);
    for (const auto& m : mutations(text, reg)) write(m.name, m.text, m.reg);
    std::cout << "round5 research plant: " << n << " cases written\n";
    return kExitOk;
}

int run(const Context& ctx) {
    const Inputs in = inputs(ctx);
    if (auto out = notetext::option(ctx.args, "--plant")) return plant(in, pathFromUtf8(*out));
    std::string text, err;
    py::Value reg;
    if (!load(in, &text, &reg, &err)) {
        std::cout << "ERROR cannot read input: " << err << "\n";
        return kExitError;
    }
    if (notetext::flag(ctx.args, "--dump-register")) {
        std::cout << py::dumps(reg, 2, false) << "\n";
        return kExitOk;
    }
    Stats st;
    const auto errs = check(text, reg, in.root, &st);
    if (!errs.empty()) {
        std::cout << notetext::join(errs, "\n") << "\n";
        std::cout << "FAIL: " << errs.size() << " defect(s)\n";
        return kExitDefects;
    }
    std::cout << "round5 research MG-613: " << st.features << "/" << round5Ids().size() << " features, " << st.rows
              << " rows, " << st.newCited << " new sources cited, " << st.cited << " sources cited, " << st.lab
              << " lab documents, 0 defects\n";
    return kExitOk;
}

void selfTest(Cases& cases, const Context& ctx) {
    Context c = ctx;
    c.args.clear();
    int total = 0;
    const int exit = selfTestRun(inputs(c), &total);
    cases.expect("mutations", exit == kExitOk, "a planted mutation was not rejected (see NOT REJECTED lines)");
    cases.expect("mutation-count", total == 20, "expected 20 planted mutations");
    // Unreadable note: exit 2.
    TempTree t("r5");
    Context missing = c;
    missing.root = t.root();
    const auto o = runCaptured(run, missing);
    cases.expect("missing-note", o.exit == kExitError && o.contains("ERROR cannot read input:"), "expected exit 2");
}

}  // namespace

MG_REPO_CHECK(song_craft_register, "round5-research", "Round 5 song craft research register (MG-613)", run, selfTest);

}  // namespace mg::repo_check
