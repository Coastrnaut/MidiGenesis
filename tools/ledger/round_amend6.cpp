// MG-840: port of `ledger.py amend-round6` (cmd_amend_round6, plan_amend6, select_amendment, amend6_records,
// build_amend6_manifest, _amend6_manifest_text and round6_amendments with every field) and of `ledger.py validate`'s
// printed text for the in-process dry runs. Names follow ledger.py so the two can be read side by side.
#include "round.h"

#include "canon.h"
#include "clock.h"
#include "commands.h"
#include "pyfmt.h"
#include "sha256.h"
#include "text.h"
#include "validate.h"

#include <algorithm>
#include <cstdlib>
#include <set>
#include <system_error>
#include <tuple>

namespace mgledger {

namespace {

const char* const ROUND6_PLAN = "docs/lab/engineering/autocreator.md";
const char* const ROUND6_OWNER_PLAN = "docs/lab/round6/round6-plan.md";
const char* const ROUND6_ID_MAP = "docs/lab/engineering/rounds/round6/id-map.json";
const char* const ROUND6_DIR = "docs/lab/engineering/rounds/round6";
const char* const AMEND_FORMAT = "midigenesis.round6.ledger_amendment_provenance";
const long long ROUND6_LAST = 827;

std::string mg3(long long n) {
    std::string t = std::to_string(n);
    if (t.size() < 3) t = std::string(3 - t.size(), '0') + t;
    return "MG-" + t;
}

std::string join(const std::vector<std::string>& v, const std::string& sep) {
    std::string s;
    for (size_t i = 0; i < v.size(); ++i) s += (i ? sep : std::string()) + v[i];
    return s;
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

std::string reprOpt(const Value* v) {
    return v ? pyRepr(*v) : std::string("None");
}

// one entry of round6_amendments()
struct R6Amend {
    std::string name;
    Value date, provenance;
    std::vector<std::string> ids;
    long long baseCount = 0;
    std::string manifest, note;
    bool engineering = false;  // MG-870: header "research": "none" (no research ids, no id-map feature entries)
    Value predEdits;           // followups1205: the header's "predecessor_edits" (absent: null)
    const std::string& first() const { return ids.front(); }
    const std::string& last() const { return ids.back(); }
};

// round6_amendments(id_map): an unreadable id map (OSError, ValueError) has none
std::vector<R6Amend> round6AmendmentList(const fs::path& p) {
    std::vector<R6Amend> out;
    std::error_code ec;
    auto bytes = readFileBytes(p);
    if (!bytes || fs::is_directory(p, ec) || !decodeUtf8Strict(*bytes)) return out;
    Value m;
    try {
        m = parse(universalNewlines(*bytes));
    } catch (const ParseError&) {
        return out;
    }
    if (!m.isObject()) return out;
    const Value* hs = m.find("amendments");
    if (!hs || !pyTruthy(*hs)) return out;
    long long base = ROUND6_LAST;
    for (const Value& h : pyIter(*hs)) {
        if (!h.isObject()) continue;
        const Value* name = h.find("name");
        if (!name || !name->isString()) continue;
        const Value* f = h.find("first");
        const Value* l = h.find("last");
        auto ids = spanIds((f ? pyStr(*f) : std::string("None")) + ".." + (l ? pyStr(*l) : std::string("None")));
        if (ids.empty()) continue;
        R6Amend a;
        a.name = name->text;
        if (const Value* d = h.find("date")) a.date = *d;
        if (const Value* pv = h.find("provenance")) a.provenance = *pv;
        a.ids = ids;
        if (const Value* rs = h.find("research")) a.engineering = pyEq(*rs, Value::str("none"));
        if (const Value* pe = h.find("predecessor_edits")) a.predEdits = *pe;
        a.baseCount = base;
        a.manifest = std::string(ROUND6_DIR) + "/ledger-amend-" + a.name + ".json";
        a.note = "R6 amendment " + a.name + ": " + pyStr(a.provenance);
        out.push_back(std::move(a));
        base += static_cast<long long>(ids.size());
    }
    return out;
}

bool isIntValue(const Value* v) {
    return v && (v->kind == Value::Kind::Int || v->kind == Value::Kind::Bool);
}

// newest_round(d)
std::optional<long long> newestRound(const Value& d) {
    std::vector<long long> ns;
    for (const auto& m : d.obj) {
        const std::string& k = m.key;
        if (k.size() < 6 || k.compare(0, 5, "round") != 0) continue;
        bool digits = true;
        for (size_t i = 5; i < k.size(); ++i) digits = digits && isPyDigit(static_cast<unsigned char>(k[i]));
        if (!digits || !m.value.isObject()) continue;
        if (!isIntValue(m.value.find("baseline_count")) || !isIntValue(m.value.find("new_count"))) continue;
        ns.push_back(pyIntOfString(k.substr(5)));
    }
    if (ns.empty()) return std::nullopt;
    std::sort(ns.begin(), ns.end());
    for (size_t i = 1; i < ns.size(); ++i)
        if (ns[i] == ns[i - 1]) throw PythonError("TypeError: '<' not supported between instances of 'dict' and 'dict'");
    return ns.back();
}

std::set<std::string> featureIdKeys(const Value& d) {
    std::set<std::string> ids;
    const Value* fv = pyGet(d, "features");
    if (fv)
        for (const Value& f : pyIter(*fv))
            if (f.isObject()) {
                const Value* id = f.find("id");
                ids.insert(pyHashKey(id ? *id : Value{}));
            }
    return ids;
}

// select_amendment(d, name, amendments)
std::pair<const R6Amend*, std::vector<std::string>> selectAmendment(const Value& d, const std::optional<std::string>& name,
                                                                    const std::vector<R6Amend>& amendments) {
    std::vector<std::string> names;
    for (const auto& a : amendments) names.push_back(a.name);
    const std::set<std::string> ids = featureIdKeys(d);
    std::set<std::string> done;
    const Value* ra = pyGet(d, "round6_amendments");
    if (ra && pyTruthy(*ra))
        for (const Value& x : pyIter(*ra))
            if (x.isObject()) {
                const Value* n = x.find("name");
                done.insert(pyHashKey(n ? *n : Value{}));
            }
    auto has = [&](const std::string& i) { return ids.count("S" + i) > 0; };
    auto applied = [&](const R6Amend& a) {
        return done.count("S" + a.name) > 0 || std::any_of(a.ids.begin(), a.ids.end(), has);
    };
    auto already = [&](const R6Amend& a) {
        std::vector<std::string> have;
        for (const auto& i : a.ids)
            if (has(i)) have.push_back(i);
        std::string h = join(have, ", ");
        return "Round 6 amendment " + a.name + " already applied (" + (h.empty() ? std::string("round6_amendments") : h) +
               "; never re-append)";
    };
    if (amendments.empty())
        return {nullptr, {"the Round 6 id map declares no amendment; apply one to the plan and the id map first with "
                          "`mg_ledger round amend apply`"}};
    const R6Amend* target = nullptr;
    if (!name) {
        for (const auto& a : amendments)
            if (!applied(a)) {
                target = &a;
                break;
            }
        if (!target)
            return {nullptr, {already(amendments.back()) + "; every amendment of the id map is in the ledger (" +
                              join(names, ", ") + "); a new one is first applied to the plan and the id map with "
                                                  "`mg_ledger round amend apply`"}};
    } else {
        for (const auto& a : amendments)
            if (a.name == *name) {
                target = &a;
                break;
            }
        if (!target)
            return {nullptr, {"Round 6 amendment " + *name + " is not in the id map (applied there: " + join(names, ", ") +
                              "); apply it to the plan and the id map first with `mg_ledger round amend apply "
                              "--amendment " + *name + "`"}};
        if (applied(*target)) return {nullptr, {already(*target)}};
    }
    std::vector<std::string> errs;
    for (const auto& a : amendments) {
        if (&a == target) break;
        if (!applied(a))
            errs.push_back("Round 6 amendment " + a.name + " (" + a.first() + ".." + a.last() +
                           ") is not in the ledger; apply it first (`amend-round6 --amendment " + a.name +
                           "`; amendments apply in order: " + join(names, ", ") + ")");
    }
    if (!errs.empty()) return {nullptr, errs};
    return {target, {}};
}

// amend6_records(plan, prior_ids, amendment, id_map)
std::pair<std::vector<Value>, std::vector<std::string>> amend6Records(const std::vector<PlanFeature>& plan,
                                                                      const std::vector<Value>& priorIds,
                                                                      const R6Amend& a, const std::string& idMapStr,
                                                                      const Paths& P) {
    std::vector<std::string> errs;
    std::vector<const PlanFeature*> entries;
    std::set<std::string> known;
    for (const auto& v : priorIds) known.insert(pyHashKey(v));
    auto inIds = [&](const std::string& i) { return std::find(a.ids.begin(), a.ids.end(), i) != a.ids.end(); };
    std::set<std::string> dup;
    for (const auto& e : plan)
        if (inIds(e.id) && std::count_if(plan.begin(), plan.end(), [&](const PlanFeature& x) { return x.id == e.id; }) > 1)
            dup.insert(e.id);
    for (const auto& i : dup) errs.push_back(i + " is defined more than once in the plan");
    for (const auto& fid : a.ids) {
        const PlanFeature* e = nullptr;
        for (const auto& x : plan)
            if (x.id == fid) {
                e = &x;
                break;
            }
        if (!e) {
            errs.push_back(fid + " is not defined in the plan");
            continue;
        }
        if (!e->hasPredecessors) errs.push_back(fid + " has no dependency line in the plan");
        for (const auto& p : e->predecessors)
            if (!known.count("S" + p))
                errs.push_back(fid + ": predecessor " + p + " is not in the ledger or an earlier amendment record");
        known.insert("S" + fid);
        entries.push_back(e);
    }
    if (!errs.empty()) return {{}, errs};
    RoundCfg cfg{6, 0, 0, 0, "", "", "", "", "", "", "", "", idMapStr, {}};
    std::map<std::string, std::vector<std::string>> notes;
    if (!a.engineering) {  // MG-870: an engineering amendment has no id-map entries, only the amendment note
        auto [n, nerrs] = roundIdMapNotes(cfg, a.ids, P);
        if (!nerrs.empty()) return {{}, nerrs};
        notes = std::move(n);
    }
    std::vector<Value> records;
    for (const auto* e : entries) {
        Value r = buildPlanRecord(*e);
        Value nl = arr();
        for (const auto& s : notes[e->id]) nl.arr.push_back(Value::str(s));
        nl.arr.push_back(Value::str(a.note));
        r.set("notes", std::move(nl));
        records.push_back(std::move(r));
    }
    return {records, {}};
}

// build_amend6_manifest(records, amendment)
Value buildAmend6Manifest(const std::vector<Value>& records, const R6Amend& a) {
    Value m = obj();
    m.set("format", Value::str(AMEND_FORMAT));
    m.set("amendment", Value::str(a.name));
    m.set("date", a.date);
    m.set("provenance", a.provenance);
    m.set("base_count", Value::integer(a.baseCount));
    m.set("new_count", Value::integer(static_cast<long long>(records.size())));
    m.set("cumulative_count", Value::integer(a.baseCount + static_cast<long long>(records.size())));
    m.set("plan", Value::str(ROUND6_PLAN));
    m.set("owner_plan", Value::str(ROUND6_OWNER_PLAN));
    m.set("id_map", Value::str(ROUND6_ID_MAP));
    m.set("warning", Value::str("Applied once by the lead with `python scripts/ledger.py amend-round6`; never "
                                "re-append. The Round 6 extend manifest ledger-append.json stays the record of "
                                "MG-644..MG-827."));
    if (!a.predEdits.isNull()) m.set("predecessor_edits", a.predEdits);  // followups1205
    Value f = arr();
    f.arr = records;
    m.set("features", std::move(f));
    return m;
}

std::vector<Value> mgPrefix(long long n) {
    std::vector<Value> v;
    for (long long i = 1; i <= n; ++i) v.push_back(Value::str(mg3(i)));
    return v;
}

bool listEq(const std::vector<Value>& a, const std::vector<Value>& b) {
    if (a.size() != b.size()) return false;
    for (size_t i = 0; i < a.size(); ++i)
        if (!pyEq(a[i], b[i])) return false;
    return true;
}

// plan_amend6(d, plan, manifest, base_rev, name, amendments, id_map)
std::pair<std::optional<Value>, std::vector<std::string>> planAmend6(const Value& d, const std::vector<PlanFeature>& plan,
                                                                     const Value* manifest, const std::string& baseRev,
                                                                     const std::optional<std::string>& name,
                                                                     const std::vector<R6Amend>& amendments,
                                                                     const std::string& idMapStr, const Paths& P) {
    const Value* block = pyGet(d, "round6");
    if (!block || !block->isObject())
        return {std::nullopt, {"round6 is not declared; extend the ledger with `extend --round 6` first"}};
    auto nr = newestRound(d);
    if (nr.value_or(0) > 6)
        return {std::nullopt, {"round" + std::to_string(*nr) + " is declared; the Round 6 amendments are frozen"}};
    auto [ap, serrs] = selectAmendment(d, name, amendments);
    if (!serrs.empty()) return {std::nullopt, serrs};
    const R6Amend& a = *ap;
    std::vector<std::string> errs;
    std::vector<Value> ids;
    const Value* fv = pyGet(d, "features");
    if (fv)
        for (const Value& f : pyIter(*fv)) {
            const Value* id = pyGet(f, "id");
            ids.push_back(id ? *id : Value{});
        }
    std::vector<Value> base = mgPrefix(a.baseCount);
    if (!listEq(ids, base)) {
        if (base.empty()) throw PythonError("IndexError: list index out of range");
        errs.push_back("ledger is not " + base.front().text + ".." + base.back().text + " in order before the amendment (" +
                       std::to_string(ids.size()) + " records)");
    } else {
        auto dt = declaredTotal(d, round6Amendments(P));
        if (!dt || *dt != a.baseCount)
            errs.push_back("the ledger declares " + (dt ? std::to_string(*dt) : std::string("None")) +
                           " records, expected " + std::to_string(a.baseCount));
    }
    if (!errs.empty()) return {std::nullopt, errs};
    auto [records, rerrs] = amend6Records(plan, ids, a, idMapStr, P);
    if (!rerrs.empty()) return {std::nullopt, rerrs};
    if (manifest) {
        Value want = buildAmend6Manifest(records, a);
        for (const char* k : {"format", "amendment", "base_count", "new_count", "cumulative_count", "predecessor_edits"}) {
            const Value* have = pyGet(*manifest, k);
            Value none;
            const Value* w = want.find(k);  // predecessor_edits: absent on both sides unless the amendment has edits
            if (!pyEq(have ? *have : none, w ? *w : none))
                errs.push_back(std::string("amendment manifest ") + k + ": " + reprOpt(have) + ", expected " +
                               reprOpt(w));
        }
        const Value* mfv = pyGet(*manifest, "features");
        std::vector<Value> mf = (mfv && pyTruthy(*mfv)) ? pyIter(*mfv) : std::vector<Value>{};
        std::vector<Value> mids, rids;
        for (const auto& f : mf) {
            const Value* id = pyGet(f, "id");
            mids.push_back(id ? *id : Value{});
        }
        for (const auto& r : records) rids.push_back(*r.find("id"));
        if (!listEq(mids, rids)) {
            errs.push_back("amendment manifest records are not " + a.first() + ".." + a.last() + " in order");
        } else {
            for (size_t i = 0; i < mf.size(); ++i) {
                const Value& m = mf[i];
                const Value& r = records[i];
                if (canon(m) == canon(r)) continue;
                std::set<std::string> keys;
                for (const auto& x : m.obj) keys.insert(x.key);
                for (const auto& x : r.obj) keys.insert(x.key);
                std::vector<std::string> diff;
                Value none;
                for (const auto& k : keys) {
                    const Value* x = m.find(k);
                    const Value* y = r.find(k);
                    if (canon(x ? *x : none) != canon(y ? *y : none)) diff.push_back(k);
                }
                errs.push_back(r.find("id")->text + " differs from the amendment manifest (" + join(diff, ", ") + ")");
            }
        }
        if (!errs.empty()) return {std::nullopt, errs};
    }
    const Value& feats = pyItem(d, "features");
    const std::string featCanon = canon(feats);
    if (featCanon.find("\xED\xA0") != std::string::npos || featCanon.find("\xED\xB0") != std::string::npos)
        throw PythonError("UnicodeEncodeError: surrogates not allowed");
    Value out = d;
    Value* of = out.find("features");
    // followups1205: predecessor edits of existing pending records (the plan entry already carries the edit; the
    // validator below compares the record with it)
    for (const Value& pe : a.predEdits.isArray() ? a.predEdits.arr : std::vector<Value>{}) {
        R6PredEdit e;
        if (const Value* i = pe.find("id")) e.id = pyStr(*i);
        for (const char* k : {"drop", "add"})
            if (const Value* l = pe.find(k); l && l->isArray())
                for (const Value& x : l->arr) (std::string(k) == "drop" ? e.drop : e.add).push_back(pyStr(x));
        Value* rec = nullptr;
        for (Value& f : of->arr)
            if (const Value* id = f.find("id"); id && pyEq(*id, Value::str(e.id))) rec = &f;
        if (!rec) {
            errs.push_back("predecessor edit: " + e.id + " is not in the ledger");
            continue;
        }
        const Value* st = rec->find("state");
        if (!st || !pyEq(*st, Value::str("pending")))
            errs.push_back("predecessor edit: " + e.id + " is " + reprOpt(st) +
                           ", only a pending record's predecessors change (a passed feature gets a new id)");
        std::vector<std::string> cur;
        if (const Value* ps = rec->find("predecessors"); ps && ps->isArray())
            for (const Value& x : ps->arr) cur.push_back(pyStr(x));
        for (const auto& x : e.drop)
            if (std::find(cur.begin(), cur.end(), x) == cur.end())
                errs.push_back("predecessor edit: " + e.id + " has no predecessor " + x + " to drop");
        for (const auto& x : e.add)
            if (std::find(cur.begin(), cur.end(), x) != cur.end())
                errs.push_back("predecessor edit: " + e.id + " already has predecessor " + x);
        Value nl = arr();
        for (const auto& x : applyPredEdit(cur, e)) nl.arr.push_back(Value::str(x));
        rec->set("predecessors", std::move(nl));
    }
    if (!errs.empty()) return {std::nullopt, errs};
    for (const auto& r : records) of->arr.push_back(r);
    Value list = arr();
    if (const Value* prior = out.find("round6_amendments"); prior && pyTruthy(*prior)) list.arr = pyIter(*prior);
    Value entry = obj();
    entry.set("name", Value::str(a.name));
    entry.set("date", a.date);
    entry.set("ids", Value::str(a.first() + ".." + a.last()));
    entry.set("count", Value::integer(static_cast<long long>(records.size())));
    entry.set("provenance", a.provenance);
    entry.set("base_revision", Value::str(baseRev));
    entry.set("base_count", Value::integer(a.baseCount));
    entry.set("base_records_sha256", Value::str(sha256Hex(featCanon)));
    entry.set("manifest", Value::str(a.manifest));
    entry.set("plan", Value::str(ROUND6_PLAN));
    entry.set("id_map", Value::str(ROUND6_ID_MAP));
    list.arr.push_back(std::move(entry));
    out.set("round6_amendments", std::move(list));
    // the prior-record, block and earlier-entry comparisons of plan_amend6 hold by construction (deep copy)
    for (const auto& e : validateLedger(out, P)) errs.push_back("validator: " + e);
    if (!errs.empty()) return {std::nullopt, errs};
    return {out, {}};
}

// _amend6_manifest_text(plan, a, id_map)
std::tuple<std::optional<std::string>, std::vector<std::string>, size_t>
amend6ManifestText(const std::vector<PlanFeature>& plan, const R6Amend& a, const std::string& idMapStr, const Paths& P) {
    auto [records, errs] = amend6Records(plan, mgPrefix(a.baseCount), a, idMapStr, P);
    if (!errs.empty()) return {std::nullopt, errs, 0};
    return {dumpIndent2(buildAmend6Manifest(records, a)) + "\n", {}, records.size()};
}

}  // namespace

int amendRound6Core(const Paths& P, const AmendRound6Args& a, std::vector<std::string>& lines) {
    // id_map = Path(a.id_map) if a.id_map else id_map_path()
    const std::string idMapStr = (a.idMap && !a.idMap->empty()) ? pyPathStr(*a.idMap) : pyPathStr(pathToUtf8(P.idMap));
    const std::vector<R6Amend> amendments = round6AmendmentList(pathFromUtf8(idMapStr));
    const std::vector<PlanFeature> plan = parseSpec(P);
    auto manifestPath = [&](const R6Amend& am) -> std::pair<fs::path, std::string> {
        if (a.manifest && !a.manifest->empty()) return {pathFromUtf8(*a.manifest), pyPathStr(*a.manifest)};
        return {P.root / pathFromUtf8(am.manifest), pyPathStr(pathToUtf8(P.root) + "/" + am.manifest)};
    };
    if (a.writeManifest || a.checkManifest) {
        std::vector<const R6Amend*> chosen;
        if (a.amendment) {
            for (const auto& x : amendments)
                if (x.name == *a.amendment) chosen.push_back(&x);
            if (chosen.empty()) {
                std::vector<std::string> names;
                for (const auto& x : amendments) names.push_back(x.name);
                std::string n = join(names, ", ");
                lines.push_back("REFUSED Round 6 amendment " + *a.amendment + " is not in the id map (" +
                                (n.empty() ? std::string("none") : n) + ")");
                return 1;
            }
        } else if (a.checkManifest) {
            for (const auto& x : amendments) chosen.push_back(&x);
        } else {
            LoadedLedger L = loadLedger(P.ledger);
            auto [target, errs] = selectAmendment(L.doc, std::nullopt, amendments);
            for (const auto& e : errs) lines.push_back("REFUSED " + e + " (name one with --amendment to rewrite its manifest)");
            if (!errs.empty()) return 1;
            chosen.push_back(target);
        }
        if (chosen.empty()) {
            lines.push_back("REFUSED the Round 6 id map declares no amendment");
            return 1;
        }
        if (a.manifest && !a.manifest->empty() && chosen.size() != 1) {
            lines.push_back("REFUSED --manifest needs one amendment (--amendment NAME)");
            return 1;
        }
        int rc = 0;
        for (const R6Amend* am : chosen) {
            auto [manPath, manShown] = manifestPath(*am);
            auto [text, errs, n] = amend6ManifestText(plan, *am, idMapStr, P);
            for (const auto& e : errs) lines.push_back("REFUSED " + e);
            if (!errs.empty()) return 1;
            if (a.writeManifest) {
                std::error_code ec;
                fs::create_directories(manPath.parent_path(), ec);
                if (!writeFileBytes(manPath, *text)) throw PythonError("OSError: cannot write " + manShown);
                lines.push_back("wrote " + manShown + " (" + std::to_string(n) + " records)");
                continue;
            }
            std::string err;
            auto cur = readJsonFile(manPath, manShown, err);
            if (!cur) {
                lines.push_back("STALE " + manShown + ": unreadable (" + err + ")");
                rc = 1;
                continue;
            }
            if (canon(*cur) != canon(parse(*text))) {
                lines.push_back("STALE " + manShown + " differs from the plan; run `mg_ledger amend-round6 --amendment " +
                                am->name + " --write-manifest`");
                rc = 1;
                continue;
            }
            lines.push_back(chosen.size() == 1 ? "amendment manifest up to date (" + std::to_string(n) + " records)"
                                               : "amendment manifest " + am->name + " up to date (" + std::to_string(n) +
                                                     " records)");
        }
        return rc;
    }
    if (!a.dryRun) holdLedgerLock(P.ledger);  // MG-3434: one lock from the load to the save
    LoadedLedger L = loadLedger(P.ledger);
    const Value& d = L.doc;
    const R6Amend* target = nullptr;
    std::vector<std::string> errs;
    const Value* block = pyGet(d, "round6");
    if (block && block->isObject() && newestRound(d).value_or(0) <= 6)
        std::tie(target, errs) = selectAmendment(d, a.amendment, amendments);
    std::optional<Value> manifest;
    if (errs.empty() && target) {
        auto [manPath, manShown] = manifestPath(*target);
        std::string err;
        manifest = readJsonFile(manPath, manShown, err);
        if (!manifest) {
            lines.push_back("REFUSED amendment manifest " + manShown + " unreadable (" + err + ")");
            lines.push_back("amend refused (1 problem(s)); nothing written");
            return 1;
        }
    }
    auto [grc, rev] = gitRunLocale(P.root, {"rev-parse", "HEAD"});
    auto [out, perrs] = planAmend6(d, plan, manifest ? &*manifest : nullptr, grc == 0 && !rev.empty() ? rev : "HEAD",
                                   a.amendment, amendments, idMapStr, P);
    if (!perrs.empty()) {
        for (const auto& e : perrs) lines.push_back("REFUSED " + e);
        lines.push_back("amend refused (" + std::to_string(perrs.size()) + " problem(s)); nothing written");
        return 1;
    }
    const Value& ra = *out->find("round6_amendments");
    const std::string lastName = ra.arr.back().find("name")->text;
    const R6Amend* am = nullptr;
    for (const auto& x : amendments)
        if (x.name == lastName) {
            am = &x;
            break;
        }
    const std::string span = am->first() + ".." + am->last();
    const std::string n = std::to_string(am->ids.size());
    if (a.dryRun) {
        lines.push_back("dry run: would append " + n + " records (" + span + ") as Round 6 amendment " + am->name +
                        "; validator: 0 errors; nothing written");
        return 0;
    }
    saveLedger(P.ledger, *out, L.crlf, nowIso());
    lines.push_back("amended round 6: " + n + " records appended pending (" + span + ", amendment " + am->name + "); " +
                    std::to_string(am->baseCount) + " prior records unchanged" +
                    (am->predEdits.isArray() && !am->predEdits.arr.empty()
                         ? " except the predecessors of " + std::to_string(am->predEdits.arr.size()) +
                               " pending record(s) (predecessor_edits)"
                         : std::string()));
    lines.push_back("next: mg_ledger evidence; mg_ledger owner-review --write; "
                    "ctest --preset windows-msvc-release -R governance.round6_migration");
    return 0;
}

std::pair<int, std::string> validateText(const Paths& paths) {
    std::vector<std::string> errs;
    size_t absent = 0;
    try {
        LoadedLedger l = loadLedger(paths.ledger);
        errs = validateLedger(l.doc, paths, &absent);
    } catch (const PythonError& e) {
        // ledger.py stops with a traceback on stderr here; mg_ledger reports the reason instead (intended difference)
        return {1, std::string("mg_ledger: ") + e.what()};
    }
    std::string out;
    for (const auto& e : errs) out += "ERROR " + e + "\n";
    out += errs.empty() ? std::string("ledger valid") : std::to_string(errs.size()) + " violation(s)";
    if (absent) out += "\n" + absentEvidenceNote(absent);
    return {errs.empty() ? 0 : 1, out};
}

}  // namespace mgledger
