// MG-3680: re-proof of prototype factory songs and title steps (include/midigenesis/orchestration/factory_reprove.h).
#include "midigenesis/orchestration/factory_reprove.h"
#include "midigenesis/orchestration/factory_provenance.h"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <map>
#include <optional>
#include <set>

#include "midigenesis/analysis/corpus.h"
#include "midigenesis/analysis/factory_judge.h"
#include "midigenesis/analysis/must_sound.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/core/project.h"
#include "midigenesis/core/text.h"
#include "midigenesis/mgl/chart.h"
#include "midigenesis/mgl/chart_check.h"
#include "midigenesis/orchestration/factory_post.h"

namespace mg::orch::factory {

namespace fs = std::filesystem;
namespace judge = mg::analysis::factory;

bool Comparison::scoreDiffers() const {
    return std::any_of(differences.begin(), differences.end(), [](const Difference& d) { return d.kind == "score"; });
}
bool Comparison::decisionDiffers() const {
    return std::any_of(differences.begin(), differences.end(), [](const Difference& d) { return d.kind != "score"; });
}

namespace {

std::string pointerToken(const std::string& key) {
    std::string out;
    for (char c : key) {
        if (c == '~') out += "~0";
        else if (c == '/') out += "~1";
        else out += c;
    }
    return out;
}

bool numbersMatch(const Json& a, const Json& b, double tol) {
    if (a.isInt() && b.isInt()) return a.asInt() == b.asInt();
    const double x = a.asDouble(), y = b.asDouble();
    const double scale = std::max({1.0, std::fabs(x), std::fabs(y)});
    return std::fabs(x - y) <= tol * scale;
}

void walk(const std::string& path, const Json& a, const Json& b, double tol, Comparison& cmp) {
    auto& out = cmp.differences;
    if (a.isNumber() && b.isNumber()) {
        if (!numbersMatch(a, b, tol)) out.push_back({path, "score", a, b});
        else if (a.asDouble() != b.asDouble() || (a.isInt() && b.isInt() && a.asInt() != b.asInt()))
            cmp.drift.push_back({path, "drift", a, b});
        return;
    }
    if (a.type() != b.type()) {
        out.push_back({path, "decision", a, b});
        return;
    }
    if (a.isObject()) {
        const bool inputs = path == "/inputs";
        Json catA = Json::array(), catB = Json::array();
        std::vector<std::string> ha, hb;
        for (const auto& [k, v] : a.asObject()) {
            if (inputs && k.rfind("catalogue:", 0) == 0) {
                ha.push_back(v.dump());
                continue;
            }
            const std::string p = path + "/" + pointerToken(k);
            if (!b.contains(k)) out.push_back({p, "missing", v, Json()});
            else walk(p, v, b[k], tol, cmp);
        }
        for (const auto& [k, v] : b.asObject()) {
            if (inputs && k.rfind("catalogue:", 0) == 0) {
                hb.push_back(v.dump());
                continue;
            }
            if (!a.contains(k)) out.push_back({path + "/" + pointerToken(k), "extra", Json(), v});
        }
        if (inputs) {
            std::stable_sort(ha.begin(), ha.end());
            std::stable_sort(hb.begin(), hb.end());
            if (ha != hb) {
                for (const auto& h : ha) catA.push(Json::parse(h).value());
                for (const auto& h : hb) catB.push(Json::parse(h).value());
                out.push_back({path + "/catalogue:*", "decision", catA, catB});
            }
        }
        return;
    }
    if (a.isArray()) {
        const auto& x = a.asArray();
        const auto& y = b.asArray();
        if (x.size() != y.size()) {
            out.push_back({path + "#length", "decision", Json(static_cast<std::int64_t>(x.size())), Json(static_cast<std::int64_t>(y.size()))});
            return;
        }
        for (std::size_t i = 0; i < x.size(); ++i) walk(path + "/" + std::to_string(i), x[i], y[i], tol, cmp);
        return;
    }
    if (a.dump() != b.dump()) out.push_back({path, "decision", a, b});
}

Status guardPath(const std::string& path) {
    if (path.empty()) return okStatus();
    auto g = analysis::corpus::holdoutGuard(path);
    if (!g.ok()) return Status::fail("factory.holdout_path", g.error().message);
    return okStatus();
}

Result<std::string> readFile(const std::string& path, std::size_t limit = 64u * 1024u * 1024u) {
    auto r = platform::readLimited(pathFromUtf8(path), limit);
    if (!r.ok()) return Result<std::string>::fail("factory.io", "cannot read " + path + ": " + r.error().message);
    return r.value();
}

std::vector<int> attemptsOf(const fs::path& dir) {
    std::vector<int> out;
    std::error_code ec;
    if (!fs::is_directory(dir, ec)) return out;
    for (const auto& e : fs::directory_iterator(dir, ec)) {
        const std::string name = pathToUtf8(e.path().filename());
        if (!e.is_directory() || name.rfind("attempt-", 0) != 0) continue;
        const std::string digits = name.substr(8);
        if (digits.empty() || digits.size() > 6 || !std::all_of(digits.begin(), digits.end(), [](char c) { return c >= '0' && c <= '9'; }))
            continue;
        const int n = std::stoi(digits);
        if (n > 0 && std::to_string(n) == digits) out.push_back(n);
    }
    std::stable_sort(out.begin(), out.end());
    return out;
}

Json build(const std::string& id, const std::string& program) {
    Json b = Json::object();
    b["id"] = id;
    b["program_sha256"] = program.empty() ? std::string("unknown") : program;
    return b;
}

Json diffJson(const Difference& d) {
    Json x = Json::object();
    x["path"] = d.path;
    x["kind"] = d.kind;
    x["archived"] = d.archived;
    x["reproved"] = d.reproved;
    return x;
}

// Puts the differences (at most kReproveMaxDifferences) and their counts into a result.
void putDrift(Json& result, const std::vector<Difference>& drift) {
    Json list = Json::array();
    for (const auto& d : drift)
        if (list.size() < kReproveMaxDifferences) list.push(diffJson(d));
    result["drift"] = list;
    if (drift.size() > kReproveMaxDifferences) result["drift_count"] = static_cast<std::int64_t>(drift.size());
}

void putDifferences(Json& result, const std::vector<Difference>& diffs) {
    Json list = Json::array();
    std::map<std::string, std::int64_t> counts;
    for (const auto& d : diffs) {
        ++counts[d.kind];
        if (list.size() < kReproveMaxDifferences) list.push(diffJson(d));
    }
    result["differences"] = list;
    if (diffs.size() > kReproveMaxDifferences) {
        result["differences_truncated"] = true;
        Json c = Json::object();
        for (const auto& [k, n] : counts) c[k] = n;
        result["difference_counts"] = c;
    }
}

void addCode(Json& result, const std::string& code, const std::string& message) {
    Json c = Json::object();
    c["code"] = code;
    c["message"] = message;
    result["codes"].push(c);
}

Json newResult(const std::string& item, const std::string& kind) {
    Json r = Json::object();
    r["item"] = item;
    r["kind"] = kind;
    r["codes"] = Json::array();
    r["differences"] = Json::array();
    return r;
}

bool hasCodes(const Json& r) { return r["codes"].size() > 0; }

struct Plan {
    std::string sha256;
    fs::path base;
    std::vector<Json> items;
};

std::string resolve(const fs::path& base, const Json& v) {
    if (!v.isString() || v.asString().empty()) return {};
    const fs::path p = pathFromUtf8(v.asString());
    return pathToUtf8(p.is_absolute() ? p : base / p);
}

// Amendment 001 (US4): a path of an item that names a `folder` is relative to that folder (itself relative to the plan).
std::string itemPath(const fs::path& base, const Json& it, const char* field) {
    if (it["folder"].isString() && !it["folder"].asString().empty()) return resolve(pathFromUtf8(resolve(base, it["folder"])), it[field]);
    return resolve(base, it[field]);
}

std::vector<std::string> splitOn(const std::string& s, char sep) {
    std::vector<std::string> out;
    std::string cur;
    for (char c : s) {
        if (c == sep) {
            out.push_back(cur);
            cur.clear();
        } else {
            cur += c;
        }
    }
    out.push_back(cur);
    return out;
}

Json stringList(const std::string& joined) {
    Json a = Json::array();
    if (joined.empty()) return a;
    for (auto& x : splitOn(joined, ',')) {
        while (!x.empty() && x.front() == ' ') x.erase(x.begin());
        while (!x.empty() && x.back() == ' ') x.pop_back();
        if (!x.empty()) a.push(Json(x));
    }
    return a;
}

// Amendment 001 (US4): the rows of one harness list as plan items. Errors: factory.io, factory.usage.
Result<std::vector<Json>> harnessListItems(const fs::path& base, const Json& entry) {
    using R = Result<std::vector<Json>>;
    if (!entry.isObject() || !entry["file"].isString() || entry["file"].asString().empty() || !entry["dialect"].isString())
        return R::fail("factory.usage", "every harness list is {file, dialect}");
    const std::string file = resolve(base, entry["file"]);
    if (auto g = guardPath(file); !g.ok()) return g.error();
    auto text = readFile(file, kReproveMaxPlanBytes);
    if (!text.ok()) return R::fail("factory.usage", "cannot read the harness list " + file);
    std::vector<std::string> lines;
    for (auto& l : splitOn(text.value(), '\n')) {
        if (!l.empty() && l.back() == '\r') l.pop_back();
        if (!l.empty()) lines.push_back(l);
    }
    if (lines.empty()) return R::fail("factory.usage", "the harness list " + file + " has no header row");
    const auto header = splitOn(lines[0], '\t');
    std::map<std::string, std::size_t> col;
    for (std::size_t i = 0; i < header.size(); ++i) col[header[i]] = i;
    for (const char* c : {"id", "folder", "midi", "midi_sha256", "prompt_sha256", "arm"})
        if (!col.count(c)) return R::fail("factory.usage", "the harness list " + file + " has no column " + c);
    std::vector<Json> items;
    for (std::size_t n = 1; n < lines.size(); ++n) {
        const auto cells = splitOn(lines[n], '\t');
        auto cell = [&](const char* name) -> std::string {
            auto f = col.find(name);
            return f == col.end() || f->second >= cells.size() ? std::string() : cells[f->second];
        };
        Json it = Json::object();
        const std::string kind = cell("kind").empty() ? "harness" : cell("kind");
        if (kind != "harness" && kind != "reexport")
            return R::fail("factory.usage", "the harness list " + file + " row " + std::to_string(n) + ": kind is harness or reexport");
        it["id"] = cell("id");
        it["kind"] = kind;
        it["dialect"] = entry["dialect"];
        for (const char* f : {"folder", "midi", "midi_sha256", "prompt_sha256", "arm", "source", "prompt", "chart", "credit", "purpose"})
            if (!cell(f).empty()) it[f] = cell(f);
        if (!cell("state").empty() || !cell("reasons").empty()) {
            Json a = Json::object();
            a["state"] = cell("state");
            a["reasons"] = stringList(cell("reasons"));
            it["archived"] = a;
        }
        if (!cell("census").empty()) it["census"] = stringList(cell("census"));
        if (!cell("maker").empty() || !cell("scorer").empty()) {
            Json h = Json::object();
            h["maker"] = cell("maker").empty() ? Json() : Json(cell("maker"));
            h["scorer"] = cell("scorer").empty() ? Json() : Json(cell("scorer"));
            it["historical"] = h;
        }
        items.push_back(it);
    }
    return items;
}

Result<Plan> readPlan(const std::string& path) {
    using R = Result<Plan>;
    if (auto g = guardPath(path); !g.ok()) return g.error();
    std::error_code ec;
    const auto size = fs::file_size(pathFromUtf8(path), ec);
    if (ec) return R::fail("factory.io", "cannot read the plan " + path);
    if (size > kReproveMaxPlanBytes) return R::fail("factory.usage", "the plan is over 16 MiB");
    auto bytes = readFile(path, kReproveMaxPlanBytes);
    if (!bytes.ok()) return bytes.error();
    auto j = Json::parse(bytes.value());
    if (!j.ok() || !j.value().isObject()) return R::fail("factory.usage", "the plan is not a JSON object");
    const Json& doc = j.value();
    if (doc["schema"].asString() != kReprovePlanSchema) return R::fail("factory.usage", std::string("the plan schema must be ") + kReprovePlanSchema);
    Plan plan;
    plan.sha256 = sha256Hex(bytes.value());
    plan.base = pathFromUtf8(path).parent_path();
    // Amendment 001 (US4): items, then the rows of every harness list, all validated alike.
    std::vector<Json> all;
    if (doc.contains("items")) {
        if (!doc["items"].isArray()) return R::fail("factory.usage", "items is a list");
        for (const auto& it : doc["items"].asArray()) all.push_back(it);
    }
    if (doc.contains("harness_lists")) {
        if (!doc["harness_lists"].isArray()) return R::fail("factory.usage", "harness_lists is a list of {file, dialect}");
        for (const auto& e : doc["harness_lists"].asArray()) {
            auto rows = harnessListItems(plan.base, e);
            if (!rows.ok()) return rows.error();
            for (auto& r : rows.value()) all.push_back(std::move(r));
            if (all.size() > kReproveMaxItems) break;
        }
    }
    if (all.empty()) return R::fail("factory.usage", "the plan needs a non-empty items list");
    if (all.size() > kReproveMaxItems) return R::fail("factory.usage", "the plan has more than 10000 items");
    std::set<std::string> ids;
    auto safeId = [](const std::string& id) {
        return id.size() <= 128 && id != "." && id != ".." && std::all_of(id.begin(), id.end(), [](char c) {
                   return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '.' || c == '_' || c == '-';
               });
    };
    for (const auto& it : all) {
        if (!it.isObject()) return R::fail("factory.usage", "every plan item is an object");
        const std::string id = it["id"].asString();
        if (id.empty()) return R::fail("factory.usage", "every plan item needs an id");
        if (!ids.insert(id).second) return R::fail("factory.usage", "duplicate item id " + id);
        const std::string kind = it["kind"].asString();
        auto need = [&](const char* field) -> Status {
            if (!it[field].isString() || it[field].asString().empty())
                return Status::fail("factory.usage", "item " + id + " needs " + field);
            return okStatus();
        };
        if (kind == "song") {
            if (auto st = need("dir"); !st.ok()) return st.error();
            if (it.contains("attempt") && (!it["attempt"].isInt() || it["attempt"].asInt() < 1))
                return R::fail("factory.usage", "item " + id + ": attempt is a whole number from 1");
            if (it.contains("catalogues") && !it["catalogues"].isArray()) return R::fail("factory.usage", "item " + id + ": catalogues is a list");
            if (it.contains("pins") && !it["pins"].isObject()) return R::fail("factory.usage", "item " + id + ": pins is an object NAME -> FILE");
        } else if (kind == "step") {
            for (const char* f : {"dialect", "chart", "midi", "binding"})
                if (auto st = need(f); !st.ok()) return st.error();
            if (!chart::dialectFromName(it["dialect"].asString())) return R::fail("factory.usage", "item " + id + ": dialect is funk or industrial");
            if (!it["made_build"].isObject() || it["made_build"]["id"].asString().empty())
                return R::fail("factory.usage", "item " + id + " needs made_build {id, program_sha256}");
        } else if (kind == "reexport") {  // amendment 001
            for (const char* f : {"dialect", "chart", "midi", "credit"})
                if (auto st = need(f); !st.ok()) return st.error();
            if (!chart::dialectFromName(it["dialect"].asString())) return R::fail("factory.usage", "item " + id + ": dialect is funk or industrial");
            if (!safeId(id)) return R::fail("factory.usage", "item " + id + ": a reexport id is letters, digits, '.', '_' or '-' (at most 128, not . or ..)");
            if (it.contains("made_build") && !it["made_build"].isObject())
                return R::fail("factory.usage", "item " + id + ": made_build is {id, program_sha256}");
        } else if (kind == "record") {  // amendment 001
            if (auto st = need("reason"); !st.ok()) return st.error();
        } else if (kind == "harness") {  // amendment 001, lead addition (US4)
            for (const char* f : {"dialect", "folder", "midi", "arm"})
                if (auto st = need(f); !st.ok()) return st.error();
            if (!chart::dialectFromName(it["dialect"].asString())) return R::fail("factory.usage", "item " + id + ": dialect is funk or industrial");
            if (!safeId(id)) return R::fail("factory.usage", "item " + id + ": a harness id is letters, digits, '.', '_' or '-' (at most 128, not . or ..)");
            for (const char* f : {"archived_rules", "current_rules"})
                if (it.contains(f) && !judge::ruleSetFromName(it[f].asString()))
                    return R::fail("factory.usage", "item " + id + ": " + f + " is judge-400 or judge-strict");
            if (it.contains("archived")) {
                const Json& a = it["archived"];
                const std::string st = a["state"].asString();
                bool ok = a.isObject() && (st == "ready" || st == "held") && (!a.contains("reasons") || a["reasons"].isArray());
                if (ok && a["reasons"].isArray())
                    for (const auto& x : a["reasons"].asArray()) ok = ok && x.isString();
                if (!ok) return R::fail("factory.usage", "item " + id + ": archived is {state: ready or held, reasons: [codes]}");
            }
        } else {
            return R::fail("factory.usage", "item " + id + ": kind must be song, step, reexport, record or harness");
        }
        // Amendment 001: census labels from the fixed set, each once; historical maker and scorer are strings or null.
        if (it.contains("census")) {
            if (!it["census"].isArray()) return R::fail("factory.usage", "item " + id + ": census is a list of labels");
            std::set<std::string> seen;
            for (const auto& l : it["census"].asArray()) {
                const bool known = l.isString() && std::any_of(std::begin(kReproveCensusLabels), std::end(kReproveCensusLabels),
                                                               [&](const char* k) { return l.asString() == k; });
                if (!known) return R::fail("factory.usage", "item " + id + ": census label " + (l.isString() ? l.asString() : l.dump()) +
                                                                " is not one of invalid, pending, revoked, copy, broad, mismatch, historical, cited");
                if (!seen.insert(l.asString()).second) return R::fail("factory.usage", "item " + id + ": census label " + l.asString() + " repeats");
            }
        }
        if (it.contains("historical")) {
            const Json& h = it["historical"];
            if (!h.isObject()) return R::fail("factory.usage", "item " + id + ": historical is {maker, scorer}");
            for (const auto& [k, v] : h.asObject())
                if ((k != "maker" && k != "scorer") || !(v.isString() || v.isNull()))
                    return R::fail("factory.usage", "item " + id + ": historical holds maker and scorer, each a string or null");
        }
        // Every path of the item passes the holdout guard.
        for (const char* f : {"dir", "binding", "verdict", "reverdict", "parent_chart", "coverage", "keymap", "folder", "parent_provenance"})
            if (auto g = guardPath(resolve(plan.base, it[f])); !g.ok()) return g.error();
        for (const char* f : {"chart", "midi", "source", "prompt"})
            if (auto g = guardPath(itemPath(plan.base, it, f)); !g.ok()) return g.error();
        if (it["catalogues"].isArray())
            for (const auto& c : it["catalogues"].asArray())
                if (auto g = guardPath(resolve(plan.base, c)); !g.ok()) return g.error();
        if (it["pins"].isObject())
            for (const auto& [n, p] : it["pins"].asObject())
                if (auto g = guardPath(resolve(plan.base, p)); !g.ok()) return g.error();
        // A named attempt must exist in a song folder that exists.
        if (kind == "song" && it.contains("attempt")) {
            const fs::path dir = pathFromUtf8(resolve(plan.base, it["dir"]));
            if (fs::is_directory(dir, ec)) {
                const auto have = attemptsOf(dir);
                if (std::find(have.begin(), have.end(), static_cast<int>(it["attempt"].asInt())) == have.end())
                    return R::fail("factory.usage", "item " + id + ": attempt " + std::to_string(it["attempt"].asInt()) + " does not exist");
            }
        }
        plan.items.push_back(it);
    }
    return plan;
}

// ---------------- songs ----------------

void reproveProvenance(const Plan& plan, const Json& it, const fs::path& adir, const Json& fresh, const std::string& midiSha, Json& r);

// MG-4250 FR-016: the version of the BAR rule that a filed song's record names: its own field, also for a song that the rule held and a
// person accepted, or the older records' warning ("accepted by the BAR rule, version 2, not by a person"). 0: the record names none.
// Only read, never replaced by today's number.
std::int64_t barRuleVersionOf(const Json& header) {
    const std::string words = "accepted by the BAR rule, version ";
    if (const auto version = header["from_cell"]["text"]["bar_rule_version"].asInt(); version > 0) return version;
    const Json& warnings = header["from_cell"]["text"]["warnings"];
    if (!warnings.isArray()) return 0;
    for (const auto& w : warnings.asArray()) {
        const std::string text = w.asString();
        const auto at = text.find(words);
        if (at == std::string::npos) continue;
        std::int64_t version = 0;
        for (std::size_t i = at + words.size(); i < text.size() && text[i] >= '0' && text[i] <= '9' && version < 1000; ++i) version = version * 10 + (text[i] - '0');
        return version;
    }
    return 0;
}

void reproveSong(const Plan& plan, const Json& it, const Json& reprovedBy, Json& results, Json& splits) {
    const std::string id = it["id"].asString();
    const std::string dirText = resolve(plan.base, it["dir"]);
    const fs::path dir = pathFromUtf8(dirText);
    std::error_code ec;

    // The record header: purpose and the made build.
    std::string purpose = "unknown";
    Json made = build("unknown", "unknown");
    Json header;
    if (auto h = readFile(pathToUtf8(dir / "record.json"), 4u * 1024u * 1024u); h.ok()) {
        if (auto j = Json::parse(h.value()); j.ok() && j.value().isObject()) header = j.value();
    }
    if (header.isObject()) {
        purpose = header["purpose"].asString("unknown");
        const Json& b = header["build"];
        made = build(b["version"].asString() + "@" + b["commit"].asString(), b["program_sha256"].asString());
    }
    const std::int64_t barRule = barRuleVersionOf(header);  // MG-4250 FR-016
    std::optional<Json> scored;
    if (it["scored_build"].isObject()) scored = build(it["scored_build"]["id"].asString(), it["scored_build"]["program_sha256"].asString());
    auto base = [&](int attempt) {
        Json r = newResult(id, "song");
        if (attempt > 0) r["attempt"] = attempt;
        r["purpose"] = purpose;
        if (barRule > 0) r["bar_rule_version"] = barRule;
        Json b = Json::object();
        b["made"] = made;
        if (scored) b["scored"] = *scored;
        b["reproved"] = reprovedBy;
        r["builds"] = b;
        return r;
    };
    auto split = [&](Json& r) {
        if (!scored || (*scored)["id"].asString() == made["id"].asString()) return;
        addCode(r, "reprove.build_split", "made on " + made["id"].asString() + ", scored on " + (*scored)["id"].asString());
    };
    if (scored && (*scored)["id"].asString() != made["id"].asString()) {
        Json s = Json::object();
        s["item"] = id;
        s["made"] = made;
        s["scored"] = *scored;
        s["parity"] = "not_proved";  // a song's made/scored parity is not proved by this command
        splits.push(s);
    }

    if (!fs::is_directory(dir, ec)) {
        Json r = base(0);
        addCode(r, "reprove.input_mismatch", "the song folder " + dirText + " does not exist");
        split(r);
        results.push(r);
        return;
    }
    std::vector<int> todo = attemptsOf(dir);
    if (it.contains("attempt")) todo = {static_cast<int>(it["attempt"].asInt())};
    if (todo.empty()) {
        Json r = base(0);
        addCode(r, "reprove.input_mismatch", "no attempt to re-prove");
        split(r);
        results.push(r);
        return;
    }
    // MG-3659 record check: a song whose files differ from its log is not re-run.
    Json problems = Json::array();
    if (auto c = checkSong(dirText); !c.ok()) {
        Json x = Json::object();
        x["code"] = c.error().code;
        x["detail"] = c.error().message;
        problems.push(x);
    } else {
        problems = c.value()["problems"];
    }
    for (int attempt : todo) {
        Json r = base(attempt);
        split(r);
        if (problems.size() > 0) {
            std::string codes;
            for (const auto& p : problems.asArray()) codes += (codes.empty() ? "" : ", ") + p["code"].asString();
            addCode(r, "reprove.record_problem", "the song record does not check clean: " + codes);
            r["record_problems"] = problems;
            results.push(r);
            continue;
        }
        const fs::path adir = dir / ("attempt-" + std::to_string(attempt));
        auto postBytes = readFile(pathToUtf8(adir / "post.json"));
        auto reply = readFile(pathToUtf8(adir / "reply.txt"), 16u * 1024u * 1024u);
        if (!postBytes.ok() || !reply.ok()) {
            addCode(r, "reprove.input_mismatch", !postBytes.ok() ? postBytes.error().message : reply.error().message);
            results.push(r);
            continue;
        }
        auto archived = Json::parse(postBytes.value());
        if (!archived.ok() || !archived.value().isObject()) {
            addCode(r, "reprove.input_mismatch", "post.json is not a JSON object");
            results.push(r);
            continue;
        }
        const Json& post = archived.value();
        r["archived_post_sha256"] = sha256Hex(postBytes.value());
        if (sha256Hex(reply.value()) != post["inputs"]["reply"].asString()) {
            addCode(r, "reprove.input_mismatch", "reply.txt differs from the reply sha256 its post record names");
            results.push(r);
            continue;
        }
        // The options the attempt was made with: recorded in the post record, inputs supplied by the plan item.
        PostOptions o;
        const auto dialect = chart::dialectFromName(post["dialect"].asString());
        if (!dialect) {
            addCode(r, "reprove.input_mismatch", "post.json names no known dialect");
            results.push(r);
            continue;
        }
        o.dialect = *dialect;
        o.kind = post["kind"].asString("first");
        o.rules = post["rule_set"].asString("judge-strict");
        o.ownerOrder = post["owner_order"].asString();
        o.credit = it["credit"].asString("MG Chart");
        o.number = post["number"].asString();
        if (it["catalogues"].isArray())
            for (const auto& c : it["catalogues"].asArray()) o.catalogues.push_back(resolve(plan.base, c));
        o.parentChart = resolve(plan.base, it["parent_chart"]);
        o.binding = resolve(plan.base, it["binding"]);
        o.coverage = resolve(plan.base, it["coverage"]);
        o.keymap = resolve(plan.base, it["keymap"]);
        o.laneRulesMark = post["sound"].contains("lane_rules");  // MG-4847
        if (const std::string mark = post["sound"]["lane_rules"].asString(); o.laneRulesMark && mark != analysis::sound::kLaneRules) {
            addCode(r, "reprove.input_mismatch", "post.json names the lane rules '" + mark + "', which this build does not know");
            results.push(r);
            continue;
        }
        o.requireSound = it["require_sound"].asBool(false);
        o.joinedReply = post["joined_reply"].asBool(false);
        o.asked = mg::factory::AskedTempo{};  // MG-4204: what the archive knew of the request, not what a file says today
        if (post["remarks"].isArray())
            for (const auto& m : post["remarks"].asArray())
                if (m["code"].asString() == "factory.tempo.felt")
                    o.asked = mg::factory::AskedTempo{static_cast<int>(m["felt"].asInt()), m["metre"].asString(), m["request_sha256"].asString()};
        // MG-4253, MG-4187 and MG-4221: the reading and the check of the archive, by its own rules; an id this build does not
        // know is refused by name, never read as the newest
        if (post["check"].isObject() && post["check"].contains("rules")) {
            const std::string rulesId = post["check"]["rules"].asString();
            const chart::CheckRulesVersion* v = chart::findCheckRules(rulesId);
            if (!v) {
                addCode(r, "reprove.input_mismatch", "post.json names the check rules '" + rulesId + "', which this build does not know");
                results.push(r);
                continue;
            }
            o.wholeDrumRows = !v->fillsDrumRows;
            o.checkMarks = v->marks;
            o.checkHits = v->hits;
        } else {
            o.wholeDrumRows = true;  // no check ran (no chart in the reply): read as before MG-4253
        }
        // MG-4577: the places of the judge's findings, by the record's own mark
        if (const Json& judged = post["judge"]; judged.isObject()) {
            o.judgePlaces = judged.contains("places_rules");
            if (const std::string mark = judged["places_rules"].asString(); o.judgePlaces && mark != judge::kPlacesRules) {
                addCode(r, "reprove.input_mismatch", "post.json names the place rules '" + mark + "', which this build does not know");
                results.push(r);
                continue;
            }
        }
        if (it["pins"].isObject())
            for (const auto& [n, p] : it["pins"].asObject()) o.pins.emplace_back(n, resolve(plan.base, p));
        std::optional<int> parent;
        if (post["parent"].isInt()) parent = static_cast<int>(post["parent"].asInt());
        auto computed = computeAttempt(o, reply.value(), attempt, parent, o.number);
        if (!computed.ok()) {
            addCode(r, "reprove.input_mismatch", computed.error().code + ": " + computed.error().message);
            results.push(r);
            continue;
        }
        const Json& fresh = computed.value().record;
        r["reproved_post_sha256"] = sha256Hex(computed.value().files.back().second);
        // Inputs first: a different input is not a re-proof of the same bytes.
        Json ai = Json::object(), ri = Json::object();
        ai["inputs"] = post["inputs"];
        ri["inputs"] = fresh["inputs"];
        const auto inputDiffs = compareRecords(ai, ri);
        if (!inputDiffs.differences.empty()) {
            addCode(r, "reprove.input_mismatch", "the plan's inputs differ from the ones the post record names");
            putDifferences(r, inputDiffs.differences);
            results.push(r);
            continue;
        }
        const auto cmp = compareRecords(post, fresh);
        if (cmp.scoreDiffers()) addCode(r, "reprove.score_differs", "a number differs by more than 1e-12 of its size");
        if (cmp.decisionDiffers()) addCode(r, "reprove.decision_differs", "a decision, hash or field differs");
        putDifferences(r, cmp.differences);
        putDrift(r, cmp.drift);
        if (const std::string note = olderLaneRulesNote(post, cmp); !note.empty()) r["lane_rules_note"] = note;
        reproveProvenance(plan, it, adir, fresh, computed.value().midiSha, r);  // MG-3686
        results.push(r);
    }
}

// MG-3686: provenance of a re-proved attempt (the plan item's parent_provenance resolved against the plan folder).
void reproveProvenance(const Plan& plan, const Json& it, const fs::path& adir, const Json& fresh, const std::string& midiSha, Json& r) {
    addAttemptProvenance(pathToUtf8(adir), fresh["inputs"]["chart"].asString(), midiSha, fresh["inputs"]["parent_chart"].asString(),
                         resolve(plan.base, it["parent_provenance"]), r);
}

// ---------------- steps ----------------

void reproveStep(const Plan& plan, const Json& it, const Json& reprovedBy, Json& results, Json& splits) {
    const std::string id = it["id"].asString();
    Json r = newResult(id, "step");
    r["purpose"] = it["purpose"].asString("unstated");
    const Json made = build(it["made_build"]["id"].asString(), it["made_build"]["program_sha256"].asString());
    Json builds = Json::object();
    builds["made"] = made;
    builds["reproved"] = reprovedBy;
    r["builds"] = builds;

    const std::string chartPath = resolve(plan.base, it["chart"]), midiPath = resolve(plan.base, it["midi"]),
                      bindingPath = resolve(plan.base, it["binding"]);
    auto chartText = readFile(chartPath, 16u * 1024u * 1024u);
    auto midi = readFile(midiPath);
    auto bindingBytes = readFile(bindingPath);
    Json binding;
    if (bindingBytes.ok())
        if (auto j = Json::parse(bindingBytes.value()); j.ok() && j.value().isObject()) binding = j.value();
    if (!chartText.ok() || !midi.ok() || !binding.isObject()) {
        addCode(r, "reprove.input_mismatch",
                !chartText.ok() ? chartText.error().message : !midi.ok() ? midi.error().message : bindingPath + " is missing or not a JSON object");
        results.push(r);
        return;
    }
    const Json& bb = binding["build"];
    const Json scored = build(bb["id"].asString("unknown"), bb["reader_sha256"].asString());
    r["builds"]["scored"] = scored;
    r["credit_label"] = binding["credit_label"].asString();
    const bool split = scored["id"].asString() != made["id"].asString();

    // The MIDI again from the chart, as midi-export builds it.
    const std::string chartSha = sha256Hex(chartText.value()), midiSha = sha256Hex(midi.value());
    Json m = Json::object();
    m["archived_sha256"] = midiSha;
    const auto dialect = *chart::dialectFromName(it["dialect"].asString());
    chart::ExpandOptions eo;
    eo.credit = it["credit"].asString("MG Chart");
    std::string rebuilt, why;
    auto compiled = chart::compileChart(chartText.value(), dialect, eo);
    if (!compiled.ok()) {
        why = compiled.error().code + ": " + compiled.error().message;
    } else {
        for (const auto& p : compiled.value().doc.problems)
            if (p.severity == chart::Severity::Error) {
                why = p.text();
                break;
            }
        if (why.empty() && compiled.value().smf.empty()) why = "the chart makes no sounding notes";
        if (why.empty()) rebuilt = sha256Hex(std::string(compiled.value().smf.begin(), compiled.value().smf.end()));
    }
    m["reproved_sha256"] = rebuilt.empty() ? Json() : Json(rebuilt);
    r["midi"] = m;
    if (rebuilt != midiSha)
        addCode(r, "reprove.midi_differs", rebuilt.empty() ? "no MIDI was built: " + why : "the chart builds different MIDI bytes on this build");

    BindingCheckOptions bo;
    bo.chartSha256 = chartSha;
    bo.midiSha256 = midiSha;
    const BindingCheck bc = checkBinding(binding, bo);
    r["binding_code"] = bc.code;
    if (!bc.bound) addCode(r, "reprove.binding", bc.code + ": " + bc.message);

    // The archived verdict (named by the binding) and the fresh one from accept.py on this build.
    const std::string verdictPath = it["verdict"].isString() ? resolve(plan.base, it["verdict"])
                                                             : pathToUtf8(pathFromUtf8(bindingPath).parent_path() / "verdict.json");
    auto verdict = readFile(verdictPath);
    std::optional<Json> archivedVerdict;
    if (verdict.ok())
        if (auto v = Json::parse(verdict.value()); v.ok() && sha256Hex(verdict.value()) == binding["verdict"]["sha256"].asString())
            archivedVerdict = v.value();
    Json versions = Json::object();   // MG-3676 amendment 001: the rule version of each verdict
    versions["archived"] = archivedVerdict ? Json(ruleVersionOf(*archivedVerdict)) : Json();
    versions["reproved"] = Json();
    if (!verdict.ok()) {
        addCode(r, "reprove.input_mismatch", verdict.error().message);
    } else if (sha256Hex(verdict.value()) != binding["verdict"]["sha256"].asString()) {
        addCode(r, "reprove.input_mismatch", "the verdict file differs from the verdict sha256 the binding names");
    } else if (!it["reverdict"].isString()) {
        addCode(r, "reprove.not_rescored", "no verdict from accept.py on this build was given (reverdict)");
    } else {
        auto again = readFile(resolve(plan.base, it["reverdict"]));
        auto a = Json::parse(verdict.value());
        if (!again.ok()) {
            addCode(r, "reprove.input_mismatch", again.error().message);
        } else if (auto b = Json::parse(again.value()); !a.ok() || !b.ok()) {
            addCode(r, "reprove.input_mismatch", "a verdict is not JSON");
        } else {
            versions["reproved"] = ruleVersionOf(b.value());
            const auto cmp = compareRecords(a.value(), b.value());
            if (cmp.scoreDiffers()) addCode(r, "reprove.score_differs", "a verdict number differs by more than 1e-12 of its size");
            if (cmp.decisionDiffers()) addCode(r, "reprove.decision_differs", "a verdict decision or field differs");
            putDifferences(r, cmp.differences);
            putDrift(r, cmp.drift);
        }
    }

    r["rule_versions"] = versions;

    // Made on one build, scored on another: quarantined until made/scored parity is proved. The proof is accept.py's
    // verdict made on the made build (made_verdict) equal to the archived scored-build verdict (decisions exactly, numbers
    // within 1e-12 of their size, all drift disclosed), with the step's own re-proof clean.
    if (split) {
        Json parity = Json::object();
        std::string state = "not_proved";
        if (!it["made_verdict"].isString()) {
            parity["reason"] = "no verdict from the made build was given (made_verdict)";
        } else if (!archivedVerdict) {
            parity["reason"] = "the archived verdict is missing or not the one bound";
        } else if (auto mv = readFile(resolve(plan.base, it["made_verdict"])); !mv.ok()) {
            parity["reason"] = mv.error().message;
        } else if (auto mj = Json::parse(mv.value()); !mj.ok()) {
            parity["reason"] = "the made-build verdict is not JSON";
        } else {
            parity["made_verdict_sha256"] = sha256Hex(mv.value());
            const auto cmp = compareRecords(mj.value(), *archivedVerdict);
            Json d = Json::object();
            putDifferences(d, cmp.differences);
            putDrift(d, cmp.drift);
            parity["differences"] = d["differences"];
            parity["drift"] = d["drift"];
            if (!cmp.differences.empty()) {
                state = "failed";
                parity["reason"] = "the made-build verdict differs from the scored-build verdict";
            } else if (hasCodes(r)) {
                parity["reason"] = "the step's own re-proof is not clean";
            } else {
                state = "proved";
            }
        }
        parity["state"] = state;
        r["parity"] = parity;
        if (state != "proved")
            addCode(r, "reprove.build_split", "made on " + made["id"].asString() + ", scored on " + scored["id"].asString() + "; parity " + state);
        Json sp = Json::object();
        sp["item"] = id;
        sp["made"] = made;
        sp["scored"] = scored;
        sp["parity"] = state;
        splits.push(sp);
    }
    results.push(r);
}

// ---------------- amendment 001: re-export of credited V2 sheets ----------------

// One event of a Standard MIDI file: its track, absolute tick and full status and data bytes (running status written in
// full). The end-of-track marker is left out.
struct SmfEvent {
    int track = 0;
    std::uint64_t tick = 0;
    std::string bytes;
};
struct SmfListing {
    bool ok = false;
    std::vector<std::vector<SmfEvent>> tracks;
};

// Reads only inside each track's declared length; a malformed file gives ok=false ("unparsed").
SmfListing listSmf(const std::string& b) {
    SmfListing out;
    auto u = [&](std::size_t i) { return static_cast<unsigned char>(b[i]); };
    auto be32 = [&](std::size_t i) {
        return (std::size_t(u(i)) << 24) | (std::size_t(u(i + 1)) << 16) | (std::size_t(u(i + 2)) << 8) | std::size_t(u(i + 3));
    };
    if (b.size() < 14 || b.compare(0, 4, "MThd") != 0) return out;
    const std::size_t headerLen = be32(4);
    if (headerLen < 6 || 8 + headerLen > b.size()) return out;
    const std::size_t declared = (std::size_t(u(10)) << 8) | u(11);
    std::size_t pos = 8 + headerLen;
    for (std::size_t t = 0; t < declared; ++t) {
        if (pos + 8 > b.size() || b.compare(pos, 4, "MTrk") != 0) return out;
        const std::size_t len = be32(pos + 4), start = pos + 8, end = start + len;
        if (end > b.size() || end < start) return out;
        std::vector<SmfEvent> events;
        std::size_t i = start;
        std::uint64_t tick = 0;
        unsigned char running = 0;
        auto varint = [&](std::uint64_t& v) {
            v = 0;
            for (int n = 0; n < 4; ++n) {
                if (i >= end) return false;
                const unsigned char c = u(i++);
                v = (v << 7) | (c & 0x7f);
                if (!(c & 0x80)) return true;
            }
            return false;
        };
        bool ended = false;
        while (i < end && !ended) {
            std::uint64_t delta = 0;
            if (!varint(delta) || i >= end) return out;
            tick += delta;
            unsigned char status = u(i);
            std::string bytes;
            if (status == 0xff) {
                if (i + 2 > end) return out;
                const unsigned char type = u(i + 1);
                const std::size_t from = i;
                i += 2;
                std::uint64_t n = 0;
                if (!varint(n) || n > end - i) return out;
                i += static_cast<std::size_t>(n);
                if (type == 0x2f) {
                    ended = true;
                    continue;
                }
                bytes = b.substr(from, i - from);
                running = 0;
            } else if (status == 0xf0 || status == 0xf7) {
                const std::size_t from = i++;
                std::uint64_t n = 0;
                if (!varint(n) || n > end - i) return out;
                i += static_cast<std::size_t>(n);
                bytes = b.substr(from, i - from);
                running = 0;
            } else {
                if (status & 0x80) {
                    running = status;
                    ++i;
                } else if (running == 0) {
                    return out;
                }
                const unsigned char kind = running & 0xf0;
                const std::size_t data = (kind == 0xc0 || kind == 0xd0) ? 1 : 2;
                if (i + data > end) return out;
                bytes = std::string(1, static_cast<char>(running)) + b.substr(i, data);
                i += data;
            }
            events.push_back({static_cast<int>(t), tick, std::move(bytes)});
        }
        out.tracks.push_back(std::move(events));
        pos = end;
    }
    out.ok = true;
    return out;
}

std::string hexOf(const std::string& bytes) {
    static const char* d = "0123456789abcdef";
    std::string h;
    for (unsigned char c : bytes) {
        h += d[c >> 4];
        h += d[c & 15];
    }
    return h;
}

// All tracks merged by tick, then track, then position in the track; `keep` selects the events compared.
template <typename Keep>
std::vector<SmfEvent> merged(const SmfListing& l, Keep keep) {
    std::vector<SmfEvent> all;
    for (const auto& t : l.tracks)
        for (const auto& e : t)
            if (keep(e)) all.push_back(e);
    std::stable_sort(all.begin(), all.end(), [](const SmfEvent& a, const SmfEvent& b) {
        return a.tick != b.tick ? a.tick < b.tick : a.track < b.track;
    });
    return all;
}

// Differing positions (each extra position of the longer list counts once) and the first difference.
Json compareEvents(const std::vector<SmfEvent>& a, const std::vector<SmfEvent>& b) {
    std::int64_t differing = 0;
    Json first;
    const std::size_t n = std::max(a.size(), b.size());
    for (std::size_t i = 0; i < n; ++i) {
        const SmfEvent* x = i < a.size() ? &a[i] : nullptr;
        const SmfEvent* y = i < b.size() ? &b[i] : nullptr;
        if (x && y && x->track == y->track && x->tick == y->tick && x->bytes == y->bytes) continue;
        ++differing;
        if (first.isNull()) {
            first = Json::object();
            const SmfEvent* e = x ? x : y;
            first["track"] = static_cast<std::int64_t>(e->track);
            first["tick"] = static_cast<std::int64_t>(e->tick);
            first["archived"] = x ? Json(hexOf(x->bytes)) : Json();
            first["reexported"] = y ? Json(hexOf(y->bytes)) : Json();
        }
    }
    Json r = Json::object();
    r["differing"] = differing;
    r["first"] = first;
    return r;
}

bool isControl(const SmfEvent& e) {
    const unsigned char s = static_cast<unsigned char>(e.bytes[0]);
    return s >= 0xa0 && s <= 0xef;  // key pressure, control change, program change, channel pressure, pitch bend
}

// The re-export of one credited V2 sheet with its V1 credit on this build. `bytesOut` receives the re-exported MIDI.
void reproveReexport(const Plan& plan, const Json& it, const Json& reprovedBy, Json& results, std::map<std::string, std::string>& bytesOut) {
    const std::string id = it["id"].asString();
    Json r = newResult(id, "reexport");
    r["purpose"] = it["purpose"].asString("unstated");
    r["credit"] = it["credit"].asString();
    Json builds = Json::object();
    builds["made"] = it["made_build"].isObject() ? build(it["made_build"]["id"].asString("unknown"), it["made_build"]["program_sha256"].asString())
                                                 : build("unknown", "unknown");
    builds["reproved"] = reprovedBy;
    r["builds"] = builds;
    auto chartText = readFile(itemPath(plan.base, it, "chart"), 16u * 1024u * 1024u);
    auto archived = readFile(itemPath(plan.base, it, "midi"));
    if (!chartText.ok() || !archived.ok()) {
        addCode(r, "reprove.input_mismatch", !chartText.ok() ? chartText.error().message : archived.error().message);
        results.push(r);
        return;
    }
    // Amendment 001 (US4, FR-A19): a listed MIDI hash must match before anything is rebuilt.
    if (it["midi_sha256"].isString() && !it["midi_sha256"].asString().empty() &&
        text::asciiLower(it["midi_sha256"].asString()) != sha256Hex(archived.value())) {
        addCode(r, "reprove.harness_hash", "midi: listed " + it["midi_sha256"].asString() + ", file " + sha256Hex(archived.value()));
        results.push(r);
        return;
    }
    chart::ExpandOptions eo;
    eo.credit = it["credit"].asString();
    std::string rebuilt, why;
    auto compiled = chart::compileChart(chartText.value(), *chart::dialectFromName(it["dialect"].asString()), eo);
    if (!compiled.ok()) {
        why = compiled.error().code + ": " + compiled.error().message;
    } else {
        for (const auto& p : compiled.value().doc.problems)
            if (p.severity == chart::Severity::Error) {
                why = p.text();
                break;
            }
        if (why.empty() && compiled.value().smf.empty()) why = "the chart makes no sounding notes";
        if (why.empty()) rebuilt.assign(compiled.value().smf.begin(), compiled.value().smf.end());
    }
    Json x = Json::object();
    x["archived_sha256"] = sha256Hex(archived.value());
    x["reexported_sha256"] = rebuilt.empty() ? Json() : Json(sha256Hex(rebuilt));
    x["bytes_equal"] = !rebuilt.empty() && rebuilt == archived.value();
    x["file"] = rebuilt.empty() ? Json() : Json("reexport/" + id + ".mid");
    if (rebuilt.empty()) x["why"] = why;
    const SmfListing la = listSmf(archived.value()), lb = rebuilt.empty() ? SmfListing{} : listSmf(rebuilt);
    Json tracks = Json::object();
    tracks["archived"] = la.ok ? Json(static_cast<std::int64_t>(la.tracks.size())) : Json();
    tracks["reexported"] = lb.ok ? Json(static_cast<std::int64_t>(lb.tracks.size())) : Json();
    x["tracks"] = tracks;
    if (la.ok && lb.ok) {
        auto conductor = [](const SmfListing& l, bool withText) {
            std::vector<std::pair<std::uint64_t, std::string>> c;
            if (!l.tracks.empty())
                for (const auto& e : l.tracks[0])
                    if (withText || !(e.bytes.size() > 1 && static_cast<unsigned char>(e.bytes[0]) == 0xff && e.bytes[1] == 0x01))
                        c.emplace_back(e.tick, e.bytes);
            return c;
        };
        x["conductor"] = conductor(la, true) == conductor(lb, true)     ? "equal"
                         : conductor(la, false) == conductor(lb, false) ? "credit only"
                                                                        : "differs";
        x["events"] = compareEvents(merged(la, [](const SmfEvent&) { return true; }), merged(lb, [](const SmfEvent&) { return true; }));
        x["controls"] = compareEvents(merged(la, isControl), merged(lb, isControl));
    } else {
        x["conductor"] = "unparsed";
        x["events"] = "unparsed";
        x["controls"] = "unparsed";
    }
    r["reexport"] = x;
    if (rebuilt.empty())
        addCode(r, "reprove.reexport_differs", "nothing was built from the chart: " + why);
    else if (rebuilt != archived.value())
        addCode(r, "reprove.reexport_differs", "the re-export differs from the archived V2 MIDI");
    if (!rebuilt.empty()) bytesOut[id] = rebuilt;
    results.push(r);
}

// ---------------- amendment 001, lead addition (US4): harness song folders ----------------

Json judgeOf(const ComputedAttempt& c, const std::string& rules) {
    Json j = Json::object();
    j["rules"] = rules;
    j["state"] = c.record["state"];
    std::set<std::string> codes;
    for (const auto& x : c.record["reasons"].asArray()) codes.insert(x.isObject() ? x["code"].asString(x["rule"].asString()) : x.asString());
    Json list = Json::array();
    for (const auto& x : codes) list.push(Json(x));
    j["reasons"] = list;
    j["midi_sha256"] = c.midiSha.empty() ? Json() : Json(c.midiSha);
    return j;
}

void reproveHarness(const Plan& plan, const Json& it, const Json& reprovedBy, Json& results) {
    const std::string id = it["id"].asString();
    Json r = newResult(id, "harness");
    r["purpose"] = it["purpose"].asString("unstated");
    r["arm"] = it["arm"].asString();
    Json builds = Json::object();
    builds["made"] = build("unknown", "unknown");
    builds["reproved"] = reprovedBy;
    r["builds"] = builds;
    struct F {
        const char* name;
        std::string path, listed;
    };
    std::vector<F> files = {{"source", itemPath(plan.base, it, "source"), ""},
                            {"midi", itemPath(plan.base, it, "midi"), it["midi_sha256"].asString()},
                            {"prompt", itemPath(plan.base, it, "prompt"), it["prompt_sha256"].asString()}};
    const fs::path folder = pathFromUtf8(resolve(plan.base, it["folder"]));
    if (!it["source"].isString() || it["source"].asString().empty()) files[0].path = pathToUtf8(folder / "source.txt");
    if (!it["prompt"].isString() || it["prompt"].asString().empty()) files[2].path = pathToUtf8(folder / "prompt.txt");
    // FR-A15: every file exists and every hash is listed, before anything is read or re-judged.
    std::string missing;
    std::error_code ec;
    for (const auto& f : files)
        if (!fs::is_regular_file(pathFromUtf8(f.path), ec)) missing += (missing.empty() ? "" : ", ") + std::string(f.name) + " file " + f.path;
    for (const char* h : {"midi_sha256", "prompt_sha256"})
        if (!it[h].isString() || it[h].asString().empty()) missing += (missing.empty() ? "" : ", ") + std::string(h);
    if (!missing.empty()) {
        addCode(r, "reprove.harness_missing", "missing: " + missing);
        results.push(r);
        return;
    }
    std::map<std::string, std::string> bytes;
    Json hf = Json::object();
    std::string differs;
    for (const auto& f : files) {
        auto b = readFile(f.path, 64u * 1024u * 1024u);
        if (!b.ok()) {
            addCode(r, "reprove.harness_missing", "cannot read " + f.path);
            results.push(r);
            return;
        }
        const std::string sha = sha256Hex(b.value());
        Json e = Json::object();
        e["path"] = f.path;
        e["sha256"] = sha;
        hf[f.name] = e;
        if (!f.listed.empty() && text::asciiLower(f.listed) != sha)
            differs += (differs.empty() ? "" : "; ") + std::string(f.name) + ": listed " + f.listed + ", file " + sha;
        bytes[f.name] = b.value();
    }
    r["harness_files"] = hf;
    r["archived_midi_sha256"] = hf["midi"]["sha256"];
    if (!differs.empty()) {
        addCode(r, "reprove.harness_hash", differs);
        results.push(r);
        return;
    }
    // FR-A16: the same in-memory post-step computation as a factory record's re-proof, under both rule sets.
    // MG-4253: these songs were judged when a drum row had to have whole bars; today's judgement fills such a row.
    auto judgeUnder = [&](const std::string& rules, bool wholeDrumRows) -> Result<Json> {
        PostOptions o;
        o.dialect = *chart::dialectFromName(it["dialect"].asString());
        o.kind = "first";
        o.rules = rules;
        o.credit = it["credit"].asString("MG Chart");
        o.number = it["number"].asString(id);
        o.joinedReply = false;
        o.wholeDrumRows = wholeDrumRows;
        auto c = computeAttempt(o, bytes["source"], 1, std::nullopt, o.number);
        if (!c.ok()) return c.error();
        return judgeOf(c.value(), rules);
    };
    const std::string archivedRules = it["archived_rules"].asString("judge-400"), currentRules = it["current_rules"].asString("judge-strict");
    auto aj = judgeUnder(archivedRules, true);
    auto cj = aj.ok() ? judgeUnder(currentRules, false) : aj;
    if (!aj.ok() || !cj.ok()) {
        const auto& e = !aj.ok() ? aj.error() : cj.error();
        addCode(r, "reprove.input_mismatch", e.code + ": " + e.message);
        results.push(r);
        return;
    }
    r["archived_judge"] = aj.value();
    r["current_judge"] = cj.value();
    r["rule_change"] = aj.value()["state"].asString() != cj.value()["state"].asString() ||
                       aj.value()["reasons"].dump() != cj.value()["reasons"].dump();
    // FR-A17: the archived-rules MIDI is the archived MIDI; a listed archived judgement agrees.
    if (aj.value()["midi_sha256"].asString() != hf["midi"]["sha256"].asString())
        addCode(r, "reprove.midi_differs", "archived " + hf["midi"]["sha256"].asString() + ", re-judged " +
                                              (aj.value()["midi_sha256"].isString() ? aj.value()["midi_sha256"].asString() : std::string("none built")));
    if (it["archived"].isObject()) {
        Json diffs = Json::array();
        auto diff = [&](const char* field, const Json& a, const Json& b) {
            Json d = Json::object();
            d["path"] = std::string("/") + field;
            d["archived"] = a;
            d["reproved"] = b;
            diffs.push(d);
        };
        if (it["archived"]["state"].asString() != aj.value()["state"].asString()) diff("state", it["archived"]["state"], aj.value()["state"]);
        std::set<std::string> listed;
        if (it["archived"]["reasons"].isArray())
            for (const auto& x : it["archived"]["reasons"].asArray()) listed.insert(x.asString());
        Json listedJson = Json::array();
        for (const auto& x : listed) listedJson.push(Json(x));
        if (listedJson.dump() != aj.value()["reasons"].dump()) diff("reasons", listedJson, aj.value()["reasons"]);
        if (diffs.size() > 0) {
            addCode(r, "reprove.decision_differs", "the listed archived judgement differs from the archived-rules re-judge");
            r["differences"] = diffs;
        }
    }
    results.push(r);
}

// A census row with nothing to re-prove: always quarantined with its reason; no file is read.
void reproveRecord(const Json& it, const Json& reprovedBy, Json& results) {
    Json r = newResult(it["id"].asString(), "record");
    r["purpose"] = it["purpose"].asString("unstated");
    r["reason"] = it["reason"].asString();
    Json builds = Json::object();
    builds["reproved"] = reprovedBy;
    r["builds"] = builds;
    addCode(r, "reprove.not_reprovable", it["reason"].asString());
    results.push(r);
}

// One census.tsv value: tabs and line breaks become spaces; empty reads "-".
std::string tsvValue(std::string v) {
    for (char& c : v)
        if (c == '\t' || c == '\r' || c == '\n') c = ' ';
    return v.empty() ? std::string("-") : v;
}

std::string censusTsv(const Json& results) {
    std::string out = "item\tkind\tlabels\tstate\tcodes\tmade\tscored\treproved\thistorical_maker\thistorical_scorer\tpurpose\n";
    auto join = [](const Json& list, const char* field) {
        std::string s;
        for (const auto& x : list.asArray()) {
            if (!s.empty()) s += ",";
            s += field ? x[field].asString() : x.asString();
        }
        return s;
    };
    for (const auto& r : results.asArray()) {
        std::string item = r["item"].asString();
        if (r.contains("attempt")) item += " attempt " + std::to_string(r["attempt"].asInt());
        const Json& b = r["builds"];
        const std::string cols[] = {item, r["kind"].asString(), join(r["census"], nullptr), r["state"].asString(), join(r["codes"], "code"),
                                    b["made"]["id"].asString(), b["scored"]["id"].asString(), b["reproved"]["id"].asString(),
                                    r["historical"]["maker"].asString(), r["historical"]["scorer"].asString(), r["purpose"].asString()};
        std::string line;
        for (const auto& c : cols) line += (line.empty() ? "" : "\t") + tsvValue(c);
        out += line + "\n";
    }
    return out;
}

// Writes one file of the new report folder through a temporary name.
Status placeReportFile(const fs::path& dest, const std::string& text) {
    std::error_code ec;
    fs::create_directories(dest.parent_path(), ec);
    const fs::path tmp = dest.parent_path() / (dest.filename().string() + ".tmp");
    {
        std::ofstream f(tmp, std::ios::binary | std::ios::trunc);
        if (!f) return Status::fail("factory.io", "cannot create " + pathToUtf8(tmp));
        f.write(text.data(), static_cast<std::streamsize>(text.size()));
        f.flush();
        if (!f) return Status::fail("factory.io", "cannot write " + pathToUtf8(tmp));
    }
    auto st = platform::placeNewFile(tmp, dest);
    if (!st.ok() && st.error().code != "io.folder_flush") {
        fs::remove(tmp, ec);
        return Status::fail("factory.io", "cannot place " + pathToUtf8(dest) + ": " + st.error().message);
    }
    return okStatus();
}

// True when `inner` is `outer` or lies inside it.
bool inside(const fs::path& inner, const fs::path& outer) {
    std::error_code ec;
    const fs::path a = fs::weakly_canonical(inner, ec), b = fs::weakly_canonical(outer, ec);
    auto ia = a.begin();
    for (auto ib = b.begin(); ib != b.end(); ++ib, ++ia) {
        if (ib->empty()) continue;
        if (ia == a.end() || *ia != *ib) return false;
    }
    return true;
}

}  // namespace

std::string ruleVersionOf(const Json& verdict) {
    const Json& rules = verdict["rule_hashes"]["rules"];
    if (!rules.isArray()) return "none";
    std::string main, chain;
    for (const auto& rule : rules.asArray()) {
        if (rule["id"].asString() == "128-142") main = rule["code_sha256"].asString();
        if (rule["id"].asString() == "chain_revoked") chain = rule["code_sha256"].asString();
    }
    for (const auto& v : kRuleVersions)
        if (main == v.rule128to142 && (v.chainRevoked == nullptr || chain == v.chainRevoked)) return v.name;
    return "unknown";
}

Comparison compareRecords(const Json& archived, const Json& reproved, double tolerance) {
    Comparison c;
    walk("", archived, reproved, tolerance, c);
    return c;
}

std::string olderLaneRulesNote(const Json& post, const Comparison& cmp) {
    if (!post["sound"]["keymap_sha256"].isString() || post["sound"].contains("lane_rules")) return {};
    if (std::none_of(cmp.differences.begin(), cmp.differences.end(), [](const Difference& d) { return d.path.rfind("/sound", 0) == 0; })) return {};
    return "this song was checked before MG-4847, which finds a lane in the key map by its name, code or number and no longer by words; a different sound result can come from that alone";
}

Result<ReproveResult> reprove(const ReproveOptions& o) {
    using R = Result<ReproveResult>;
    if (o.plan.empty() || o.out.empty()) return R::fail("factory.usage", "factory reprove needs --plan FILE and --out DIR");
    if (auto g = guardPath(o.out); !g.ok()) return g.error();
    auto plan = readPlan(o.plan);
    if (!plan.ok()) return plan.error();
    const fs::path out = pathFromUtf8(o.out);
    std::error_code ec;
    if (fs::exists(out, ec)) return R::fail("factory.usage", o.out + " exists; the report goes into a new folder");
    for (const auto& it : plan.value().items)
        if (it["kind"].asString() == "song" && inside(out, pathFromUtf8(resolve(plan.value().base, it["dir"]))))
            return R::fail("factory.usage", "the report folder lies inside the song folder of item " + it["id"].asString());

    Json results = Json::array(), splits = Json::array();
    std::map<std::string, std::string> reexported;  // amendment 001: id -> re-exported MIDI bytes
    std::map<std::string, const Json*> byId;
    for (const auto& it : plan.value().items) byId[it["id"].asString()] = &it;
    for (const auto& it : plan.value().items) {
        const std::string kind = it["kind"].asString();
        if (kind == "song") reproveSong(plan.value(), it, o.reprovedBy, results, splits);
        else if (kind == "step") reproveStep(plan.value(), it, o.reprovedBy, results, splits);
        else if (kind == "reexport") reproveReexport(plan.value(), it, o.reprovedBy, results, reexported);
        else if (kind == "harness") reproveHarness(plan.value(), it, o.reprovedBy, results);
        else reproveRecord(it, o.reprovedBy, results);
    }
    ReproveResult rr;
    Json finalResults = Json::array();
    Json census = Json::object();
    std::int64_t reexports = 0, reexportsDiffer = 0, records = 0, harness = 0;
    for (const auto& r0 : results.asArray()) {
        Json r = r0;
        r["state"] = hasCodes(r) ? "quarantined" : "reproved";
        if (hasCodes(r)) ++rr.quarantined;
        else ++rr.reproved;
        // Amendment 001: census labels and historical maker/scorer, verbatim from the plan item.
        const Json& item = *byId.at(r["item"].asString());
        r["census"] = item["census"].isArray() ? item["census"] : Json::array();
        Json hist = Json::object();
        hist["maker"] = item["historical"]["maker"].isString() ? item["historical"]["maker"] : Json();
        hist["scorer"] = item["historical"]["scorer"].isString() ? item["historical"]["scorer"] : Json();
        r["historical"] = hist;
        for (const auto& l : r["census"].asArray()) {
            Json& c = census[l.asString()];
            if (!c.isObject()) c = Json::parse(R"({"items":0,"reproved":0,"quarantined":0})").value();
            c["items"] = c["items"].asInt() + 1;
            const char* side = hasCodes(r) ? "quarantined" : "reproved";
            c[side] = c[side].asInt() + 1;
        }
        if (r["kind"].asString() == "reexport") {
            ++reexports;
            if (hasCodes(r)) ++reexportsDiffer;
        }
        if (r["kind"].asString() == "record") ++records;
        if (r["kind"].asString() == "harness") ++harness;
        finalResults.push(r);
    }
    rr.splits = static_cast<int>(splits.size());
    Json report = Json::object();
    report["schema"] = kReproveSchema;
    report["plan_sha256"] = plan.value().sha256;
    report["reproved_by"] = o.reprovedBy;
    report["tolerance"] = kReproveTolerance;
    report["purpose_changed"] = false;
    report["results"] = finalResults;
    report["build_splits"] = splits;
    Json totals = Json::object();
    totals["results"] = static_cast<std::int64_t>(finalResults.size());
    totals["reproved"] = static_cast<std::int64_t>(rr.reproved);
    totals["quarantined"] = static_cast<std::int64_t>(rr.quarantined);
    totals["build_splits"] = static_cast<std::int64_t>(rr.splits);
    totals["reexports"] = reexports;
    totals["reexports_differ"] = reexportsDiffer;
    totals["records"] = records;
    totals["harness"] = harness;
    report["totals"] = totals;
    report["census"] = census;
    report["census_file"] = kReproveCensusFile;
    // MG-3676 amendment 001: step results per rule version, archived and reproved apart (songs carry no verdict).
    Json perVersion = Json::object();
    for (const char* side : {"archived", "reproved"}) {
        Json counts = Json::object();
        for (const auto& r : finalResults.asArray()) {
            const Json& v = r["rule_versions"][side];
            if (!v.isString()) continue;
            counts[v.asString()] = counts[v.asString()].asInt(0) + 1;
        }
        perVersion[side] = counts;
    }
    report["rule_versions"] = perVersion;
    rr.report = report;

    // Write once: a new folder, a temporary name, then the final name.
    if (!fs::create_directories(out, ec) || ec) return R::fail("factory.io", "cannot create " + o.out);
    // Amendment 001: the re-exports and census.tsv first, so reprove.json never exists without them.
    for (const auto& [id, bytes] : reexported)
        if (auto st = placeReportFile(out / "reexport" / (id + ".mid"), bytes); !st.ok()) return st.error();
    if (auto st = placeReportFile(out / kReproveCensusFile, censusTsv(finalResults)); !st.ok()) return st.error();
    const std::string text = report.dump(1) + "\n";
    const fs::path tmp = out / (std::string(kReproveFile) + ".tmp");
    {
        std::ofstream f(tmp, std::ios::binary | std::ios::trunc);
        if (!f) return R::fail("factory.io", "cannot create " + pathToUtf8(tmp));
        f.write(text.data(), static_cast<std::streamsize>(text.size()));
        f.flush();
        if (!f) return R::fail("factory.io", "cannot write " + pathToUtf8(tmp));
    }
    auto st = platform::placeNewFile(tmp, out / kReproveFile);
    if (!st.ok() && st.error().code != "io.folder_flush") {
        fs::remove(tmp, ec);
        return R::fail("factory.io", "cannot place " + pathToUtf8(out / kReproveFile) + ": " + st.error().message);
    }
    return rr;
}


void addAttemptProvenance(const std::string& attemptDir, const std::string& chartSha, const std::string& midiSha,
                          const std::string& parentChartSha, const std::string& parentProvenance, Json& r) {
    namespace pv = mg::orch::provenance;
    auto load = [](const std::string& path) -> std::optional<Json> {
        auto b = platform::readLimited(pathFromUtf8(path), 4u * 1024u * 1024u);
        if (!b.ok()) return std::nullopt;
        auto j = Json::parse(b.value());
        if (!j.ok() || !j.value().isObject()) return std::nullopt;
        return j.value();
    };
    if (!r["codes"].isArray()) r["codes"] = Json::array();
    auto code = [&](const std::string& c, const std::string& m) {
        Json x = Json::object();
        x["code"] = c;
        x["message"] = m;
        r["codes"].push(x);
    };
    if (!parentChartSha.empty()) {
        std::string why;
        if (parentProvenance.empty()) {
            why = "the item names a parent chart but no parent_provenance record";
        } else if (auto rec = load(parentProvenance); !rec) {
            why = "parent_provenance " + parentProvenance + " cannot be read as a JSON record";
        } else if (auto c = pv::checkRecord(*rec, parentChartSha); !c.ok()) {
            why = c.code + ": " + c.message;
        }
        r["parent_provenance"] = why.empty() ? "ok" : "refused";
        if (!why.empty()) code("reprove.parent_provenance", why);
    }
    const fs::path own = pathFromUtf8(attemptDir) / "provenance.json";
    std::error_code ec;
    if (!fs::exists(own, ec)) {
        r["provenance"] = "absent";
        return;
    }
    auto rec = load(pathToUtf8(own));
    const auto c = rec ? pv::checkRecord(*rec, chartSha, midiSha) : pv::CheckResult{"provenance_changed", "provenance.json is not a JSON record"};
    r["provenance"] = c.code;
    if (!c.ok()) code("reprove.provenance_mismatch", c.code + ": " + c.message);
}

}  // namespace mg::orch::factory
