// E50 diagnostic information and fix effectiveness (MG-806, R6-175; migrated by MG-943, Round 7 M5): the analysis of
// scripts/experiments/e50/analysis.py up to the R7 rewrite, ported literally over recorded studio results.
//
// The step list makes the studio calls in the old order and asks the stages what to call next:
//   --stage catalog          the old catalog check (missing commands -> the not_estimable result and check line)
//   --stage codes            the error codes of the recorded `mgl diagnostics --list`, sorted by code
//   --stage seed --code C    the old seeding rule on the recorded `--explain C`; writes items/<code>--example.mgl
//   --stage reachable --code C  the recorded example validate: is C its first error; writes the song candidates
//   --stage items            items.json, the item-set check line and the item list (or the too-few-codes result)
// and the full analysis replays every recorded call (exclusions in call order), writes items.json, raw.json and
// per-code.json and returns the old result: code-level C minus B contrast (cluster_mean_t one-sided, sign-test
// fallback, code-cluster bootstrap), secondary contrasts and McNemar rows, rates and the outcome. Cluster counts of
// every cluster bootstrap go to the runner's MG-721 gate.
#include "canonjson.h"
#include "entry.h"
#include "pyjson.h"

#include "midigenesis/analysis/experiment_stats.h"

#include <algorithm>
#include <cmath>
#include <functional>
#include <map>
#include <optional>
#include <set>

namespace mgevidence::entries {

namespace {

namespace xs = mg::xstats;
using mg::Json;

const Json kNull;
const Json& get(const Json& o, const std::string& key) { return o.isObject() && o.contains(key) ? o[key] : kNull; }
bool truthy(const Json& v) {
    if (v.isNull()) return false;
    if (v.isBool()) return v.asBool();
    if (v.isInt()) return v.asInt() != 0;
    if (v.isNumber()) return v.asDouble() != 0.0;
    if (v.isString()) return !v.asString().empty();
    if (v.isArray() || v.isObject()) return v.size() > 0;
    return true;
}
const Json& orEmpty(const Json& v, const Json& empty) { return truthy(v) ? v : empty; }
Json obj(std::initializer_list<std::pair<const char*, Json>> kv) {
    Json o = Json::object();
    for (const auto& [k, v] : kv) o[k] = v;
    return o;
}
Json strs(std::initializer_list<const char*> v) {
    Json a = Json::array();
    for (const char* s : v) a.push(Json(s));
    return a;
}

const char* const kArms[4][2] = {{"A", "code"}, {"B", "locator"}, {"C", "hint"}, {"D", "fix"}};

std::vector<std::string> deviations() {
    return {
        "E50 method note: the R6-169 seed table has no CLI exporter; items are the registry's plan examples and their "
        "bodies re-seeded into the 24 R6-004 songs (declared procedure, about 25 items per reachable code instead of about "
        "1,000 items); R6-172 mined instances are represented by marking the codes of the MG-739 taxonomy.",
        "E50 method note: `studio mgl repair` returns only the reply's sha256, so one-turn success is 'no error remains'; "
        "the entry's 'AST outside the seeded span unchanged' is reported as a proxy (reply equal to the fix-applied text).",
        "E50 method note: the product's locator level sends code and location without the message; the message is sent "
        "from the hint level on, so C minus B measures message plus hint.",
        "E50 method note: secondaries are recorded with raw p only; Holm within the entry and within C05-R3 runs in R6-090.",
    };
}

std::vector<Constant> constants() {
    Json arms = Json::array();
    for (const auto& a : kArms) arms.push(strs({a[0], a[1]}));
    return {
        {"ARMS", arms, false},
        {"MIN_CODES", Json(std::int64_t{25}), false},
        {"MAX_CODES", Json(), true},  // every reachable code (a bounded test run sets a small number)
        {"ALPHA", Json(0.05), false},
        {"MDE", Json(0.51), false},
        {"RESAMPLES", Json(std::int64_t{xs::kBootstrapResamples}), true},
        {"SONGS", Json("tests/fixtures/r6/main/songs"), false},
        {"TAXONOMY", Json("tests/r6/mgl/taxonomy/taxonomy.json"), false},
        {"REPAIRER", strs({"src/mgl/repair_turn.cpp", "include/midigenesis/mgl/repair_turn.h"}), false},
        {"COMMANDS", strs({"mgl diagnostics", "mgl validate", "mgl repair"}), false},
    };
}

// re.sub(r"[^A-Za-z0-9._-]+", "_", name)
std::string safe(const std::string& s) {
    std::string out;
    bool run = false;
    for (char ch : s) {
        const bool ok = (ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z') || (ch >= '0' && ch <= '9') || ch == '.' ||
                        ch == '_' || ch == '-';
        if (ok) {
            out.push_back(ch);
            run = false;
        } else if (!run) {
            out.push_back('_');
            run = true;
        }
    }
    return out;
}

void utf8(std::string& out, unsigned cp) {
    if (cp < 0x80) out.push_back(static_cast<char>(cp));
    else {
        out.push_back(static_cast<char>(0xC0 | (cp >> 6)));
        out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
    }
}

int hexv(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

// ESCAPE.sub: registry examples escape control bytes as \xNN (chr(NN), written as UTF-8).
std::string unescape(const std::string& s) {
    std::string out;
    for (std::size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '\\' && i + 4 <= s.size() && s[i + 1] == 'x' &&
            hexv(s[i + 2]) >= 0 && hexv(s[i + 3]) >= 0) {
            utf8(out, static_cast<unsigned>(hexv(s[i + 2]) * 16 + hexv(s[i + 3])));
            i += 3;
        } else {
            out.push_back(s[i]);
        }
    }
    return out;
}

std::vector<std::string> splitLines(const std::string& s) {  // str.split("\n")
    std::vector<std::string> out;
    std::size_t start = 0;
    for (;;) {
        const auto nl = s.find('\n', start);
        if (nl == std::string::npos) {
            out.push_back(s.substr(start));
            return out;
        }
        out.push_back(s.substr(start, nl - start));
        start = nl + 1;
    }
}

std::string stripNl(const std::string& s) {
    std::size_t a = 0, b = s.size();
    while (a < b && s[a] == '\n') ++a;
    while (b > a && s[b - 1] == '\n') --b;
    return s.substr(a, b - a);
}

// Path.read_text(encoding="utf-8"): universal newlines.
std::string universal(const std::string& s) {
    std::string out;
    for (std::size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '\r') {
            out.push_back('\n');
            if (i + 1 < s.size() && s[i + 1] == '\n') ++i;
        } else {
            out.push_back(s[i]);
        }
    }
    return out;
}

std::string lower(std::string s) {
    for (char& ch : s) ch = static_cast<char>(ch >= 'A' && ch <= 'Z' ? ch - 'A' + 'a' : ch);
    return s;
}

struct Item {
    std::string id, code, origin, file, sha;
    Json stage;
    std::int64_t fixes = 0;
    Json fixedSha;
    bool mined = false;
};

struct Attempt {
    bool success = false, worse = false, sameAsFix = false;
    Json outcome;
};

struct E50 {
    const EntryInput& in;
    EntryOutput& out;
    std::size_t next = 0;
    std::string lastPath;

    fs::path rootFile(const std::string& rel) const { return in.root / pathFromUtf8(rel); }
    fs::path itemsDir() const { return in.runDir / "items"; }

    void exclude(const std::string& unit, const std::string& reason) {
        out.exclusions.push(obj({{"unit", Json(unit)}, {"reason", Json(reason)}}));
    }

    const Json& callsList() const {
        const Json& c = get(in.steps, "calls");
        if (!c.isArray()) throw EvidenceError(kExitValidation, "entry.validation.steps", "steps.json has no calls list");
        return c;
    }

    // A recorded call: (exit or null for a timeout, envelope or nullopt). A refused read refuses the analysis (the call
    // plan depends on each call; reversible lead decision 2026-12-07, as E32).
    struct Rec {
        Json exit;
        std::optional<Json> env;
        std::string path;
    };
    Rec read(const Json& c, const std::string& what) {
        const Json& n = get(c, "call");
        if (!n.isInt())
            throw EvidenceError(kExitRefused, "entry.refused.recorded.unlisted", "steps.json names no recorded call for " + what);
        auto e = in.recorded->envelopeOfCall(n.asInt());
        if (!e.refused.empty())
            throw EvidenceError(kExitRefused, "entry.refused." + e.refused, "recorded input " + e.path + " of " + what + ": " + e.refused);
        lastPath = e.path;
        return {e.exit.isInt() ? e.exit : Json(), e.envelope, e.path};
    }

    // The next steps.json call, which must be `step` (and `key` when given) of the old flow.
    Rec pop(const std::string& step, const std::string& key = "", const std::string& value = "") {
        const Json& calls = callsList();
        if (next >= calls.size())
            throw EvidenceError(kExitValidation, "entry.validation.steps", "steps.json lists no " + step + " call (missing call)");
        const Json& c = calls.asArray()[next++];
        if (get(c, "step").asString() != step || (!key.empty() && get(c, key).asString() != value))
            throw EvidenceError(kExitValidation, "entry.validation.steps",
                                "steps.json call " + std::to_string(next) + " is " + get(c, "step").asString() +
                                    ", expected " + step + (key.empty() ? "" : " of " + value));
        return read(c, step + " " + value);
    }

    // The last listed call of `step` (with key == value): the stages look back at the calls made so far.
    Rec last(const std::string& step, const std::string& key = "", const std::string& value = "") {
        const auto& calls = callsList().asArray();
        for (auto it = calls.rbegin(); it != calls.rend(); ++it)
            if (get(*it, "step").asString() == step && (key.empty() || get(*it, key).asString() == value))
                return read(*it, step + " " + value);
        throw EvidenceError(kExitValidation, "entry.validation.steps", "steps.json lists no " + step + " call " + value);
    }

    std::vector<std::string> catalogMissing(const Rec& r) const {
        std::set<std::string> have;
        // S7: result.commands[].id required; a call with no envelope keeps the old default (every command missing,
        // the not_estimable direction)
        if (r.env)
            for (const auto& c : needArray(needObject(*r.env, "result", "", r.path), "commands", "result", r.path).asArray())
                have.insert(xs::pyStr(need(c, "id", "result.commands[]", r.path)));
        std::vector<std::string> missing;
        for (const auto& c : in.c("COMMANDS").asArray())
            if (!have.count(c.asString())) missing.push_back(c.asString());
        return missing;
    }

    // The registry: error codes of `--list`, sorted by code (stable).
    std::vector<Json> registry(const Rec& r) const {
        std::vector<Json> codes;
        if (!r.env) return codes;  // no envelope: the old default (an empty registry)
        const Json& result = needObject(*r.env, "result", "", r.path);
        for (const auto& c : needArray(result, "codes", "result", r.path).asArray()) {
            const Json& sev = need(c, "severity", "result.codes[]", r.path);
            needString(c, "code", "result.codes[]", r.path);
            if (sev.isString() && sev.asString() == "error") codes.push_back(c);
        }
        std::stable_sort(codes.begin(), codes.end(),
                         [](const Json& a, const Json& b) { return a["code"].asString() < b["code"].asString(); });
        return codes;
    }

    // The old seeding rule on an explain: the example text, or nullopt with the not_seedable reason.
    std::optional<std::string> example(const Rec& r, Json& reason) const {
        const Json empty = Json::object();
        const Json& entry = orEmpty(get(orEmpty(get(r.env ? *r.env : empty, "result"), empty), "entry"), empty);
        const Json& kind = get(entry, "example_kind");
        if (!(r.exit.isInt() && r.exit.asInt() == 0) || !(kind.isString() && kind.asString() == "plan") ||
            !truthy(get(entry, "example"))) {
            reason = truthy(kind) ? kind : Json("no example");
            return std::nullopt;
        }
        return unescape(entry["example"].asString());
    }

    // sorted((root / SONGS).glob("*.mgl")): (stem, text) in Windows path order.
    std::vector<std::pair<std::string, std::string>> songs() const {
        std::vector<std::string> names;
        std::error_code ec;
        const fs::path dir = rootFile(in.c("SONGS").asString());
        if (fs::is_directory(dir, ec))
            for (const auto& d : fs::directory_iterator(dir, ec)) {
                const std::string n = pathToUtf8(d.path().filename());
                if (n.size() > 4 && lower(n.substr(n.size() - 4)) == ".mgl" && n.substr(n.size() - 4) == ".mgl") names.push_back(n);
            }
        std::sort(names.begin(), names.end(), [](const std::string& a, const std::string& b) {
            const auto la = lower(a), lb = lower(b);
            return la != lb ? la < lb : a < b;
        });
        std::vector<std::pair<std::string, std::string>> outList;
        for (const auto& n : names) {
            const auto bytes = readBytes(dir / pathFromUtf8(n));
            if (!bytes) throw AnalysisError("OSError", "cannot read " + n);
            outList.push_back({n.substr(0, n.size() - 4), universal(*bytes)});
        }
        return outList;
    }

    std::vector<std::pair<std::string, std::string>> candidates(const std::string& code, const std::string& ex) const {
        std::string body;
        bool first = true;
        for (const auto& ln : splitLines(ex))
            if (ln.rfind("MGL ", 0) != 0) {
                body += (first ? "" : "\n") + ln;
                first = false;
            }
        body = stripNl(body);
        std::vector<std::pair<std::string, std::string>> c = {{safe(code) + "--example.mgl", ex}};
        for (const auto& [stem, text] : songs()) {
            std::string t = text;
            while (!t.empty() && t.back() == '\n') t.pop_back();
            c.push_back({safe(code) + "--" + stem + ".mgl", t + "\n" + body + "\n"});
        }
        return c;
    }

    void writeItem(const std::string& name, const std::string& text) {
        std::error_code ec;
        fs::create_directories(itemsDir(), ec);
        if (!writeBytes(itemsDir() / pathFromUtf8(name), text))
            throw EvidenceError(kExitIo, "entry.io.write", "cannot write items/" + name);
    }

    // first_error() of a validate envelope; required: result.diagnostics, severity and code (S7).
    std::optional<Json> firstError(const Rec& r) const {
        if (!r.exit.isInt() || (r.exit.asInt() != 0 && r.exit.asInt() != 4 && r.exit.asInt() != 5) || !r.env) return std::nullopt;
        const Json& result = needObject(*r.env, "result", "", r.path);
        for (const auto& d : needArray(result, "diagnostics", "result", r.path).asArray()) {
            const Json& sev = need(d, "severity", "result.diagnostics[]", r.path);
            need(d, "code", "result.diagnostics[]", r.path);
            if (sev.isString() && sev.asString() == "error") return d;
        }
        return std::nullopt;
    }

    // apply_fix(): the bytes with one fix's edits applied (byte offsets, back to front, stable on equal starts).
    std::string applyFix(std::string data, const Json& fix, const std::string& file) const {
        std::vector<Json> edits;
        for (const auto& e : needArray(fix, "edits", "fixes[]", file).asArray()) edits.push_back(e);
        std::stable_sort(edits.begin(), edits.end(), [](const Json& a, const Json& b) {
            return get(a, "start").asInt() > get(b, "start").asInt();
        });
        for (const auto& e : edits) {
            const auto start = static_cast<std::size_t>(std::clamp<std::int64_t>(need(e, "start", "fixes[].edits[]", file).asInt(), 0,
                                                                                  static_cast<std::int64_t>(data.size())));
            const auto end = static_cast<std::size_t>(std::clamp<std::int64_t>(need(e, "end", "fixes[].edits[]", file).asInt(), 0,
                                                                                static_cast<std::int64_t>(data.size())));
            const std::string rep = xs::pyStr(need(e, "replacement", "fixes[].edits[]", file));
            data = data.substr(0, start) + rep + (end < data.size() ? data.substr(end) : std::string());
        }
        return data;
    }

    std::string shortPath(const std::string& name) const {  // ctx.short(str(out_dir / "items" / name))
        std::error_code ec;
        const fs::path root = fs::weakly_canonical(in.root, ec), run = fs::weakly_canonical(in.runDir, ec);
        const fs::path rel = run.lexically_relative(root);
        if (!root.empty() && !rel.empty() && *rel.begin() != "..")
            return pathToUtf8(rel).empty() ? "items/" + name : [&] {
                std::string s = pathToUtf8(rel / "items" / pathFromUtf8(name));
                std::replace(s.begin(), s.end(), '\\', '/');
                return s;
            }();
        return name;
    }

    // build_items() over the recorded calls; `replay` pops them in order (full), else they are looked up (items stage).
    struct Build {
        std::vector<Item> items;
        Json notSeedable = Json::object(), unreachable = Json::array(), dropped = Json::object();
    };
    Build buildItems(const std::set<std::string>& mined) {
        Build b;
        const auto reg = registry(pop("list"));
        const Json& maxCodes = in.c("MAX_CODES");
        std::set<std::string> codesWithItems;
        for (const auto& c : reg) {
            if (!maxCodes.isNull() && static_cast<std::int64_t>(codesWithItems.size()) >= maxCodes.asInt()) break;
            const std::string code = c["code"].asString();
            Json reason;
            const auto ex = example(pop("explain", "code", code), reason);
            if (!ex) {
                b.notSeedable[code] = reason;
                continue;
            }
            for (const auto& [name, text] : candidates(code, *ex)) {
                const Rec v = pop("validate", "file", name);
                const auto first = firstError(v);
                if (!(v.exit.isInt() && (v.exit.asInt() == 0 || v.exit.asInt() == 4 || v.exit.asInt() == 5)))
                    exclude("validate " + name, v.exit.isInt() ? "exit " + std::to_string(v.exit.asInt()) : "timeout");
                if (!first || !((*first)["code"].isString() && (*first)["code"].asString() == code)) {
                    if (name == safe(code) + "--example.mgl") {
                        b.unreachable.push(Json(code));
                        break;
                    }
                    b.dropped[code] = Json(get(b.dropped, code).asInt() + 1);
                    continue;
                }
                const Json& fixes = first->contains("fixes") ? (*first)["fixes"] : Json::array();  // omitted when empty
                Item it;
                it.id = name.substr(0, name.size() - 4);
                it.code = code;
                it.stage = get(c, "stage");
                it.origin = name.substr(safe(code).size() + 2, name.size() - safe(code).size() - 6);
                it.file = name;
                it.sha = xs::sha256Text(text);
                it.fixes = static_cast<std::int64_t>(fixes.size());
                if (fixes.size() == 1) it.fixedSha = Json(xs::sha256Text(applyFix(text, fixes.asArray()[0], v.path)));
                it.mined = mined.count(code) > 0;
                b.items.push_back(it);
                codesWithItems.insert(code);
            }
        }
        return b;
    }

    Json pin() const {
        Json p = Json::object();
        for (const auto& r : in.c("REPAIRER").asArray()) {
            const auto bytes = readBytes(rootFile(r.asString()));
            if (!bytes) {
                p[r.asString()] = Json();
                continue;
            }
            std::string s;
            for (std::size_t i = 0; i < bytes->size(); ++i)
                if (!((*bytes)[i] == '\r' && i + 1 < bytes->size() && (*bytes)[i + 1] == '\n')) s.push_back((*bytes)[i]);
            p[r.asString()] = Json(xs::sha256Text(s));
        }
        return p;
    }

    std::set<std::string> mined() const {
        std::set<std::string> m;
        const auto bytes = readBytes(rootFile(in.c("TAXONOMY").asString()));
        if (!bytes) return m;
        const auto doc = parseJson(*bytes);
        if (!doc) throw AnalysisError("JSONDecodeError", "taxonomy is not JSON");
        const Json& codes = get(*doc, "codes");
        if (codes.isArray())
            for (const auto& c : codes.asArray()) m.insert(c["code"].asString());
        return m;
    }

    std::string itemSet(const std::vector<Item>& items) const {
        std::vector<std::string> shas;
        for (const auto& i : items) shas.push_back(i.sha);
        std::sort(shas.begin(), shas.end());
        std::string joined;
        for (std::size_t k = 0; k < shas.size(); ++k) joined += (k ? "\n" : "") + shas[k];
        return xs::sha256Text(joined);
    }

    void writeItemsJson(const Json& p, const std::string& set, const std::vector<Item>& items) {
        Json listing = Json::array();
        for (const auto& i : items)
            listing.push(obj({{"id", Json(i.id)}, {"code", Json(i.code)}, {"stage", i.stage}, {"origin", Json(i.origin)},
                              {"file", Json(shortPath(i.file))}, {"sha256", Json(i.sha)}, {"fixes", Json(i.fixes)},
                              {"fixed_sha256", i.fixedSha}, {"mined", Json(i.mined)}}));
        Json doc = obj({{"repairer", p}, {"item_set_sha256", Json(set)}, {"items", listing}});
        writeRunJson(in, out, "items.json", doc);
    }

    Json base(const Json& p, const std::string& set, const Build& b, const std::set<std::string>& mined,
              const std::vector<std::string>& reachable) const {
        Json mc = Json::array();
        for (const auto& c : reachable)
            if (mined.count(c)) mc.push(Json(c));
        return obj({{"repairer_pin", p}, {"item_set_sha256", Json(set)},
                    {"reachable_codes", Json(static_cast<std::int64_t>(reachable.size()))},
                    {"items", Json(static_cast<std::int64_t>(b.items.size()))}, {"not_seedable", b.notSeedable},
                    {"unreachable", b.unreachable}, {"dropped", b.dropped}, {"mined_codes", mc}});
    }

    static std::vector<std::string> reachableOf(const std::vector<Item>& items) {
        std::set<std::string> s;
        for (const auto& i : items) s.insert(i.code);
        return {s.begin(), s.end()};
    }

    Json tooFew(const Build& b, const std::vector<std::string>& reachable, const Json& baseJ) const {
        return obj({{"outcome", Json("not_estimable")},
                    {"reason", Json(std::to_string(reachable.size()) + " reachable codes, fewer than the " +
                                    std::to_string(in.c("MIN_CODES").asInt()) + " the primary needs")},
                    {"coverage", Json(mg::JsonArray{obj({{"arm", Json("items")},
                                                         {"status", Json(std::to_string(b.items.size()) + " items over " +
                                                                         std::to_string(reachable.size()) + " codes")}})})},
                    {"secondary", baseJ}});
    }

    // ------------------------------------------------------------------------------------------ stages
    EntryOutput stage() {
        Json& r = out.result;
        r = Json::object();
        if (in.stage == "catalog") {
            const auto missing = catalogMissing(last("catalog"));
            if (missing.empty()) {
                r["stop"] = Json();
                return out;
            }
            std::string list;
            Json cov = Json::array();
            for (const auto& m : missing) {
                list += (list.empty() ? "" : ", ") + m;
                cov.push(obj({{"arm", Json("catalog")}, {"status", Json("missing " + m)}}));
            }
            r["check"] = strs({"catalog", "missing"});
            r["check"].push(Json(list));
            r["stop"] = obj({{"outcome", Json("not_estimable")},
                             {"reason", Json("midigenesis_ws (release) has no studio " + missing[0])}, {"coverage", cov}});
            return out;
        }
        if (in.stage == "codes") {
            Json codes = Json::array();
            for (const auto& c : registry(last("list"))) codes.push(c["code"]);
            r["codes"] = codes;
            return out;
        }
        if (in.stage == "seed") {
            Json reason;
            const auto ex = example(last("explain", "code", in.code), reason);
            r["seedable"] = Json(ex.has_value());
            r["reason"] = ex ? Json() : reason;
            if (ex) {
                const auto c = candidates(in.code, *ex);
                writeItem(c[0].first, c[0].second);
                r["file"] = Json(c[0].first);
            }
            return out;
        }
        if (in.stage == "reachable") {
            const std::string name = safe(in.code) + "--example.mgl";
            const auto first = firstError(last("validate", "file", name));
            const bool ok = first && (*first)["code"].isString() && (*first)["code"].asString() == in.code;
            r["reachable"] = Json(ok);
            Json files = Json::array();
            if (ok) {
                Json reason;
                const auto ex = example(last("explain", "code", in.code), reason);
                const auto c = candidates(in.code, *ex);
                for (std::size_t k = 1; k < c.size(); ++k) {
                    writeItem(c[k].first, c[k].second);
                    files.push(Json(c[k].first));
                }
            }
            r["files"] = files;
            return out;
        }
        // items
        pop("catalog");
        const auto m = mined();
        const Json p = pin();
        const Build b = buildItems(m);
        const auto reachable = reachableOf(b.items);
        const std::string set = itemSet(b.items);
        writeItemsJson(p, set, b.items);
        r["check"] = strs({"item_set", "frozen"});
        r["check"].push(Json(std::to_string(b.items.size()) + " items, " + std::to_string(reachable.size()) +
                             " reachable codes, sha256 " + set));
        Json list = Json::array();
        for (const auto& i : b.items) list.push(obj({{"id", Json(i.id)}, {"file", Json(i.file)}}));
        r["items"] = list;
        r["stop"] = Json();
        if (static_cast<std::int64_t>(reachable.size()) < in.c("MIN_CODES").asInt())
            r["stop"] = tooFew(b, reachable, base(p, set, b, m, reachable));  // the run ends here: its exclusions count
        else
            out.exclusions = Json::array();  // reported once, by the full analysis
        return out;
    }

    // ------------------------------------------------------------------------------------------ full analysis
    using Attempts = std::map<std::pair<std::string, std::string>, Attempt>;

    static std::map<std::string, std::vector<double>> paired(const std::vector<Item>& items, const Attempts& at,
                                                             const std::string& hi, const std::string& lo) {
        std::map<std::string, std::vector<double>> o;
        for (const auto& it : items) {
            const auto a = at.find({it.id, hi}), b = at.find({it.id, lo});
            if (a != at.end() && b != at.end())
                o[it.code].push_back(static_cast<double>(static_cast<int>(a->second.success) - static_cast<int>(b->second.success)));
        }
        return o;
    }

    Json contrast(const std::map<std::string, std::vector<double>>& diffs, const std::string& name) {
        std::vector<std::vector<double>> clusters;
        std::vector<double> means;
        for (const auto& [c, v] : diffs) {
            clusters.push_back(v);
            means.push_back(xs::pySum(v) / static_cast<double>(v.size()));
        }
        if (means.empty())
            return obj({{"id", Json(name)}, {"estimate", Json()}, {"interval", Json()}, {"p_raw", Json()}, {"test", Json()},
                        {"n", Json(std::int64_t{0})}});
        const Json t = xs::clusterMeanT(clusters);
        const bool gate = truthy(get(get(in.steps, "context"), "fallback_active"));
        const bool fallback = gate || !get(t, "reason").isNull();
        const Json p = fallback ? xs::signTest(means)["p_greater"] : t["p_greater"];
        const Json boot = xs::clusterBootstrapCi(
            clusters, [](const std::vector<double>& v) { return xs::mean(v); }, static_cast<int>(in.c("RESAMPLES").asInt()),
            xs::kBootstrapSeed, 0.95, "statistic");
        out.clusterBootstraps.push(Json(static_cast<std::int64_t>(clusters.size())));
        std::int64_t nItems = 0;
        for (const auto& v : clusters) nItems += static_cast<std::int64_t>(v.size());
        return obj({{"id", Json(name)}, {"estimate", Json(xs::pySum(means) / static_cast<double>(means.size()))},
                    {"interval", boot["interval"]}, {"p_raw", p}, {"test", Json(fallback ? "sign_test" : "cluster_mean_t")},
                    {"sided", Json("greater")}, {"n", Json(static_cast<std::int64_t>(means.size()))},
                    {"n_items", Json(nItems)}, {"item_mean", boot["estimate"]},
                    {"fallback_reason", fallback ? (gate ? Json("method gate") : get(t, "reason")) : Json()}});
    }

    static Json mcnemar(const std::vector<Item>& items, const Attempts& at, const std::string& hi, const std::string& lo,
                        const std::string& name) {
        std::int64_t b = 0, c = 0;
        for (const auto& it : items) {
            const auto x = at.find({it.id, hi}), y = at.find({it.id, lo});
            if (x != at.end() && y != at.end()) {
                b += x->second.success && !y->second.success;
                c += y->second.success && !x->second.success;
            }
        }
        return obj({{"id", Json(name)}, {"discordant_hi", Json(b)}, {"discordant_lo", Json(c)},
                    {"p_raw", Json(xs::mcnemarExact(b, c))}, {"test", Json("exact_mcnemar (description, two-sided)")}});
    }

    void rawTable(const std::vector<Item>& items, const Attempts& at) {
        Json rows = Json::array();
        for (const auto& it : items) {
            const auto a = at.find({it.id, "C"}), b = at.find({it.id, "B"});
            const bool ok = a != at.end() && b != at.end();
            Json values = Json::object();
            values["B"] = ok ? Json(static_cast<double>(static_cast<int>(a->second.success) - static_cast<int>(b->second.success)))
                             : Json();
            rows.push(obj({{"unit", Json(it.code)}, {"status", Json(ok ? "ok" : "technical_failure")}, {"values", values}}));
        }
        Json pre = obj({{"aggregation", Json("seed_mean")}, {"zeros", Json("pratt")}, {"exclusions", Json("as_registered")},
                        {"unknown", Json("exclude")}, {"test", Json("permutation")}, {"interval", Json("percentile")}});
        Json doc = obj({{"schema", Json("mg.multiverse.raw/1")}, {"preregistered", pre}, {"skipped", strs({"aggregation"})},
                        {"reference", Json("B")}, {"rows", rows}});
        const std::string text = pyDumps(doc, 1) + "\n";  // write_raw_table: write_bytes, LF
        if (!writeBytes(in.runDir / "raw.json", text)) throw EvidenceError(kExitIo, "entry.io.write", "cannot write raw.json");
        out.written["raw.json"] = Json(xs::sha256Text(text));
    }

    EntryOutput full() {
        pop("catalog");
        const auto m = mined();
        const Json p = pin();
        const Build b = buildItems(m);
        const auto reachable = reachableOf(b.items);
        const std::string set = itemSet(b.items);
        writeItemsJson(p, set, b.items);
        const Json baseJ = base(p, set, b, m, reachable);
        if (static_cast<std::int64_t>(reachable.size()) < in.c("MIN_CODES").asInt()) {
            out.result = tooFew(b, reachable, baseJ);
            return out;
        }
        Attempts at;
        Json excluded = Json::array();
        for (const auto& it : b.items)
            for (const auto& arm : kArms) {
                const Rec r = pop("repair", "item", it.id + "|" + arm[0]);
                const bool ok = r.exit.isInt() && r.exit.asInt() == 0;
                if (!ok) {
                    const std::string st = r.exit.isInt() ? "exit " + std::to_string(r.exit.asInt()) : "timeout";
                    exclude(it.id + " arm " + arm[0], st);
                    excluded.push(obj({{"item", Json(it.id)}, {"arm", Json(arm[0])}, {"status", Json(st)}}));
                    continue;
                }
                const Json empty = Json::object();
                const Json& res = needObject(r.env ? *r.env : empty, "result", "", r.path);
                const Json& after = need(res, "errors_after", "result", r.path);
                const Json& outcome = need(res, "outcome", "result", r.path);
                const Json& reply = get(res, "reply_sha256");  // optional: omitted when nothing was to repair
                Attempt a;
                a.success = (after.isNumber() && after.asDouble() == 0.0) || (after.isBool() && !after.asBool());
                a.outcome = outcome;
                a.worse = outcome.isString() && outcome.asString() == "worse";
                a.sameAsFix = truthy(it.fixedSha) && reply == it.fixedSha;
                at[{it.id, arm[0]}] = a;
            }
        if (next != callsList().size())
            throw EvidenceError(kExitValidation, "entry.validation.steps",
                                "steps.json lists " + std::to_string(callsList().size() - next) + " call(s) the old flow never makes (extra call)");
        rawTable(b.items, at);
        const Json primary = contrast(paired(b.items, at, "C", "B"), "E50.c_minus_b");
        const std::int64_t minCodes = in.c("MIN_CODES").asInt();
        if (primary["n"].asInt() < minCodes) {
            Json cov = Json::array();
            for (const auto& x : excluded.asArray()) cov.push(obj({{"excluded", x}}));
            if (excluded.size() == 0) cov.push(obj({{"arm", Json("repair")}, {"status", Json("too few codes")}}));
            out.result = obj({{"outcome", Json("not_estimable")},
                              {"reason", Json(std::to_string(primary["n"].asInt()) + " codes with paired B and C items after "
                                              "exclusions, fewer than " + std::to_string(minCodes))},
                              {"coverage", cov}, {"secondary", baseJ}});
            return out;
        }
        Json perCode = Json::array();
        std::vector<std::string> negative;
        for (const auto& code : reachable) {
            std::vector<const Item*> its;
            for (const auto& i : b.items)
                if (i.code == code) its.push_back(&i);
            Json row = obj({{"code", Json(code)}, {"stage", its[0]->stage}, {"mined", Json(its[0]->mined)},
                            {"items", Json(static_cast<std::int64_t>(its.size()))}});
            for (const auto& arm : kArms) {
                std::int64_t k = 0, n = 0;
                for (const auto* i : its) {
                    const auto f = at.find({i->id, arm[0]});
                    if (f != at.end()) ++n, k += f->second.success;
                }
                row[arm[0]] = n ? Json(static_cast<double>(k) / static_cast<double>(n)) : Json();
            }
            row["c_minus_b"] = !row["C"].isNull() && !row["B"].isNull() ? Json(row["C"].asDouble() - row["B"].asDouble()) : Json();
            if (!row["c_minus_b"].isNull() && row["c_minus_b"].asDouble() < 0) negative.push_back(code);
            perCode.push(row);
        }
        writeRunJson(in, out, "per-code.json", perCode);
        auto rate = [&](const std::string& arm, int key, const std::function<bool(const Item&)>& among) {
            std::int64_t k = 0, n = 0;
            for (const auto& i : b.items) {
                const auto f = at.find({i.id, arm});
                if (f == at.end() || (among && !among(i))) continue;
                ++n;
                k += key == 0 ? f->second.success : key == 1 ? f->second.worse : f->second.sameAsFix;
            }
            return n ? Json(static_cast<double>(k) / static_cast<double>(n)) : Json();
        };
        std::set<std::string> stages;
        for (const auto& i : b.items)
            if (truthy(i.stage)) stages.insert(i.stage.asString());
        Json secondary = baseJ, byArm = Json::object(), byStage = Json::object(), newErr = Json::object(), coll = Json::object();
        for (const auto& arm : kArms) {
            byArm[arm[0]] = rate(arm[0], 0, nullptr);
            newErr[arm[0]] = rate(arm[0], 1, nullptr);
            coll[arm[0]] = rate(arm[0], 2, [](const Item& i) { return truthy(i.fixedSha); });
        }
        for (const auto& s : stages) {
            Json o = Json::object();
            for (const auto& arm : kArms)
                o[arm[0]] = rate(arm[0], 0, [&](const Item& i) { return i.stage.isString() && i.stage.asString() == s; });
            byStage[s] = o;
        }
        secondary["by_arm"] = byArm;
        secondary["by_stage"] = byStage;
        secondary["new_error_rate"] = newErr;
        secondary["collateral_proxy"] = coll;
        secondary["excluded"] = excluded;
        secondary["per_code"] = Json("per-code.json");
        secondary["primary_item_mean"] = primary["item_mean"];
        secondary["fallback_reason"] = primary["fallback_reason"];
        Json secs = Json::array();
        secs.push(contrast(paired(b.items, at, "D", "C"), "E50.d_minus_c"));
        secs.push(contrast(paired(b.items, at, "B", "A"), "E50.b_minus_a"));
        secs.push(mcnemar(b.items, at, "C", "B", "E50.mcnemar_c_vs_b"));
        secs.push(mcnemar(b.items, at, "D", "C", "E50.mcnemar_d_vs_c"));
        secs.push(mcnemar(b.items, at, "B", "A", "E50.mcnemar_b_vs_a"));
        const double est = primary["estimate"].asDouble(), pv = primary["p_raw"].asDouble();
        const Json& iv = primary["interval"];
        std::string outcome = "null";
        if (pv < in.c("ALPHA").asDouble() && est > 0) outcome = "support";
        else if (est < 0 && iv.asArray()[1].asDouble() < 0) outcome = "contrary";
        if (outcome == "contrary") {
            Json neg = Json::array();
            for (const auto& c : negative) neg.push(Json(c));
            secondary["negative_codes"] = neg;
        }
        Json cov = Json::array();
        for (const auto& arm : kArms) cov.push(obj({{"arm", Json(arm[0])}, {"status", Json("observed")}}));
        for (const auto& x : excluded.asArray()) cov.push(obj({{"excluded", x}}));
        Json prim = obj({{"metric", Json("one-turn repair success (no error remains), arm C (hint) minus arm B (locator), "
                                         "mean of code-level differences; mechanical repairer on the mock provider")},
                         {"estimate", primary["estimate"]}, {"interval", iv},
                         {"interval_method", Json("cluster_bootstrap_ci (codes, 10,000)")}, {"p_raw", primary["p_raw"]},
                         {"test", primary["test"]}, {"sided", Json("one-sided, greater")}, {"mde", in.c("MDE")},
                         {"mde_unit", Json("Cohen's d (family level)")}, {"n", primary["n"]}, {"n_items", primary["n_items"]}});
        out.result = obj({{"outcome", Json(outcome)}, {"primary", prim}, {"secondaries", secs}, {"secondary", secondary},
                          {"coverage", cov}});
        return out;
    }
};

}  // namespace

EntryDef e50Entry() {
    EntryDef e;
    e.id = "E50";
    e.summary = "E50 diagnostic information and fix effectiveness (MG-806; migrated by MG-943)";
    e.constants = constants();
    e.methods = {"cluster_mean_t", "cluster_bootstrap_ci", "exact_mcnemar", "sign_test", "holm (R6-090)"};
    e.deviations = deviations();
    e.needsRoot = true;
    e.stages = {"catalog", "codes", "seed", "reachable", "items"};
    e.analyze = [](const EntryInput& in) {
        EntryOutput out;
        E50 run{in, out};
        return in.stage == "full" ? run.full() : run.stage();
    };
    return e;
}

}  // namespace mgevidence::entries
