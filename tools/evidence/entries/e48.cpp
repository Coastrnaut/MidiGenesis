// E48 critique checker validity, stored-critique support and explanation consistency (MG-804, R6-164; migrated by
// MG-940, Round 7 M4): the analysis of scripts/experiments/e48/analysis.py up to the R7 rewrite, ported literally over
// recorded studio results.
//
// The step list makes the old calls in the old order: the catalog, one `critique check` per stage 1 statement of the
// frozen R6-211 set, and when stage 1 passes the faithful and planted mock checks, the stored-item checks (items
// through the unchanged recorded-corpus loader) and the critic's `critique run` then `critique check` per song, then
// `critique consistency` per song. Its call plan needs four answers from here (`entry step`, research W5): `set` (the
// set verification, the statements after LIMIT and the songs), `stage1` (does stage 1 pass), `texts` (the stored items'
// fact files and texts and the mock sentences, the argv files of the calls) and `critic` (the critic text of the last
// `critique run`). `entry analyze` re-reads the same recorded files and writes statement-verdicts.json and the result.
// Weight check: no p, no claim family.
#include "entry.h"
#include "m4common.h"
#include "pyjson.h"

#include "canonjson.h"

#include <algorithm>
#include <cmath>
#include <regex>
#include <set>

namespace mgevidence::entries {

namespace {

using mg::Json;
using m4::Call;
using m4::Reader;

Json object(std::initializer_list<std::pair<const char*, Json>> kv) {
    Json o = Json::object();
    for (const auto& [k, v] : kv) o[k] = v;
    return o;
}

std::vector<Constant> constants() {
    Json songs = Json::array();
    for (int n = 1; n <= 24; ++n) songs.push(Json((n < 10 ? "main-0" : "main-") + std::to_string(n)));
    Json seeds = Json::array();
    for (std::int64_t s = 20261203; s <= 20261207; ++s) seeds.push(Json(s));
    return {
        {"SET_DIR", Json("tests/r6/critique/validation_set"), false},
        {"STORED_DIR", Json("tests/r6/critique/stored"), false},
        {"FACT_MAP", Json("tests/r6/e48/stored-fact-map.json"), false},
        {"SONG_DIR", Json("tests/fixtures/r6/main/songs"), false},
        {"SONGS", songs, false},  // a set LIMIT selects SONGS[:2], as the old script
        {"SEEDS", seeds, false},
        {"RECALL_BAR", Json(0.9), false},
        {"FALSE_FLAG_BAR", Json(0.02), false},
        {"MOCK_FACTS", Json(std::int64_t{5}), false},
        {"MOCK_SHIFT", Json(0.25), false},
        {"LIMIT", Json(), true},  // statements checked in stage 1 (null = all; a bounded dry run sets a few)
        {"FLAGGED", m4::strArray({"contradicted", "unsupported"}), false},
    };
}

fs::path rootOf(const EntryInput& in) {
    return pathFromUtf8(needString(in.steps, "root", "steps", "steps.json").asString());
}

std::string readFile(const fs::path& p, const std::string& what) {
    const auto b = readBytes(p);
    if (!b) throw EvidenceError(kExitIo, "entry.io.input", "cannot read " + what);
    return *b;
}

Json readJsonFile(const fs::path& p, const std::string& what) {
    std::string why;
    const auto doc = parseJson(readFile(p, what), &why);
    if (!doc) throw EvidenceError(kExitValidation, "entry.validation.input", what + " is not JSON " + why);
    return *doc;
}

Json prop(std::int64_t k, std::int64_t n) {
    return object({{"k", Json(k)}, {"n", Json(n)},
                   {"rate", n ? Json(static_cast<double>(k) / static_cast<double>(n)) : Json()}});
}

// ------------------------------------------------------------------------------------------------- set and stage 1
struct SetInfo {
    std::vector<std::string> problems;
    std::vector<Json> statements;  // after LIMIT
    std::vector<std::string> songs;
};

// verify_set and the statements.jsonl read of the old script (the set read from the repository root).
SetInfo readSet(const EntryInput& in) {
    SetInfo s;
    const fs::path root = rootOf(in);
    const std::string setDir = in.c("SET_DIR").asString();
    const Json man = readJsonFile(root / pathFromUtf8(setDir + "/manifest.json"), "the set manifest");
    const Json& files = man["files"];
    std::vector<std::pair<Json, Json>> rows;  // (path, row)
    if (files.isObject())
        for (const auto& [k, v] : files.asObject()) rows.emplace_back(Json(k), v);
    else
        for (const auto& f : files.asArray()) rows.emplace_back(f["path"], f);
    // A dict manifest is read in sorted key order (mg::Json objects are sorted); the R6-211 manifest and the
    // `studio validity critique-set write` manifest list `files` as an array, read in file order as the old script.
    for (const auto& [path, row] : rows) {
        const Json want = row.isObject() ? row["sha256"] : row;
        const std::string rel = m4::pyStr(path);
        const auto bytes = readBytes(root / pathFromUtf8(rel));
        std::error_code ec;
        if (!fs::is_regular_file(root / pathFromUtf8(rel), ec) || !bytes || !want.isString() ||
            sha256(*bytes) != want.asString())
            s.problems.push_back(rel);
    }
    if (rows.empty()) s.problems = {"manifest lists no files"};
    if (!s.problems.empty()) return s;
    const std::string text = readFile(root / pathFromUtf8(setDir + "/statements.jsonl"), "statements.jsonl");
    std::size_t at = 0;
    while (at <= text.size()) {
        std::size_t nl = text.find('\n', at);
        if (nl == std::string::npos) nl = text.size();
        std::string ln = text.substr(at, nl - at);
        at = nl + 1;
        if (!ln.empty() && ln.back() == '\r') ln.pop_back();
        if (ln.find_first_not_of(" \t\r\n\f\v") == std::string::npos) continue;
        std::string why;
        const auto doc = parseJson(ln, &why);
        if (!doc)  // the old json.loads raised: the run fails (condition 5, a crash)
            throw EvidenceError(kExitValidation, "entry.validation.input", "statements.jsonl line is not JSON " + why);
        s.statements.push_back(*doc);
    }
    const Json& limit = in.c("LIMIT");
    if (!limit.isNull() && static_cast<std::size_t>(std::max<std::int64_t>(0, limit.asInt())) < s.statements.size())
        s.statements.resize(static_cast<std::size_t>(std::max<std::int64_t>(0, limit.asInt())));
    for (const auto& x : in.c("SONGS").asArray()) s.songs.push_back(x.asString());
    if (!limit.isNull() && s.songs.size() > 2) s.songs.resize(2);
    return s;
}

// The labels of one `critique check` call, or nullopt (the old check(): excluded technical failure or refusal).
std::optional<std::vector<Json>> checkLabels(const Reader& rd, const Json& call, const std::string& unit,
                                             std::vector<Json>* matchesOut = nullptr) {
    const Call c = rd.call(call);
    if (!c.ok()) {
        rd.exclude(unit, "recorded input " + c.refused);
        return std::nullopt;
    }
    if (c.timeout || !c.env) {
        rd.exclude(unit, c.timeout ? "timeout" : "crash exit " + c.codeText());
        return std::nullopt;
    }
    const Json& env = *c.env;
    if (c.code != 0 || !env["ok"].asBool()) {
        const Json& code = env["error"]["code"];
        const bool truthy = code.isString() ? !code.asString().empty() : !code.isNull() && !(code == Json(false));
        rd.exclude(unit, "refused " + (truthy ? m4::pyStr(code) : "exit " + c.codeText()));
        return std::nullopt;
    }
    const Json& res = rd.result(c, "critique check of " + unit);
    std::vector<Json> labels;
    for (const auto& m : needArray(res, "matches", "result", c.path).asArray()) {
        labels.push_back(need(m, "label", "result.matches[]", c.path));
        if (matchesOut) {
            need(m, "fact_id", "result.matches[]", c.path);
            matchesOut->push_back(m);
        }
    }
    return labels;
}

bool isFlagged(const Json& lab) {
    return lab.isString() && (lab.asString() == "contradicted" || lab.asString() == "unsupported");
}

struct Stage1 {
    SetInfo set;
    std::vector<Json> verdicts;
    std::int64_t t[3][2] = {{0, 0}, {0, 0}, {0, 0}};  // cu, sup, nc
    Json recall, ff, nc;
    bool scored = false, passes = false;
};

Stage1 stage1(const EntryInput& in, const Reader& rd) {
    Stage1 s;
    s.set = readSet(in);
    const Json& listed = in.steps["statements"];
    if (listed.asArray().size() != s.set.statements.size())
        throw EvidenceError(kExitValidation, "entry.validation.steps",
                            "steps.json statements do not match the set's statements after LIMIT");
    for (std::size_t i = 0; i < s.set.statements.size(); ++i) {
        const Json& st = s.set.statements[i];
        const std::string id = m4::pyStr(st["id"]);
        if (listed.asArray()[i]["id"] != st["id"])
            throw EvidenceError(kExitValidation, "entry.validation.steps", "steps.json statement " + id + " out of order");
        const auto labels = checkLabels(rd, listed.asArray()[i]["call"], id);
        if (!labels) continue;
        bool flagged = false, allNc = true;
        for (const auto& l : *labels) {
            flagged = flagged || isFlagged(l);
            allNc = allNc && l.isString() && l.asString() == "not_checkable";
        }
        const bool notCheckable = !flagged && allNc;
        s.verdicts.push_back(object({{"id", st["id"]}, {"song", st["song"]}, {"class", st["class"]}, {"label", st["label"]},
                                     {"parts", Json(mg::JsonArray(labels->begin(), labels->end()))},
                                     {"flagged", Json(flagged)}, {"not_checkable", Json(notCheckable)}}));
        const std::string lab = st["label"].isString() ? st["label"].asString() : "";
        const int key = (lab == "contradicted" || lab == "unsupported") ? 0 : lab == "supported" ? 1 : 2;
        s.t[key][1] += 1;
        s.t[key][0] += key != 2 ? flagged : notCheckable;
    }
    s.recall = prop(s.t[0][0], s.t[0][1]);
    s.ff = prop(s.t[1][0], s.t[1][1]);
    s.nc = prop(s.t[2][0], s.t[2][1]);
    s.scored = s.t[0][1] && s.t[1][1];
    if (s.scored)
        s.passes = s.recall["rate"].asDouble() >= in.c("RECALL_BAR").asDouble() &&
                   s.ff["rate"].asDouble() <= in.c("FALSE_FLAG_BAR").asDouble();
    return s;
}

// --------------------------------------------------------------------------------------------- stage 2 text files
std::string pyStrip(const std::string& s) {
    const char* ws = " \t\n\r\f\v\x1c\x1d\x1e\x1f";
    const auto b = s.find_first_not_of(ws);
    if (b == std::string::npos) return "";
    return s.substr(b, s.find_last_not_of(ws) - b + 1);
}

std::string rstripDots(std::string s) {
    while (!s.empty() && s.back() == '.') s.pop_back();
    return s;
}

// item_text: the critique text of a stored item, its string fields in key order.
std::string itemText(const Json& obj) {
    if (obj.isString()) return obj.asString();
    std::vector<std::string> parts;
    for (const auto& [k, v] : obj.asObject()) {  // mg::Json objects iterate in sorted (code point) key order
        if (v.isString()) parts.push_back(rstripDots(pyStrip(v.asString())) + ".");
        else if (v.isArray())
            for (const auto& x : v.asArray())
                if (x.isString()) parts.push_back(rstripDots(pyStrip(x.asString())) + ".");
    }
    std::string out;
    for (std::size_t i = 0; i < parts.size(); ++i) out += (i ? " " : "") + parts[i];
    return out;
}

std::size_t codePoints(const std::string& s) {
    std::size_t n = 0;
    for (unsigned char ch : s) n += (ch & 0xC0) != 0x80;
    return n;
}

// stored_facts: (the fact file text as json.dumps wrote it, the fact ids left out).
std::pair<std::string, Json> storedFacts(const Json& item, const Json& aliases) {
    std::vector<std::string> names;
    for (const auto& [k, v] : aliases.asObject()) names.push_back(k);
    std::stable_sort(names.begin(), names.end(), [](const std::string& a, const std::string& b) {
        return codePoints(a) > codePoints(b);
    });
    static const std::regex num(R"(-?[0-9]+(?:\.[0-9]+)?)");
    std::string facts;
    Json left = Json::array();
    for (const auto& f : item["facts"].asArray()) {
        const Json& t = f["text"];
        const std::string text = t.isString() ? t.asString() : "";
        const std::string* alias = nullptr;
        for (const auto& a : names)
            if (text.rfind(a, 0) == 0) {
                alias = &a;
                break;
            }
        std::smatch m;
        const std::string rest = alias ? text.substr(alias->size()) : std::string();
        if (!alias || !std::regex_search(rest, m, num)) {
            left.push(f["id"]);
            continue;
        }
        const double value = std::stod(m.str(0));
        if (!facts.empty()) facts += ", ";
        facts += "{\"id\": " + pyDumpsLine(f["id"]) + ", \"kind\": \"metric\", \"metric\": " + pyDumpsLine(aliases[*alias]) +
                 ", \"value\": " + pyDumpsLine(Json(value)) + ", \"explanation\": " + pyDumpsLine(Json(text)) +
                 ", \"units\": \"as stated in the stored fact\"}";
    }
    return {"{\"facts\": [" + facts + "], \"sections\": []}", left};
}

bool pyNumeric(const Json& v) { return v.isNumber() || v.isBool(); }
double pyValue(const Json& v) { return v.isBool() ? (v.asBool() ? 1.0 : 0.0) : v.asDouble(); }

// The mock sentences of one song (mock_arms): the first MOCK_FACTS metric facts with a number, shifted.
std::string mockText(const EntryInput& in, const Json& songFacts, const std::string& song, double shift) {
    std::vector<const Json*> ms;
    for (const auto& f : songFacts["facts"].asArray())
        if (f["kind"].isString() && f["kind"].asString() == "metric" && pyNumeric(f["value"])) ms.push_back(&f);
    if (ms.size() > static_cast<std::size_t>(in.c("MOCK_FACTS").asInt()))
        ms.resize(static_cast<std::size_t>(in.c("MOCK_FACTS").asInt()));
    std::string text;
    for (std::size_t i = 0; i < ms.size(); ++i)
        text += (i ? " " : "") + std::string("The ") + m4::pyStr((*ms[i])["metric"]) + " of " + song + " is " +
                m4::fixed(pyValue((*ms[i])["value"]) + shift, 3) + ".";
    return text;
}

const Json& songFacts(const Json& factsDoc, const std::string& song) {
    for (const auto& s : factsDoc["songs"].asArray())
        if (s["song"].isString() && s["song"].asString() == song) return s;
    // the old by_song[song] raised KeyError (condition 5: a crash)
    throw EvidenceError(kExitValidation, "entry.validation.input", "facts.json has no song " + song);
}

// The critic text of one `critique run` reply (critic_arm), nullopt when the run is refused, "" when no finding has a
// number and a metric.
std::optional<std::string> criticText(const Reader& rd, const Json& call, const std::string& song) {
    const Call c = rd.call(call);
    if (!c.ok() || c.timeout || !c.env || c.code != 0 || !(*c.env)["ok"].asBool()) return std::nullopt;
    const Json& res = rd.result(c, "critique run of " + song);
    const Json& report = needObject(res, "report", "result", c.path);
    std::string text;
    for (const auto& f : needArray(report, "findings", "result.report", c.path).asArray()) {
        const Json& value = need(f, "value", "result.report.findings[]", c.path);
        const Json& metric = need(f, "metric", "result.report.findings[]", c.path);
        const bool metricTruthy = metric.isString() ? !metric.asString().empty() : !(metric.isNull() || metric == Json(false));
        if (!pyNumeric(value) || !metricTruthy) continue;
        auto intOr1 = [](const Json& v) -> std::int64_t {  // int(v or 1)
            if (v.isNull() || (v.isNumber() && v.asDouble() == 0.0) || v == Json(false)) return 1;
            return v.isBool() ? 1 : static_cast<std::int64_t>(std::trunc(v.asDouble()));
        };
        const std::int64_t bar = intOr1(need(f, "bar", "result.report.findings[]", c.path));
        const std::int64_t bars = std::max<std::int64_t>(1, intOr1(need(f, "bars", "result.report.findings[]", c.path)));
        const std::string where = bars == 1 ? "bar " + std::to_string(bar)
                                            : "bars " + std::to_string(bar) + "-" + std::to_string(bar + bars - 1);
        text += (text.empty() ? "" : " ") + m4::pyStr(metric) + " is " + m4::fixed(pyValue(value), 3) + " in " + where + ".";
    }
    return text;
}

// arm_counts: rows [(item, labels)] -> counts over statements, rate over checkable ones, per-item rows.
Json armCounts(const std::vector<std::pair<Json, std::vector<Json>>>& rows) {
    Json c = object({{"contradicted", Json(std::int64_t{0})}, {"unsupported", Json(std::int64_t{0})},
                     {"supported", Json(std::int64_t{0})}, {"not_checkable", Json(std::int64_t{0})}});
    Json perItem = Json::array();
    std::int64_t n = 0;
    for (const auto& [item, labels] : rows) {
        std::int64_t flagged = 0;
        for (const auto& lab : labels) {
            const std::string k = lab.isString() ? lab.asString() : (lab.isNull() ? "null" : lab.dump());
            c[k] = Json(c[k].asInt() + 1);
            ++n;
            flagged += isFlagged(lab);
        }
        perItem.push(object({{"item", item}, {"statements", Json(static_cast<std::int64_t>(labels.size()))},
                             {"flagged", Json(flagged)}}));
    }
    const std::int64_t checkable = n - c["not_checkable"].asInt();
    Json out = c;
    out["statements"] = Json(n);
    out["items"] = Json(static_cast<std::int64_t>(rows.size()));
    out["rate"] = prop(c["contradicted"].asInt() + c["unsupported"].asInt(), checkable);
    out["not_checkable_share"] = prop(c["not_checkable"].asInt(), n);
    out["per_item"] = perItem;
    return out;
}

Json storedItems(const EntryInput& in) {
    const Json& stored = in.steps["stored"];
    return stored.isObject() ? stored["items"] : Json();
}

// ------------------------------------------------------------------------------------------------------ the steps
Json stepSet(const EntryInput& in) {
    const SetInfo s = readSet(in);
    Json sts = Json::array();
    for (const auto& st : s.statements)
        sts.push(object({{"id", st["id"]}, {"song", st["song"]}, {"text", st["text"]}}));
    return object({{"problems", m4::strArray(s.problems)}, {"statements", sts}, {"songs", m4::strArray(s.songs)}});
}

Json stepStage1(const EntryInput& in) {
    EntryOutput scratch;
    const Stage1 s = stage1(in, Reader{in, scratch});
    return object({{"passes", Json(s.passes)}});
}

Json stepTexts(const EntryInput& in) {
    const fs::path root = rootOf(in);
    const Json factsDoc = readJsonFile(root / pathFromUtf8(in.c("SET_DIR").asString() + "/facts.json"), "facts.json");
    const SetInfo s = readSet(in);
    Json mock = Json::array();
    for (const auto& song : s.songs) {
        const Json& sf = songFacts(factsDoc, song);
        mock.push(object({{"arm", Json("faithful")}, {"song", Json(song)}, {"text", Json(mockText(in, sf, song, 0.0))}}));
        mock.push(object({{"arm", Json("planted")}, {"song", Json(song)},
                          {"text", Json(mockText(in, sf, song, in.c("MOCK_SHIFT").asDouble()))}}));
    }
    Json stored = Json::array();
    const Json items = storedItems(in);
    if (items.isArray()) {
        const Json aliases = readJsonFile(root / pathFromUtf8(in.c("FACT_MAP").asString()), "the stored fact map")["aliases"];
        for (const auto& row : items.asArray()) {
            const Json& it = row["item"];
            const auto [facts, left] = storedFacts(it, aliases);
            stored.push(object({{"item", it["id"]}, {"name", Json("stored-" + m4::pyStr(it["index"]) + "-" + m4::pyStr(it["stage"]))},
                                {"facts", Json(facts)}, {"text", Json(itemText(row["object"]))}}));
        }
    }
    return object({{"mock", mock}, {"stored", stored}});
}

Json stepCritic(const EntryInput& in) {
    EntryOutput scratch;
    const Reader rd{in, scratch};
    const auto& list = in.steps["critic"].asArray();
    if (list.empty()) throw EvidenceError(kExitValidation, "entry.validation.steps", "steps.json has no critic entry");
    const auto text = criticText(rd, list.back()["run_call"], list.back()["song"].asString());
    return object({{"text", text && !text->empty() ? Json(*text) : Json()}});
}

// ---------------------------------------------------------------------------------------------------- the analysis
Json storedArm(const EntryInput& in, const Reader& rd) {
    const fs::path root = rootOf(in);
    const Json aliases = readJsonFile(root / pathFromUtf8(in.c("FACT_MAP").asString()), "the stored fact map")["aliases"];
    const auto& items = storedItems(in).asArray();
    const auto& calls = in.steps["stored"]["calls"].asArray();
    if (calls.size() != items.size())
        throw EvidenceError(kExitValidation, "entry.validation.steps", "steps.json stored calls do not match the items");
    std::vector<std::pair<Json, std::vector<Json>>> rows;
    std::int64_t hits = 0, n = 0;
    Json left = Json::object();
    std::set<std::string> models;
    for (std::size_t i = 0; i < items.size(); ++i) {
        const Json& it = items[i]["item"];
        models.insert(m4::pyStr(it["label"]));
        left[m4::pyStr(it["id"])] = storedFacts(it, aliases).second;
        std::vector<Json> matches;
        const auto labels = checkLabels(rd, calls[i]["call"], m4::pyStr(it["id"]), &matches);
        if (!labels) continue;
        rows.emplace_back(it["id"], *labels);
        std::set<std::string> cited, found;
        for (const auto& x : it["cited_fact_ids"].asArray()) cited.insert(x.dump());
        for (const auto& m : matches) found.insert(m["fact_id"].dump());
        n += static_cast<std::int64_t>(cited.size());
        for (const auto& x : cited) hits += found.count(x);
    }
    Json out = armCounts(rows);
    out["models"] = m4::strArray({models.begin(), models.end()});
    out["facts_left_out"] = left;
    out["splitter_recall"] = prop(hits, n);
    return out;
}

std::pair<Json, Json> mockArms(const EntryInput& in, const Reader& rd) {
    std::vector<std::pair<Json, std::vector<Json>>> faithful, planted;
    for (const auto& m : in.steps["mock"].asArray()) {
        const std::string arm = m["arm"].asString(), song = m["song"].asString();
        const auto labels = checkLabels(rd, m["call"], "mock-" + arm + "|" + song);
        if (labels) (arm == "faithful" ? faithful : planted).emplace_back(Json(song), *labels);
    }
    Json a = armCounts(faithful), b = armCounts(planted);
    a["label"] = Json("mock");
    b["label"] = Json("mock");
    return {a, b};
}

Json criticArm(const EntryInput& in, const Reader& rd) {
    std::vector<std::pair<Json, std::vector<Json>>> rows;
    std::vector<std::string> refused;
    for (const auto& e : in.steps["critic"].asArray()) {
        const std::string song = e["song"].asString();
        const auto text = criticText(rd, e["run_call"], song);
        if (!text) {
            refused.push_back(song);
            continue;
        }
        if (text->empty()) continue;
        const auto labels = checkLabels(rd, e["check_call"], "critic|" + song);
        if (labels) rows.emplace_back(Json(song), *labels);
    }
    if (!refused.empty() && rows.empty())
        return object({{"run", Json(false)},
                       {"reason", Json("`critique run` refused the input songs (" + std::to_string(refused.size()) + ")")}});
    Json out = armCounts(rows);
    out["run"] = Json(true);
    out["label"] = Json("offline");
    out["songs_refused"] = m4::strArray(refused);
    return out;
}

Json consistency(const EntryInput& in, const Reader& rd) {
    Json rows = Json::array();
    Json unchanged(std::int64_t{0}), flips(std::int64_t{0});
    std::int64_t identical = 0;
    for (const auto& e : in.steps["consistency"].asArray()) {
        const std::string song = e["song"].asString();
        const Call c = rd.call(e["call"]);
        if (!c.ok()) {
            rd.exclude(song, "recorded input " + c.refused);
            continue;
        }
        if (c.timeout || !c.env || c.code != 0 || !(*c.env)["ok"].asBool()) {
            rd.exclude(song, c.timeout ? "timeout" : "consistency exit " + c.codeText());
            continue;
        }
        const Json& r = rd.result(c, "critique consistency of " + song);
        const Json& t = needObject(r, "totals", "result", c.path);
        const Json& u = need(t, "unchanged", "result.totals", c.path);
        const Json& f = need(t, "flips", "result.totals", c.path);
        const Json& ident = need(needObject(r, "repeat_identity", "result", c.path), "identical", "result.repeat_identity", c.path);
        const bool same = ident.isBool() ? ident.asBool() : (ident.isNumber() ? ident.asDouble() != 0.0 : !ident.isNull());
        rows.push(object({{"song", Json(song)},
                          {"pairs", Json(static_cast<std::int64_t>(needArray(r, "pairs", "result", c.path).size()))},
                          {"unchanged", u}, {"flips", f}, {"repeat_identical", Json(same)}}));
        unchanged = m4::pyAdd(unchanged, u);
        flips = m4::pyAdd(flips, f);
        identical += same;
    }
    const Json rate = unchanged.asDouble() != 0.0 ? Json(flips.asDouble() / unchanged.asDouble()) : Json();
    return object({{"songs", rows}, {"totals", object({{"unchanged", unchanged}, {"flips", flips}, {"rate", rate}})},
                   {"repeat_identical", prop(identical, static_cast<std::int64_t>(rows.size()))}, {"seeds", in.c("SEEDS")},
                   {"note", Json("a flip is a property of the typicality design, reported as a count, not a defect")}});
}

EntryOutput analyze(const EntryInput& in) {
    EntryOutput out;
    Reader rd{in, out};
    std::set<std::string> have;
    {
        const Call c = rd.call(in.steps["help_call"]);
        if (c.ok() && c.env && c.env->isObject() && (*c.env)["result"].isObject())
            for (const auto& cmd : needArray((*c.env)["result"], "commands", "result", c.path).asArray())
                have.insert(needString(cmd, "id", "result.commands[]", c.path).asString());
    }
    std::vector<std::string> missing;
    for (const char* cmd : {"critique check", "critique consistency"})  // sorted(need - ids)
        if (!have.count(cmd)) missing.push_back(cmd);
    if (!missing.empty()) {
        std::string list;
        for (std::size_t i = 0; i < missing.size(); ++i) list += (i ? ", " : "") + missing[i];
        out.result = object({{"outcome", Json("not_estimable")}, {"reason", Json("missing studio commands: " + list)},
                             {"coverage", Json(mg::JsonArray{object({{"unit", Json("all")}, {"status", Json("no_commands")}})})}});
        return out;
    }
    const SetInfo set = readSet(in);
    if (!set.problems.empty()) {
        std::string list = "[";
        for (std::size_t i = 0; i < set.problems.size(); ++i) list += (i ? ", " : "") + m4::pyReprStr(set.problems[i]);
        list += "]";
        Json cov = Json::array();
        for (const auto& p : set.problems) cov.push(object({{"unit", Json(p)}, {"status", Json("hash_mismatch")}}));
        out.result = object({{"outcome", Json("not_estimable")},
                             {"reason", Json("R6-211 set does not verify against its manifest: " + list)}, {"coverage", cov}});
        return out;
    }
    const Stage1 s = stage1(in, rd);
    writeRunJson(in, out, "statement-verdicts.json", Json(mg::JsonArray(s.verdicts.begin(), s.verdicts.end())));
    const Json cov = Json(mg::JsonArray{object({{"unit", Json("statements")},
                                                {"status", Json(std::to_string(s.verdicts.size()) + " checked of " +
                                                                std::to_string(s.set.statements.size()))}})});
    if (!s.scored) {
        out.result = object({{"outcome", Json("not_estimable")},
                             {"reason", Json("no scored statement in a primary denominator")}, {"coverage", cov}});
        return out;
    }
    Json primary = object({
        {"metric", Json("checker recall of contradicted-or-unsupported statements on the frozen R6-211 set (validated "
                        "jointly with the false-flag rate on supported statements)")},
        {"estimate", s.recall["rate"]}, {"recall", s.recall}, {"false_flag", s.ff}, {"false_flag_rate", s.ff["rate"]},
        {"not_checkable_class", s.nc},
        {"thresholds", object({{"recall_min", in.c("RECALL_BAR")}, {"false_flag_max", in.c("FALSE_FLAG_BAR")}})},
        {"passes", Json(s.passes)},
        {"mde", Json("not_applicable: a census of a frozen constructed set (no test, no p)")},
    });
    Json stage2;
    if (s.passes) {
        const auto [faithful, planted] = mockArms(in, rd);  // the old call order: mock, stored, critic
        const Json& stored = in.steps["stored"];
        Json storedOut = storedItems(in).isArray() ? storedArm(in, rd)
                                                   : object({{"run", Json(false)}, {"reason", stored["reason"]}});
        stage2 = object({{"described", Json(true)}, {"stored", storedOut}, {"mock_faithful", faithful},
                         {"mock_planted", planted}, {"critic", criticArm(in, rd)},
                         {"basis", Json("counts and proportions with n; never tested against each other or a threshold")}});
    } else {
        stage2 = object({{"described", Json(false)},
                         {"reason", Json("stage 1 failed its validation thresholds; stage 2 is not described")}});
    }
    Json res = object({{"outcome", Json(s.passes ? "support" : "contrary")}, {"primary", primary}, {"stage2", stage2},
                       {"consistency", consistency(in, rd)}, {"cost_usd", Json(0.0)}, {"coverage", cov}});
    if (!s.passes)
        res["reason"] = Json("checker validation failed: recall " + m4::fixed(s.recall["rate"].asDouble(), 4) + " (bar " +
                             m4::pyStr(in.c("RECALL_BAR")) + "), false-flag rate " + m4::fixed(s.ff["rate"].asDouble(), 4) +
                             " (bar " + m4::pyStr(in.c("FALSE_FLAG_BAR")) + ")");
    out.result = res;
    return out;
}

}  // namespace

EntryDef e48Entry() {
    EntryDef e;
    e.id = "E48";
    e.summary = "critique checker validity, stored-critique support and explanation consistency (MG-804, R6-164; "
                "migrated by MG-940)";
    e.constants = constants();
    e.methods = {};
    e.deviations = {};
    e.analyze = analyze;
    e.steps = {{"set", stepSet}, {"stage1", stepStage1}, {"texts", stepTexts}, {"critic", stepCritic}};
    return e;
}

}  // namespace mgevidence::entries
