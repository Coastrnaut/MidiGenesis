// Baseline integrity check (MG-839, R6-263). See baseline.h; each step mirrors baseline_check.py.
#include "baseline.h"

#include "ledger.h"
#include "process.h"
#include "pyfmt.h"
#include "pyjson.h"
#include "reports.h"
#include "sha256.h"
#include "text.h"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <map>
#include <optional>
#include <set>
#include <system_error>

namespace mgledger {

namespace fs = std::filesystem;

namespace {

const char* const kDigestRel = "ledger/baseline/round1-records.json";
const char* const kReconRel = "ledger/baseline/reconciliation.json";
const char* const kReportRel = "docs/lab/engineering/rounds/round2/baseline.md";

std::vector<std::string> hist() {
    std::vector<std::string> h;
    char buf[16];
    for (int i = 1; i <= 136; ++i) {
        std::snprintf(buf, sizeof buf, "MG-%03d", i);
        h.push_back(buf);
    }
    return h;
}

std::vector<std::string> superseded() {
    std::vector<std::string> s;
    char buf[16];
    for (int i = 69; i < 76; ++i) {
        std::snprintf(buf, sizeof buf, "MG-%03d", i);
        s.push_back(buf);
    }
    s.push_back("MG-128");
    return s;
}

void say(const std::string& s) {
    pyWrite(s);
    pyWrite("\n");
}

int usage(const std::string& why) {
    std::fprintf(stderr, "mg_ledger baseline: %s\nusage: mg_ledger baseline freeze [--snapshot REV] [--force] [--root DIR]\n"
                         "       mg_ledger baseline check [--root DIR] [--no-git]\n"
                         "       mg_ledger baseline report [--check-stale] [--root DIR]\n"
                         "       mg_ledger baseline evidence-paths [--root DIR]\n", why.c_str());
    return 2;
}

// load_json(p): json.loads(p.read_text(encoding="utf-8")); throws std::runtime_error (OSError/ValueError) or
// PythonError
Value loadJson(const fs::path& p) {
    auto bytes = readFileBytes(p);
    if (!bytes) throw std::runtime_error("[Errno 2] No such file or directory: " + pyReprString(pathToUtf8(p)));
    if (!decodeUtf8Strict(*bytes)) throw std::runtime_error("'utf-8' codec can't decode " + pathToUtf8(p));
    try {
        return parse(universalNewlines(*bytes));
    } catch (const ParseError& e) {
        throw std::runtime_error(e.what());
    }
}

std::optional<Value> gitLedger(const fs::path& repo, const std::string& rev) {
    ProcessResult r = runGit(repo, {"show", rev + ":" + kLedgerRel});
    if (r.rc != 0) r = runGit(repo, {"show", rev + ":" + kLegacyLedgerRel});  // revisions before the ledger/ move
    if (r.rc != 0) return std::nullopt;
    if (!decodeUtf8Strict(r.out)) throw PythonError("UnicodeDecodeError in git show output");
    try {
        return parse(r.out);
    } catch (const ParseError& e) {
        throw PythonError(std::string("JSONDecodeError: ") + e.what());
    }
}

std::optional<std::string> gitFull(const fs::path& repo, const std::string& rev) {
    ProcessResult r = runGit(repo, {"rev-parse", rev});
    if (r.rc != 0) return std::nullopt;
    auto u = decodeLocale(r.out);
    if (!u) throw PythonError("UnicodeDecodeError in git rev-parse output");
    return u32ToWtf8(pyStrip(*u));
}

std::string sha(const std::string& b) {
    return sha256Hex(b);
}

struct Item {
    std::optional<Value> path;
    std::optional<Value> want;
};

// evidence_items(rec)
std::vector<Item> evidenceItems(const Value& rec) {
    std::vector<Item> out;
    auto orEmpty = [](const Value* v) { return (v && pyTruthy(*v)) ? pyIter(*v) : std::vector<Value>{}; };
    for (const Value& c : orEmpty(pyGet(rec, "checks"))) {
        const Value* log = pyGet(c, "log");
        if (log && pyTruthy(*log)) {
            const Value* w = pyGet(c, "log_sha256");
            out.push_back({*log, w ? std::optional<Value>(*w) : std::nullopt});
        }
    }
    for (const Value& e : orEmpty(pyGet(rec, "evidence"))) {
        if (e.isString()) {
            out.push_back({e, std::nullopt});
        } else {
            const Value* p = pyGet(e, "path");
            const Value* w = pyGet(e, "sha256");
            out.push_back({p ? std::optional<Value>(*p) : std::nullopt, w ? std::optional<Value>(*w) : std::nullopt});
        }
    }
    const Value* rv = pyGet(rec, "real_validation");
    if (rv && pyTruthy(*rv)) {
        for (const Value& e : orEmpty(pyGet(*rv, "evidence"))) {
            const Value* p = pyGet(e, "path");
            const Value* w = pyGet(e, "sha256");
            out.push_back({p ? std::optional<Value>(*p) : std::nullopt, w ? std::optional<Value>(*w) : std::nullopt});
        }
    }
    return out;
}

bool isFile(const fs::path& p) {
    std::error_code ec;
    return fs::is_regular_file(p, ec);
}

struct Opts {
    std::optional<std::string> root;
    bool noGit = false, force = false, checkStale = false;
    std::string snapshot = "6de8bf2";
};

fs::path dataRoot(const fs::path& repo, const Opts& o) {
    if (!o.root) return repo;
    std::error_code ec;
    fs::path p = fs::weakly_canonical(fs::absolute(pathFromUtf8(*o.root), ec), ec);
    return p;
}

int cmdFreeze(const fs::path& repo, const Opts& o) {
    fs::path out = dataRoot(repo, o) / pathFromUtf8(kDigestRel);
    std::error_code ec;
    if (fs::exists(out, ec) && !o.force) {
        say("refusing to overwrite " + nativeRel(kDigestRel) + " (use --force deliberately)");
        return 2;
    }
    auto led = gitLedger(repo, o.snapshot);
    auto full = gitFull(repo, o.snapshot);
    if (!led || !full) {
        say("snapshot " + o.snapshot + " is not readable from Git");
        return 2;
    }
    std::vector<std::string> H = hist();
    std::vector<Value> feats = pyIter(pyItem(*led, "features"));
    std::map<std::string, const Value*> by;
    bool same = feats.size() == H.size();
    for (size_t i = 0; i < feats.size(); ++i) {
        const Value& id = pyItem(feats[i], "id");
        if (same && !(id.isString() && id.text == H[i])) same = false;
        by[pyHashKey(id)] = &feats[i];
    }
    if (!same) {
        say("snapshot ledger does not contain exactly MG-001..MG-136");
        return 2;
    }
    Value d;
    d.kind = Value::Kind::Object;
    d.set("schema", Value::str("midigenesis.baseline-digest"));
    d.set("version", Value::integer(1));
    d.set("snapshot", Value::str(*full));
    d.set("count", Value::integer(static_cast<long long>(H.size())));
    Value recs;
    recs.kind = Value::Kind::Object;
    for (const auto& i : H) recs.set(i, Value::str(sha(pyCanon(*by.at(pyHashKey(Value::str(i)))))));
    d.set("records", recs);
    fs::create_directories(out.parent_path(), ec);
    if (!writeFileBytes(out, platformNewlines(pyDumpsIndent2Sorted(d, true) + "\n"))) {
        std::fprintf(stderr, "mg_ledger: cannot write %s\n", pathToUtf8(out).c_str());
        return 1;
    }
    say("froze " + std::to_string(H.size()) + " records from " + *full);
    return 0;
}

int cmdCheck(const fs::path& repo, const Opts& o) {
    auto t0 = std::chrono::steady_clock::now();
    fs::path root = dataRoot(repo, o);
    Value led, dig;
    try {
        led = loadJson(root / pathFromUtf8(kLedgerRel));
        dig = loadJson(root / pathFromUtf8(kDigestRel));
    } catch (const std::runtime_error& e) {
        if (dynamic_cast<const PythonError*>(&e)) throw;
        say(std::string("cannot read ledger or digest: ") + e.what());
        return 2;
    }
    const std::vector<std::string> H = hist();
    std::set<std::string> histKeys;
    for (const auto& i : H) histKeys.insert(pyHashKey(Value::str(i)));
    std::vector<std::string> problems;
    const Value* schema = pyGet(dig, "schema");
    const Value* records = pyGet(dig, "records");
    Value emptyObj;
    emptyObj.kind = Value::Kind::Object;
    const Value& recs = records ? *records : emptyObj;
    std::set<std::string> recKeys;
    for (const Value& k : pyIter(recs)) recKeys.insert(pyHashKey(k));
    if (!(schema && schema->isString() && schema->text == "midigenesis.baseline-digest") || recKeys != histKeys)
        problems.push_back("DIGEST invalid schema or record set");
    const Value* r2 = pyGet(led, "round2");
    const Value* baseRev = (r2 && pyTruthy(*r2)) ? pyGet(*r2, "baseline_revision") : nullptr;
    const Value* snapV = pyGet(dig, "snapshot");
    if (baseRev && pyTruthy(*baseRev) && !(snapV && pyEq(*snapV, *baseRev)))
        problems.push_back("DIGEST snapshot " + (snapV ? pyStr(*snapV) : std::string("None")) + " != plan baseline " +
                           pyStr(*baseRev));
    std::vector<Value> feats = pyIter(pyItem(led, "features"));
    std::vector<Value> ids;
    for (const Value& f : feats) ids.push_back(pyItem(f, "id"));
    std::vector<std::string> histIds;
    for (const Value& i : ids)
        if (histKeys.count(pyHashKey(i))) histIds.push_back(i.text);
    if (histIds != H) {
        for (const auto& i : H) {
            auto n = std::count(histIds.begin(), histIds.end(), i);
            if (n != 1) problems.push_back("HISTORY " + i + " " + (n == 0 ? "missing" : "duplicated"));
        }
    }
    bool orderOk = ids.size() >= 136;
    for (size_t k = 0; orderOk && k < 136; ++k) orderOk = ids[k].isString() && ids[k].text == H[k];
    if (!orderOk) problems.push_back("HISTORY order: MG-001..MG-136 must be the first 136 records");
    std::map<std::string, const Value*> by;
    for (const Value& f : feats) by.emplace(pyHashKey(pyItem(f, "id")), &f);  // setdefault: first wins
    std::optional<Value> snap;
    if (!o.noGit) snap = gitLedger(repo, snapV ? pyStr(*snapV) : std::string());
    std::vector<Value> snapFeats;
    std::map<std::string, const Value*> snapBy;
    if (snap && pyTruthy(*snap)) {
        snapFeats = pyIter(pyItem(*snap, "features"));
        for (const Value& f : snapFeats) snapBy[pyHashKey(pyItem(f, "id"))] = &f;
    }
    auto digestOf = [&](const std::string& i) -> const Value* { return pyGet(recs, i); };
    long checked = 0, absent = 0, mismatched = 0;
    for (const auto& i : H) {
        auto it = by.find(pyHashKey(Value::str(i)));
        if (it == by.end()) continue;
        const Value& rec = *it->second;
        const Value* want = digestOf(i);
        std::string h = sha(pyCanon(rec));
        if (!(want && want->isString() && want->text == h)) {
            std::vector<std::string> fields;
            if (!snapBy.empty()) {
                auto sit = snapBy.find(pyHashKey(Value::str(i)));
                if (sit == snapBy.end()) throw PythonError("KeyError: '" + i + "'");
                const Value& s = *sit->second;
                std::set<std::string> keys;
                for (const auto& m : rec.obj) keys.insert(m.key);
                for (const auto& m : s.obj) keys.insert(m.key);
                Value none;
                for (const auto& k : keys) {
                    const Value* a = rec.find(k);
                    const Value* b = s.find(k);
                    if (!pyEq(a ? *a : none, b ? *b : none)) fields.push_back(k);
                }
            }
            std::string fl;
            for (size_t k = 0; k < fields.size(); ++k) fl += (k ? "," : "") + fields[k];
            problems.push_back("HISTORY " + i + " " + (fields.empty() ? std::string("record differs from frozen digest") : fl));
        }
        for (const Item& item : evidenceItems(rec)) {
            if (!item.path || !pyTruthy(*item.path)) continue;
            const std::string& path = pyRequireStr(*item.path, "path");
            fs::path p = resolveRecorded(root, path);
            ++checked;
            if (!isFile(p)) {
                ++absent;  // local evidence not available (out/evidence/ is never committed): not a problem
            } else if (item.want && pyTruthy(*item.want)) {
                auto got = sha256File(p);
                if (!(item.want->isString() && got && *got == item.want->text)) {
                    ++mismatched;
                    problems.push_back("EVIDENCE-HASH " + path);
                }
            }
        }
    }
    for (const auto& p : problems)
        if (!pyWrite(p) || !pyWrite("\n")) {
            std::fflush(stdout);
            throw PythonError("UnicodeEncodeError: message cannot be encoded for stdout");
        }
    long unchanged = 0;
    for (const auto& i : H) {
        auto it = by.find(pyHashKey(Value::str(i)));
        const Value* want = digestOf(i);
        if (it != by.end() && want && want->isString() && want->text == sha(pyCanon(*it->second))) ++unchanged;
    }
    std::string gitNote = o.noGit ? "snapshot comparison skipped (--no-git)"
                                  : ((snap && pyTruthy(*snap)) ? "snapshot comparison ok"
                                                               : "snapshot unreadable: digest-only verification");
    double secs = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    char tbuf[64];
    std::snprintf(tbuf, sizeof tbuf, "%.2fs", secs);
    say(std::to_string(unchanged) + "/136 historical records unchanged; evidence " + std::to_string(checked) +
        " checked, " + std::to_string(absent) + " not available locally, " + std::to_string(mismatched) +
        " mismatched; " + gitNote +
        "; " + tbuf);
    return problems.empty() ? 0 : 1;
}

Value obj() {
    Value v;
    v.kind = Value::Kind::Object;
    return v;
}

Value arr() {
    Value v;
    v.kind = Value::Kind::Array;
    return v;
}

Value orNull(const Value* v) {
    return v ? *v : Value::null();
}

// cell = lambda s: (s or "").replace("|", "/").replace("\n", " ")
std::string bcell(const Value& v) {
    if (!pyTruthy(v)) return "";
    std::string s = pyRequireStr(v, "cell");
    std::string out;
    for (char c : s) out += c == '|' ? std::string("/") : c == '\n' ? std::string(" ") : std::string(1, c);
    return out;
}

void buildReport(const Value& led, Value& data, std::string& md) {
    const std::vector<std::string> H = hist();
    std::vector<Value> feats = pyIter(pyItem(led, "features"));
    std::map<std::string, const Value*> by;
    for (const Value& f : feats) by[pyHashKey(pyItem(f, "id"))] = &f;  // dict comprehension: last wins
    std::vector<const Value*> h;
    for (const auto& i : H) {
        auto it = by.find(pyHashKey(Value::str(i)));
        if (it != by.end()) h.push_back(it->second);
    }
    std::map<std::string, long long> states;  // str keys only (sorted by code point = UTF-8 byte order)
    for (const Value* f : h) ++states[pyRequireStr(pyItem(*f, "state"), "state")];
    std::vector<Value> active;
    for (const Value& f : feats) {
        auto parts = pyRequireStr(pyItem(f, "id"), "id");
        size_t dash = parts.find('-');
        if (dash == std::string::npos) throw PythonError("IndexError: list index out of range");
        std::string second = parts.substr(dash + 1);
        second = second.substr(0, second.find('-'));
        long long n = pyIntOfString(second);
        if (137 <= n && n <= 301) active.push_back(pyItem(f, "id"));
    }
    std::vector<long long> nums;
    for (const Value& a : active) {
        std::string s = a.text.substr(a.text.find('-') + 1);
        nums.push_back(pyIntOfString(s.substr(0, s.find('-'))));
    }
    bool contiguous = true;
    for (size_t k = 0; k < nums.size(); ++k) contiguous = contiguous && nums[k] == 137 + static_cast<long long>(k);
    const Value* r2v = pyGet(led, "round2");
    Value r2 = (r2v && pyTruthy(*r2v)) ? *r2v : obj();
    Value snapshot = orNull(pyGet(r2, "baseline_revision"));
    Value archived = orNull(pyGet(r2, "historical_plan"));

    Value historical = obj();
    historical.set("count", Value::integer(static_cast<long long>(h.size())));
    Value byState = obj();
    for (const auto& [k, v] : states) byState.set(k, Value::integer(v));
    historical.set("by_state", byState);
    historical.set("snapshot", snapshot);
    historical.set("archived_plan", archived);
    Value blocked = arr();
    for (const Value* f : h) {
        if (!(pyItem(*f, "state").isString() && pyItem(*f, "state").text == "blocked")) continue;
        Value b = obj();
        b.set("id", pyItem(*f, "id"));
        b.set("name", pyItem(*f, "name"));
        b.set("blocker", orNull(pyGet(*f, "blocker")));
        b.set("next_action", orNull(pyGet(*f, "next_action")));
        blocked.arr.push_back(b);
    }
    Value sup = arr();
    for (const auto& i : superseded()) {
        auto it = by.find(pyHashKey(Value::str(i)));
        if (it == by.end()) continue;
        Value s = obj();
        s.set("id", Value::str(i));
        s.set("name", pyItem(*it->second, "name"));
        s.set("state", pyItem(*it->second, "state"));
        sup.arr.push_back(s);
    }
    Value rvs = arr();
    for (const Value* f : h) {
        const Value* rv = pyGet(*f, "real_validation");
        Value r = (rv && pyTruthy(*rv)) ? *rv : obj();
        const Value* st = pyGet(r, "state");
        if (!st || !((st->isString() && st->text == "pending") || (st->isString() && st->text == "blocked"))) continue;
        const Value& rvd = pyItem(*f, "real_validation");
        Value x = obj();
        x.set("id", pyItem(*f, "id"));
        x.set("state", pyItem(rvd, "state"));
        x.set("scope", orNull(pyGet(rvd, "scope")));
        x.set("note", orNull(pyGet(rvd, "note")));
        rvs.arr.push_back(x);
    }
    Value act = obj();
    act.set("first", active.empty() ? Value::null() : active.front());
    act.set("last", active.empty() ? Value::null() : active.back());
    act.set("count", Value::integer(static_cast<long long>(active.size())));
    act.set("contiguous", Value::boolean(contiguous));
    data = obj();
    data.set("historical", historical);
    data.set("blocked", blocked);
    data.set("superseded_in_scope", sup);
    data.set("real_validation", rvs);
    data.set("active", act);

    std::vector<std::string> L = {"# Round 2 baseline reconciliation (MG-137)", "",
        "Generated by `python -I scripts/baseline_check.py report`; do not edit by hand.",
        "Round-1 history is frozen at snapshot `" + pyStr(snapshot) + "` and verified by "
        "`python -I scripts/baseline_check.py check` (CTest `governance.baseline_integrity`). "
        "The archived round-1 plan is [" + pyStr(archived) + "](../archive/autocreator-round1.md).", "",
        "## Historical features (MG-001..MG-136)", "", "| State | Count |", "|---|---|"};
    for (const auto& [k, v] : states) L.push_back("| " + k + " | " + std::to_string(v) + " |");
    L.insert(L.end(), {"", "## Owner holds: blocked historical features", "", "| ID | Feature | Blocker | Owner action |",
                       "|---|---|---|---|"});
    for (const Value& b : blocked.arr)
        L.push_back("| " + pyStr(*b.find("id")) + " | " + pyStr(*b.find("name")) + " | " + bcell(*b.find("blocker")) +
                    " | " + bcell(*b.find("next_action")) + " |");
    L.insert(L.end(), {"", "## Superseded in active scope (historical state unchanged)", "",
                       "Round 2 removes specialized neural-model scope; these records stay as historical observations.", "",
                       "| ID | Feature | Historical state |", "|---|---|---|"});
    for (const Value& s : sup.arr)
        L.push_back("| " + pyStr(*s.find("id")) + " | " + pyStr(*s.find("name")) + " | " + pyStr(*s.find("state")) + " |");
    L.insert(L.end(), {"", "## Real-validation sub-gates still open", "", "| ID | State | Scope | Note |", "|---|---|---|---|"});
    for (const Value& r : rvs.arr)
        L.push_back("| " + pyStr(*r.find("id")) + " | " + pyStr(*r.find("state")) + " | " + bcell(*r.find("scope")) + " | " +
                    bcell(*r.find("note")) + " |");
    L.insert(L.end(), {"", "## Active round-2 scope", "",
                       std::to_string(active.size()) + " active IDs, " + pyStr(*act.find("first")) + ".." +
                           pyStr(*act.find("last")) + ", contiguous: " + (contiguous ? "yes" : "NO") + ".",
                       ""});
    md.clear();
    for (size_t k = 0; k < L.size(); ++k) md += (k ? "\n" : "") + L[k];
}

int cmdReport(const fs::path& repo, const Opts& o) {
    fs::path base = dataRoot(repo, o);
    Value led;
    try {
        led = loadJson(base / pathFromUtf8(kLedgerRel));
    } catch (const std::runtime_error& e) {
        if (dynamic_cast<const PythonError*>(&e)) throw;
        throw PythonError(e.what());
    }
    Value data;
    std::string md;
    buildReport(led, data, md);
    std::string js = pyDumpsIndent2Sorted(data, false) + "\n";
    fs::path mdp = base / pathFromUtf8(kReportRel), jsp = base / pathFromUtf8(kReconRel);
    if (o.checkStale) {
        auto curMd = readTextUtf8(mdp);
        auto curJs = readTextUtf8(jsp);
        if (!curMd || *curMd != md || !curJs || *curJs != js) {
            say("STALE reconciliation report: run `python -I scripts/baseline_check.py report`");
            return 1;
        }
        say("reconciliation report current");
        return 0;
    }
    std::error_code ec;
    fs::create_directories(mdp.parent_path(), ec);
    if (!writeFileBytes(mdp, md) || !writeFileBytes(jsp, js)) throw PythonError("OSError: cannot write the report");
    say("wrote " + nativeRel(kReportRel) + " and " + nativeRel(kReconRel));
    return 0;
}

int cmdEvidencePaths(const fs::path& repo, const Opts& o) {
    fs::path root = dataRoot(repo, o);
    Value led;
    try {
        led = loadJson(root / pathFromUtf8(kLedgerRel));
    } catch (const std::runtime_error& e) {
        std::fprintf(stderr, "mg_ledger: %s\n", e.what());
        return 2;
    }
    std::set<std::string> histKeys;
    for (const auto& i : hist()) histKeys.insert(i);
    std::set<std::string> seen;
    for (const Value& f : pyIter(pyItem(led, "features"))) {
        const Value* id = pyGet(f, "id");
        if (!id || !id->isString() || !histKeys.count(id->text)) continue;
        for (const Item& it : evidenceItems(f)) {
            if (!it.path || !it.path->isString() || it.path->text.empty()) continue;
            if (!isFile(resolveRecorded(root, it.path->text)) || !seen.insert(it.path->text).second) continue;
            std::fwrite(it.path->text.data(), 1, it.path->text.size(), stdout);
            std::fputc('\n', stdout);
        }
    }
    return 0;
}

}  // namespace

int cmdBaseline(const fs::path& repo, const std::vector<std::string>& args) {
    if (args.empty()) return usage("missing subcommand");
    const std::string sub = args[0];
    Opts o;
    for (size_t i = 1; i < args.size(); ++i) {
        const std::string& a = args[i];
        auto value = [&](std::string& dst) {
            if (i + 1 >= args.size()) return false;
            dst = args[++i];
            return true;
        };
        std::string tmp;
        if (a == "--root" && sub != "x") {
            if (!value(tmp)) return usage("--root needs a value");
            o.root = tmp;
        } else if (a == "--no-git" && sub == "check") {
            o.noGit = true;
        } else if (a == "--force" && sub == "freeze") {
            o.force = true;
        } else if (a == "--snapshot" && sub == "freeze") {
            if (!value(o.snapshot)) return usage("--snapshot needs a value");
        } else if (a == "--check-stale" && sub == "report") {
            o.checkStale = true;
        } else {
            return usage("unrecognized argument " + a);
        }
    }
    int rc;
    if (sub == "freeze") rc = cmdFreeze(repo, o);
    else if (sub == "check") rc = cmdCheck(repo, o);
    else if (sub == "report") rc = cmdReport(repo, o);
    else if (sub == "evidence-paths") rc = cmdEvidencePaths(repo, o);
    else return usage("invalid choice " + sub);
    std::fflush(stdout);
    return rc;
}

}  // namespace mgledger
