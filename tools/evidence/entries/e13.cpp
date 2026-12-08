// MG-947 (Round 7 M7): E13 telemetry and stored-attempt mining (MG-778, R6-046) as an entry analysis of mg_evidence.
// Port of scripts/experiments/e13/analysis.py at the oracle revision (99dda71f1): call_class, classify, parity, share,
// cost_table, audit_export (reading the recorded call), paper_comparison and analyze.
//
// The old script read the recorded corpus through the R6-220 loader (corpus.load); the records and the source census
// now come from two declared studio calls the step list makes, `studio corpus census --root ROOT` and `studio corpus
// read --root ROOT` (midigenesis_studio_core, MG-913, a byte-for-byte port of the loader), recorded by MG-909. The step
// `sources` lists the absent recorded sources (corpus.missing_local_sources) so the step list knows whether to make
// them. The paper figures (paper_figures.py beside the step list, or null) come in steps.json `figures`.
//
// Reversible decisions (slot-3, 2026-12-07; specs/947 research Y2/Y3): a census or read call that failed or that the
// MG-909 reader refuses ends the analysis with exit 5 (the old loader raised, so the run ended not_run as before, with
// another exception name); labels mixing None and text sort None first (the old sorted() raised TypeError).
#include "entry.h"
#include "m7common.h"

#include "canonjson.h"
#include "files.h"
#include "midigenesis/analysis/experiment_stats.h"
#include "pyfmt.h"

#include <algorithm>
#include <filesystem>
#include <map>
#include <set>

namespace mgevidence::entries {

using mg::Json;

namespace {

const char* const kSources = "scripts/experiments/corpus_sources.json";

std::vector<Constant> constants() {
    return {
        {"AUDIT_FIXTURE", Json("tests/fixtures/r6/e13/mock-session-audit.json"), false},
        {"AUDIT_FIELDS", m4::strArray({"provider", "model", "class", "stop_reason", "millis", "usd", "tokens.reported"}),
         false},
        {"TOO_FEW", Json(std::int64_t{5}), false},
        {"MALFORMED_REASONS", m4::strArray({"stage_unusable", "stage_file_mismatch"}), false},
        {"MALFORMED_STATUS", m4::strArray({"invalid", "malformed", "parse"}), false},
        {"CAP_STOPS", m4::strArray({"max_tokens", "length"}), false},
    };
}

bool truthy(const Json& v) {
    switch (v.type()) {
        case Json::Type::Null: return false;
        case Json::Type::Bool: return v.asBool();
        case Json::Type::Int: return v.asInt() != 0;
        case Json::Type::Double: return v.asDouble() != 0.0;
        case Json::Type::String: return !v.asString().empty();
        case Json::Type::Array: return !v.asArray().empty();
        default: return !v.asObject().empty();
    }
}

bool isText(const Json& v, const std::string& s) { return v.isString() && v.asString() == s; }

bool inList(const Json& list, const std::string& s) {
    for (const auto& x : list.asArray())
        if (isText(x, s)) return true;
    return false;
}

Json share(std::int64_t n, std::int64_t d) {
    return d ? Json(mg::xstats::pyRound6(static_cast<double>(n) / static_cast<double>(d))) : Json();
}

std::string providerOf(const Json& r) { return truthy(r["provider"]) ? m4::pyStr(r["provider"]) : "-"; }

std::string callClass(const Json& r) {
    return m4::pyStr(r["kind"]) + ":" + (truthy(r["arm"]) ? m4::pyStr(r["arm"]) : "-");
}

struct Row {
    std::string provider, cls;
    std::int64_t calls = 0, withResult = 0, capStops = 0, refusals = 0, malformed = 0, usageIncomplete = 0;
    std::map<std::string, std::int64_t> stops;
    std::vector<Json> labels;  // a set
    std::map<std::string, std::map<std::string, std::int64_t>> bySource;
};

using Key = std::pair<std::string, std::string>;

std::map<Key, Row> classify(const EntryInput& in, const std::vector<Json>& records) {
    const Json caps = in.c("CAP_STOPS"), reasons = in.c("MALFORMED_REASONS"), statuses = in.c("MALFORMED_STATUS");
    std::map<Key, Row> rows;
    for (const auto& r : records) {
        const Key key{providerOf(r), callClass(r)};
        Row& row = rows[key];
        row.provider = key.first;
        row.cls = key.second;
        std::vector<std::string> stops;
        if (r["stop_reasons"].isArray())
            for (const auto& s : r["stop_reasons"].asArray())
                if (!s.isNull()) stops.push_back(m4::pyStr(s));
        const std::string status = truthy(r["status"]) ? m4::pyStr(r["status"]) : "";
        const Json& reason = r["reason"];
        ++row.calls;
        row.withResult += isText(reason, "no_result") ? 0 : 1;
        bool cap = false, refusal = status == "refused", bad = reason.isString() && inList(reasons, reason.asString());
        for (const auto& s : stops) {
            cap = cap || inList(caps, s);
            refusal = refusal || s == "refusal";
        }
        for (const auto& p : statuses.asArray()) bad = bad || status.rfind(p.asString(), 0) == 0;
        row.capStops += cap ? 1 : 0;
        row.refusals += refusal ? 1 : 0;
        row.malformed += bad ? 1 : 0;
        row.usageIncomplete += (r["input_tokens"].isNull() || r["output_tokens"].isNull()) ? 1 : 0;
        if (stops.empty()) stops.push_back("(none)");
        for (const auto& s : stops) ++row.stops[s];
        if (std::none_of(row.labels.begin(), row.labels.end(), [&](const Json& x) { return pyEqual(x, r["label"]); }))
            row.labels.push_back(r["label"]);
        ++row.bySource[m4::pyStr(r["source"])][m4::pyStr(r["kind"])];
    }
    return rows;
}

Json parity(const std::map<Key, Row>& rows, const Json& census) {
    std::map<std::string, std::map<std::string, std::int64_t>> ours;
    for (const auto& [k, row] : rows)
        for (const auto& [sid, kinds] : row.bySource)
            for (const auto& [kind, n] : kinds) ours[sid][kind] += n;
    std::map<std::string, std::map<std::string, Json>> theirs;
    for (const auto& [sid, s] : needObject(census, "sources", "corpus census result", "the census call").asObject())
        for (const auto& [kind, n] : s["records"].asObject()) theirs[sid][kind] = n;
    std::set<std::string> sids;
    for (const auto& [s, _] : ours) sids.insert(s);
    for (const auto& [s, _] : theirs) sids.insert(s);
    Json diffs = Json::array();
    for (const auto& sid : sids) {
        std::set<std::string> kinds;
        if (ours.count(sid))
            for (const auto& [k, _] : ours[sid]) kinds.insert(k);
        if (theirs.count(sid))
            for (const auto& [k, _] : theirs[sid]) kinds.insert(k);
        for (const auto& kind : kinds) {
            const Json a(ours.count(sid) && ours[sid].count(kind) ? ours[sid][kind] : std::int64_t{0});
            const Json b = theirs.count(sid) && theirs[sid].count(kind) ? theirs[sid][kind] : Json(std::int64_t{0});
            if (!pyEqual(a, b)) {
                Json d = Json::object();
                d["source"] = sid;
                d["kind"] = kind;
                d["table"] = a;
                d["census"] = b;
                diffs.push(d);
            }
        }
    }
    Json bySource = Json::object();
    for (const auto& [sid, kinds] : theirs) {
        Json o = Json::object();
        for (const auto& [k, n] : kinds) {
            Json pair = Json::array();
            pair.push(Json(ours.count(sid) && ours[sid].count(k) ? ours[sid][k] : std::int64_t{0}));
            pair.push(n);
            o[k] = pair;
        }
        bySource[sid] = o;
    }
    Json p = Json::object();
    p["ok"] = Json(diffs.asArray().empty());
    p["differences"] = diffs;
    p["by_source"] = bySource;
    return p;
}

// statistics.median of numbers (odd: the middle value as it is; even: the float mean of the two middle values).
Json median(std::vector<Json> v) {
    std::stable_sort(v.begin(), v.end(), [](const Json& a, const Json& b) { return m4::pyLess(a, b); });
    const std::size_t n = v.size();
    if (n % 2 == 1) return v[n / 2];
    return Json(m4::pyAdd(v[n / 2 - 1], v[n / 2]).asDouble() / 2.0);
}

Json round6(const Json& v) { return v.type() == Json::Type::Double ? Json(mg::xstats::pyRound6(v.asDouble())) : v; }

Json costTable(const std::vector<Json>& records) {
    std::map<Key, std::vector<const Json*>> groups;
    for (const auto& r : records) groups[{providerOf(r), callClass(r)}].push_back(&r);
    Json out = Json::array();
    for (const auto& [key, rs] : groups) {
        std::vector<Json> ms;
        Json usd(std::int64_t{0}), msTotal(std::int64_t{0}), inTok(std::int64_t{0}), outTok(std::int64_t{0});
        std::int64_t usdN = 0;
        for (const Json* r : rs) {
            if ((*r)["millis"].isNumber()) {
                ms.push_back((*r)["millis"]);
                msTotal = m4::pyAdd(msTotal, (*r)["millis"]);
            }
            if ((*r)["usd"].isNumber()) {
                ++usdN;
                usd = m4::pyAdd(usd, (*r)["usd"]);
            }
            inTok = m4::pyAdd(inTok, truthy((*r)["input_tokens"]) ? (*r)["input_tokens"] : Json(std::int64_t{0}));
            outTok = m4::pyAdd(outTok, truthy((*r)["output_tokens"]) ? (*r)["output_tokens"] : Json(std::int64_t{0}));
        }
        const auto n = static_cast<std::int64_t>(rs.size());
        Json row = Json::object();
        row["provider"] = key.first;
        row["class"] = key.second;
        row["n"] = Json(n);
        row["input_tokens"] = inTok;
        row["output_tokens"] = outTok;
        row["usd_recorded"] = round6(usd);
        row["usd_unknown"] = Json(n - usdN);
        row["wall_ms_median"] = ms.empty() ? Json() : median(ms);
        row["wall_ms_total"] = msTotal;
        row["wall_ms_unknown"] = Json(n - static_cast<std::int64_t>(ms.size()));
        out.push(row);
    }
    return out;
}

Json auditExport(const EntryInput& in, const m4::Reader& rd) {
    Json a = Json::object();
    a["ran"] = Json(false);
    if (in.steps["no_binaries"].isBool() && in.steps["no_binaries"].asBool()) {
        a["reason"] = "no studio binaries (dry run without --dev-bin)";
        return a;
    }
    const m4::Call c = rd.call(need(in.steps, "audit_call", "steps", "steps.json"));
    if (!c.ok() || c.timeout || !c.env) {
        rd.exclude("audit_export", !c.ok() ? "recorded input " + c.refused
                                           : c.timeout ? "timeout" : "crash exit " + std::to_string(c.code));
        a["reason"] = "excluded technical failure";
        a["exit"] = c.ok() ? m7::exitJson(c) : Json();
        return a;
    }
    const Json& env = *c.env;
    const Json& result = env["result"];
    const Json calls = truthy(result) && truthy(result["calls"]) ? result["calls"] : Json::array();
    const auto n = static_cast<std::int64_t>(calls.asArray().size());
    Json fields = Json::object();
    for (const auto& f : in.c("AUDIT_FIELDS").asArray()) {
        std::int64_t present = 0;
        for (const auto& call : calls.asArray()) {
            Json v = call;
            std::string path = f.asString(), part;
            for (std::size_t at = 0; at <= path.size(); ++at)
                if (at == path.size() || path[at] == '.') {
                    v = v.isObject() ? v[part] : Json();
                    part.clear();
                } else part += path[at];
            present += (v.isNull() || isText(v, "")) ? 0 : 1;
        }
        fields[f.asString()] = share(present, n);
    }
    a["ran"] = Json(true);
    a["exit"] = Json(c.code);
    a["ok"] = env["ok"];
    a["calls"] = Json(n);
    a["fields"] = fields;
    return a;
}

Json paperComparison(const EntryInput& in, const std::map<Key, Row>& rows) {
    Json p = Json::object();
    const Json& figures = in.steps["figures"];
    if (figures.isNull()) {
        p["made"] = Json(false);
        p["note"] = "no paper_figures.py beside the analysis: comparison not made";
        return p;
    }
    std::map<std::string, std::map<std::string, std::int64_t>> calls;
    for (const auto& [k, row] : rows)
        if (row.cls.rfind("call:", 0) == 0) {
            calls[row.provider]["cap_hits"] += row.capStops;
            calls[row.provider]["refusals"] += row.refusals;
        }
    Json diffs = Json::array();
    for (const auto& [prov, figs] : figures.asObject())
        for (const auto& [k, v] : figs.asObject()) {
            const std::int64_t got = calls.count(prov) && calls[prov].count(k) ? calls[prov][k] : 0;
            if (!pyEqual(Json(got), v)) {
                Json d = Json::object();
                d["provider"] = prov;
                d["figure"] = k;
                d["paper"] = v;
                d["census"] = Json(got);
                diffs.push(d);
            }
        }
    p["made"] = Json(true);
    p["differences"] = diffs;
    return p;
}

// The absent recorded sources in list order (corpus.missing_local_sources).
Json absentSources(const EntryInput& in) {
    const auto text = m7::rootFile(in, kSources);
    if (!text) throw EvidenceError(kExitValidation, "entry.validation.sources", std::string(kSources) + " is absent");
    std::string why;
    const auto doc = parseJson(*text, &why);
    if (!doc) throw EvidenceError(kExitValidation, "entry.validation.sources", std::string(kSources) + ": " + why);
    const std::filesystem::path root = pathFromUtf8(in.steps["root"].asString());
    Json absent = Json::array();
    if (doc->isObject() && (*doc)["sources"].isArray())
        for (const auto& s : (*doc)["sources"].asArray()) {
            std::error_code ec;
            if (!std::filesystem::exists(root / pathFromUtf8(s["path"].asString()), ec)) absent.push(s["path"]);
        }
    return absent;
}

Json sourcesStep(const EntryInput& in) {
    Json r = Json::object();
    r["absent"] = absentSources(in);
    return r;
}

Json studioResult(const m4::Reader& rd, const Json& number, const std::string& what) {
    const m4::Call c = rd.call(number);
    if (!c.ok() || c.timeout || c.code != 0)
        throw EvidenceError(kExitValidation, "entry.validation.corpus",
                            what + " did not give a result (" + (c.ok() ? "exit " + c.codeText() : c.refused) + ")");
    return rd.result(c, what);
}

EntryOutput analyze(const EntryInput& in) {
    m7::refuseWithoutListing(in, m7::callNamed(in, "census_call") || m7::callNamed(in, "read_call") ||
                                     m7::callNamed(in, "audit_call"));
    EntryOutput out;
    m4::Reader rd{in, out};
    Json& res = out.result;
    const Json absent = absentSources(in);
    if (!absent.asArray().empty()) {
        const Json audit = auditExport(in, rd);
        res["outcome"] = "not_estimable";
        res["reason"] = "recorded sources absent from this checkout (" + std::to_string(absent.asArray().size()) +
                        "; recorded evidence is local only, owner 2026-12-05): no census without them";
        Json cov = Json::array();
        for (const auto& p : absent.asArray()) {
            Json row = Json::object();
            row["source_path"] = p;
            row["present"] = Json(false);
            cov.push(row);
        }
        Json arm = Json::object();
        arm["arm"] = "audit_export";
        arm["ran"] = audit["ran"];
        arm["detail"] = audit.contains("reason") ? audit["reason"] : Json("ran");
        cov.push(arm);
        res["coverage"] = cov;
        Json sec = Json::object();
        sec["audit_export"] = audit;
        res["secondary"] = sec;
        return out;
    }
    const Json census = studioResult(rd, need(in.steps, "census_call", "steps", "steps.json"), "studio corpus census");
    const Json read = studioResult(rd, need(in.steps, "read_call", "steps", "steps.json"), "studio corpus read");
    const std::vector<Json> records = needArray(read, "records", "corpus read result", "the read call").asArray();
    const auto rows = classify(in, records);
    const Json par = parity(rows, census);
    Json table = Json::array();
    std::int64_t withResult = 0, cap = 0;
    std::map<std::string, std::pair<std::int64_t, std::int64_t>> byProvider;
    Json usage = Json::object(), tooFew = Json::array();
    const std::int64_t few = in.c("TOO_FEW").asInt();
    for (const auto& [key, row] : rows) {
        std::vector<Json> labels = row.labels;
        std::stable_sort(labels.begin(), labels.end(), [](const Json& a, const Json& b) {
            if (a.isNull() || b.isNull()) return a.isNull() && !b.isNull();
            return m4::pyStr(a) < m4::pyStr(b);
        });
        Json stops = Json::object();
        for (const auto& [s, n] : row.stops) stops[s] = Json(n);
        Json bySource = Json::object();
        for (const auto& [sid, kinds] : row.bySource) {
            Json o = Json::object();
            for (const auto& [k, n] : kinds) o[k] = Json(n);
            bySource[sid] = o;
        }
        Json t = Json::object();
        t["provider"] = row.provider;
        t["class"] = row.cls;
        t["calls"] = Json(row.calls);
        t["with_result"] = Json(row.withResult);
        t["cap_stops"] = Json(row.capStops);
        t["refusals"] = Json(row.refusals);
        t["malformed"] = Json(row.malformed);
        t["usage_incomplete"] = Json(row.usageIncomplete);
        t["stop_reasons"] = stops;
        t["labels"] = Json(mg::JsonArray(labels.begin(), labels.end()));
        t["by_source"] = bySource;
        t["cap_share"] = share(row.capStops, row.withResult);
        table.push(t);
        if (row.cls.rfind("call:", 0) == 0) {
            withResult += row.withResult;
            cap += row.capStops;
        }
        byProvider[row.provider].first += row.refusals;
        byProvider[row.provider].second += row.malformed;
        Json u = Json::array();
        u.push(Json(row.usageIncomplete));
        u.push(Json(row.calls));
        usage[row.provider + "|" + row.cls] = u;
        if (row.calls < few) {
            Json f = Json::object();
            f["provider"] = row.provider;
            f["class"] = row.cls;
            f["calls"] = Json(row.calls);
            tooFew.push(f);
        }
    }
    Json provs = Json::object();
    for (const auto& [p, rm] : byProvider) {
        Json o = Json::object();
        o["refusals"] = Json(rm.first);
        o["malformed"] = Json(rm.second);
        provs[p] = o;
    }
    const Json paper = paperComparison(in, rows);
    const Json audit = auditExport(in, rd);
    const bool parityOk = par["ok"].asBool();
    std::string reason;
    if (!parityOk || truthy(paper["differences"])) {
        res["outcome"] = "contrary";
        reason = !parityOk ? "census parity failed (a recorded record is missing from the table)"
                           : "paper figures differ from the census";
    } else if (withResult == 0) {
        res["outcome"] = "null";
        reason = "too few records: no call record has a result";
    } else res["outcome"] = "support";
    Json primary = Json::object();
    primary["metric"] = "cap_hit_share (calls whose recorded stop reason is the token cap / calls with a result)";
    primary["estimate"] = withResult ? share(cap, withResult) : Json(0.0);
    primary["mde"] = "not_applicable: census of a frozen set (no interval, no p)";
    primary["cap_stops"] = Json(cap);
    primary["n_calls_with_result"] = Json(withResult);
    primary["by_provider_class"] = table;
    Json sec = Json::object();
    sec["refusals_and_malformed_by_provider"] = provs;
    sec["usage_incomplete"] = usage;
    sec["cost_by_provider_class"] = costTable(records);
    sec["rt_c12_1"] = need(census, "output_caps", "corpus census result", "the census call");
    sec["too_few"] = tooFew;
    sec["audit_export"] = audit;
    sec["paper_comparison"] = paper;
    sec["basis"] = need(census, "basis", "corpus census result", "the census call");
    sec["records_total"] =
        need(needObject(census, "records", "corpus census result", "the census call"), "total", "census records",
             "the census call");
    res["primary"] = primary;
    res["secondary"] = sec;
    res["census_parity"] = par;
    if (!reason.empty()) res["reason"] = reason;
    return out;
}

}  // namespace

EntryDef e13Entry() {
    EntryDef e;
    e.id = "E13";
    e.summary = "telemetry and stored-attempt mining (MG-778, R6-046; migrated by MG-947)";
    e.constants = constants();
    e.analyze = analyze;
    e.steps = {{"sources", sourcesStep}};
    return e;
}

}  // namespace mgevidence::entries
