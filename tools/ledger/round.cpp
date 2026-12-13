// MG-840: port of scripts/round6_bootstrap.py, byte for byte (stdout, exit codes, written files):
//
//   mg_ledger [--root DIR] round bootstrap map [--proposal P] [--order mg_order|r6] [--id-map-out P]
//   mg_ledger [--root DIR] round bootstrap plan-section [--proposal P] --out P
//   mg_ledger [--root DIR] round bootstrap dry-run [--proposal P] [--ledger P] --workdir DIR
//   mg_ledger [--root DIR] round amend map [--proposal P] [--id-map P]
//   mg_ledger [--root DIR] round amend section [--proposal P] [--id-map P] --out P
//   mg_ledger [--root DIR] round amend apply [--proposal P] [--id-map P] [--round6-plan P] [--plan P] [--amendment NAME]
//   mg_ledger [--root DIR] round amend dry-run [--ledger P] --workdir DIR [--manifest P] [--amendment NAME] [--id-map P]
//   mg_ledger [--root DIR] amend-round6 [--amendment NAME] [--id-map P] [--dry-run] [--manifest P]
//                                       [--write-manifest | --check-manifest]
//
// Defaults are the repository paths under the root, as round6_bootstrap.py takes them from its own location. The two
// dry runs run the extend (commands.h extendPlan), amend-round6 (round.h) and validate in process; their printed
// `validate:` text is what `python -I scripts/ledger.py validate` prints on the copies. Function names follow
// round6_bootstrap.py so the two can be read side by side.
#include "round.h"

#include "commands.h"
#include "mgid.h"
#include "output.h"
#include "part4_cli.h"
#include "pyfmt.h"
#include "pyjson.h"
#include "reports.h"
#include "sha256.h"
#include "text.h"
#include "validate.h"

#include <algorithm>
#include <cstdio>
#include <map>
#include <set>
#include <system_error>

namespace mgledger {

namespace {

const char* const PROPOSAL_FORMAT = "midigenesis.round6.ledger_proposal";
const long long FIRST = 644;
const long long BASELINE = 643;
const long long FROZEN_COUNT = 184;
const char* const PROPOSAL_ONLY[] = {"speckit_prompts", "paper_claims", "theme", "experiments",
                                     "evidence_expected", "files", "kind", "cost"};
const char* const EM = " \xE2\x80\x94 ";  // " — "

// ------------------------------------------------------------------------------------------------- small helpers

std::string mg(long long n) {
    std::string t = std::to_string(n);
    if (t.size() < 3) t = std::string(3 - t.size(), '0') + t;
    return "MG-" + t;
}

std::string join(const std::vector<std::string>& v, const std::string& sep) {
    std::string s;
    for (size_t i = 0; i < v.size(); ++i) s += (i ? sep : std::string()) + v[i];
    return s;
}

std::string strip(const std::string& s) {
    return u32ToWtf8(pyStrip(wtf8ToU32(s)));
}

std::string rstripDots(std::string s) {
    while (!s.empty() && s.back() == '.') s.pop_back();
    return s;
}

bool contains(const std::string& s, const std::string& sub) {
    return s.find(sub) != std::string::npos;
}

bool startsWith(const std::string& s, const std::string& p) {
    return s.compare(0, p.size(), p) == 0;
}

Value arr() {
    Value v;
    v.kind = Value::Kind::Array;
    return v;
}

Value obj() {
    Value v;
    v.kind = Value::Kind::Object;
    return v;
}

Value strList(const std::vector<std::string>& v) {
    Value a = arr();
    for (const auto& s : v) a.arr.push_back(Value::str(s));
    return a;
}

std::string reprOpt(const Value* v) {
    return v ? pyRepr(*v) : std::string("None");
}

[[maybe_unused]] std::string strOpt(const Value* v) {
    return v ? pyStr(*v) : std::string("None");
}

// `v or []` iterated
std::vector<Value> listOr(const Value* v) {
    if (!v || !pyTruthy(*v)) return {};
    return pyIter(*v);
}

bool asciiDigits(const std::string& s, size_t from, size_t n) {
    if (s.size() != from + n) return false;
    for (size_t i = from; i < s.size(); ++i)
        if (!isPyDigit(static_cast<unsigned char>(s[i]))) return false;
    return true;
}

bool isR6Id(const std::string& s) {  // R6_ID.fullmatch
    return startsWith(s, "R6-") && asciiDigits(s, 3, 3);
}

// MG_ID.fullmatch; MG-1001 (four-digit chore QA note a): the canonical id form of mgid.h (three digits, or four
// without a leading zero). mapPred keeps a predecessor below the round's first id, so a Round 8 round (first MG-1000)
// keeps three-digit predecessors as before and four-digit ones are canonical too.
bool isMgId(const std::string& s) { return mgid::isCanonical(s); }

// _num(i) = int(str(i)[3:])
long long num(const std::string& s) {
    return pyIntOfString(pySliceFrom(s, 3));
}

// read_text(encoding="utf-8") + json.loads; raises like Python
Value loadJson(const fs::path& p) {
    std::error_code ec;
    auto bytes = readFileBytes(p);
    if (!bytes || fs::is_directory(p, ec)) throw PythonError("FileNotFoundError: " + pathToUtf8(p));
    if (!decodeUtf8Strict(*bytes)) throw PythonError("UnicodeDecodeError: " + pathToUtf8(p));
    try {
        return parse(universalNewlines(*bytes));
    } catch (const ParseError& e) {
        throw PythonError(std::string("JSONDecodeError: ") + e.what());
    }
}

std::string readLf(const fs::path& p) {  // _lf(path)
    auto t = readTextUtf8(p);
    if (!t) throw PythonError("FileNotFoundError: " + pathToUtf8(p));
    return *t;
}

void writeText(const fs::path& p, const std::string& text) {
    if (!writeFileBytes(p, text)) throw PythonError("OSError: cannot write " + pathToUtf8(p));
}

void mkdirParents(const fs::path& p) {
    std::error_code ec;
    if (!p.empty()) fs::create_directories(p, ec);
}

// text_sha256(path)
std::string textSha256(const fs::path& p) {
    auto bytes = readFileBytes(p);
    std::error_code ec;
    if (!bytes || fs::is_directory(p, ec)) throw PythonError("FileNotFoundError: " + pathToUtf8(p));
    std::string out;
    const std::string& b = *bytes;
    for (size_t i = 0; i < b.size(); ++i) {
        if (b[i] == '\r' && i + 1 < b.size() && b[i + 1] == '\n') continue;
        out.push_back(b[i]);
    }
    return sha256Hex(out);
}

// A Python dict keyed by proposal values (research ids), insertion ordered; values are MG id texts.
struct Mapping {
    std::vector<std::pair<Value, std::string>> items;
    std::map<std::string, size_t> idx;
    const std::string* get(const Value& k) const {
        auto it = idx.find(pyHashKey(k));
        return it == idx.end() ? nullptr : &items[it->second].second;
    }
    void put(const Value& k, const std::string& m) {
        const std::string h = pyHashKey(k);
        auto it = idx.find(h);
        if (it != idx.end()) {
            items[it->second].second = m;
            return;
        }
        idx[h] = items.size();
        items.emplace_back(k, m);
    }
    bool empty() const { return items.empty(); }
    size_t size() const { return items.size(); }
    // sorted(mapping.items(), key=lambda kv: kv[1])
    std::vector<std::pair<Value, std::string>> byMg() const {
        auto v = items;
        std::stable_sort(v.begin(), v.end(), [](const auto& a, const auto& b) { return a.second < b.second; });
        return v;
    }
};

struct Entry {
    std::string id;
    Value researchId;
    std::string name;
    Value phase;
    std::vector<std::optional<std::string>> preds;
    std::string slug, scope, acceptance;
    Value speckit;
};

std::vector<Value> features(const Value& prop) {
    return listOr(pyGet(prop, "features"));
}

// ------------------------------------------------------------------------------------------------- bootstrap

// assign_ids(prop, order, first)
std::pair<Mapping, std::vector<std::string>> assignIds(const Value& prop, const std::string& order, long long first) {
    std::vector<std::string> errs;
    const std::vector<Value> feats = features(prop);
    std::vector<Value> ids;
    for (const auto& f : feats) {
        const Value* id = pyGet(f, "id");
        ids.push_back(id ? *id : Value{});
    }
    Value bad = arr();
    for (const auto& i : ids)
        if (!i.isString() || !isR6Id(i.text)) bad.arr.push_back(i);
    if (!bad.arr.empty()) {
        if (bad.arr.size() > 5) bad.arr.resize(5);
        errs.push_back("feature ids not of the form R6-NNN: " + pyRepr(bad));
    }
    std::set<std::string> idSet;
    for (const auto& i : ids) idSet.insert(pyHashKey(i));
    if (idSet.size() != ids.size()) errs.push_back("duplicate feature ids in the proposal");
    const Value* fmt = pyGet(prop, "format");
    if (!fmt || !pyEq(*fmt, Value::str(PROPOSAL_FORMAT)))
        errs.push_back("proposal format " + reprOpt(fmt) + ", expected " + pyReprString(PROPOSAL_FORMAT));
    const Value* hc = pyGet(prop, "historical_count");
    if (!hc || !pyEq(*hc, Value::integer(first - 1)))
        errs.push_back("historical_count " + reprOpt(hc) + ", expected " + std::to_string(first - 1));
    const Value* nc = pyGet(prop, "new_count");
    if (!nc || !pyEq(*nc, Value::integer(static_cast<long long>(feats.size()))))
        errs.push_back("new_count " + reprOpt(nc) + " but " + std::to_string(feats.size()) + " features");
    const Value* cc = pyGet(prop, "cumulative_count");
    const long long cum = first - 1 + static_cast<long long>(feats.size());
    if (!cc || !pyEq(*cc, Value::integer(cum)))
        errs.push_back("cumulative_count " + reprOpt(cc) + ", expected " + std::to_string(cum));
    std::vector<Value> seq;
    if (order == "mg_order") {
        seq = listOr(pyGet(prop, "mg_order"));
        std::set<std::string> seqSet;
        for (const auto& s : seq) seqSet.insert(pyHashKey(s));
        auto a = pySorted(seq);
        auto b = pySorted(ids);
        bool same = a.size() == b.size();
        for (size_t i = 0; same && i < a.size(); ++i) same = pyEq(a[i], b[i]);
        if (!same || seq.size() != seqSet.size()) {
            auto diff = [](const std::vector<Value>& x, const std::set<std::string>& minus) {
                std::vector<Value> out;
                std::set<std::string> seen;
                for (const auto& v : x) {
                    const std::string h = pyHashKey(v);
                    if (!minus.count(h) && seen.insert(h).second) out.push_back(v);
                }
                Value r = arr();
                r.arr = pySorted(out);
                if (r.arr.size() > 5) r.arr.resize(5);
                return pyRepr(r);
            };
            errs.push_back("mg_order must list every feature id exactly once (missing " + diff(ids, seqSet) +
                           ", unknown " + diff(seq, idSet) + ", " + std::to_string(seq.size() - seqSet.size()) +
                           " duplicates)");
            return {{}, errs};
        }
    } else if (order == "r6") {
        seq = ids;
        std::vector<std::pair<long long, Value>> keyed;
        for (const auto& i : ids) {
            if (!i.isString()) throw PythonError("TypeError: object is not subscriptable");
            keyed.emplace_back(num(i.text), i);
        }
        std::stable_sort(keyed.begin(), keyed.end(), [](const auto& x, const auto& y) { return x.first < y.first; });
        seq.clear();
        for (auto& k : keyed) seq.push_back(k.second);
    } else {
        return {{}, {"unknown order " + pyReprString(order)}};
    }
    Mapping m;
    for (size_t k = 0; k < seq.size(); ++k) m.put(seq[k], mg(first + static_cast<long long>(k)));
    return {m, errs};
}

// map_pred(p, mapping, first)
std::optional<std::string> mapPred(const Value& p, const Mapping& m, long long first = FIRST) {
    if (const std::string* q = m.get(p)) return *q;
    if (p.isString() && isMgId(p.text) && num(p.text) < first) return p.text;
    return std::nullopt;
}

// order_problems(prop, mapping, first)
std::vector<std::string> orderProblems(const Value& prop, const Mapping& m, long long first = FIRST) {
    std::vector<std::string> errs;
    for (const auto& f : features(prop)) {
        const Value* id = pyGet(f, "id");
        const std::string* me = m.get(id ? *id : Value{});
        if (!me) continue;
        for (const auto& p : listOr(pyGet(f, "predecessors"))) {
            auto q = mapPred(p, m, first);
            const std::string fid = pyStr(pyItem(f, "id"));
            if (!q) errs.push_back(fid + " (" + *me + "): predecessor " + pyStr(p) + " unknown");
            else if (num(*q) >= num(*me))
                errs.push_back(fid + " (" + *me + "): predecessor " + pyStr(p) + " (" + *q + ") not earlier");
        }
    }
    return errs;
}

// batch_of(prop): research id -> batch index value
std::map<std::string, Value> batchOf(const Value& prop) {
    std::map<std::string, Value> out;
    for (const auto& b : listOr(pyGet(prop, "batches"))) {
        const Value* idx = pyGet(b, "index");
        for (const auto& i : listOr(pyGet(b, "features"))) out[pyHashKey(i)] = idx ? *idx : Value{};
    }
    return out;
}

std::string batchStr(const std::map<std::string, Value>& bt, const Value& researchId) {
    auto it = bt.find(pyHashKey(researchId));
    return it == bt.end() ? std::string("None") : pyStr(it->second);
}

Value batchVal(const std::map<std::string, Value>& bt, const Value& researchId) {
    auto it = bt.find(pyHashKey(researchId));
    return it == bt.end() ? Value{} : it->second;
}

// plan_slug(r6_slug, mgid)
std::string planSlug(const Value* r6Slug, const std::string& mgid) {
    std::string base = (r6Slug && pyTruthy(*r6Slug)) ? pyStr(*r6Slug) : std::string();
    if (startsWith(base, "r6-") && base.size() >= 7 && isPyDigit(static_cast<unsigned char>(base[3])) &&
        isPyDigit(static_cast<unsigned char>(base[4])) && isPyDigit(static_cast<unsigned char>(base[5])) && base[6] == '-')
        base = base.substr(7);
    return "mg-" + mgid.substr(3) + "-" + base;
}

std::string strField(const Value& f, const char* key) {  // str(f.get(key, "")).strip()
    const Value* v = pyGet(f, key);
    return strip(v ? pyStr(*v) : std::string());
}

std::map<std::string, Value> byId(const Value& prop) {  // {f["id"]: f for f in features}
    std::map<std::string, Value> by;
    for (const auto& f : features(prop)) by[pyHashKey(pyItem(f, "id"))] = f;
    return by;
}

const Value& byGet(const std::map<std::string, Value>& by, const Value& k) {
    auto it = by.find(pyHashKey(k));
    if (it == by.end()) throw PythonError("KeyError: " + pyRepr(k));
    return it->second;
}

// entries(prop, mapping)
std::vector<Entry> entries(const Value& prop, const Mapping& m) {
    auto by = byId(prop);
    std::vector<Entry> out;
    for (const auto& [researchId, mgid] : m.byMg()) {
        const Value& f = byGet(by, researchId);
        Entry e;
        e.id = mgid;
        e.researchId = researchId;
        e.name = strField(f, "name");
        if (const Value* ph = pyGet(f, "phase")) e.phase = *ph;
        for (const auto& p : listOr(pyGet(f, "predecessors"))) e.preds.push_back(mapPred(p, m));
        e.slug = planSlug(pyGet(f, "slug"), mgid);
        e.scope = strField(f, "scope");
        e.acceptance = strField(f, "acceptance");
        if (const Value* sp = pyGet(f, "speckit_prompts")) e.speckit = *sp;
        out.push_back(std::move(e));
    }
    return out;
}

bool slugOk(const std::string& s) {
    if (s.empty()) return false;
    for (char c : s)
        if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-')) return false;
    return true;
}

// entry_problems(es)
std::vector<std::string> entryProblems(const std::vector<Entry>& es) {
    std::vector<std::string> errs;
    for (const auto& e : es) {
        const std::string& fid = e.id;
        for (const char* k : {"name", "phase", "scope", "acceptance"}) {
            std::string k2 = k;
            bool falsy;
            std::string sv;
            if (k2 == "phase") {
                falsy = !pyTruthy(e.phase);
                sv = pyStr(e.phase);
            } else {
                sv = k2 == "name" ? e.name : k2 == "scope" ? e.scope : e.acceptance;
                falsy = sv.empty();
            }
            if (falsy || strip(sv).empty()) errs.push_back(fid + ": empty " + k2);
            else if (contains(sv, "\n") || contains(sv, "\r")) errs.push_back(fid + ": " + k2 + " contains a line break");
        }
        if (contains(e.scope, "**Acceptance:**") || contains(e.scope, "**Scope:**"))
            errs.push_back(fid + ": scope contains a field marker");
        if (!slugOk(e.slug)) errs.push_back(fid + ": slug " + pyReprString(e.slug) + " is not [a-z0-9-]+");
        if (std::any_of(e.preds.begin(), e.preds.end(), [](const auto& p) { return !p; }))
            errs.push_back(fid + ": unmapped predecessor");
    }
    return errs;
}

std::string period(const std::string& s) {
    return (!s.empty() && s.back() == '.') ? s : s + ".";
}

// render_section(es, intros)
std::string renderSection(const std::vector<Entry>& es, const std::map<std::string, std::string>& intros = {}) {
    std::vector<std::string> L;
    bool first = true;
    Value phase;
    for (const auto& e : es) {
        if (first || !pyEq(e.phase, phase)) {
            first = false;
            phase = e.phase;
            L.push_back("### Phase" + std::string(EM) + pyStr(phase));
            L.push_back("");
        }
        auto it = intros.find(e.id);
        if (it != intros.end()) {
            L.push_back(it->second);
            L.push_back("");
        }
        std::vector<std::string> ps;
        for (const auto& p : e.preds) ps.push_back(p ? *p : std::string("None"));
        std::string deps = join(ps, ", ");
        if (deps.empty()) deps = "none";
        L.push_back("####" + std::string(" ") + e.id + EM + e.name);
        L.push_back("");
        L.push_back("**Dependency:** " + deps + ". **Spec slug:** " + e.slug + ". **Scope:** " + period(e.scope) +
                    " **Acceptance:** " + period(e.acceptance));
        L.push_back("");
        std::string ref = "**Research id:** " + pyStr(e.researchId) + ".";
        if (pyTruthy(e.speckit))
            ref += " **Spec Kit prompts:** " + pyStr(e.speckit) + " (R6 ids resolve through the Round 6 id map).";
        L.push_back(ref);
        L.push_back("");
    }
    return join(L, "\n");
}

// round6_cfg(n_new)
RoundCfg round6Cfg(long long n) {
    return RoundCfg{6, FIRST, FIRST + n - 1, BASELINE, "docs/lab/engineering/autocreator.md",
                    "docs/lab/engineering/rounds/archive/autocreator-round5.md",
                    "docs/lab/engineering/rounds/round6/ledger-append.json", "docs/lab/round6/round6-plan.md",
                    "midigenesis.round6.ledger_append_provenance", "round5", "ctest --preset windows-msvc-release -R governance.round6_migration",
                    "Round 6 owner started after MG-643; the " + std::to_string(BASELINE) +
                        " prior records are preserved exactly as data (digest baseline_records_sha256 at "
                        "baseline_revision); " + std::to_string(n) +
                        " new records appended pending by `ledger.py extend --round 6` with MG ids assigned in the "
                        "proposal's mg_order; never re-append.",
                    "", {}};
}

// record_diffs(prop, mapping, records)
std::vector<std::string> recordDiffs(const Value& prop, const Mapping& m, const std::vector<Value>& records) {
    auto by = byId(prop);
    std::map<std::string, Value> inv;  // MG id -> R6 id
    for (const auto& [researchId, mgid] : m.items) inv[mgid] = researchId;
    std::vector<std::string> notes;
    DumpOptions o;
    o.sortKeys = true;
    for (const auto& r : records) {
        const std::string rid = pyItem(r, "id").text;
        auto it = inv.find(rid);
        if (it == inv.end()) throw PythonError("KeyError: " + pyReprString(rid));
        const Value& src = byGet(by, it->second);
        if (!src.isObject()) throw PythonError("TypeError: dict() argument");
        Value p = obj();
        for (const auto& x : src.obj)
            if (std::find(std::begin(PROPOSAL_ONLY), std::end(PROPOSAL_ONLY), x.key) == std::end(PROPOSAL_ONLY))
                p.obj.push_back(x);
        p.set("id", *r.find("id"));
        Value preds = arr();
        for (const auto& x : listOr(p.find("predecessors"))) {
            auto q = mapPred(x, m);
            preds.arr.push_back(q ? Value::str(*q) : Value{});
        }
        p.set("predecessors", std::move(preds));
        std::set<std::string> keys;
        for (const auto& x : p.obj) keys.insert(x.key);
        for (const auto& x : r.obj) keys.insert(x.key);
        for (const auto& k : keys) {
            if (k == "slug" || k == "spec_path") continue;
            const Value* a = p.find(k);
            const Value* b = r.find(k);
            if (a && b && a->isString() && b->isString() && rstripDots(a->text) == rstripDots(b->text)) continue;
            Value none;
            if (pyDumps(a ? *a : none, o) != pyDumps(b ? *b : none, o))
                notes.push_back(rid + " (" + pyStr(it->second) + "): " + k + " proposal " + reprOpt(a) + " -> ledger " +
                                reprOpt(b));
        }
    }
    return notes;
}

// id_map(prop, mapping, experiments)
Value idMapDoc(const Value& prop, const Mapping& m, const fs::path& experiments) {
    auto bt = batchOf(prop);
    auto by = byId(prop);
    std::error_code ec;
    Value d = obj();
    d.set("format", Value::str("midigenesis.round6.id_map"));
    d.set("first", Value::str(mg(FIRST)));
    d.set("count", Value::integer(static_cast<long long>(m.size())));
    d.set("experiments_r6_sha256", fs::is_regular_file(experiments, ec) ? Value::str(textSha256(experiments)) : Value{});
    Value fs_ = arr();
    for (const auto& [researchId, mgid] : m.byMg()) {
        const Value& f = byGet(by, researchId);
        Value e = obj();
        e.set("r6", researchId);
        e.set("mg", Value::str(mgid));
        e.set("batch", batchVal(bt, researchId));
        const Value* name = pyGet(f, "name");
        e.set("name", name ? *name : Value{});
        for (const char* k : PROPOSAL_ONLY)
            if (const Value* v = f.find(k)) e.set(k, *v);
        fs_.arr.push_back(std::move(e));
    }
    d.set("features", std::move(fs_));
    return d;
}

struct Prepared {
    Mapping mapping;
    std::vector<Entry> es;
    std::vector<std::string> errs;
};

// prepare(prop, order)
Prepared prepare(const Value& prop, const std::string& order = "mg_order") {
    Prepared p;
    std::tie(p.mapping, p.errs) = assignIds(prop, order, FIRST);
    if (p.mapping.empty()) {
        p.mapping = Mapping{};
        return p;
    }
    auto op = orderProblems(prop, p.mapping);
    p.errs.insert(p.errs.end(), op.begin(), op.end());
    p.es = entries(prop, p.mapping);
    auto ep = entryProblems(p.es);
    p.errs.insert(p.errs.end(), ep.begin(), ep.end());
    return p;
}

// ------------------------------------------------------------------------------------------------- CLI context

struct Ctx {
    Paths paths;   // root plus the environment-resolved ledger, plan and id map (for validate and amend-round6)
    std::string rootUtf8;
    std::string def(const std::string& rel) const { return pyPathStr(rootUtf8 + "/" + rel); }
    fs::path abs(const std::string& rel) const { return paths.root / pathFromUtf8(rel); }
};

const char* const DEFAULT_PROPOSAL = "docs/lab/round6/ledger-proposal.json";
const char* const EXPERIMENTS = "docs/lab/round6/experiments-r6.md";
const char* const ID_MAP = "docs/lab/engineering/rounds/round6/id-map.json";
const char* const ROUND6_PLAN = "docs/lab/engineering/rounds/round6/round6-plan.md";
const char* const ACTIVE_PLAN = "docs/lab/engineering/autocreator.md";
const char* const REPO_LEDGER = ".autonomy/ledger.json";

Value loadProposal(const std::string& p) {
    return loadJson(pathFromUtf8(p));
}

// beside(proposal) or the repository experiments file
fs::path experimentsFor(const Ctx& c, const std::string& proposal) {
    fs::path p = pathFromUtf8(proposal).parent_path() / "experiments-r6.md";
    std::error_code ec;
    return fs::is_regular_file(p, ec) ? p : c.abs(EXPERIMENTS);
}

struct DryRep {
    std::vector<std::string> errors, notes;
    bool validated = false;
    int validateRc = 0;
    std::string validateOut, span;
    size_t appended = 0, total = 0;
};

// dry_run(prop, ledger_path, workdir, experiments)
int dryRun(const Ctx& c, const Value& prop, const fs::path& ledgerPath, const fs::path& workdir,
           const fs::path& experiments, DryRep& rep) {
    mkdirParents(workdir);
    Prepared pr = prepare(prop);
    if (!pr.errs.empty()) {
        rep.errors = pr.errs;
        return 1;
    }
    const fs::path planSrc = c.abs(ACTIVE_PLAN);
    const fs::path planCopy = workdir / "autocreator-round6-dryrun.md";
    const fs::path ledgerCopy = workdir / "ledger-round6-dryrun.json";
    const std::string section = renderSection(pr.es);
    const std::string base = readLf(planSrc);
    std::string text = base;
    if (!contains(base, "#### " + pr.es[0].id + EM)) {
        std::string b = base;
        while (!b.empty() && b.back() == '\n') b.pop_back();
        text = b + "\n\n" + section;
    }
    writeText(planCopy, text);
    writeText(workdir / "round6-plan-section.md", section);
    Paths vp = c.paths;
    vp.spec = planCopy;
    vp.ledger = ledgerCopy;
    const RoundCfg cfg = round6Cfg(static_cast<long long>(pr.es.size()));
    Value d = loadJson(ledgerPath);
    const std::vector<PlanFeature> plan = parseSpec(vp);
    std::vector<Value> ids;
    for (const auto& f : pyIter(pyItem(d, "features"))) ids.push_back(pyItem(f, "id"));
    auto [records, rerrs] = extendRoundRecords(plan, ids, cfg, vp);
    if (!rerrs.empty()) {
        for (const auto& e : rerrs) rep.errors.push_back("plan: " + e);
        return 1;
    }
    Value manifest = extendBuildManifest(records, cfg);
    writeText(workdir / "ledger-append-dryrun.json", platformNewlines(dumpIndent2(manifest) + "\n"));
    auto [grc, head] = gitRunLocale(c.paths.root, {"rev-parse", "HEAD"});
    auto [out, eerrs] = extendPlan(d, plan, manifest, grc == 0 ? head : "HEAD", cfg, vp);
    if (!eerrs.empty()) {
        for (const auto& e : eerrs) rep.errors.push_back("extend: " + e);
        return 1;
    }
    writeText(ledgerCopy, platformNewlines(dumpIndent2(*out) + "\n"));
    writeText(workdir / "id-map-dryrun.json",
              platformNewlines(dumpIndent2(idMapDoc(prop, pr.mapping, experiments)) + "\n"));
    rep.notes = recordDiffs(prop, pr.mapping, records);
    auto [vrc, vout] = validateText(vp);
    rep.validated = true;
    rep.validateRc = vrc;
    rep.validateOut = strip(vout);
    rep.appended = records.size();
    rep.span = pyItem(records.front(), "id").text + ".." + pyItem(records.back(), "id").text;
    rep.total = out->find("features")->arr.size();
    return vrc == 0 ? 0 : 1;
}

// ------------------------------------------------------------------------------------------------- amendments

struct Decl {
    std::string name, date, provenance;
    bool hasMap = false;
    std::vector<std::pair<std::string, std::string>> map;
    std::string r6First, r6Last;
    // MG-870: an engineering amendment (no research id) lists its MG ids here; it has no research ids, no id-map feature
    // entries and no plan section rendered from the proposal (its plan entry is written in the active plan by hand)
    std::vector<std::string> mgOnly;
    std::vector<R6PredEdit> predEdits;  // followups1205: predecessor edits of existing entries (round.h)
};

// round6_bootstrap.AMENDMENTS, in application order
const std::vector<Decl>& AMENDMENTS() {
    static const std::vector<Decl> a = {
        {"rp178", "2026-12-04",
         "research handoff RP-178 2026-12-04 (end-user bug audit, docs/lab/eng-support/bug-audit/); owner request to "
         "fix end-user bugs",
         true,
         {{"R6-252", "MG-828"}, {"R6-253", "MG-829"}, {"R6-254", "MG-830"}, {"R6-255", "MG-831"},
          {"R6-256", "MG-832"}, {"R6-257", "MG-833"}, {"R6-258", "MG-834"}, {"R6-259", "MG-835"}},
         "", ""},
        {"cpptools", "2026-12-04",
         "owner approval 2026-12-04 of the C++/CMake tooling consolidation (research Round 6 plan block A13, "
         "docs/lab/round6/prompts.md)",
         false, {}, "", "R6-293", {}},  // MG-870: R6 range closed at R6-293 (a later amendment follows)
        {"cpptools2", "2026-12-05",
         "owner request 2026-12-05 (\"do MG-869b now\"), the split of MG-869 under cycle-time rule 7 (MG-869b becomes "
         "MG-870); engineering-only, no research id",
         true, {}, "", "", {"MG-870"}, {}},
        {"followups1205", "2026-12-05",
         "lead amendment window 2026-12-05 (throughput rule 4): owner-approved multi-key Claude credentials and announced "
         "rollover (MG-871, MG-872), the ledger Python part B (MG-873), the theory red-team follow-ups of MG-725, MG-728 "
         "and MG-736 (MG-874..MG-876) and the MG-753 dependency of schedule rule 3; engineering-only, no research id",
         true, {}, "", "", {"MG-871", "MG-872", "MG-873", "MG-874", "MG-875", "MG-876"},
         {{"MG-753", {"MG-742"}, {"MG-725"}}}},
        {"followups1206", "2026-12-06",
         "lead amendment window 2026-12-06 (throughput rule 4): checker implementation of theory-definitions "
         "version 2 V5-V8, V11 and V13 in the located checkers and the reference (MG-877), the open end-user "
         "findings MG-835 reported (MG-878 CLI paths, MG-879 SMF plausibility warnings), the MGL product findings "
         "of MG-734 and MG-735 (MG-880 formatter keyword themes, MG-881 diagnostic locators), the version 2 label "
         "defects MG-875 found (MG-882), repeated pinned-seed studio runs (MG-883), the transposition findings "
         "of MG-715 (MG-884), the MG-753 quantisation guard that MG-756 red team B2 found (MG-885) and the prose "
         "tempo units MG-716 found (MG-886); engineering-only, no research id",
         true, {}, "", "", {"MG-877", "MG-878", "MG-879", "MG-880", "MG-881", "MG-882", "MG-883", "MG-884",
          "MG-885", "MG-886"}, {}},
        {"followups1206b", "2026-12-06",
         "lead amendment window 2026-12-06 afternoon (throughput rule 4): the TD 9 step 4 inner-voice exception on two "
         "version 2 labels (MG-887, amendment A2 of MG-882), the operator transcript on a dirty tree (MG-888), the lab "
         "arm declared-key check (MG-889), sep/1 voice separation in the realised-notes cadence checker (MG-890), "
         "--engine-mode on studio analyze and snapshot with a seams block (MG-891), --clock for op plan and op run "
         "(MG-892), the MG-732 parity follow-ups (MG-893), the MG-785 dependency on MG-890 and MG-891, and three "
         "ids added in the same window (lead decision on a PM request): the section ENERGY velocity ramp of the "
         "grammar (MG-894, MG-653 defect), the MG-086 composite in studio analyze so E59 has a primary (MG-895), "
         "both before MG-769, and the one consent store split from MG-893 (MG-896, was MG-893b); "
         "engineering-only, no research id",
         true, {}, "", "", {"MG-887", "MG-888", "MG-889", "MG-890", "MG-891", "MG-892", "MG-893", "MG-894",
          "MG-895", "MG-896"},
         {}},
        {"e44family1206", "2026-12-06",
         "owner decision 2026-12-06 evening (\"Want 480\", via the PM): the E44 engine-family factor (MG-897), so E44 "
         "realises 24 R6-004 songs x 5 seeds x 4 engine families = 480 as registered; single-item amendment, lands "
         "before MG-769; engineering-only, no research id",
         true, {}, "", "", {"MG-897"}, {}},
        {"round7pre1206", "2026-12-06",
         "owner direction 2026-12-06 late evening EST via the PM (\"change of plans, i want to execute all of "
         "round 7 before running the freeze and experiments\") and owner to the lead (\"Yes, amend both\", "
         "CLAUDE.md e912ef9cf): the Round 7 engineering items before MG-769 (stats.py port with parity oracle, "
         "mg_evidence, experiment CLI, migration of the 42 experiment scripts with a Track C equivalence proof "
         "on dev inputs, removal of the duplicated Python, Linux x64 support; MG-898..MG-993, plan "
         "docs/lab/engineering/rounds/round7/round7-plan.md); engineering-only, no research id",
         true, {}, "", "", {"MG-898", "MG-899", "MG-900", "MG-901", "MG-902", "MG-903", "MG-904", "MG-905", "MG-906",
          "MG-907", "MG-908", "MG-909", "MG-910", "MG-911", "MG-912", "MG-913", "MG-914", "MG-915", "MG-916",
          "MG-917", "MG-918", "MG-919", "MG-920", "MG-921", "MG-922", "MG-923", "MG-924", "MG-925", "MG-926",
          "MG-927", "MG-928", "MG-929", "MG-930", "MG-931", "MG-932", "MG-933", "MG-934", "MG-935", "MG-936",
          "MG-937", "MG-938", "MG-939", "MG-940", "MG-941", "MG-942", "MG-943", "MG-944", "MG-945", "MG-946",
          "MG-947", "MG-948", "MG-949", "MG-950", "MG-951", "MG-952", "MG-953", "MG-954", "MG-955", "MG-956",
          "MG-957", "MG-958", "MG-959", "MG-960", "MG-961", "MG-962", "MG-963", "MG-964", "MG-965", "MG-966",
          "MG-967", "MG-968", "MG-969", "MG-970", "MG-971", "MG-972", "MG-973", "MG-974", "MG-975", "MG-976",
          "MG-977", "MG-978", "MG-979", "MG-980", "MG-981", "MG-982", "MG-983", "MG-984", "MG-985", "MG-986",
          "MG-987", "MG-988", "MG-989", "MG-990", "MG-991", "MG-992", "MG-993"},
         {}},
    };
    return a;
}

// r6_dependency_order(ids, prop)
std::vector<std::string> r6DependencyOrder(std::vector<std::string> ids, const Value* prop) {
    std::map<std::string, std::set<std::string>> preds;  // hash key of the id -> hash keys of its predecessors
    if (prop)
        for (const auto& f : listOr(pyGet(*prop, "features"))) {
            if (!f.isObject()) continue;
            const Value* id = f.find("id");
            std::set<std::string> ps;
            for (const auto& p : listOr(f.find("predecessors"))) ps.insert(pyHashKey(p));
            preds[pyHashKey(id ? *id : Value{})] = ps;
        }
    std::stable_sort(ids.begin(), ids.end(), [](const std::string& a, const std::string& b) { return num(a) < num(b); });
    std::vector<std::string> left = ids, out;
    while (!left.empty()) {
        std::set<std::string> leftKeys;
        for (const auto& i : left) leftKeys.insert("S" + i);
        size_t pick = 0;
        for (size_t k = 0; k < left.size(); ++k) {
            auto it = preds.find("S" + left[k]);
            bool free = true;
            if (it != preds.end())
                for (const auto& p : it->second)
                    if (leftKeys.count(p)) {
                        free = false;
                        break;
                    }
            if (free) {
                pick = k;
                break;
            }
        }
        out.push_back(left[pick]);
        left.erase(left.begin() + static_cast<long>(pick));
    }
    return out;
}

// resolve_amendments(prop, amendments); `full` is `amendments is AMENDMENTS`
std::pair<std::vector<Decl>, std::vector<std::string>> resolveAmendments(const Value* prop, const std::vector<Decl>& as,
                                                                         bool full) {
    std::vector<Decl> out;
    std::vector<std::string> errs;
    long long prevR6 = 0, nxt = FIRST + FROZEN_COUNT;
    std::vector<std::string> pids;
    if (prop) {
        std::set<std::string> seen;
        for (const auto& f : listOr(pyGet(*prop, "features"))) {
            if (!f.isObject()) continue;
            const Value* id = f.find("id");
            if (id && id->isString() && isR6Id(id->text) && seen.insert(id->text).second) pids.push_back(id->text);
        }
        std::stable_sort(pids.begin(), pids.end(), [](const std::string& a, const std::string& b) { return num(a) < num(b); });
    }
    for (size_t k = 0; k < as.size(); ++k) {
        Decl a = as[k];
        if (!a.hasMap) {
            if (!prop) errs.push_back("amendment " + a.name + ": its R6 ids come from the proposal, none given");
            const long long lo = !a.r6First.empty() ? num(a.r6First) : prevR6 + 1;
            const bool open = a.r6Last.empty();
            const long long hi = open ? 0 : num(a.r6Last);
            if (open && k != as.size() - 1 && full)
                errs.push_back("amendment " + a.name + ": open R6 range but a later amendment follows; close it with "
                               "r6_last");
            std::vector<std::string> sel;
            for (const auto& i : pids)
                if (num(i) >= lo && (open || num(i) <= hi)) sel.push_back(i);
            sel = r6DependencyOrder(sel, prop);
            a.map.clear();
            for (size_t j = 0; j < sel.size(); ++j) a.map.emplace_back(sel[j], mg(nxt + static_cast<long long>(j)));
            a.hasMap = true;
        }
        if (!a.map.empty()) {
            for (const auto& pr : a.map) prevR6 = std::max(prevR6, num(pr.first));
            nxt = std::max(nxt, num(a.map.back().second) + 1);
        }
        if (!a.mgOnly.empty()) nxt = std::max(nxt, num(a.mgOnly.back()) + 1);  // MG-870: engineering MG ids are taken
        out.push_back(std::move(a));
    }
    return {out, errs};
}

struct AmendCtx {
    const Ctx& c;
    // _default_proposal(), loaded once when an open amendment has no proposal
    std::optional<std::optional<Value>> defaultProp;
    const Value* defaultProposal() {
        if (!defaultProp) {
            try {
                defaultProp = std::optional<Value>(loadJson(c.abs(DEFAULT_PROPOSAL)));
            } catch (const PythonError&) {
                defaultProp = std::optional<Value>();
            }
        }
        return *defaultProp ? &**defaultProp : nullptr;
    }
    // _resolved(amendments, prop)
    std::vector<Decl> resolved(const std::vector<Decl>& as, const Value* prop, bool full) {
        if (!prop && std::any_of(as.begin(), as.end(), [](const Decl& a) { return !a.hasMap; })) prop = defaultProposal();
        return resolveAmendments(prop, as, full).first;
    }
    // amendment_pairs(amendments, prop)
    std::vector<std::pair<std::string, std::string>> pairs(const std::vector<Decl>& as, const Value* prop, bool full) {
        std::vector<std::pair<std::string, std::string>> out;
        for (const auto& a : resolved(as, prop, full))
            for (const auto& p : a.map) out.push_back(p);
        return out;
    }
    // amendment_intros(amendments, prop)
    std::map<std::string, std::string> intros(const std::vector<Decl>& as, const Value* prop, bool full) {
        std::map<std::string, std::string> out;
        for (const auto& a : resolved(as, prop, full)) {
            if (a.map.empty()) continue;
            const std::string& f = a.map.front().second;
            const std::string& l = a.map.back().second;
            out[f] = "Round 6 amendment " + a.name + " (" + f + ".." + l + "): " + a.provenance +
                     ". MG ids fixed after the extend, MG-" + std::to_string(FIRST) + ".." + mg(FIRST + FROZEN_COUNT - 1) +
                     " never renumbered; appended to the ledger by `python scripts/ledger.py amend-round6`.";
        }
        return out;
    }
};

// applied_amendments(id_map, amendments)
std::pair<std::vector<Decl>, std::vector<std::string>> appliedAmendments(const Value& idMap, const std::vector<Decl>& as) {
    Value names = arr();
    for (const auto& h : listOr(pyGet(idMap, "amendments")))
        if (h.isObject()) {
            const Value* n = h.find("name");
            names.arr.push_back(n ? *n : Value{});
        }
    std::vector<std::string> declared;
    for (const auto& a : as) declared.push_back(a.name);
    std::vector<std::string> errs;
    bool same = names.arr.size() <= declared.size();
    for (size_t i = 0; same && i < names.arr.size(); ++i) same = pyEq(names.arr[i], Value::str(declared[i]));
    if (!same)
        errs.push_back("id map amendments " + pyRepr(names) + " are not the first of round6_bootstrap.AMENDMENTS " +
                       pyRepr(strList(declared)) + " in order");
    std::set<std::string> nk;
    for (const auto& n : names.arr) nk.insert(pyHashKey(n));
    std::vector<Decl> out;
    for (const auto& a : as)
        if (nk.count("S" + a.name)) out.push_back(a);
    return {out, errs};
}

// frozen_mapping(id_map, amendments, prop)
std::pair<Mapping, std::vector<std::string>> frozenMapping(AmendCtx& ac, const Value& idMap, const std::vector<Decl>& as,
                                                           const Value* prop, bool full) {
    std::set<std::string> amended;
    for (const auto& [researchId, m] : ac.pairs(as, prop, full)) amended.insert("S" + researchId);
    std::vector<Value> feats;
    for (const auto& e : listOr(pyGet(idMap, "features")))
        if (e.isObject()) feats.push_back(e);
    Mapping frozen;
    size_t n = 0;
    for (const auto& e : feats) {
        const Value* researchId = e.find("r6");
        const Value key = researchId ? *researchId : Value{};
        if (amended.count(pyHashKey(key))) continue;
        ++n;
        const Value* m = e.find("mg");
        frozen.put(key, m ? pyStr(*m) : std::string("None"));
    }
    std::vector<std::string> errs;
    if (frozen.size() != n) errs.push_back("frozen id map: an R6 id appears twice");
    std::vector<std::string> vals;
    for (const auto& it : frozen.items) vals.push_back(it.second);
    std::stable_sort(vals.begin(), vals.end());
    std::vector<std::string> want;
    for (long long i = FIRST; i < FIRST + FROZEN_COUNT; ++i) want.push_back(mg(i));
    if (vals != want)
        errs.push_back("frozen id map: MG ids are not " + want.front() + ".." + want.back() + " once each (" +
                       std::to_string(frozen.size()) + " entries)");
    return {frozen, errs};
}

// _pending_hint(r6, prop, applied)
std::string pendingHint(const Value& researchId, const Value& prop, const std::set<std::string>& applied) {
    for (const auto& a : resolveAmendments(&prop, AMENDMENTS(), true).first) {
        if (applied.count(a.name)) continue;
        for (const auto& [x, m] : a.map)
            if (pyEq(Value::str(x), researchId))
                return "; it belongs to amendment " + a.name + ", declared in round6_bootstrap.AMENDMENTS but not "
                       "applied: run `mg_ledger round amend apply --amendment " + a.name + "`";
    }
    return "";
}

// assign_amended(prop, id_map, amendments)
std::pair<Mapping, std::vector<std::string>> assignAmended(AmendCtx& ac, const Value& prop, const Value& idMap,
                                                           const std::optional<std::vector<Decl>>& amendmentsIn,
                                                           bool full) {
    std::vector<std::string> errs;
    std::vector<Decl> amendments;
    if (!amendmentsIn) {
        std::tie(amendments, errs) = appliedAmendments(idMap, AMENDMENTS());
        full = false;
    } else {
        amendments = *amendmentsIn;
    }
    auto [resolved, rerrs] = resolveAmendments(&prop, amendments, full);
    errs.insert(errs.end(), rerrs.begin(), rerrs.end());
    auto [mapping, ferrs] = frozenMapping(ac, idMap, resolved, &prop, false);
    errs.insert(errs.end(), ferrs.begin(), ferrs.end());
    const std::vector<Value> feats = features(prop);
    std::vector<Value> ids;
    for (const auto& f : feats) {
        const Value* id = pyGet(f, "id");
        ids.push_back(id ? *id : Value{});
    }
    const Value* fmt = pyGet(prop, "format");
    if (!fmt || !pyEq(*fmt, Value::str(PROPOSAL_FORMAT)))
        errs.push_back("proposal format " + reprOpt(fmt) + ", expected " + pyReprString(PROPOSAL_FORMAT));
    const Value* hc = pyGet(prop, "historical_count");
    if (!hc || !pyEq(*hc, Value::integer(BASELINE)))
        errs.push_back("historical_count " + reprOpt(hc) + ", expected " + std::to_string(BASELINE));
    const Value* nc = pyGet(prop, "new_count");
    const Value* cc = pyGet(prop, "cumulative_count");
    const long long nf = static_cast<long long>(feats.size());
    if (!nc || !pyEq(*nc, Value::integer(nf)) || !cc || !pyEq(*cc, Value::integer(BASELINE + nf)))
        errs.push_back("new_count/cumulative_count " + reprOpt(nc) + "/" + reprOpt(cc) + " but " + std::to_string(nf) +
                       " features");
    std::set<std::string> idSet;
    for (const auto& i : ids) idSet.insert(pyHashKey(i));
    if (idSet.size() != ids.size()) errs.push_back("duplicate feature ids in the proposal");
    long long nxt = FIRST + FROZEN_COUNT;
    for (const auto& a : resolved)
        for (const auto& [researchId, m] : a.map) {
            const Value k = Value::str(researchId);
            if (const std::string* have = mapping.get(k)) {
                errs.push_back("amendment " + a.name + ": " + researchId + " is already mapped to " + *have);
                continue;
            }
            if (m != mg(nxt))
                errs.push_back("amendment " + a.name + ": " + researchId + " -> " + m + ", expected " + mg(nxt) +
                               " (amended ids follow " + mg(nxt - 1) + " without a gap)");
            mapping.put(k, m);
            ++nxt;
        }
    std::set<std::string> applied;
    for (const auto& a : amendments) applied.insert(a.name);
    for (const auto& i : ids)
        if (!mapping.get(i))
            errs.push_back("proposal R6 id " + pyStr(i) + " has no MG id (neither in the frozen id map nor in an "
                           "applied amendment" + pendingHint(i, prop, applied) + ")");
    std::vector<std::pair<Value, std::string>> extra;
    for (const auto& it : mapping.items)
        if (!idSet.count(pyHashKey(it.first))) extra.push_back(it);
    std::stable_sort(extra.begin(), extra.end(),
                     [](const auto& a, const auto& b) { return pyStr(a.first) < pyStr(b.first); });
    for (const auto& [researchId, m] : extra) errs.push_back(pyStr(researchId) + " (" + m + ") is not in the proposal");
    return {mapping, errs};
}

// amended_order(prop, mapping, amendments)
std::pair<std::vector<std::string>, std::vector<std::string>> amendedOrder(AmendCtx& ac, const Value& prop,
                                                                           const Mapping& m,
                                                                           const std::vector<Decl>& as, bool full) {
    std::map<std::string, long long> group;  // research id -> amendment index
    auto res = ac.resolved(as, &prop, full);
    for (size_t k = 0; k < res.size(); ++k)
        for (const auto& [researchId, x] : res[k].map) group["S" + researchId] = static_cast<long long>(k);
    std::vector<std::string> errs, deferred;
    for (const auto& f : features(prop)) {
        const Value* id = pyGet(f, "id");
        const std::string* me = m.get(id ? *id : Value{});
        if (!me) continue;
        for (const auto& p : listOr(pyGet(f, "predecessors"))) {
            auto q = mapPred(p, m);
            const Value& fidV = pyItem(f, "id");
            const std::string fid = pyStr(fidV);
            if (!q) {
                errs.push_back(fid + " (" + *me + "): predecessor " + pyStr(p) + " unknown");
            } else if (num(*q) >= num(*me)) {
                auto g = group.find(pyHashKey(fidV));
                long long gp = -1;
                if (auto pg = group.find(pyHashKey(p)); pg != group.end()) gp = pg->second;
                if (g != group.end() && gp <= g->second)
                    errs.push_back(fid + " (" + *me + "): predecessor " + pyStr(p) + " (" + *q +
                                   ") is not an existing or earlier amended MG id");
                else
                    deferred.push_back(fid + " (" + *me + "): proposal predecessor " + pyStr(p) + " (" + *q +
                                       ") is later; the existing entry keeps its predecessors (dependency not applied)");
            }
        }
    }
    return {errs, deferred};
}

struct PreparedAmended {
    Mapping mapping;
    std::vector<Entry> es;
    std::vector<std::string> deferred, errs;
};

// prepare_amended(prop, id_map, amendments)
PreparedAmended prepareAmended(AmendCtx& ac, const Value& prop, const Value& idMap,
                               const std::optional<std::vector<Decl>>& amendmentsIn, bool full) {
    PreparedAmended r;
    std::vector<Decl> amendments;
    if (!amendmentsIn) {
        std::tie(amendments, r.errs) = appliedAmendments(idMap, AMENDMENTS());
        full = false;
    } else {
        amendments = *amendmentsIn;
    }
    auto [mapping, aerrs] = assignAmended(ac, prop, idMap, amendments, full);
    r.mapping = std::move(mapping);
    r.errs.insert(r.errs.end(), aerrs.begin(), aerrs.end());
    if (!r.errs.empty()) return r;
    auto [oerrs, deferred] = amendedOrder(ac, prop, r.mapping, amendments, full);
    r.errs.insert(r.errs.end(), oerrs.begin(), oerrs.end());
    r.deferred = deferred;
    r.es = entries(prop, r.mapping);
    for (auto& e : r.es) {
        std::vector<std::optional<std::string>> keep;
        for (const auto& p : e.preds)
            if (!p || num(*p) < num(e.id)) keep.push_back(p);
        e.preds = keep;
    }
    for (const auto& a : amendments)  // followups1205: predecessor edits of existing entries
        for (const auto& pe : a.predEdits)
            for (auto& e : r.es) {
                if (e.id != pe.id) continue;
                std::vector<std::string> cur;
                for (const auto& p : e.preds)
                    if (p) cur.push_back(*p);
                e.preds.clear();
                for (const auto& p : applyPredEdit(cur, pe)) e.preds.push_back(p);
            }
    auto ep = entryProblems(r.es);
    r.errs.insert(r.errs.end(), ep.begin(), ep.end());
    return r;
}

// amendment_entries(es, amendments, prop)
std::vector<Entry> amendmentEntries(AmendCtx& ac, const std::vector<Entry>& es, const std::vector<Decl>& as,
                                    const Value* prop, bool full) {
    std::set<std::string> nw;
    for (const auto& [researchId, m] : ac.pairs(as, prop, full)) nw.insert(m);
    std::vector<Entry> out;
    for (const auto& e : es)
        if (nw.count(e.id)) out.push_back(e);
    return out;
}

// amended_id_map(id_map, prop, amendments)
Value amendedIdMap(AmendCtx& ac, const Value& idMap, const Value& prop, const std::vector<Decl>& as) {
    std::vector<Decl> resolved;
    for (auto& a : ac.resolved(as, &prop, false))
        if (!a.map.empty() || !a.mgOnly.empty()) resolved.push_back(a);
    auto bt = batchOf(prop);
    auto by = byId(prop);
    if (!idMap.isObject()) throw PythonError("AttributeError: id map is not a dict");
    Value out = obj();
    for (const auto& x : idMap.obj)
        if (x.key != "features") out.obj.push_back(x);
    std::vector<Value> feats = listOr(idMap.find("features"));
    std::set<std::string> have;
    for (const auto& e : feats)
        if (e.isObject()) {
            const Value* researchId = e.find("r6");
            have.insert(pyHashKey(researchId ? *researchId : Value{}));
        }
    for (const auto& a : resolved)
        for (const auto& [researchId, m] : a.map) {
            if (have.count("S" + researchId)) continue;
            const Value k = Value::str(researchId);
            const Value& f = byGet(by, k);
            Value e = obj();
            e.set("r6", k);
            e.set("mg", Value::str(m));
            e.set("batch", batchVal(bt, k));
            const Value* name = pyGet(f, "name");
            e.set("name", name ? *name : Value{});
            for (const char* key : PROPOSAL_ONLY)
                if (const Value* v = f.find(key)) e.set(key, *v);
            feats.push_back(std::move(e));
        }
    out.set("count", Value::integer(static_cast<long long>(feats.size())));
    out.set("frozen_count", Value::integer(FROZEN_COUNT));
    Value hs = arr();
    for (const auto& a : resolved) {
        Value h = obj();
        h.set("name", Value::str(a.name));
        h.set("date", Value::str(a.date));
        h.set("provenance", Value::str(a.provenance));
        if (!a.mgOnly.empty()) {  // MG-870: engineering amendment, no research ids
            h.set("first", Value::str(a.mgOnly.front()));
            h.set("last", Value::str(a.mgOnly.back()));
            h.set("count", Value::integer(static_cast<long long>(a.mgOnly.size())));
            h.set("research", Value::str("none"));
            if (!a.predEdits.empty()) {  // followups1205
                Value pes = arr();
                for (const auto& pe : a.predEdits) {
                    Value o;
                    o.kind = Value::Kind::Object;
                    o.set("id", Value::str(pe.id));
                    o.set("drop", strList(pe.drop));
                    o.set("add", strList(pe.add));
                    pes.arr.push_back(std::move(o));
                }
                h.set("predecessor_edits", std::move(pes));
            }
        } else {
            h.set("first", Value::str(a.map.front().second));
            h.set("last", Value::str(a.map.back().second));
            h.set("count", Value::integer(static_cast<long long>(a.map.size())));
        }
        hs.arr.push_back(std::move(h));
    }
    out.set("amendments", std::move(hs));
    Value fv = arr();
    fv.arr = feats;
    out.set("features", std::move(fv));
    return out;
}

// re `^\| MG-\d{3} \| .+ \| \w+ \|\s*$`
bool isIndexRow(const std::string& l) {
    if (!startsWith(l, "| MG-") || l.size() < 11) return false;
    for (size_t i = 5; i < 8; ++i)
        if (!isPyDigit(static_cast<unsigned char>(l[i]))) return false;
    if (l.compare(8, 3, " | ") != 0) return false;
    std::u32string rest = wtf8ToU32(l.substr(11));
    while (!rest.empty() && isPySpace(rest.back())) rest.pop_back();
    if (rest.size() < 2 || rest[rest.size() - 1] != U'|' || rest[rest.size() - 2] != U' ') return false;
    rest.resize(rest.size() - 2);
    size_t w = rest.size();
    while (w > 0 && isPyWord(rest[w - 1])) --w;
    if (w == rest.size()) return false;
    // rest[:w] must be `.+ \| ` (at least one character before " | ")
    return w >= 4 && rest[w - 1] == U' ' && rest[w - 2] == U'|' && rest[w - 3] == U' ';
}

// re `^\| ([^|]+?) \| (\d+) \|\s*$`: the count (group 2) when it matches
std::optional<long long> countRow(const std::string& l) {
    if (!startsWith(l, "| ")) return std::nullopt;
    size_t bar = l.find('|', 2);
    if (bar == std::string::npos || bar < 4 || l[bar - 1] != ' ') return std::nullopt;
    if (bar + 1 >= l.size() || l[bar + 1] != ' ') return std::nullopt;
    size_t i = bar + 2, st = i;
    while (i < l.size() && isPyDigit(static_cast<unsigned char>(l[i]))) ++i;
    if (i == st) return std::nullopt;
    const std::string digits = l.substr(st, i - st);
    if (l.compare(i, 2, " |") != 0) return std::nullopt;
    std::u32string tail = wtf8ToU32(l.substr(i + 2));
    for (char32_t c : tail)
        if (!isPySpace(c)) return std::nullopt;
    return pyIntOfString(digits);
}

std::vector<std::string> splitNl(const std::string& s) {
    std::vector<std::string> out;
    size_t st = 0;
    for (;;) {
        size_t p = s.find('\n', st);
        if (p == std::string::npos) {
            out.push_back(s.substr(st));
            return out;
        }
        out.push_back(s.substr(st, p - st));
        st = p + 1;
    }
}

// insert_index_rows(text, es)
std::pair<std::string, std::vector<std::string>> insertIndexRows(const std::string& text, const std::vector<Entry>& es) {
    const size_t i6 = text.find("\n## 6. "), i7 = text.find("\n## 7. ");
    if (i6 == std::string::npos || i7 == std::string::npos || i7 < i6)
        return {text, {"active plan: sections 6 and 7 not found"}};
    const std::string head = text.substr(0, i6), sec = text.substr(i6, i7 - i6), tail = text.substr(i7);
    std::vector<std::string> lines = splitNl(sec);
    std::optional<size_t> lastRow;
    for (size_t k = 0; k < lines.size(); ++k)
        if (isIndexRow(lines[k])) lastRow = k;
    if (!lastRow) return {text, {"active plan: feature index has no rows"}};
    std::vector<std::string> rows;
    for (const auto& e : es) rows.push_back("| " + e.id + " | " + e.name + " | pending |");
    lines.insert(lines.begin() + static_cast<long>(*lastRow + 1), rows.begin(), rows.end());
    std::vector<Value> phases;
    std::set<std::string> seen;
    for (const auto& e : es)
        if (seen.insert(pyHashKey(e.phase)).second) phases.push_back(e.phase);
    for (const auto& phase : phases) {
        long long n = 0;
        for (const auto& e : es)
            if (pyEq(e.phase, phase)) ++n;
        std::vector<size_t> counts;
        for (size_t k = 0; k < lines.size(); ++k)
            if (countRow(lines[k]) && !startsWith(lines[k], "| Total |")) counts.push_back(k);
        const std::string ps = pyStr(phase);
        std::optional<size_t> hit;
        for (size_t k : counts)
            if (startsWith(lines[k], "| " + ps + " | ")) {
                hit = k;
                break;
            }
        if (hit) {
            const auto parts = [&] {
                std::vector<std::string> v;
                size_t st = 0;
                const std::string& l = lines[*hit];
                for (;;) {
                    size_t p = l.find('|', st);
                    if (p == std::string::npos) {
                        v.push_back(l.substr(st));
                        break;
                    }
                    v.push_back(l.substr(st, p - st));
                    st = p + 1;
                }
                return v;
            }();
            lines[*hit] = "| " + ps + " | " + std::to_string(pyIntOfString(parts.at(2)) + n) + " |";
        } else if (!counts.empty()) {
            lines.insert(lines.begin() + static_cast<long>(counts.back() + 1), "| " + ps + " | " + std::to_string(n) + " |");
        }
    }
    for (size_t k = 0; k < lines.size(); ++k)
        if (startsWith(lines[k], "| Total |") && countRow(lines[k])) {
            long long sum = 0;
            for (const auto& l : lines)
                if (!startsWith(l, "| Total |"))
                    if (auto c = countRow(l)) sum += *c;
            lines[k] = "| Total | " + std::to_string(sum) + " |";
            break;
        }
    return {head + join(lines, "\n") + tail, {}};
}

std::string rstripNl(std::string s) {
    while (!s.empty() && s.back() == '\n') s.pop_back();
    return s;
}

// apply_amendment(prop, id_map_path, round6_plan, active_plan, AMENDMENTS, name): (written paths, refusals)
std::pair<std::vector<std::string>, std::vector<std::string>> applyAmendment(AmendCtx& ac, const Value& prop,
                                                                             const std::string& idMapArg,
                                                                             const std::string& round6PlanArg,
                                                                             const std::string& activePlanArg,
                                                                             const std::optional<std::string>& name) {
    const std::vector<Decl>& amendments = AMENDMENTS();
    const fs::path idMapPath = pathFromUtf8(idMapArg), round6Plan = pathFromUtf8(round6PlanArg),
                   activePlan = pathFromUtf8(activePlanArg);
    const Value idMap = loadJson(idMapPath);
    auto [applied, errs] = appliedAmendments(idMap, amendments);
    if (!errs.empty()) return {{}, errs};
    std::set<std::string> done;
    for (const auto& a : applied) done.insert(a.name);
    auto [resolved, rerrs] = resolveAmendments(&prop, amendments, true);
    if (!rerrs.empty()) return {{}, rerrs};
    auto already = [](const Decl& a) {
        return "amendment " + a.name + " already applied (" + (a.map.empty() ? std::string("id map header") : a.map.front().second) +
               " already in the id map)";
    };
    std::vector<std::string> names;
    for (const auto& a : resolved) names.push_back(a.name);
    const Decl* target = nullptr;
    if (!name) {
        for (const auto& a : resolved)
            if (!done.count(a.name)) {
                target = &a;
                break;
            }
        if (!target || target->map.empty()) {
            std::vector<std::string> e;
            for (const auto& a : resolved)
                if (done.count(a.name)) e.push_back(already(a));
            if (target) e.push_back("amendment " + target->name + " has no R6 ids in the proposal yet");
            else if (e.empty()) e.push_back("round6_bootstrap.AMENDMENTS declares no amendment");
            return {{}, e};
        }
    } else {
        for (const auto& a : resolved)
            if (a.name == *name) {
                target = &a;
                break;
            }
        if (!target)
            return {{}, {"amendment " + *name + " is not declared in round6_bootstrap.AMENDMENTS (" + join(names, ", ") + ")"}};
        if (done.count(*name)) return {{}, {already(*target)}};
        std::vector<std::string> missing;
        for (const auto& a : resolved) {
            if (&a == target) break;
            if (!done.count(a.name))
                missing.push_back("amendment " + a.name + " is not applied; amendments apply in order (" + join(names, ", ") +
                                  ")");
        }
        if (!missing.empty()) return {{}, missing};
        if (target->map.empty()) return {{}, {"amendment " + *name + " has no R6 ids in the proposal yet"}};
    }
    if (!target->mgOnly.empty())  // MG-870
        return {{}, {"amendment " + target->name + " is an engineering amendment (no R6 ids): write its plan entry in "
                     "the active plan and its header in the id map by hand"}};
    std::vector<Decl> use;
    for (const auto& a : amendments)
        if (done.count(a.name) || a.name == target->name) use.push_back(a);
    PreparedAmended pa = prepareAmended(ac, prop, idMap, use, false);
    if (!pa.errs.empty()) return {{}, pa.errs};
    const std::vector<Decl> tv = {*target};
    std::vector<Entry> nw = amendmentEntries(ac, pa.es, tv, &prop, false);
    const std::string own = readLf(round6Plan);
    std::string act = readLf(activePlan);
    std::vector<std::string> e2;
    for (const auto& e : nw) {
        for (const auto& [label, text] : {std::pair<std::string, const std::string*>{"round6-plan.md", &own},
                                          std::pair<std::string, const std::string*>{"active plan", &act}})
            if (contains(*text, "#### " + e.id + EM) || contains(*text, "| " + e.id + " |"))
                e2.push_back(e.id + " already in the " + label);
        for (const auto& x : listOr(pyGet(idMap, "features"))) {
            const Value* researchId = pyGet(x, "r6");
            const Value* m = pyGet(x, "mg");
            if ((researchId && pyEq(*researchId, e.researchId)) || (m && pyEq(*m, Value::str(e.id)))) {
                e2.push_back(e.id + " (" + pyStr(e.researchId) + ") already in the id map");
                break;
            }
        }
    }
    if (!e2.empty()) return {{}, e2};
    const std::string section = renderSection(nw, ac.intros(tv, &prop, false));
    auto [act2, ierrs] = insertIndexRows(act, nw);
    if (!ierrs.empty()) return {{}, ierrs};
    writeText(round6Plan, rstripNl(own) + "\n\n" + section);
    writeText(activePlan, rstripNl(act2) + "\n\n" + section);
    writeText(idMapPath, dumpIndent2(amendedIdMap(ac, idMap, prop, use)) + "\n");
    return {{pyPathStr(round6PlanArg), pyPathStr(activePlanArg), pyPathStr(idMapArg)}, {}};
}

// ------------------------------------------------------------------------------------------------- commands

int cmdMap(const Ctx& c, const std::string& proposal, const std::string& order, const std::optional<std::string>& idMapOut) {
    const Value prop = loadProposal(proposal);
    Prepared pr = prepare(prop, order);
    auto bt = batchOf(prop);
    for (const auto& [researchId, m] : pr.mapping.byMg())
        printLine(pyStr(researchId) + "\t" + m + "\tbatch " + batchStr(bt, researchId));
    if (!pr.errs.empty()) {
        for (const auto& e : pr.errs) printArgs({"REFUSED", e});
        printLine("map refused (" + std::to_string(pr.errs.size()) + " problem(s)) with order " + order);
        return 1;
    }
    if (idMapOut && !idMapOut->empty())
        writeText(pathFromUtf8(*idMapOut),
                  platformNewlines(dumpIndent2(idMapDoc(prop, pr.mapping, experimentsFor(c, proposal))) + "\n"));
    printLine("mapped " + std::to_string(pr.mapping.size()) + " features " + mg(FIRST) + ".." +
              mg(FIRST + static_cast<long long>(pr.mapping.size()) - 1) + " in " + order + "; every predecessor earlier");
    return 0;
}

int cmdPlanSection(const Ctx&, const std::string& proposal, const std::string& out) {
    Prepared pr = prepare(loadProposal(proposal));
    if (!pr.errs.empty()) {
        for (const auto& e : pr.errs) printArgs({"REFUSED", e});
        return 1;
    }
    const fs::path pp = pathFromUtf8(proposal);
    const std::string head = "# Round 6 feature entries with MG ids\n\nGenerated by `python -I scripts/round6_bootstrap.py "
                             "plan-section` from " + pathToUtf8(pp.filename()) + " (sha256 " + textSha256(pp) +
                             " over LF text); MG ids assigned in the proposal's mg_order. The research plan, prompts and "
                             "preregistration stay in docs/lab/round6/. Regenerate, never hand-edit.\n\n";
    const fs::path op = pathFromUtf8(out);
    mkdirParents(op.parent_path());
    writeText(op, head + renderSection(pr.es));
    printLine("wrote " + out + " (" + std::to_string(pr.es.size()) + " entries)");
    return 0;
}

int cmdDryRun(const Ctx& c, const std::string& proposal, const std::string& ledger, const std::string& workdir) {
    const Value prop = loadProposal(proposal);
    DryRep rep;
    const int rc = dryRun(c, prop, pathFromUtf8(ledger), pathFromUtf8(workdir), experimentsFor(c, proposal), rep);
    for (const auto& e : rep.errors) printArgs({"REFUSED", e});
    for (const auto& n : rep.notes) printArgs({"NOTE", n});
    if (rep.validated) {
        printLine("dry run: appended " + std::to_string(rep.appended) + " records (" + rep.span + "), ledger copy holds " +
                  std::to_string(rep.total));
        printArgs({"validate:", rep.validateOut});
    }
    printLine(rc == 0 ? "dry run OK" : "dry run FAILED");
    return rc;
}

// _amend_prepare(a): every declared amendment through the frozen id map
struct AmendPrep {
    Value prop, idMap;
    PreparedAmended pa;
};

AmendPrep amendPrepare(AmendCtx& ac, const std::string& proposal, const std::string& idMap) {
    AmendPrep p;
    p.prop = loadProposal(proposal);
    p.idMap = loadJson(pathFromUtf8(idMap));
    p.pa = prepareAmended(ac, p.prop, p.idMap, AMENDMENTS(), true);
    return p;
}

int cmdAmendMap(AmendCtx& ac, const std::string& proposal, const std::string& idMap) {
    AmendPrep p = amendPrepare(ac, proposal, idMap);
    auto bt = batchOf(p.prop);
    auto pairs = ac.pairs(AMENDMENTS(), &p.prop, true);
    for (const auto& [researchId, m] : pairs)
        printLine(researchId + "\t" + m + "\tbatch " + batchStr(bt, Value::str(researchId)));
    for (const auto& n : p.pa.deferred) printArgs({"DEFERRED", n});
    if (!p.pa.errs.empty()) {
        for (const auto& e : p.pa.errs) printArgs({"REFUSED", e});
        printLine("amend map refused (" + std::to_string(p.pa.errs.size()) + " problem(s))");
        return 1;
    }
    if (pairs.empty()) throw PythonError("IndexError: list index out of range");
    printLine("amended " + std::to_string(pairs.size()) + " features " + pairs.front().second + ".." + pairs.back().second +
              " after the frozen " + std::to_string(FROZEN_COUNT) + " (" + std::to_string(p.pa.mapping.size()) +
              " mapped); every amended predecessor is an existing or earlier amended MG id");
    return 0;
}

int cmdAmendSection(AmendCtx& ac, const std::string& proposal, const std::string& idMap, const std::string& out) {
    AmendPrep p = amendPrepare(ac, proposal, idMap);
    if (!p.pa.errs.empty()) {
        for (const auto& e : p.pa.errs) printArgs({"REFUSED", e});
        return 1;
    }
    std::vector<Entry> nw = amendmentEntries(ac, p.pa.es, AMENDMENTS(), &p.prop, true);
    const fs::path op = pathFromUtf8(out);
    mkdirParents(op.parent_path());
    writeText(op, renderSection(nw, ac.intros(AMENDMENTS(), &p.prop, true)));
    printLine("wrote " + out + " (" + std::to_string(nw.size()) + " entries)");
    return 0;
}

int cmdAmendApply(AmendCtx& ac, const std::string& proposal, const std::string& idMap, const std::string& round6Plan,
                  const std::string& plan, const std::optional<std::string>& name) {
    auto [written, errs] = applyAmendment(ac, loadProposal(proposal), idMap, round6Plan, plan, name);
    for (const auto& e : errs) printArgs({"REFUSED", e});
    if (!errs.empty()) {
        printLine("amend apply refused (" + std::to_string(errs.size()) + " problem(s)); nothing written");
        return 1;
    }
    for (const auto& w : written) printArgs({"wrote", w});
    return 0;
}

// amend_dry_run(ledger, workdir, manifest, name, id_map) + cmd_amend_dry_run
int cmdAmendDryRun(const Ctx& c, const std::string& ledger, const std::string& workdir,
                   const std::optional<std::string>& manifest, const std::optional<std::string>& name,
                   const std::optional<std::string>& idMap) {
    const fs::path wd = pathFromUtf8(workdir);
    mkdirParents(wd);
    const fs::path planCopy = wd / "autocreator-amend-dryrun.md", ledgerCopy = wd / "ledger-amend-dryrun.json";
    for (const auto& [src, dst] : {std::pair<fs::path, fs::path>{c.abs(ACTIVE_PLAN), planCopy},
                                   std::pair<fs::path, fs::path>{pathFromUtf8(ledger), ledgerCopy}}) {
        auto bytes = readFileBytes(src);
        if (!bytes) throw PythonError("FileNotFoundError: " + pathToUtf8(src));
        writeText(dst, *bytes);
    }
    Paths ap = c.paths;
    ap.ledger = ledgerCopy;
    ap.spec = planCopy;
    if (idMap && !idMap->empty()) ap.idMap = pathFromUtf8(pyPathStr(*idMap));
    AmendRound6Args a;
    if (manifest && !manifest->empty()) a.manifest = *manifest;
    if (name && !name->empty()) a.amendment = *name;
    std::vector<std::string> lines;
    int arc;
    try {
        arc = amendRound6Core(ap, a, lines);
    } catch (const PythonError& e) {
        // ledger.py stops with a traceback here; mg_ledger names the reason instead (intended difference)
        lines.push_back(std::string("mg_ledger: ") + e.what());
        arc = 1;
    }
    const std::string amendOut = strip(join(lines, "\n"));
    printArgs({"amend-round6:", amendOut});
    int rc = 1;
    if (arc == 0) {
        auto [vrc, vout] = validateText(ap);
        const Value d = loadJson(ledgerCopy);
        printLine("dry run: ledger copy holds " + std::to_string(pyItem(d, "features").arr.size()) + " records");
        printArgs({"validate:", strip(vout)});
        rc = vrc == 0 ? 0 : 1;
    }
    printLine(rc == 0 ? "amend dry run OK" : "amend dry run FAILED");
    return rc;
}

// ------------------------------------------------------------------------------------------------- argument parsing

struct Opts {
    std::map<std::string, std::string> vals;
    std::set<std::string> flags;
    std::optional<std::string> get(const std::string& k) const {
        auto it = vals.find(k);
        if (it == vals.end()) return std::nullopt;
        return it->second;
    }
};

int usageError(const std::string& prog, const std::string& why) {
    std::fprintf(stderr, "usage: mg_ledger %s ...\nmg_ledger %s: error: %s\n", prog.c_str(), prog.c_str(), why.c_str());
    return 2;
}

// argparse-like: value options (`--opt V`, `--opt=V`) and flags; no positionals
std::optional<Opts> parseOpts(const std::vector<std::string>& args, size_t from, const std::set<std::string>& valueOpts,
                              const std::set<std::string>& flagOpts, std::string& why) {
    Opts o;
    for (size_t i = from; i < args.size(); ++i) {
        const std::string& a = args[i];
        std::string key = a, val;
        bool hasEq = false;
        if (size_t eq = a.find('='); startsWith(a, "--") && eq != std::string::npos) {
            key = a.substr(0, eq);
            val = a.substr(eq + 1);
            hasEq = true;
        }
        if (valueOpts.count(key)) {
            if (!hasEq) {
                if (i + 1 >= args.size() || (args[i + 1].size() > 1 && args[i + 1][0] == '-')) {
                    why = "argument " + key + ": expected one argument";
                    return std::nullopt;
                }
                val = args[++i];
            }
            o.vals[key] = val;
            continue;
        }
        if (flagOpts.count(key) && !hasEq) {
            o.flags.insert(key);
            continue;
        }
        why = "unrecognized arguments: " + a;
        return std::nullopt;
    }
    return o;
}

std::optional<Ctx> context(const std::optional<fs::path>& root) {
    auto p = resolvePaths(root);
    if (!p) return std::nullopt;
    Ctx c{*p, pathToUtf8(p->root)};
    return c;
}

int noRoot() {
    std::fprintf(stderr, "mg_ledger: no repository root (no .git above the working directory); use --root\n");
    return 1;
}

}  // namespace

int runRound(const std::vector<std::string>& args, const std::optional<std::filesystem::path>& root) {
    if (args.size() < 2 || (args[0] != "bootstrap" && args[0] != "amend"))
        return usageError("round", "expected `round bootstrap map|plan-section|dry-run` or `round amend "
                                   "map|section|apply|dry-run`");
    const std::string fam = args[0], sub = args[1];
    const std::string prog = "round " + fam + " " + sub;
    auto c = context(root);
    if (!c) return noRoot();
    std::string why;
    if (fam == "bootstrap") {
        if (sub == "map") {
            auto o = parseOpts(args, 2, {"--proposal", "--order", "--id-map-out"}, {}, why);
            if (!o) return usageError(prog, why);
            const std::string order = o->get("--order").value_or("mg_order");
            if (order != "mg_order" && order != "r6")
                return usageError(prog, "argument --order: invalid choice: " + pyReprString(order) +
                                            " (choose from 'mg_order', 'r6')");
            return cmdMap(*c, o->get("--proposal").value_or(c->def(DEFAULT_PROPOSAL)), order, o->get("--id-map-out"));
        }
        if (sub == "plan-section") {
            auto o = parseOpts(args, 2, {"--proposal", "--out"}, {}, why);
            if (!o) return usageError(prog, why);
            if (!o->get("--out")) return usageError(prog, "the following arguments are required: --out");
            return cmdPlanSection(*c, o->get("--proposal").value_or(c->def(DEFAULT_PROPOSAL)), *o->get("--out"));
        }
        if (sub == "dry-run") {
            auto o = parseOpts(args, 2, {"--proposal", "--ledger", "--workdir"}, {}, why);
            if (!o) return usageError(prog, why);
            if (!o->get("--workdir")) return usageError(prog, "the following arguments are required: --workdir");
            return cmdDryRun(*c, o->get("--proposal").value_or(c->def(DEFAULT_PROPOSAL)),
                             o->get("--ledger").value_or(c->def(REPO_LEDGER)), *o->get("--workdir"));
        }
        return usageError("round bootstrap", "invalid choice: " + pyReprString(sub) +
                                                 " (choose from 'map', 'plan-section', 'dry-run')");
    }
    AmendCtx ac{*c, std::nullopt};
    if (sub == "map" || sub == "section" || sub == "apply") {
        std::set<std::string> vo = {"--proposal", "--id-map"};
        if (sub == "section") vo.insert("--out");
        if (sub == "apply") vo.insert({"--round6-plan", "--plan", "--amendment"});
        auto o = parseOpts(args, 2, vo, {}, why);
        if (!o) return usageError(prog, why);
        const std::string proposal = o->get("--proposal").value_or(c->def(DEFAULT_PROPOSAL));
        const std::string idMap = o->get("--id-map").value_or(c->def(ID_MAP));
        if (sub == "map") return cmdAmendMap(ac, proposal, idMap);
        if (sub == "section") {
            if (!o->get("--out")) return usageError(prog, "the following arguments are required: --out");
            return cmdAmendSection(ac, proposal, idMap, *o->get("--out"));
        }
        return cmdAmendApply(ac, proposal, idMap, o->get("--round6-plan").value_or(c->def(ROUND6_PLAN)),
                             o->get("--plan").value_or(c->def(ACTIVE_PLAN)), o->get("--amendment"));
    }
    if (sub == "dry-run") {
        auto o = parseOpts(args, 2, {"--ledger", "--workdir", "--manifest", "--amendment", "--id-map"}, {}, why);
        if (!o) return usageError(prog, why);
        if (!o->get("--workdir")) return usageError(prog, "the following arguments are required: --workdir");
        return cmdAmendDryRun(*c, o->get("--ledger").value_or(c->def(REPO_LEDGER)), *o->get("--workdir"),
                              o->get("--manifest"), o->get("--amendment"), o->get("--id-map"));
    }
    return usageError("round amend", "invalid choice: " + pyReprString(sub) +
                                         " (choose from 'map', 'section', 'apply', 'dry-run')");
}

int runAmendRound6(const std::vector<std::string>& args, const std::optional<std::filesystem::path>& root) {
    std::string why;
    auto o = parseOpts(args, 0, {"--amendment", "--id-map", "--manifest"},
                       {"--dry-run", "--write-manifest", "--check-manifest"}, why);
    if (!o) return usageError("amend-round6", why);
    if (o->flags.count("--write-manifest") && o->flags.count("--check-manifest"))
        return usageError("amend-round6", "argument --check-manifest: not allowed with argument --write-manifest");
    auto paths = resolvePaths(root);
    if (!paths) return noRoot();
    AmendRound6Args a;
    a.amendment = o->get("--amendment");
    a.idMap = o->get("--id-map");
    a.manifest = o->get("--manifest");
    a.dryRun = o->flags.count("--dry-run") > 0;
    a.writeManifest = o->flags.count("--write-manifest") > 0;
    a.checkManifest = o->flags.count("--check-manifest") > 0;
    std::vector<std::string> lines;
    int rc;
    try {
        rc = amendRound6Core(*paths, a, lines);
    } catch (...) {
        for (const auto& l : lines) printLine(l);
        throw;
    }
    for (const auto& l : lines) printLine(l);
    return rc;
}

// ------------------------------------------------------------------------------------------------- MG-867 facade
// (R6-291): the round6_bootstrap functions the Round 6 migration audit (mg_repo_check round6-migration) calls.

std::vector<std::string> applyPredEdit(const std::vector<std::string>& preds, const R6PredEdit& e) {
    std::vector<std::string> out;
    for (const auto& p : preds)
        if (std::find(e.drop.begin(), e.drop.end(), p) == e.drop.end()) out.push_back(p);
    for (const auto& p : e.add)
        if (std::find(out.begin(), out.end(), p) == out.end()) out.push_back(p);
    return out;
}

R6Scope round6Scope(const Value& idMap, const Value& proposal) {
    R6Scope s;
    auto [applied, errs] = appliedAmendments(idMap, AMENDMENTS());
    auto [resolved, rerrs] = resolveAmendments(&proposal, applied, false);
    s.errors = errs;
    s.errors.insert(s.errors.end(), rerrs.begin(), rerrs.end());
    for (const auto& a : applied) s.appliedNames.push_back(a.name);
    for (const auto& a : resolved) s.resolved.push_back(R6Amendment{a.name, a.date, a.provenance, a.map, a.mgOnly, a.predEdits});
    return s;
}

namespace {
std::vector<Decl> declsNamed(const std::vector<std::string>& names) {
    std::vector<Decl> out;
    for (const auto& a : AMENDMENTS())
        if (std::find(names.begin(), names.end(), a.name) != names.end()) out.push_back(a);
    return out;
}
Ctx facadeCtx(const fs::path& root) {
    Ctx c;
    c.paths.root = root;
    c.paths.ledger = root / ".autonomy" / "ledger.json";
    c.paths.spec = root / "docs" / "lab" / "engineering" / "autocreator.md";
    c.paths.idMap = root / "docs" / "lab" / "engineering" / "rounds" / "round6" / "id-map.json";
    c.rootUtf8 = pathToUtf8(root);
    return c;
}
}  // namespace

R6Render round6RenderAmended(const fs::path& root, const Value& proposal, const Value& idMap) {
    R6Render r;
    const Ctx c = facadeCtx(root);
    AmendCtx ac{c, std::nullopt};
    const R6Scope s = round6Scope(idMap, proposal);
    const std::vector<Decl> applied = declsNamed(s.appliedNames);
    PreparedAmended pa = prepareAmended(ac, proposal, idMap, applied, false);
    r.errors = s.errors;
    r.errors.insert(r.errors.end(), pa.errs.begin(), pa.errs.end());
    r.deferred = pa.deferred;
    r.entries = pa.es.size();
    if (r.errors.empty()) {
        std::vector<Decl> resolved;
        for (const auto& a : s.resolved) {
            Decl d;
            d.name = a.name;
            d.date = a.date;
            d.provenance = a.provenance;
            d.hasMap = true;
            d.map = a.pairs;
            resolved.push_back(d);
        }
        r.section = renderSection(pa.es, ac.intros(resolved, &proposal, false));
    }
    return r;
}

Value round6AmendedIdMap(const fs::path& root, const Value& idMap, const Value& proposal,
                         const std::vector<std::string>& appliedNames) {
    const Ctx c = facadeCtx(root);
    AmendCtx ac{c, std::nullopt};
    return amendedIdMap(ac, idMap, proposal, declsNamed(appliedNames));
}

}  // namespace mgledger
