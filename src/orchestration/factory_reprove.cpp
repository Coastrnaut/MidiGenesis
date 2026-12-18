// MG-3680: re-proof of prototype factory songs and title steps (include/midigenesis/orchestration/factory_reprove.h).
#include "midigenesis/orchestration/factory_reprove.h"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <map>
#include <optional>
#include <set>

#include "midigenesis/analysis/corpus.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/core/project.h"
#include "midigenesis/mgl/chart.h"
#include "midigenesis/mgl/chart_check.h"
#include "midigenesis/orchestration/factory_post.h"

namespace mg::orch::factory {

namespace fs = std::filesystem;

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
    if (!doc["items"].isArray() || doc["items"].size() == 0) return R::fail("factory.usage", "the plan needs a non-empty items list");
    if (doc["items"].size() > kReproveMaxItems) return R::fail("factory.usage", "the plan has more than 10000 items");
    Plan plan;
    plan.sha256 = sha256Hex(bytes.value());
    plan.base = pathFromUtf8(path).parent_path();
    std::set<std::string> ids;
    for (const auto& it : doc["items"].asArray()) {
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
            const bool safe = id.size() <= 128 && id != "." && id != ".." &&
                              std::all_of(id.begin(), id.end(), [](char c) {
                                  return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '.' || c == '_' || c == '-';
                              });
            if (!safe) return R::fail("factory.usage", "item " + id + ": a reexport id is letters, digits, '.', '_' or '-' (at most 128, not . or ..)");
            if (it.contains("made_build") && !it["made_build"].isObject())
                return R::fail("factory.usage", "item " + id + ": made_build is {id, program_sha256}");
        } else if (kind == "record") {  // amendment 001
            if (auto st = need("reason"); !st.ok()) return st.error();
        } else {
            return R::fail("factory.usage", "item " + id + ": kind must be song, step, reexport or record");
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
        for (const char* f : {"dir", "chart", "midi", "binding", "verdict", "reverdict", "parent_chart", "coverage", "keymap"})
            if (auto g = guardPath(resolve(plan.base, it[f])); !g.ok()) return g.error();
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
    std::optional<Json> scored;
    if (it["scored_build"].isObject()) scored = build(it["scored_build"]["id"].asString(), it["scored_build"]["program_sha256"].asString());
    auto base = [&](int attempt) {
        Json r = newResult(id, "song");
        if (attempt > 0) r["attempt"] = attempt;
        r["purpose"] = purpose;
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
        o.requireSound = it["require_sound"].asBool(false);
        o.joinedReply = post["joined_reply"].asBool(false);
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
        results.push(r);
    }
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
    for (const auto& it : plan.value().items) {
        if (it["kind"].asString() == "song") reproveSong(plan.value(), it, o.reprovedBy, results, splits);
        else reproveStep(plan.value(), it, o.reprovedBy, results, splits);
    }
    ReproveResult rr;
    Json finalResults = Json::array();
    for (const auto& r0 : results.asArray()) {
        Json r = r0;
        r["state"] = hasCodes(r) ? "quarantined" : "reproved";
        if (hasCodes(r)) ++rr.quarantined;
        else ++rr.reproved;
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
    report["totals"] = totals;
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

}  // namespace mg::orch::factory
