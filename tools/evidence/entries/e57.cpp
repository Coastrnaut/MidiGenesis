// E57 LLM plan plus engines vs the parser-only route (MG-812, R6-221; migrated by MG-936, Round 7 M2): the analysis of
// scripts/experiments/e57/analysis.py up to the R7 rewrite, ported literally over recorded studio results.
//
// The step list loads the R6-220 cells (corpus.py), realises every bindable plan (`studio snapshot`) and reads it with
// `studio adherence`, runs the six stand-ins (`studio lab arm`, then adherence) at every (prompt, seed) with an LLM cell,
// draws the random valid plans (random_plan stays input preparation in the step list) with the reproduce compile check,
// and lists the calls in steps.json. This file judges every realisation against the R6-220 sidecar (R6-007
// tolerances, corpus.key_met through the MG-923 port), builds the comparisons (ITT, per protocol, Wilson 95%, b, c),
// the shuffled-brief and random controls, the key-miss, genre and by-construction tables, the X8 rows and the outcome,
// and writes realisations.json, comparisons.json, controls.json and x8.json. Every constant below is the one source (B1).
#include "attributes_common.h"
#include "entry.h"
#include "pyjson.h"

#include <algorithm>
#include <map>
#include <set>

namespace mgevidence::entries {

namespace {

namespace xs = mg::xstats;
using mg::Json;
using namespace attr;

Json strs(std::initializer_list<const char*> v) {
    Json a = Json::array();
    for (const char* s : v) a.push(Json(s));
    return a;
}

std::vector<std::string> deviations() {
    return {
        "E57 method note: the entry cites the loader at scripts/r6/corpus/loader.py; the same R6-220 loader now lives at "
        "scripts/experiments/corpus.py (folder renamed 2026-12-05).",
        "E57 method note: the entry names `studio reproduce` for re-realisation; it writes no file, so the scored "
        "realisation comes from `studio snapshot` (equal SMF sha256); reproduce is the compile check of the random plans.",
        "E57 method note: the realised key, tempo and metre are read once per realisation with `studio adherence` and "
        "judged against the sidecar with the R6-007 tolerances outside the call, so one realisation is judged against its "
        "own, a deranged and every prompt's attributes.",
        "E57 method note: the R6-166 grammar export holds productions and example sentences, not a generator; random plans "
        "are drawn statement by statement (TEMPO, KEY, METER, SECTION values and the export's example harmony sentences).",
    };
}

const char* const kCause =
    "evidence-build prompt grammar (never PromptKeyGrammar::Round1) and the notes-only realised key (X8 judged "
    "the declared or parsed key); X8 values are stated for comparison only, never reused";

std::vector<Constant> constants() {
    Json x8 = Json::object();
    x8["text_stand_in_key_met"] = Json(20);
    x8["hint_stand_in_key_met"] = Json(20);
    x8["b_vs_p_text"] = Json(10);
    x8["c_vs_p_text"] = Json(2);
    Json seeds = Json::array();
    seeds.push(Json(2026));
    seeds.push(Json(7));
    return {
        {"PRIMARY_SEED", Json(2026), false},
        {"STAND_INS", strs({"P-text", "P-hint", "A0", "A1", "A2", "A3"}), false},
        {"RANDOM_SEEDS", seeds, false},
        {"RANDOM_PLANS", Json(30), true},
        {"MAX_ATTEMPTS", Json(10), false},
        {"DERANGEMENT_SEED", Json(20261203), false},
        {"GRAMMAR", Json("docs/mgl/grammar/mgl-1.grammar.json"), false},
        {"NEUTRAL", Json(mg::analysis::kLabNeutralPlan), false},
        {"TONICS", strs({"C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"}), false},
        {"X8", x8, false},
        {"CAUSE", Json(kCause), false},
        {"LLM_ARMS", strs({"claude-direct-mgl", "claude-tools", "local-llm", "local-llm-tools"}), false},  // corpus.LLM_ARMS
    };
}

std::vector<std::string> strList(const Json& a) {
    std::vector<std::string> v;
    for (const auto& x : a.asArray()) v.push_back(x.asString());
    return v;
}

const std::vector<std::string> kFields = {"tempo", "metre", "key"};

struct Analysis {
    const EntryInput& in;
    EntryOutput& out;
    std::map<std::string, Json> attrs;  // sidecar rows by prompt id
    Json attrsOrder = Json::array();
    Json excluded = Json::array();

    void exclude(const std::string& unit, const std::string& reason) {
        Json e = Json::object();
        e["unit"] = Json(unit);
        e["reason"] = Json(reason);
        out.exclusions.push(e);
    }
    void listExcluded(const std::string& id, const std::string& reason) {
        Json e = Json::object();
        e["id"] = Json(id);
        e["reason"] = Json(reason);
        excluded.push(e);
    }
    // A refused recorded read: excluded (census incomplete) with a technical-failure attempt line.
    void recordedFailure(const std::string& unit, const Call& c) {
        exclude(unit, "recorded input " + c.refusedReason);
        out.technicalFailures.push(technicalFailure(c.path, c.refusedReason));
    }

    const Json& attrsOf(const std::string& prompt) const {
        const auto it = attrs.find(prompt);
        if (it == attrs.end()) throw EvidenceError(kExitInternal, "entry.internal.prompt", "no sidecar row for " + prompt);
        return it->second;
    }

    // `judge(real, attrs)`: tempo, metre, key; None where the prompt does not state it.
    static Json judge(const Json& real, const Json& a) {
        Json v = Json::object();
        v["tempo"] = Json();
        v["metre"] = Json();
        v["key"] = Json();
        if (truthy(get(a, "tempo"))) v["tempo"] = Json(tempoMet(real, a["tempo"]["value"]));
        if (truthy(get(a, "metre"))) v["metre"] = Json(pyEq(real["metre"], a["metre"]["value"]));
        if (truthy(get(a, "key_tonic"))) v["key"] = Json(keyMetTrue(real["key"], a));
        return v;
    }

    // `realised` on an adherence call: "ok" with the realised values, "excluded" or "refused".
    std::string realised(const std::string& unit, const Json& callNo, Json& real) {
        const Call c = readCall(*in.recorded, callNo);
        real = Json();
        if (c.status == "recorded") {
            recordedFailure(unit, c);
            return "recorded";
        }
        if (c.status == "crashed") return "excluded";
        if (c.status == "refused") return "refused";
        real = realisedOf(c);
        return "ok";
    }

    Json llmRow(const Json& cell) {
        Json row = Json::object();
        for (const char* k : {"id", "arm", "provider", "label", "prompt", "seed"}) row[k] = cell[k];
        row["kind"] = Json("llm");
        row["status"] = Json("not_accepted");
        row["realised"] = Json();
        row["verdicts"] = Json();
        const std::string id = cell["id"].asString();
        if (cell["reason"].isString() && cell["reason"].asString() == "mgl_sha256_mismatch") {
            exclude(id, "plan file sha256 differs from its cell");
            listExcluded(id, "mgl_sha256_mismatch");
            row["status"] = Json("excluded");
        } else if (cell["grade"].isString() && cell["grade"].asString() == "bindable") {
            const Call snap = readCall(*in.recorded, cell["snapshot"]);
            std::string st;
            Json real;
            if (snap.status == "recorded") {
                recordedFailure(id, snap);
                st = "recorded";
            } else if (snap.status == "crashed") {
                st = "excluded";
            } else {
                st = snap.status == "ok" && cell["written"].isBool() && cell["written"].asBool() ? "ok" : "refused";
            }
            if (st == "ok") st = realised(id, cell["adherence"], real);
            if (st == "excluded") {
                exclude(id, "crash or timeout");
                listExcluded(id, "crash or timeout");
            } else if (st == "recorded") {
                listExcluded(id, "crash or timeout");
                st = "excluded";
            }
            row["status"] = Json(st == "ok" ? std::string("accepted") : st);
            row["realised"] = real;
            row["verdicts"] = real.isNull() ? Json() : judge(real, attrsOf(cell["prompt"].asString()));
        } else if (!(cell["status"].isString() && cell["status"].asString() == "ok")) {
            row["status"] = Json("failed");
        }
        return row;
    }

    Json standinRow(const Json& s) {
        const std::string arm = s["arm"].asString(), prompt = s["prompt"].asString();
        const std::string uid = "standin:" + arm + ":" + prompt + ":" + std::to_string(s["seed"].asInt());
        Json row = Json::object();
        row["id"] = Json(uid);
        row["arm"] = Json(arm);
        row["kind"] = Json("stand_in");
        row["provider"] = Json();
        row["prompt"] = Json(prompt);
        row["seed"] = s["seed"];
        row["status"] = Json("ran");
        row["realised"] = Json();
        row["verdicts"] = Json();
        row["parsed"] = Json();
        const Call c = readCall(*in.recorded, s["arm_call"]);
        if (c.status == "recorded") {
            recordedFailure(uid, c);
            listExcluded(uid, "crash or timeout");
            row["status"] = Json("excluded");
            return row;
        }
        if (c.status == "crashed") {
            exclude(uid, crashReason(c));
            listExcluded(uid, "crash or timeout");
            row["status"] = Json("excluded");
            return row;
        }
        if (c.status == "refused") {
            row["status"] = Json("refused");
            return row;
        }
        // lab arm (src/evolution/lab_commands.cpp:214-239): constraint_set {key, genre} and manifest.grammar always emitted
        const Json& res = resultOf(c, "lab arm");
        const Json& cs = needObject(res, "constraint_set", "result", c.path);
        Json parsed = Json::object();
        parsed["key"] = need(cs, "key", "result.constraint_set", c.path);
        parsed["genre"] = need(cs, "genre", "result.constraint_set", c.path);
        parsed["grammar"] = need(needObject(res, "manifest", "result", c.path), "grammar", "result.manifest", c.path);
        row["parsed"] = parsed;
        Json real;
        const std::string st = realised(uid, s["adherence"], real);
        if (st == "excluded" || st == "recorded") {
            if (st == "excluded") exclude(uid, "crash or timeout");
            listExcluded(uid, "crash or timeout");
        }
        row["status"] = Json(st == "ok" ? std::string("ran") : st == "recorded" ? std::string("excluded") : st);
        if (!real.isNull()) {
            const Json& a = attrsOf(prompt);
            row["realised"] = real;
            Json v = judge(real, a);
            if (truthy(get(a, "genre"))) {
                const std::string g = parsed["genre"].isString() ? parsed["genre"].asString() : std::string();
                v["genre"] = Json(lower(g) == lower(xs::pyStr(a["genre"]["value"])));
            }
            row["verdicts"] = v;
            if (!truthy(v["key"])) row["key_miss"] = Json(keyMiss(a, real));
        }
        return row;
    }

    static std::string lower(std::string s) {
        for (char& ch : s) ch = static_cast<char>(ch >= 'A' && ch <= 'Z' ? ch - 'A' + 'a' : ch);
        return s;
    }

    Json randomBaseline() {
        Json res = Json::object();
        for (const auto& seedJ : in.c("RANDOM_SEEDS").asArray()) {
            const std::string key = std::to_string(seedJ.asInt());
            const Json& r = needObject(needObject(in.steps, "random", "", "steps.json"), key, "random", "steps.json");
            Json tally = Json::object();
            for (const auto& f : kFields) {
                Json t = Json::object();
                t["met"] = Json(0);
                t["judged"] = Json(0);
                tally[f] = t;
            }
            std::int64_t kept = 0;
            for (const auto& callNo : needArray(r, "kept", "random." + key, "steps.json").asArray()) {
                Json real;
                if (realised("random:" + key, callNo, real) != "ok") continue;
                ++kept;
                for (const auto& a : attrsOrder.asArray()) {
                    const Json v = judge(real, a);
                    for (const auto& f : kFields) {
                        if (v[f].isNull()) continue;
                        tally[f]["judged"] = Json(tally[f]["judged"].asInt() + 1);
                        tally[f]["met"] = Json(tally[f]["met"].asInt() + (v[f].asBool() ? 1 : 0));
                    }
                }
            }
            for (const auto& f : kFields) {
                const auto judged = tally[f]["judged"].asInt();
                tally[f]["rate"] = judged ? Json(pyRound(static_cast<double>(tally[f]["met"].asInt()) / static_cast<double>(judged), 6)) : Json();
            }
            Json o = Json::object();
            o["kept"] = Json(kept);
            o["attempts"] = need(r, "attempts", "random." + key, "steps.json");
            o["attributes"] = tally;
            res[key] = o;
        }
        return res;
    }
};

Json interval(std::int64_t k, std::int64_t n) {
    if (!n) return Json();
    const auto [lo, hi] = xs::wilson(k, n);
    Json a = Json::array();
    a.push(Json(pyRound(lo, 6)));
    a.push(Json(pyRound(hi, 6)));
    return a;
}

bool met(const Json* row) {
    return row && truthy((*row)["verdicts"]) && truthy((*row)["verdicts"]["key"]);
}

using Table = std::map<std::string, const Json*>;  // prompt -> row (the last one wins, as the old dict)

Json compare(const Table& llm, const Table& other, const std::vector<std::string>& prompts) {
    Json out = Json::object();
    std::vector<std::string> pp;
    for (const auto& p : prompts) {
        const auto it = llm.find(p);
        const std::string st = it != llm.end() && (*it->second)["status"].isString() ? (*it->second)["status"].asString() : "";
        if (st == "accepted" || st == "refused") pp.push_back(p);
    }
    for (const auto& [name, units] : std::vector<std::pair<std::string, std::vector<std::string>>>{{"itt", prompts}, {"per_protocol", pp}}) {
        const auto n = static_cast<std::int64_t>(units.size());
        std::int64_t a = 0, s = 0, b = 0, c = 0;
        for (const auto& p : units) {
            const auto li = llm.find(p);
            const auto oi = other.find(p);
            const bool x = met(li == llm.end() ? nullptr : li->second), y = met(oi == other.end() ? nullptr : oi->second);
            a += x;
            s += y;
            b += x && !y;
            c += y && !x;
        }
        Json r = Json::object();
        r["n"] = Json(n);
        r["arm_met"] = Json(a);
        r["against_met"] = Json(s);
        r["arm_interval"] = interval(a, n);
        r["against_interval"] = interval(s, n);
        r["b"] = Json(b);
        r["c"] = Json(c);
        r["b_interval"] = interval(b, n);
        r["c_interval"] = interval(c, n);
        out[name] = r;
    }
    return out;
}

std::string pyStrOf(const Json& v) { return v.isNull() ? std::string("None") : xs::pyStr(v); }

Json obj(std::initializer_list<std::pair<const char*, Json>> kv) {
    Json o = Json::object();
    for (const auto& [k, v] : kv) o[k] = v;
    return o;
}

EntryOutput analyze(const EntryInput& in) {
    EntryOutput out;
    Analysis an{in, out};
    const Json& steps = in.steps;
    const Json missing = get(steps, "missing");
    if (missing.isArray()) {  // corpus.missing_local_sources (the step list ran no call)
        Json cov = Json::array();
        for (const auto& p : missing.asArray()) cov.push(obj({{"source_path", p}, {"present", Json(false)}}));
        out.result = obj({{"outcome", Json("not_estimable")},
                          {"reason", Json("recorded sources absent from this checkout (" + std::to_string(missing.size()) +
                                          "); no cell is synthesised")},
                          {"coverage", cov}});
        return out;
    }
    for (const auto& a : needArray(steps, "attrs", "", "steps.json").asArray()) {
        an.attrs[a["id"].asString()] = a;
        an.attrsOrder.push(a);
    }
    std::vector<Json> rows;
    for (const auto& cell : needArray(steps, "cells", "", "steps.json").asArray()) rows.push_back(an.llmRow(cell));
    std::vector<std::pair<std::string, std::int64_t>> units;
    for (const auto& s : needArray(steps, "standins", "", "steps.json").asArray()) {
        rows.push_back(an.standinRow(s));
        const std::pair<std::string, std::int64_t> u{s["prompt"].asString(), s["seed"].asInt()};
        if (units.empty() || units.back() != u) units.push_back(u);
    }
    const Json rand = an.randomBaseline();

    const auto table = [&](const std::string& arm, std::int64_t seed, const std::string& kind) {
        Table t;
        for (const auto& r : rows)
            if (r["arm"].asString() == arm && r["seed"].asInt() == seed && r["kind"].asString() == kind) t[r["prompt"].asString()] = &r;
        return t;
    };
    const auto standIns = strList(in.c("STAND_INS"));
    std::vector<Json> comparisons;
    for (const auto& arm : strList(in.c("LLM_ARMS"))) {
        std::set<std::int64_t> seeds;
        for (const auto& r : rows)
            if (r["arm"].asString() == arm) seeds.insert(r["seed"].asInt());
        for (const auto seed : seeds) {
            const Table llm = table(arm, seed, "llm");
            std::string first;  // next(iter(llm.values())): the row of the first prompt inserted
            for (const auto& r : rows)
                if (r["arm"].asString() == arm && r["seed"].asInt() == seed && r["kind"].asString() == "llm") {
                    first = r["prompt"].asString();
                    break;
                }
            const Json provider = (*llm.at(first))["provider"];
            for (const auto& other : standIns) {
                const Table sti = table(other, seed, "stand_in");
                std::set<std::string> mine;
                for (const auto& r : rows)
                    if (r["kind"].asString() == "llm" && pyEq(r["provider"], provider) && r["seed"].asInt() == seed)
                        mine.insert(r["prompt"].asString());
                std::vector<std::string> ps;
                for (const auto& [p, r] : sti)
                    if ((*r)["status"].asString() == "ran" && mine.count(p)) ps.push_back(p);
                Json c = compare(llm, sti, ps);
                c["provider"] = provider;
                c["arm"] = Json(arm);
                c["against"] = Json(other);
                c["seed"] = Json(seed);
                comparisons.push_back(c);
            }
        }
    }
    std::vector<const Json*> plans;
    for (const auto& r : rows)
        if (r["kind"].asString() == "llm" && r["status"].asString() == "accepted") plans.push_back(&r);
    std::vector<std::string> ids;
    for (const auto& [id, a] : an.attrs) ids.push_back(id);  // sorted(attrs)
    const Json der = derangement(ids, static_cast<std::uint64_t>(in.c("DERANGEMENT_SEED").asInt()));
    std::map<std::string, std::pair<Json, std::vector<double>>> shuffledDiffs;
    std::vector<std::string> shuffledOrder;
    for (const Json* r : plans) {
        const auto m = shareOf((*r)["verdicts"], kFields);
        const auto d = shareOf(Analysis::judge((*r)["realised"], an.attrsOf(der[(*r)["prompt"].asString()].asString())), kFields);
        if (!m || !d) continue;
        const std::string arm = (*r)["arm"].asString();
        if (!shuffledDiffs.count(arm)) {
            shuffledDiffs[arm].first = (*r)["provider"];
            shuffledOrder.push_back(arm);
        }
        shuffledDiffs[arm].second.push_back(*m - *d);
    }
    Json shuffled = Json::object();
    for (const auto& arm : shuffledOrder) {
        const auto& [provider, d] = shuffledDiffs[arm];
        std::int64_t pos = 0, zero = 0, neg = 0;
        for (double x : d) {
            pos += x > 0;
            zero += x == 0;
            neg += x < 0;
        }
        shuffled[arm] = obj({{"provider", provider}, {"plans", Json(static_cast<std::int64_t>(d.size()))},
                             {"mean_difference", Json(pyRound(xs::mean(d), 6))}, {"positive", Json(pos)},
                             {"zero", Json(zero)}, {"negative", Json(neg)}});
    }
    Json misses = Json::object(), genre = Json::object(), construction = Json::object();
    for (const auto& r : rows) {
        if (r["kind"].asString() != "stand_in") continue;
        const std::string cell = r["arm"].asString() + "|" + std::to_string(r["seed"].asInt());
        if (truthy(get(r, "key_miss"))) {
            Json k = misses.contains(cell) ? misses[cell] : Json::object();
            const std::string miss = r["key_miss"].asString();
            k[miss] = Json((k.contains(miss) ? k[miss].asInt() : 0) + 1);
            misses[cell] = k;
        }
        const Json g = get(r["verdicts"], "genre");
        if (!g.isNull()) {
            Json t = genre.contains(cell) ? genre[cell] : obj({{"met", Json(0)}, {"stated", Json(0)}});
            t["met"] = Json(t["met"].asInt() + (g.asBool() ? 1 : 0));
            t["stated"] = Json(t["stated"].asInt() + 1);
            genre[cell] = t;
        }
    }
    for (const Json* r : plans) {
        const std::string arm = (*r)["arm"].asString();
        Json t = construction.contains(arm) ? construction[arm]
                                            : obj({{"tempo", obj({{"met", Json(0)}, {"stated", Json(0)}})},
                                                   {"metre", obj({{"met", Json(0)}, {"stated", Json(0)}})}});
        for (const char* f : {"tempo", "metre"}) {
            const Json& v = (*r)["verdicts"][f];
            if (v.isNull()) continue;
            t[f]["stated"] = Json(t[f]["stated"].asInt() + 1);
            t[f]["met"] = Json(t[f]["met"].asInt() + (v.asBool() ? 1 : 0));
        }
        construction[arm] = t;
    }
    Json differ = Json::array();
    for (const auto& [prompt, seed] : units) {
        const Table a = table("P-text", seed, "stand_in"), b = table("P-hint", seed, "stand_in");
        const auto ai = a.find(prompt);
        const auto bi = b.find(prompt);
        if (ai == a.end() || bi == b.end()) continue;
        const Json &pa = (*ai->second)["parsed"], &pb = (*bi->second)["parsed"];
        if (truthy(pa) && truthy(pb) && !pyEq(pa["key"], pb["key"]))
            differ.push(Json(prompt + "@" + std::to_string(seed) + ": P-text " + pyStrOf(pa["key"]) + ", P-hint " + pyStrOf(pb["key"])));
    }
    const std::int64_t primarySeed = in.c("PRIMARY_SEED").asInt();
    const auto find = [&](const std::string& arm, const std::string& against) -> const Json* {
        for (const auto& c : comparisons)
            if (c["arm"].asString() == arm && c["against"].asString() == against && c["seed"].asInt() == primarySeed) return &c;
        return nullptr;
    };
    const Json* prim = find("claude-direct-mgl", "P-hint");
    const Json* vsText = find("claude-direct-mgl", "P-text");
    const Json& X8 = in.c("X8");
    const Json cause = in.c("CAUSE");
    Json x8 = Json::array();
    x8.push(obj({{"statement", Json("P-hint parsed key equals P-text's on every prompt and seed")}, {"x8", Json(0)},
                 {"observed", Json(static_cast<std::int64_t>(differ.size()))}, {"decisive", Json(true)}, {"detail", differ}}));
    if (vsText) {
        const Json& itt = (*vsText)["itt"];
        x8.push(obj({{"statement", Json("P-text met the stated key at seed 2026")}, {"x8", X8["text_stand_in_key_met"]},
                     {"observed", itt["against_met"]}, {"decisive", Json(false)}, {"cause", cause}}));
        x8.push(obj({{"statement", Json("claude-direct-mgl vs P-text key discordants b at seed 2026")}, {"x8", X8["b_vs_p_text"]},
                     {"observed", itt["b"]}, {"decisive", Json(false)}, {"cause", cause}}));
        x8.push(obj({{"statement", Json("claude-direct-mgl vs P-text key discordants c at seed 2026")}, {"x8", X8["c_vs_p_text"]},
                     {"observed", itt["c"]}, {"decisive", Json(false)}, {"cause", cause}}));
    }
    if (prim)
        x8.push(obj({{"statement", Json("P-hint met the stated key at seed 2026")}, {"x8", X8["hint_stand_in_key_met"]},
                     {"observed", (*prim)["itt"]["against_met"]}, {"decisive", Json(false)}, {"cause", cause}}));
    Json x8Rows = Json::array();
    for (auto x : x8.asArray()) {
        x["agrees"] = Json(pyEq(x["observed"], x["x8"]));
        x8Rows.push(x);
    }
    Json controls = obj({{"shuffled", obj({{"derangement", der}, {"arms", shuffled}})}, {"random", rand}});
    Json rowsJ = Json::array(), compJ = Json::array();
    for (const auto& r : rows) rowsJ.push(r);
    for (const auto& c : comparisons) compJ.push(c);
    writeRunJson(in, out, "realisations.json", rowsJ);
    writeRunJson(in, out, "comparisons.json", compJ);
    writeRunJson(in, out, "controls.json", controls);
    writeRunJson(in, out, "x8.json", x8Rows);
    Json grammars = Json::object();
    for (const auto& arm : standIns) {
        std::set<std::string> g;
        for (const auto& r : rows)
            if (r["kind"].asString() == "stand_in" && r["arm"].asString() == arm && truthy(get(r, "parsed")))
                g.insert(pyStrOf(r["parsed"]["grammar"]));
        Json a = Json::array();
        for (const auto& s : g) a.push(Json(s));
        grammars[arm] = a;
    }
    Json coverage = Json::array();
    for (const auto& r : rows) coverage.push(obj({{"id", r["id"]}, {"status", r["status"]}}));
    Json secondary = obj({{"comparisons", Json(static_cast<std::int64_t>(comparisons.size()))}, {"shuffled", shuffled},
                          {"random", rand}, {"key_misses", misses}, {"genre", genre}, {"by_construction", construction},
                          {"x8", x8Rows}, {"excluded", an.excluded}, {"grammar", grammars},
                          {"genre_llm", Json("not_estimable: MGL has no genre field")},
                          {"note", Json("Claude and local rows side by side, never pooled or compared")}});
    std::int64_t crashed = 0;
    for (const auto& x : an.excluded.asArray()) crashed += x["reason"].asString() == "crash or timeout";
    bool anyPlan = false;
    for (const Json* r : plans) anyPlan = anyPlan || ((*r)["seed"].asInt() == primarySeed && (*r)["arm"].asString() == "claude-direct-mgl");
    if (crashed || !prim || !anyPlan) {
        out.result = obj({{"outcome", Json("not_estimable")}, {"coverage", coverage}, {"secondary", secondary},
                          {"reason", Json(crashed ? "incomplete census: " + std::to_string(crashed) + " unit(s) excluded for a crash or timeout"
                                                  : std::string("no accepted claude-direct-mgl plan at seed 2026"))}});
        return out;
    }
    const Json& itt = (*prim)["itt"];
    const double n = static_cast<double>(itt["n"].asInt());
    Json grammar = obj({{"P-text", grammars["P-text"]}, {"P-hint", grammars["P-hint"]}});
    Json primary = obj({
        {"metric", Json("prompt-level realised-key satisfaction (notes-only key) of claude-direct-mgl and P-hint at seed 2026, ITT, "
                        "with discordant counts")},
        {"estimate", Json(pyRound(static_cast<double>(itt["arm_met"].asInt()) / n, 6))},
        {"interval", itt["arm_interval"]},
        {"hint_stand_in", obj({{"estimate", Json(pyRound(static_cast<double>(itt["against_met"].asInt()) / n, 6))},
                               {"interval", itt["against_interval"]}})},
        {"b", itt["b"]}, {"c", itt["c"]}, {"b_interval", itt["b_interval"]}, {"c_interval", itt["c_interval"]},
        {"n_units", itt["n"]}, {"per_protocol", (*prim)["per_protocol"]},
        {"x8", obj({{"b_vs_p_text", X8["b_vs_p_text"]}, {"c_vs_p_text", X8["c_vs_p_text"]},
                    {"hint_stand_in_key_met", X8["hint_stand_in_key_met"]}})},
        {"grammar", grammar},
        {"mde", Json("not_applicable: descriptive reanalysis of X8 units (no test, no p)")},
    });
    out.result = obj({{"outcome", Json(differ.size() ? "contrary" : "support")}, {"primary", primary}, {"secondary", secondary},
                      {"coverage", coverage}});
    if (differ.size()) {
        std::string reason = "P-hint parsed key differs from P-text: ";
        for (std::size_t i = 0; i < differ.size() && i < 10; ++i) reason += std::string(i ? "; " : "") + differ.asArray()[i].asString();
        out.result["reason"] = Json(reason);
    }
    return out;
}

}  // namespace

EntryDef e57Entry() {
    EntryDef e;
    e.id = "E57";
    e.summary = "E57 LLM plan plus engines vs the parser-only route (MG-812, R6-221; MG-936)";
    e.constants = constants();
    e.methods = {"wilson_ci"};
    e.deviations = deviations();
    e.analyze = analyze;
    return e;
}

}  // namespace mgevidence::entries
