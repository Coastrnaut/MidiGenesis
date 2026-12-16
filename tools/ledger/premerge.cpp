// MG-840: `mg_ledger premerge check|order|frozen ...`, port of scripts/premerge_check.py (MG-652,
// RP-167 P1/P4/P5): lead-side pre-merge checks. Offline; never writes anything.
//
//   premerge check  [--repo DIR] [--branch REF] [--base REF] [--ledger-ref REF | --ledger FILE] [--feature MG-NNN]...
//                   [--all] [--from N] [--json]
//   premerge order  BRANCH... [--repo DIR] [--base REF]
//   premerge frozen [--repo DIR] [--rev REF] [--ledger-ref REF | --ledger FILE] [--from N] [--all]
//
// check: STALE when a gated spec.md/plan.md/checklists/*.md blob differs between the feature's source_revision and the
// file the merge would produce (wording notes accepted), UNTICKED for open `- [ ]` items in checklists the branch
// changes or that belong to a --feature. order: golden-touching branches last. frozen: FROZEN-DRIFT,
// AMENDMENT-UNREFERENCED and NO-REVISION after the gated revision (frozen-findings code shared with `lint`).
//
// Same stdout lines, --json output (json.dumps indent=2) and exit codes as the Python tool: 0 no finding, 1 findings,
// 2 usage, repository or ledger error (`premerge_check: ERROR ...` on stderr). --repo defaults to the repository root
// (global --root, else the enclosing checkout). All blob ids of `check` come from one `git cat-file --batch-check`.
// Intended differences (plan A4/A5): git's own stderr text is not appended to `git ... failed` errors (process.h
// discards it), argparse usage text names `mg_ledger premerge`, prefix abbreviations of options are not accepted.
// Accepts the slot hook arguments of cmake/agent_slot.cmake unchanged: `check --repo <slot> --branch HEAD --base <BASE>
// [--feature MG-NNN]`.
#include "part4_cli.h"

#include "archive.h"
#include "commands.h"
#include "ledger.h"
#include "output.h"
#include "premerge.h"
#include "process.h"
#include "pyfmt.h"
#include "pyjson.h"
#include "repath.h"
#include "text.h"

#include <chrono>
#include <cstdio>
#include <map>
#include <set>
#include <system_error>

namespace mgledger {

namespace {

const char* const kLedgerRel = ".autonomy/ledger.json";
const long long kRound6First = 644;
const char* const kGoldenDir = "tests/fixtures/";
const char* const kGenerated[] = {"tests/resources/generated/engineering/rounds/round3/ux/inventory.md",
                                  "tools/repo_check/data/ux/inventory.json",
                                  "docs/lab/engineering/reports/feature-evidence.md",
                                  "docs/lab/engineering/rounds/round2/owner-review.md"};

const char* const kUsage =
    "usage: mg_ledger premerge [-h] {check,order,frozen} ...\n";

bool startsWith(const std::string& s, const std::string& p) { return s.compare(0, p.size(), p) == 0; }
bool endsWith(const std::string& s, const std::string& p) {
    return s.size() >= p.size() && s.compare(s.size() - p.size(), p.size(), p) == 0;
}

// text.splitlines() of git output already decoded with universal newlines
std::vector<std::string> lines(const std::string& text) {
    std::vector<std::string> out;
    size_t a = 0;
    while (a < text.size()) {
        size_t b = text.find('\n', a);
        if (b == std::string::npos) b = text.size();
        out.push_back(text.substr(a, b - a));
        a = b + 1;
    }
    return out;
}

std::vector<std::string> nonEmptyLines(const std::string& text) {
    std::vector<std::string> out;
    for (auto& l : lines(text))
        if (!l.empty()) out.push_back(l);
    return out;
}

std::string strip(const std::string& s) { return u32ToWtf8(pyStrip(wtf8ToU32(s))); }

bool truthy(const Value* v) { return v && pyTruthy(*v); }

// num(): int of MG-(\d+), -1 otherwise (re.fullmatch on a non-str raises TypeError)
long long num(const Value* fid) {
    if (!truthy(fid)) return -1;
    if (!fid->isString()) throw PythonError("TypeError: expected string or bytes-like object");
    const std::string& s = fid->text;
    if (s.size() < 4 || s.compare(0, 3, "MG-") != 0) return -1;
    for (size_t i = 3; i < s.size(); ++i)
        if (!isPyDigit(static_cast<unsigned char>(s[i]))) return -1;
    return pyIntOfString(s.substr(3));
}
long long numStr(const std::string& s) {
    Value v = Value::str(s);
    return num(&v);
}

std::string fmt03(long long n) {
    std::string t = std::to_string(n);
    if (n >= 0 && t.size() < 3) t = std::string(3 - t.size(), '0') + t;
    return t;
}

const std::string& reqStr(const Value* v, const char* what) {
    if (!v || !v->isString()) throw PythonError(std::string("TypeError: ") + what + " is not a str");
    return v->text;
}

// git(..., check=False): stdout whatever the exit code
std::string gitNoCheck(const fs::path& repo, const std::vector<std::string>& args) {
    ProcessResult r = runGit(repo, args);
    return u32ToWtf8(decodeUtf8Replace(universalNewlines(r.out)));
}

// blob_ids(): blob id per `<rev>:<path>` spec (nullopt when missing), from one cat-file call. The default batch-check
// format ("<id> <type> <size>" / "<spec> missing") is used because process.h cannot pass '%' on every platform; the
// ids found are the same as with Python's "%(objectname) %(objecttype)".
std::vector<std::optional<std::string>> blobIds(const fs::path& repo, const std::vector<std::string>& specs) {
    std::vector<std::optional<std::string>> res;
    if (specs.empty()) return res;
    std::string in;
    for (const auto& s : specs) in += s + "\n";
    std::vector<std::string> out = lines(premergeGit(repo, {"cat-file", "--batch-check"}, in));
    for (size_t i = 0; i < out.size() && i < specs.size(); ++i) {
        std::vector<std::u32string> parts = pySplitWs(wtf8ToU32(out[i]));
        bool digits = parts.size() == 3 && !parts[2].empty();
        if (digits)
            for (char32_t c : parts[2])
                if (c < U'0' || c > U'9') digits = false;
        res.push_back(digits && parts[1] == U"blob" ? std::optional<std::string>(u32ToWtf8(parts[0])) : std::nullopt);
    }
    // Python indexes ids[4*i:4*i+4] of a shorter list: missing entries unpack as an error (ValueError)
    if (res.size() < specs.size()) throw PythonError("ValueError: not enough values to unpack");
    return res;
}

// tracked_docs(): spec.md, plan.md and checklists/*.md among the paths of one spec directory (relative to it)
std::vector<std::string> trackedDocs(const std::vector<std::string>& paths, const std::string& sp) {
    std::vector<std::string> out;
    const std::string pre = sp + "/";
    for (const auto& p : paths) {
        if (!startsWith(p, pre)) continue;
        std::string r = p.substr(pre.size());
        size_t slashes = 0;
        for (char c : r) slashes += c == '/';
        if (r == "spec.md" || r == "plan.md" || (startsWith(r, "checklists/") && endsWith(r, ".md") && slashes == 1))
            out.push_back(r);
    }
    return out;
}

// ^specs/[^/]+/checklists/[^/]+\.md$
bool isChecklistPath(const std::string& p) {
    if (!startsWith(p, "specs/")) return false;
    size_t a = 6, b = p.find('/', a);
    if (b == std::string::npos || b == a) return false;
    if (p.compare(b, 12, "/checklists/") != 0) return false;
    std::string name = p.substr(b + 12);
    return name.size() > 3 && name.find('/') == std::string::npos && endsWith(name, ".md");
}

// len(re.findall(r"^\s*- \[ \]", text, re.M))
long long openItems(const std::string& text) {
    long long n = 0;
    for (const auto& l : lines(text)) {
        std::u32string u = wtf8ToU32(l);
        size_t i = 0;
        while (i < u.size() && isPySpace(u[i])) ++i;
        if (u.compare(i, 5, U"- [ ]") == 0) ++n;
    }
    return n;
}

// ^specs/\d+-mg-(\d+)-  -> the digits, nullopt when it does not match
std::optional<std::string> boundId(const std::string& p) {
    if (!startsWith(p, "specs/")) return std::nullopt;
    size_t i = 6, d = i;
    while (i < p.size() && isPyDigit(static_cast<unsigned char>(p[i]))) ++i;
    if (i == d || p.compare(i, 4, "-mg-") != 0) return std::nullopt;
    i += 4;
    size_t g = i;
    while (i < p.size() && isPyDigit(static_cast<unsigned char>(p[i]))) ++i;
    if (i == g || i >= p.size() || p[i] != '-') return std::nullopt;
    return p.substr(g, i - g);
}

std::vector<const Value*> passFeatures(const Value& led) {
    std::vector<const Value*> out;
    for (const Value& f : pyItem(led, "features").arr) {
        const Value* st = pyGet(f, "state");
        // owner decision 97: an archived row has no spec folder to keep fresh (its spec is read at its revision)
        if (st && st->isString() && st->text == "pass" && !isArchivedRow(f)) out.push_back(&f);
    }
    return out;
}

// load_ledger(repo, ref, file)
Value loadPremergeLedger(const fs::path& repo, const std::string& ref, const std::optional<std::string>& file) {
    const std::string shown = file ? *file : ref + ":" + kLedgerRel;
    Value d;
    try {
        if (file) {
            std::string err;
            auto v = readJsonFile(pathFromUtf8(*file), pyPathStr(*file), err);
            if (!v) throw PremergeUsageError(err);
            d = std::move(*v);
        } else {
            std::string text = premergeGit(repo, {"show", ref + ":" + kLedgerRel});
            try {
                d = parse(text);
            } catch (const ParseError& e) {
                throw PremergeUsageError(e.what());
            }
        }
        if (!d.isObject()) throw PythonError("AttributeError: the ledger has no attribute 'get'");
        const Value* f = d.find("features");
        if (!f || !f->isArray()) throw PremergeUsageError("no features list");
    } catch (const PremergeUsageError& e) {
        throw PremergeUsageError("unreadable ledger (" + shown + "): " + e.what());
    }
    return d;
}

// ------------------------------------------------------------------------------------------------------------ check
struct CheckResult {
    std::vector<PremergeFinding> findings;
    size_t scope = 0;
};

CheckResult check(const fs::path& repo, const std::string& branch, const std::string& base, const Value& led,
                  const std::vector<std::string>& features, bool all, long long frm) {
    const std::string bsha = premergeResolve(repo, branch);
    const std::string baseSha = premergeResolve(repo, base);
    const std::string mb = strip(premergeGit(repo, {"merge-base", baseSha, bsha}));
    const std::vector<std::string> changed =
        nonEmptyLines(premergeGit(repo, {"diff", "--name-only", "--no-renames", mb, bsha}));
    std::map<std::string, const Value*> byId;  // {f["id"]: f}; only str ids can be looked up by a --feature
    for (const Value& f : pyItem(led, "features").arr) {
        const Value& id = pyItem(f, "id");
        if (id.isString()) byId[id.text] = &f;
    }
    for (const auto& fid : features)
        if (numStr(fid) < 0) throw PremergeUsageError("bad feature id " + fid + " (expected MG-NNN)");
    std::vector<const Value*> scope;
    for (const Value* f : passFeatures(led)) {
        const Value* spv = pyGet(*f, "spec_path");
        if (!truthy(pyGet(*f, "source_revision")) || !truthy(spv)) continue;
        const std::string& sp = reqStr(spv, "spec_path");
        bool touched = false;
        for (const auto& p : changed)
            if (startsWith(p, sp + "/")) touched = true;
        bool named = false;
        const Value& id = pyItem(*f, "id");
        if (!(all || touched) && id.isString())
            for (const auto& x : features)
                if (x == id.text) named = true;
        if (all || touched || named || num(&id) >= frm) scope.push_back(f);
    }
    CheckResult res;
    res.scope = scope.size();
    const std::vector<std::string> branchSpecs =
        nonEmptyLines(premergeGit(repo, {"ls-tree", "-r", "--name-only", bsha, "--", "specs/"}));
    // One `git ls-tree` per distinct gated revision (all its spec paths as pathspecs) instead of one per feature:
    // under parallel load a process per feature pushed the repository check past the 10 s hook limit (gate AD
    // known-flaky, governance.r6_premerge_freshness). trackedDocs() filters each listing by its feature's spec path.
    std::map<std::string, std::vector<std::string>> specsByRev;
    for (const Value* f : scope) {
        const std::string rev = pyStr(pyItem(*f, "source_revision"));
        if (!rev.empty()) specsByRev[rev].push_back(reqStr(pyGet(*f, "spec_path"), "spec_path") + "/");
    }
    std::map<std::string, std::vector<std::string>> pathsByRev;
    for (const auto& [rev, specs] : specsByRev) {
        std::vector<std::string> args = {"ls-tree", "-r", "--name-only", rev, "--"};
        args.insert(args.end(), specs.begin(), specs.end());
        pathsByRev[rev] = nonEmptyLines(gitNoCheck(repo, args));
    }
    static const std::vector<std::string> kNoPaths;
    std::vector<std::string> queries;
    std::vector<std::pair<const Value*, std::string>> keys;
    for (const Value* f : scope) {
        const std::string& sp = reqStr(pyGet(*f, "spec_path"), "spec_path");
        const std::string rev = pyStr(pyItem(*f, "source_revision"));
        const auto found = pathsByRev.find(rev);
        const std::vector<std::string>& revPaths = found == pathsByRev.end() ? kNoPaths : found->second;
        std::set<std::string> docs;
        for (auto& r : trackedDocs(branchSpecs, sp)) docs.insert(r);
        for (auto& r : trackedDocs(revPaths, sp)) docs.insert(r);
        for (const auto& rel : docs) {
            keys.push_back({f, rel});
            for (const std::string* r : {&rev, &bsha, &mb, &baseSha}) queries.push_back(*r + ":" + sp + "/" + rel);
        }
    }
    const auto ids = blobIds(repo, queries);
    // chore C39: a changed gated doc that a recorded repath explains (reversed it equals the gated blob) is not stale
    // The substitutions come from the checked ledger and from the branch's own ledger: a folder-move branch records
    // its repath pairs together with the move (lead decision, chore C39); repathAccepts still refuses registration.
    Value rep;
    rep.kind = Value::Kind::Object;
    {
        Value list;
        list.kind = Value::Kind::Array;
        if (const Value* r = led.find("path_repins"); r && r->isArray()) list.arr = r->arr;
        bool drift = false;  // read the branch ledger only when some gated doc differs (keeps the hook fast)
        for (size_t i = 0; i < keys.size() && !drift; ++i)
            drift = ids[4 * i] != (ids[4 * i + 1] != ids[4 * i + 2] ? ids[4 * i + 1] : ids[4 * i + 3]);
        ProcessResult shown;
        if (drift) shown = runGit(repo, {"show", bsha + ":" + kLedgerRel});
        if (drift && shown.rc == 0) {
            try {
                const Value bl = parse(shown.out);
                if (const Value* r = bl.isObject() ? bl.find("path_repins") : nullptr; r && r->isArray())
                    for (const Value& e : r->arr) list.arr.push_back(e);
            } catch (const std::exception&) {
            }
        }
        rep.set("path_repins", std::move(list));
    }
    const bool repins = hasRepins(rep);
    std::vector<RepathItem> repathItems;
    std::vector<size_t> repathAt;
    for (size_t i = 0; i < keys.size(); ++i) {
        const Value& f = *keys[i].first;
        const std::string& rel = keys[i].second;
        const auto &old = ids[4 * i], &br = ids[4 * i + 1], &atMb = ids[4 * i + 2], &atBase = ids[4 * i + 3];
        // the file the merge would produce: the branch's version when the branch changed it, otherwise the base's
        const std::optional<std::string> nw = br != atMb ? br : atBase;
        if (old != nw && !premergeWordingOk(f, rel, nw)) {
            const char* what = !old ? "missing at gated revision" : (!nw ? "removed on branch" : "changed");
            const Value& src = pyItem(f, "source_revision");
            PremergeFinding fd{"STALE", pyStr(pyItem(f, "id")), pyStr(pyItem(f, "spec_path")) + "/" + rel,
                               std::string(what) + " after gated revision " +
                                   pySliceTo(reqStr(&src, "source_revision"), 10)};
            if (repins && old && nw) {
                const std::string path = reqStr(pyGet(f, "spec_path"), "spec_path") + "/" + rel;
                const std::string& at = br != atMb ? bsha : baseSha;
                repathItems.push_back({reqStr(&src, "source_revision") + ":" + path, at + ":" + path, path});
                repathAt.push_back(res.findings.size());
            }
            res.findings.push_back(std::move(fd));
        }
    }
    if (!repathItems.empty()) {
        // the merge result's registration applies: the branch's when it changed the file, else the base's; both are
        // read at the branch head, whose registration a branch must not have changed (registration-unchanged check)
        const std::vector<bool> ok = repathAccepts(repo, rep, bsha, repathItems);
        std::vector<bool> drop(res.findings.size(), false);
        for (size_t i = 0; i < ok.size(); ++i) drop[repathAt[i]] = ok[i];
        std::vector<PremergeFinding> kept;
        for (size_t i = 0; i < res.findings.size(); ++i)
            if (!drop[i]) kept.push_back(std::move(res.findings[i]));
        res.findings = std::move(kept);
    }
    // MG-1001 (lead QA item 3): a named feature whose enforced later-id ordering predecessor has not passed is not
    // ready to merge or record, whatever the id order
    for (const auto& fid : features)
        for (const auto& e : laterIdEdges(pyItem(led, "features")))
            if (e.enforced && e.from == fid) {
                auto it = byId.find(e.to);
                if (it == byId.end() || !(pyGet(*it->second, "state") && pyGet(*it->second, "state")->isString() && pyGet(*it->second, "state")->text == "pass"))
                    res.findings.push_back({"ORDER", fid, e.to, "later-id ordering predecessor not passed"});
            }
    // open checklist items: checklists the branch changes, plus every checklist of a --feature
    std::set<std::string> lists;
    for (const auto& p : changed)
        if (isChecklistPath(p)) lists.insert(p);
    for (const auto& fid : features) {
        // the slot's feature may not be in the ledger yet (planned, bound from its plan entry): specs/NNN-mg-NNN-*
        std::string sp;
        auto it = byId.find(fid);
        if (it != byId.end() && pyTruthy(*it->second)) {
            const Value* v = pyGet(*it->second, "spec_path");
            if (truthy(v)) sp = reqStr(v, "spec_path");
        }
        const long long n = numStr(fid);
        const std::string pref = "specs/" + fmt03(n) + "-mg-" + fmt03(n) + "-";
        for (const auto& p : branchSpecs)
            if (isChecklistPath(p) && ((!sp.empty() && startsWith(p, sp + "/")) || startsWith(p, pref))) lists.insert(p);
    }
    for (const auto& p : lists) {
        const long long n = openItems(gitNoCheck(repo, {"show", bsha + ":" + p}));
        if (!n) continue;
        std::optional<std::string> owner;
        for (const Value& f : pyItem(led, "features").arr) {
            const Value* spv = pyGet(f, "spec_path");
            if (truthy(spv) && startsWith(p, reqStr(spv, "spec_path") + "/")) {
                owner = pyStr(pyItem(f, "id"));
                break;
            }
        }
        if (!owner) {  // a feature bound on the branch but not yet in the ledger: specs/NNN-mg-NNN-...
            auto m = boundId(p);
            owner = m ? "MG-" + *m : "-";
        }
        res.findings.push_back({"UNTICKED", *owner, p, std::to_string(n) + " open item(s)"});
    }
    return res;
}

// ------------------------------------------------------------------------------------------------------------ order
bool isGolden(const std::string& path) {
    size_t s = path.rfind('/');
    std::string name = s == std::string::npos ? path : path.substr(s + 1);
    return startsWith(path, kGoldenDir) || u32ToWtf8(pyLower(wtf8ToU32(name))).find("golden") != std::string::npos ||
           name.find(".expected.") != std::string::npos;
}

struct OrderRow {
    std::string branch;
    std::vector<std::string> golden, generated;
};

std::vector<OrderRow> mergeOrder(const fs::path& repo, const std::vector<std::string>& branches, const std::string& base) {
    const std::string baseSha = premergeResolve(repo, base);
    std::vector<OrderRow> rows;
    for (const auto& b : branches) {
        const std::string sha = premergeResolve(repo, b);
        const std::string mb = strip(premergeGit(repo, {"merge-base", baseSha, sha}));
        OrderRow r{b, {}, {}};
        for (const auto& p : nonEmptyLines(premergeGit(repo, {"diff", "--name-only", "--no-renames", mb, sha}))) {
            if (isGolden(p)) r.golden.push_back(p);
            for (const char* g : kGenerated)
                if (p == g) r.generated.push_back(p);
        }
        rows.push_back(std::move(r));
    }
    std::vector<OrderRow> out;
    for (auto& r : rows)
        if (r.golden.empty()) out.push_back(r);
    for (auto& r : rows)
        if (!r.golden.empty()) out.push_back(r);
    return out;
}

std::string join(const std::vector<std::string>& v, const std::string& sep) {
    std::string s;
    for (size_t i = 0; i < v.size(); ++i) s += (i ? sep : "") + v[i];
    return s;
}

// ------------------------------------------------------------------------------------------------------------- emit
int emit(const std::vector<PremergeFinding>& findings, const std::string& tool, const std::string& extra, bool asJson) {
    if (asJson) {
        Value doc;
        doc.kind = Value::Kind::Object;
        doc.set("tool", Value::str(tool));
        doc.set("ok", Value::boolean(findings.empty()));
        doc.set("summary", Value::str(extra));
        Value list;
        list.kind = Value::Kind::Array;
        for (const auto& f : findings) {
            Value o;
            o.kind = Value::Kind::Object;
            o.set("code", Value::str(f.code));
            o.set("id", Value::str(f.id));
            o.set("path", Value::str(f.path));
            o.set("detail", Value::str(f.detail));
            list.arr.push_back(std::move(o));
        }
        doc.set("findings", std::move(list));
        DumpOptions o;
        o.indent = 2;
        o.itemSep = ",";
        printLine(pyDumps(doc, o));
    } else {
        for (const auto& f : findings) printLine(f.code + " " + f.id + " " + f.path + " (" + f.detail + ")");
        printLine("premerge_check " + tool + ": " + (findings.empty() ? "OK" : "FAIL") + " (" + extra + ")");
    }
    return findings.empty() ? 0 : 1;
}

std::string seconds(std::chrono::steady_clock::time_point t0) {
    const double t = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    char buf[64];
    std::snprintf(buf, sizeof buf, "%.1f", t);
    return buf;
}

// ----------------------------------------------------------------------------------------------------------- argparse
struct Args {
    std::string cmd;
    std::string repo, branch = "HEAD", base = "main", rev = "HEAD";
    std::vector<std::string> features, branches;
    bool all = false, json = false;
    std::optional<std::string> ledgerRef, ledger;
    long long frm = kRound6First;
};

int usageError(const std::string& sub, const std::string& why) {
    std::fflush(stdout);
    std::fprintf(stderr, "%smg_ledger premerge%s: error: %s\n", kUsage, sub.empty() ? "" : (" " + sub).c_str(),
                 why.c_str());
    return 2;
}

void printHelp(const std::string& sub) {
    if (sub == "check")
        printLine("usage: mg_ledger premerge check [-h] [--branch BRANCH] [--base BASE] [--feature FEATURE] [--all] [--json]\n"
                  "                                [--repo REPO] [--ledger-ref LEDGER_REF] [--ledger LEDGER] [--from FRM]");
    else if (sub == "order")
        printLine("usage: mg_ledger premerge order [-h] [--base BASE] [--repo REPO] branches [branches ...]");
    else if (sub == "frozen")
        printLine("usage: mg_ledger premerge frozen [-h] [--rev REV] [--all] [--repo REPO] [--ledger-ref LEDGER_REF]\n"
                  "                                 [--ledger LEDGER] [--from FRM]");
    else
        printLine(std::string(kUsage) +
                  "\nMG-652 (R6-250, RP-167 P1/P4/P5): lead-side pre-merge checks (MG-840 C++ port; the Python script was retired by MG-873).\n\n"
                  "positional arguments:\n  {check,order,frozen}\n\noptions:\n  -h, --help            show this help message and exit");
    std::fflush(stdout);
}

// argparse's "looks like a negative number" (no option of these parsers looks like one)
bool negativeNumber(const std::string& s) {
    if (s.size() < 2 || s[0] != '-') return false;
    bool dot = false, digit = false;
    for (size_t i = 1; i < s.size(); ++i) {
        if (s[i] == '.' && !dot) dot = true;
        else if (s[i] >= '0' && s[i] <= '9') digit = true;
        else return false;
    }
    return digit;
}

// 0 parsed, 1 help printed (exit 0), 2 usage error printed
int parseArgs(const std::vector<std::string>& in, Args& a) {
    if (in.empty()) return usageError("", "the following arguments are required: cmd");
    const std::string& c = in[0];
    if (c == "-h" || c == "--help") {
        printHelp("");
        return 1;
    }
    if (c != "check" && c != "order" && c != "frozen")
        return usageError("", "argument cmd: invalid choice: " + pyReprString(c) +
                                  " (choose from 'check', 'order', 'frozen')");
    a.cmd = c;
    // option -> kind: v value, f flag, a append
    std::map<std::string, char> opts = {{"--repo", 'v'}};
    if (c == "check") {
        for (const char* o : {"--branch", "--base", "--ledger-ref", "--ledger", "--from"}) opts[o] = 'v';
        opts["--feature"] = 'a';
        opts["--all"] = 'f';
        opts["--json"] = 'f';
    } else if (c == "order") {
        opts["--base"] = 'v';
    } else {
        for (const char* o : {"--rev", "--ledger-ref", "--ledger", "--from"}) opts[o] = 'v';
        opts["--all"] = 'f';
    }
    std::vector<std::string> extras;
    bool positionalsDone = false, inPositionals = false, dashdash = false;
    std::optional<std::string> fromText;
    for (size_t i = 1; i < in.size(); ++i) {
        const std::string& t = in[i];
        const bool isOpt = !dashdash && t.size() > 1 && t[0] == '-' && !negativeNumber(t);
        if (!dashdash && t == "--") {
            dashdash = true;
            continue;
        }
        if (!isOpt) {
            if (c == "order" && !positionalsDone) {
                a.branches.push_back(t);
                inPositionals = true;
            } else {
                extras.push_back(t);
            }
            continue;
        }
        if (inPositionals) {
            positionalsDone = true;
            inPositionals = false;
        }
        if (t == "-h" || t == "--help") {
            printHelp(c);
            return 1;
        }
        size_t eq = t.find('=');
        std::string name = t.substr(0, eq);
        auto it = opts.find(name);
        if (!startsWith(t, "--") || it == opts.end()) {
            extras.push_back(t);
            continue;
        }
        std::string value;
        if (it->second == 'f') {
            if (eq != std::string::npos) return usageError(c, "argument " + name + ": ignored explicit argument " +
                                                                  pyReprString(t.substr(eq + 1)));
            if (name == "--all") a.all = true;
            else a.json = true;
            continue;
        }
        if (eq != std::string::npos) {
            value = t.substr(eq + 1);
        } else {
            if (i + 1 >= in.size() || (in[i + 1].size() > 1 && in[i + 1][0] == '-' && !negativeNumber(in[i + 1])))
                return usageError(c, "argument " + name + ": expected one argument");
            value = in[++i];
        }
        if (name == "--repo") a.repo = value;
        else if (name == "--branch") a.branch = value;
        else if (name == "--base") a.base = value;
        else if (name == "--rev") a.rev = value;
        else if (name == "--ledger-ref") a.ledgerRef = value;
        else if (name == "--ledger") a.ledger = value;
        else if (name == "--feature") a.features.push_back(value);
        else if (name == "--from") fromText = value;
    }
    if (fromText) {
        try {
            a.frm = pyIntOfString(*fromText);
        } catch (const PythonError&) {
            return usageError(c, "argument --from: invalid int value: " + pyReprString(*fromText));
        }
    }
    if (c == "order" && a.branches.empty()) return usageError(c, "the following arguments are required: branches");
    if (!extras.empty()) {
        std::fflush(stdout);
        std::fprintf(stderr, "%smg_ledger premerge: error: unrecognized arguments: %s\n", kUsage,
                     join(extras, " ").c_str());
        return 2;
    }
    return 0;
}

}  // namespace

int runPremerge(const std::vector<std::string>& args, const std::optional<std::filesystem::path>& root) {
    Args a;
    {
        std::error_code ec;
        auto paths = resolvePaths(root);
        a.repo = pyPathStr(pathToUtf8(paths ? paths->root : fs::current_path(ec)));
    }
    int pr = parseArgs(args, a);
    if (pr == 1) return 0;
    if (pr == 2) return 2;
    const fs::path repo = pathFromUtf8(a.repo);
    const auto t0 = std::chrono::steady_clock::now();
    try {
        std::error_code ec;
        if (!fs::is_directory(repo, ec))
            throw PythonError("FileNotFoundError: [WinError 267] The directory name is invalid: " + pyReprString(a.repo));
        if (!fs::exists(repo / ".git", ec) && strip(gitNoCheck(repo, {"rev-parse", "--git-dir"})).empty())
            throw PremergeUsageError("not a git repository: " + pyPathStr(a.repo));
        if (a.cmd == "check") {
            const Value led = loadPremergeLedger(repo, a.ledgerRef && !a.ledgerRef->empty() ? *a.ledgerRef : a.base, a.ledger);
            CheckResult r = check(repo, a.branch, a.base, led, a.features, a.all, a.frm);
            return emit(r.findings, "check", std::to_string(r.scope) + " features in scope, " + seconds(t0) + " s", a.json);
        }
        if (a.cmd == "order") {
            size_t i = 0;
            for (const auto& r : mergeOrder(repo, a.branches, a.base)) {
                printLine(std::to_string(++i) + " " + r.branch + (r.golden.empty() ? "" : " golden: " + join(r.golden, ", ")) +
                          (r.generated.empty() ? "" : " regenerate: " + join(r.generated, ", ")));
            }
            return 0;
        }
        const Value led = loadPremergeLedger(repo, a.ledgerRef && !a.ledgerRef->empty() ? *a.ledgerRef : a.rev, a.ledger);
        auto findings = premergeFrozenFindings(repo, a.rev, led, a.frm, a.all);
        return emit(findings, "frozen",
                    (a.all ? std::string("all") : "MG-" + std::to_string(a.frm) + "+") + " pass features, " + seconds(t0) + " s",
                    false);
    } catch (const PremergeUsageError& e) {
        std::fflush(stdout);
        std::fprintf(stderr, "premerge_check: ERROR %s\n", e.what());
        return 2;
    }
}

}  // namespace mgledger
