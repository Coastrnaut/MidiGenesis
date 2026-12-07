// MG-927: see include/midigenesis/analysis/critique_set.h. Every step mirrors scripts/experiments/validity.py (MG-701)
// line for line, including the order of random draws, so the committed set regenerates byte for byte.
#include "midigenesis/analysis/critique_set.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <set>
#include <tuple>
#include <utility>

#include "midigenesis/analysis/py_json.h"
#include "midigenesis/core/project.h"
#include "midigenesis/core/random.h"

namespace mg::analysis::critiqueset {

namespace {

using pyjson::dumps;
using pyjson::repr;
using pyjson::str;

const char* const kOrdinals[] = {"first", "second", "third", "fourth", "fifth", "sixth"};

struct NumberFormat {
    int decimals;
    double scale;
    double precision;
    bool percent;
};

bool numberFormat(const std::string& fmt, NumberFormat& out) {
    if (fmt == "dec2") out = {2, 1, 0.005, false};
    else if (fmt == "dec3") out = {3, 1, 0.0005, false};
    else if (fmt == "pct0") out = {0, 100, 0.005, true};
    else if (fmt == "pct1") out = {1, 100, 0.0005, true};
    else return false;
    return true;
}

const std::map<std::string, std::string>& builtFrom() {
    static const std::map<std::string, std::string> m = {
        {"true_precision", "a metric or located fact, number within its stated precision, true section"},
        {"altered_number", "a metric fact, number moved by at least max(0.1, 25%) beyond its precision"},
        {"wrong_bar", "a located fact stated at another section or bar span of the same song"},
        {"wrong_direction", "a direction fact (value against the set median) stated the other way"},
        {"invented_metric", "a section of the song; a metric name that is no registry id and no alias"},
        {"taste_advice", "a section of the song; taste or advice that no measurement can check"}};
    return m;
}

std::string flip(const std::string& d) { return d == "above" ? "below" : d == "below" ? "above" : d; }

std::string lower(std::string s) {
    for (auto& c : s)
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    return s;
}

bool isSpace(char c) { return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\f' || c == '\v'; }

std::vector<std::string> splitWs(const std::string& s) {
    std::vector<std::string> out;
    std::string cur;
    for (char c : s) {
        if (isSpace(c)) {
            if (!cur.empty()) out.push_back(cur);
            cur.clear();
        } else {
            cur.push_back(c);
        }
    }
    if (!cur.empty()) out.push_back(cur);
    return out;
}

bool allDigits(const std::string& s) {
    if (s.empty()) return false;
    for (char c : s)
        if (c < '0' || c > '9') return false;
    return true;
}

std::string locPhrase(const Json& sec, const std::string& form) {
    if (form == "name") return "in " + sec["name"].asString();
    if (form == "bars") return "in bars " + std::to_string(sec["start_bar"].asInt()) + "-" + std::to_string(sec["end_bar"].asInt());
    const auto words = splitWs(sec["label"].asString());
    if (words.size() == 2 && allDigits(words[1]) && words[1].size() < 4) {
        const int n = std::stoi(words[1]);
        if (n >= 1 && n <= 6) return std::string("in the ") + kOrdinals[n - 1] + " " + lower(words[0]);
    }
    return "in the " + lower(sec["label"].asString());
}

double num(const Json& v) { return v.asDouble(); }

struct Fail {
    std::string code, message;
};

// The template's pattern with its slots filled (str.format with named fields), spaces collapsed, stripped and the
// first letter capitalised unless the first word is an id (holds '.' before its last character or a '-').
std::string fillPattern(const std::string& pattern, const std::map<std::string, std::string>& slots, Fail& fail) {
    static const std::set<std::string> known = {"song", "metric", "value", "loc", "dir", "dir2", "hedge"};
    std::string text;
    for (std::size_t i = 0; i < pattern.size(); ++i) {
        if (pattern[i] == '{') {
            const auto close = pattern.find('}', i);
            const std::string name = close == std::string::npos ? std::string() : pattern.substr(i + 1, close - i - 1);
            if (!known.count(name)) {
                fail = {"critique_set.generate", "template pattern has an unknown slot '" + name + "'"};
                return {};
            }
            auto it = slots.find(name);
            if (it != slots.end()) text += it->second;
            i = close;
        } else {
            text.push_back(pattern[i]);
        }
    }
    std::string col;
    for (char c : text) {
        if (c == ' ' && !col.empty() && col.back() == ' ') continue;
        col.push_back(c);
    }
    std::size_t a = 0, b = col.size();
    while (a < b && isSpace(col[a])) ++a;
    while (b > a && isSpace(col[b - 1])) --b;
    col = col.substr(a, b - a);
    const std::string first = col.substr(0, col.find(' '));
    const bool keep = (first.size() > 1 && first.substr(0, first.size() - 1).find('.') != std::string::npos) ||
                      first.find('-') != std::string::npos;
    if (!keep && !col.empty() && col[0] >= 'a' && col[0] <= 'z') col[0] = static_cast<char>(col[0] - 'a' + 'A');
    return col;
}

struct Generator {
    const Json& facts;
    const Json& tpl;
    RandomStream rng{kSeed};
    std::map<std::string, std::vector<std::pair<std::string, const Json*>>> pools;  // kind -> (song, fact)
    std::map<std::string, const JsonArray*> secs;                                    // song -> sections (sorted keys)

    std::uint64_t below(std::size_t n) { return rng.below(static_cast<std::uint64_t>(n)); }
    template <class T>
    const T& pick(const std::vector<T>& v) { return v[static_cast<std::size_t>(below(v.size()))]; }
    const Json& pickJ(const JsonArray& v) { return v[static_cast<std::size_t>(below(v.size()))]; }

    Json one(const std::string& cls, const Json& t, Fail& fail) {
        std::map<std::string, std::string> slots;
        slots["hedge"] = pickJ(tpl["hedges"].asArray()).asString();
        JsonArray forms;
        std::vector<std::string> fs;
        for (const auto& f : t["forms"].asArray()) fs.push_back(f.asString());
        std::sort(fs.begin(), fs.end());
        for (const auto& f : fs) forms.push_back(f);
        Json rec = Json::object();
        rec["class"] = cls;
        rec["label"] = tpl["labels"][cls];
        rec["template"] = t["id"];
        rec["forms"] = Json(forms);
        rec["stated"] = Json();
        rec["stated_section"] = Json();
        rec["stated_direction"] = Json();
        rec["stated_metric"] = Json();
        const std::string kind = t["kind"].asString();
        const bool aliased = std::find(fs.begin(), fs.end(), "alias") != fs.end();
        std::string song;
        const Json* f = nullptr;
        if (pools.count(kind)) {
            const auto& entry = pick(pools[kind]);
            song = entry.first;
            f = entry.second;
            rec["source_fact"] = (*f)["id"];
            rec["stated_metric"] = (*f)["metric"];
            const std::string metric = (*f)["metric"].asString();
            slots["metric"] = aliased ? tpl["aliases"][metric].asString() : metric;
        } else {
            std::vector<std::string> songs;
            for (const auto& [s, _] : secs) songs.push_back(s);
            song = pick(songs);
            const Json& sec = pickJ(*secs[song]);
            rec["source_fact"] = sec["id"];
            rec["stated_section"] = sec["name"];
            if (cls == "invented_metric") {
                const std::string m = pickJ(tpl["invented_metrics"].asArray()).asString();
                rec["stated_metric"] = m;
                slots["metric"] = m;
            }
            static const std::vector<std::string> locForms = {"name", "bars", "plain"};
            slots["loc"] = locPhrase(sec, pick(locForms));
        }
        slots["song"] = song;
        rec["song"] = song;
        if (kind == "located") {
            const std::string at = (*f)["section"].asString();
            JsonArray others;
            const Json* same = nullptr;
            for (const auto& s : *secs[song]) {
                if (s["name"].asString() != at) others.push_back(s);
                else if (!same) same = &s;
            }
            Json sec;
            if (cls == "true_precision") {
                if (!same) {
                    fail = {"critique_set.generate", "located fact " + (*f)["id"].asString() + " names an unknown section"};
                    return {};
                }
                sec = *same;
            } else {
                if (others.empty()) {
                    fail = {"critique_set.generate", "song " + song + " has no other section"};
                    return {};
                }
                sec = pickJ(others);
            }
            rec["stated_section"] = sec["name"];
            static const std::vector<std::string> locForms = {"name", "bars", "plain"};
            slots["loc"] = locPhrase(sec, pick(locForms));
        }
        if (kind == "direction") {
            const std::string d = (*f)["direction"].asString();
            const std::string claim = cls == "true_precision" ? d : flip(d);
            rec["stated_direction"] = claim;
            slots["dir"] = claim;
            slots["dir2"] = flip(claim);
        }
        const std::string number = t["number"].asString();
        if (number != "none") {
            NumberFormat nf;
            if (!numberFormat(number, nf)) {
                fail = {"critique_set.generate", "template " + t["id"].asString() + " has an unknown number format " + number};
                return {};
            }
            double value = 0.0;
            if (cls == "invented_metric") {
                value = static_cast<double>(rng.below(1000)) / 1000.0;
            } else {
                value = num((*f)["value"]);
                if (cls == "altered_number") {
                    const double base = 0.25 * std::fabs(value);
                    const double d = (base > 0.1 ? base : 0.1) * (1 + static_cast<double>(rng.below(3)) * 0.5);
                    value = value + d <= 1 ? value + d : value - d;
                }
            }
            std::string text = pyjson::fixed(value * nf.scale, nf.decimals);
            double parsed = 0.0;
            {
                const Json p = Json::parse(text).ok() ? Json::parse(text).value() : Json(0.0);
                parsed = p.asDouble();
            }
            if (nf.percent) text += "%";
            slots["value"] = text;
            Json st = Json::object();
            st["number"] = pyjson::round(parsed / nf.scale, 6);
            st["precision"] = nf.precision;
            st["text"] = text;
            rec["stated"] = st;
        }
        const std::string out = fillPattern(t["pattern"].asString(), slots, fail);
        if (!fail.code.empty()) return {};
        rec["text"] = out;
        return rec;
    }
};

Json countsOf(const std::vector<Json>& stmts) {
    std::map<std::string, std::int64_t> byLabel, byClass;
    for (const auto& s : stmts) {
        ++byLabel[str(s["label"])];
        ++byClass[str(s["class"])];
    }
    Json c = Json::object(), l = Json::object(), k = Json::object();
    for (const auto& [n, v] : byLabel) l[n] = Json(v);
    for (const auto& [n, v] : byClass) k[n] = Json(v);
    c["by_label"] = l;
    c["by_class"] = k;
    return c;
}

std::string readmeText(const std::vector<Json>& stmts, const Json& tpl, const std::vector<std::string>& labelOrder) {
    const Json c = countsOf(stmts);
    std::string rows;
    for (const auto& k : labelOrder) {
        const auto it = builtFrom().find(k);
        rows += "| `" + k + "` | " + tpl["labels"][k].asString() + " | " + std::to_string(c["by_class"][k].asInt(0)) + " | " +
                (it == builtFrom().end() ? std::string() : it->second) + " |\n";
    }
    std::string labels;
    for (const auto& [k, v] : c["by_label"].asObject()) {
        if (!labels.empty()) labels += ", ";
        labels += k + " " + std::to_string(v.asInt());
    }
    std::string s;
    s += "# R6-211 critique validation set (MG-701)\n\n";
    s += "Labelled critique statements about the 24 R6-004 songs, for validating the critique checker in E48 (stage 1).\n";
    s += "Every label comes from how the statement was built (its class), never from a checker. The set, its facts and\n";
    s += "the template list were frozen with [manifest.json](manifest.json) before any checker code existed. Generated by\n";
    s += "`python -I scripts/experiments/validity.py critique write`; do not edit by hand.\n\n";
    s += "## Classes\n\n| Class | Label | Statements | Built from |\n|---|---|---|---|\n" + rows + "\n";
    s += "Labels: " + labels + " (total " + std::to_string(stmts.size()) + ").\n\n";
    s += "Surface forms: sentence order, number format (2 or 3 decimals, whole or one-decimal percent), metric alias,\n";
    s += "locator phrasing (section name, bar span, ordinal) and hedges; each record lists its form tags. Records are\n";
    s += "shuffled, so the position of a statement says nothing about its class.\n\n";
    s += "## Files\n\n";
    s += "- `facts.json`: measured facts (registry metrics from `studio analyze --all`, located facts from the song.*\n";
    s += "  explanations that name a section, section spans from the R6-004 plans, direction against the set median),\n";
    s += "  captured once with the binary's `--version --json`.\n";
    s += "- `statements.jsonl`: one statement per line (id, song, text, class, label, forms, template, source_fact,\n";
    s += "  stated number with its text and precision, stated section, stated direction, stated metric).\n";
    s += "- `scripts/experiments/critique_templates.json`: the frozen template list.\n";
    s += "- `manifest.json`: sha256 and size of the four files above, the counts and the set hash.\n\n";
    s += "## Loading rule for checker features (R6-158, R6-210)\n\n";
    s += "1. Read `manifest.json` and recompute the sha256 of every listed file; refuse on any mismatch.\n";
    s += "2. Then read `statements.jsonl` and `facts.json`. Never write here and never regenerate from checker code.\n";
    s += "3. Score against `label`; `stated` holds the number and the precision the text states.\n\n";
    s += "## Limits\n\n";
    s += "Template statements are cleaner than free model prose, so E48 also measures the splitter's recall on real\n";
    s += "stored critiques (R6-158) and describes stored critiques only. The facts are frozen from one capture build; a\n";
    s += "later metric change does not change this set. English only; offline; no model; 0 USD.\n\n";
    s += "Check: `python -I scripts/experiments/validity.py critique test` (CTest `governance.r6_critique_validation_set`).\n";
    return s;
}

Result<Json> parseDoc(std::string_view bytes, const std::string& what) {
    auto j = Json::parse(bytes);
    if (!j.ok()) return Result<Json>::fail("critique_set.parse", what + " is not valid JSON: " + j.error().message);
    if (!j.value().isObject()) return Result<Json>::fail("critique_set.parse", what + " is not a JSON object");
    return j.value();
}

Result<std::vector<Json>> generate(const Json& facts, const Json& tpl) {
    using R = Result<std::vector<Json>>;
    if (!facts["songs"].isArray() || !tpl["templates"].isArray() || !tpl["labels"].isObject() || !tpl["counts"].isObject() ||
        !tpl["hedges"].isArray() || !tpl["aliases"].isObject())
        return R::fail("critique_set.parse", "facts need 'songs'; the template list needs labels, counts, hedges, aliases and templates");
    Generator g{facts, tpl};
    const Json& aliases = tpl["aliases"];
    g.pools["metric"];
    g.pools["located"];
    g.pools["direction"];
    for (const auto& s : facts["songs"].asArray()) {
        g.secs[s["song"].asString()] = &s["sections"].asArray();
        for (const auto& f : s["facts"].asArray()) {
            const std::string kind = f["kind"].asString();
            if (!aliases.contains(f["metric"].asString()) || !g.pools.count(kind)) continue;
            if (kind == "direction" || (num(f["value"]) >= 0 && num(f["value"]) <= 1)) g.pools[kind].emplace_back(s["song"].asString(), &f);
        }
    }
    for (const char* k : {"metric", "located", "direction"})
        if (g.pools[k].empty()) return R::fail("critique_set.generate", std::string("critique write: no ") + k + " facts");
    std::map<std::pair<std::string, std::string>, std::vector<const Json*>> byClass;
    for (const auto& t : tpl["templates"].asArray()) byClass[{t["class"].asString(), t["kind"].asString()}].push_back(&t);
    const Json& c = tpl["counts"];
    const std::vector<std::tuple<std::string, std::string, std::int64_t>> plan = {
        {"true_precision", "metric", c["true_precision_metric"].asInt()},
        {"true_precision", "located", c["true_precision_located"].asInt()},
        {"altered_number", "metric", c["altered_number"].asInt()},
        {"wrong_bar", "located", c["wrong_bar"].asInt()},
        {"wrong_direction", "direction", c["wrong_direction"].asInt()},
        {"invented_metric", "invented", c["invented_metric"].asInt()},
        {"taste_advice", "section", c["taste_advice"].asInt()}};
    std::vector<Json> out;
    std::set<std::string> seen;
    for (const auto& [cls, kind, n] : plan) {
        const auto& temps = byClass[{cls, kind}];
        if (temps.empty() && n > 0) return R::fail("critique_set.generate", "critique write: no template for " + cls + "/" + kind);
        for (std::int64_t i = 0; i < n; ++i) {
            const Json& t = *temps[static_cast<std::size_t>(i) % temps.size()];
            Json rec;
            bool fresh = false;
            for (int tries = 0; tries < 1000; ++tries) {
                Fail fail;
                rec = g.one(cls, t, fail);
                if (!fail.code.empty()) return R::fail(fail.code, fail.message);
                if (!seen.count(rec["text"].asString())) {
                    fresh = true;
                    break;
                }
            }
            if (!fresh) return R::fail("critique_set.generate", "critique write: cannot draw a new " + cls + " statement from " + t["id"].asString());
            seen.insert(rec["text"].asString());
            out.push_back(std::move(rec));
        }
    }
    for (std::size_t i = out.size() - 1; i > 0 && !out.empty(); --i) {
        const std::size_t j = static_cast<std::size_t>(g.rng.below(static_cast<std::uint64_t>(i + 1)));
        std::swap(out[i], out[j]);
    }
    for (std::size_t i = 0; i < out.size(); ++i) {
        char id[32];  // room for any size_t
        std::snprintf(id, sizeof id, "S-%04zu", i + 1);
        out[i]["id"] = std::string(id);
    }
    return out;
}

std::vector<std::string> splitLines(const std::string& s) {  // bytes.split(b"\n")
    std::vector<std::string> out;
    std::size_t a = 0;
    while (true) {
        const auto b = s.find('\n', a);
        if (b == std::string::npos) {
            out.push_back(s.substr(a));
            return out;
        }
        out.push_back(s.substr(a, b - a));
        a = b + 1;
    }
}

bool contains(const std::string& hay, const std::string& needle) { return hay.find(needle) != std::string::npos; }

std::vector<std::string> statementProblems(const std::vector<Json>& stmts, const Json& factsDoc, const Json& tpl,
                                           const std::vector<std::string>& countOrder) {
    std::vector<std::string> probs;
    std::map<std::string, std::pair<std::string, const Json*>> facts;
    std::map<std::string, std::set<std::string>> secs;
    std::set<std::string> known;  // str() of every fact metric (None for sections), alias ids and alias texts
    for (const auto& s : factsDoc["songs"].asArray()) {
        for (const char* part : {"facts", "sections"})
            for (const auto& f : s[part].asArray()) {
                facts[f["id"].asString()] = {s["song"].asString(), &f};
                known.insert(str(f["metric"]));
            }
        for (const auto& x : s["sections"].asArray()) secs[s["song"].asString()].insert(x["name"].asString());
    }
    for (const auto& [k, v] : tpl["aliases"].asObject()) {
        known.insert(k);
        known.insert(v.asString());
    }
    std::vector<std::pair<std::string, std::int64_t>> want;
    std::int64_t tp = 0;
    for (const auto& k : countOrder) {
        if (k.rfind("true_precision", 0) == 0) continue;
        want.emplace_back(k, tpl["counts"][k].asInt());
    }
    tp = tpl["counts"]["true_precision_metric"].asInt() + tpl["counts"]["true_precision_located"].asInt();
    want.emplace_back("true_precision", tp);
    std::int64_t total = 0;
    for (const auto& [_, n] : want) total += n;
    auto wantOf = [&](const std::string& cls) -> std::int64_t {
        for (const auto& [k, n] : want)
            if (k == cls) return n;
        return 0;
    };
    if (static_cast<std::int64_t>(stmts.size()) != total)
        probs.push_back("statement count " + std::to_string(stmts.size()) + " != " + std::to_string(total));
    const Json got = countsOf(stmts)["by_class"];
    for (const auto& [k, n] : want)
        if (got[k].asInt(0) != n)
            probs.push_back("class " + k + " has " + std::to_string(got[k].asInt(0)) + " statements, want " + std::to_string(n));
    for (const char* key : {"id", "text"}) {
        std::map<std::string, int> cnt;
        for (const auto& s : stmts) ++cnt[str(s[key])];
        for (const auto& [v, n] : cnt)
            if (n > 1) probs.push_back(std::string("duplicate ") + key + " " + v);
    }
    for (const auto& s : stmts) {
        const std::string sid = s.contains("id") ? str(s["id"]) : std::string("?");
        const std::string cls = str(s["class"]);
        const Json& st = s["stated"];
        const bool stTruthy = st.isObject() && st.size() > 0;
        const std::string text = s["text"].isString() ? s["text"].asString() : std::string();
        if (!s["class"].isString() || !tpl["labels"].contains(cls)) {
            probs.push_back(sid + ": unknown class " + cls);
            continue;
        }
        if (!(s["label"] == tpl["labels"][cls]))
            probs.push_back(sid + ": label " + str(s["label"]) + " disagrees with its construction class " + cls);
        const auto fit = s["source_fact"].isString() ? facts.find(s["source_fact"].asString()) : facts.end();
        if (fit == facts.end()) {
            probs.push_back(sid + ": source fact " + str(s["source_fact"]) + " is not in facts.json");
            continue;
        }
        const std::string song = fit->second.first;
        const Json& f = *fit->second.second;
        if (!(s["song"].isString() && s["song"].asString() == song) || !contains(text, song))
            probs.push_back(sid + ": song " + str(s["song"]) + " does not match its source fact or its text");
        if (stTruthy && !(st["text"].isString() && contains(text, st["text"].asString())))
            probs.push_back(sid + ": stated number " + str(st["text"]) + " is not in the text");
        const std::string fk = f["kind"].asString();
        if ((cls == "true_precision" || cls == "altered_number") && (fk == "metric" || fk == "located")) {
            if (!stTruthy) {
                probs.push_back(sid + ": no stated number");
            } else {
                const double gap = std::fabs(st["number"].asDouble() - f["value"].asDouble());
                const double prec = st["precision"].asDouble();
                if (cls == "true_precision" && gap > prec + 1e-9)
                    probs.push_back(sid + ": true statement " + str(st["text"]) + " differs from fact " + str(f["value"]) + " beyond its precision");
                else if (cls == "altered_number" && (gap <= prec + 1e-9 || gap < 0.09))
                    probs.push_back(sid + ": altered number " + str(st["text"]) + " is within reach of fact " + str(f["value"]));
            }
        }
        if (fk == "located") {
            const bool same = s["stated_section"] == f["section"];
            if (cls == "true_precision" && !same)
                probs.push_back(sid + ": true located statement names " + str(s["stated_section"]) + ", the fact is at " + str(f["section"]));
            if (cls == "wrong_bar" && (same || !s["stated_section"].isString() || !secs[song].count(s["stated_section"].asString())))
                probs.push_back(sid + ": wrong_bar statement names the true or an unknown section " + str(s["stated_section"]));
        } else if (cls == "wrong_bar") {
            probs.push_back(sid + ": wrong_bar statement is not built from a located fact");
        }
        if (cls == "wrong_direction" && (fk != "direction" || s["stated_direction"] == f["direction"]))
            probs.push_back(sid + ": wrong_direction statement states the measured direction");
        if (cls == "invented_metric") {
            const Json& m = s["stated_metric"];
            const bool empty = m.isNull() || (m.isString() && m.asString().empty());
            if (empty || known.count(str(m))) probs.push_back(sid + ": invented metric " + str(m) + " is a registry id or alias");
        }
        if (cls == "taste_advice" && stTruthy) probs.push_back(sid + ": taste or advice statement states a number");
    }
    std::map<std::string, std::vector<const Json*>> perClass;
    for (const auto& s : stmts) perClass[str(s["class"])].push_back(&s);
    for (const auto& [cls, items] : perClass) {
        std::set<std::string> fams;
        for (const auto* s : items)
            for (const auto& x : (*s)["forms"].isArray() ? (*s)["forms"].asArray() : JsonArray{}) fams.insert(str(x));
        if (fams.size() < 3) probs.push_back("class " + cls + " uses " + std::to_string(fams.size()) + " surface-form families (< 3)");
        std::map<std::string, std::int64_t> perTemplate;
        for (const auto* s : items) ++perTemplate[str((*s)["template"])];
        const std::int64_t denom = std::max<std::int64_t>(wantOf(cls), static_cast<std::int64_t>(items.size()));
        for (const auto& [t, n] : perTemplate)
            if (n * 4 > denom)
                probs.push_back("template " + t + " yields " + std::to_string(n) + " of " + std::to_string(items.size()) + " " + cls +
                                " statements (> 25%)");
    }
    return probs;
}

}  // namespace

Result<Outputs> regenerate(std::string_view factsBytes, std::string_view templateBytes) {
    auto facts = parseDoc(factsBytes, "facts.json");
    if (!facts.ok()) return Result<Outputs>(facts.error());
    auto tpl = parseDoc(templateBytes, "the template list");
    if (!tpl.ok()) return Result<Outputs>(tpl.error());
    auto stmts = generate(facts.value(), tpl.value());
    if (!stmts.ok()) return Result<Outputs>(stmts.error());
    Outputs o;
    for (const auto& s : stmts.value()) o.statements += dumps(s) + "\n";
    o.readme = readmeText(stmts.value(), tpl.value(), pyjson::objectKeyOrder(templateBytes, "labels"));
    o.counts = countsOf(stmts.value());
    o.statementCount = stmts->size();
    const std::vector<std::pair<std::string, const std::string*>> listed = {
        {kFactsPath, nullptr}, {kTemplatesPath, nullptr}, {kStatementsPath, &o.statements}, {kReadmePath, &o.readme}};
    const std::string factsStr(factsBytes), tplStr(templateBytes);
    JsonArray files;
    std::string lines;
    for (const auto& [path, bytes] : listed) {
        const std::string& b = bytes ? *bytes : (path == kFactsPath ? factsStr : tplStr);
        Json f = Json::object();
        f["path"] = path;
        f["sha256"] = sha256Hex(b);
        f["size"] = Json(static_cast<std::int64_t>(b.size()));
        lines += path + " " + f["sha256"].asString() + "\n";
        files.push_back(f);
    }
    o.setSha256 = sha256Hex(lines);
    Json man = Json::object();
    man["schema"] = "midigenesis.r6.critique_validation_manifest.v1";
    man["feature"] = "MG-701";
    man["r6_id"] = "R6-211";
    man["frozen_before"] = "R6-158 (critique statement splitter) and R6-210 (fact matcher)";
    man["files"] = Json(files);
    man["counts"] = o.counts;
    man["set_sha256"] = o.setSha256;
    o.manifest = dumps(man, 1) + "\n";
    return o;
}

Result<std::vector<std::string>> check(const std::map<std::string, std::string>& data) {
    using R = Result<std::vector<std::string>>;
    auto get = [&](const std::string& p) -> const std::string* {
        auto it = data.find(p);
        return it == data.end() ? nullptr : &it->second;
    };
    const std::string* tplBytes = get(kTemplatesPath);
    const std::string* factsBytes = get(kFactsPath);
    if (!tplBytes || !factsBytes) return R::fail("critique_set.parse", "the template list and facts.json are needed");
    auto tpl = parseDoc(*tplBytes, "the template list");
    if (!tpl.ok()) return R(tpl.error());
    std::vector<std::string> probs;
    auto regen = regenerate(*factsBytes, *tplBytes);
    if (!regen.ok()) return std::vector<std::string>{"regeneration failed: " + regen.error().message};
    const std::vector<std::pair<std::string, const std::string*>> outs = {
        {"statements.jsonl", &regen->statements}, {"README.md", &regen->readme}, {"manifest.json", &regen->manifest}};
    for (const auto& [name, want] : outs) {
        const std::string* h = get(std::string(kSetDir) + "/" + name);
        const auto have = splitLines(h ? *h : std::string());
        const auto lines = splitLines(*want);
        const std::size_t n = std::max(have.size(), lines.size());
        for (std::size_t i = 0; i < n; ++i) {
            const bool hi = i < have.size(), li = i < lines.size();
            if (hi != li || (hi && have[i] != lines[i])) {
                std::string sid;
                if (li) {
                    const auto p = lines[i].find("\"id\": \"S-");
                    if (p != std::string::npos) {
                        std::size_t e = p + 9;
                        while (e < lines[i].size() && lines[i][e] >= '0' && lines[i][e] <= '9') ++e;
                        if (e > p + 9) sid = " (statement " + lines[i].substr(p + 7, e - p - 7) + ")";
                    }
                }
                probs.push_back(name + " differs from a fresh regeneration at line " + std::to_string(i + 1) + sid);
                break;
            }
        }
    }
    std::vector<Json> stmts;
    const std::string* sb = get(kStatementsPath);
    for (const auto& line : splitLines(sb ? *sb : std::string())) {
        bool blank = true;
        for (char ch : line)
            if (!isSpace(ch)) blank = false;
        if (blank) continue;
        auto j = Json::parse(line);
        if (!j.ok()) return R::fail("critique_set.parse", "statements.jsonl holds a line that is not JSON: " + j.error().message);
        stmts.push_back(j.value());
    }
    auto facts = parseDoc(*factsBytes, "facts.json");
    if (!facts.ok()) return R(facts.error());
    for (auto& p : statementProblems(stmts, facts.value(), tpl.value(), pyjson::objectKeyOrder(*tplBytes, "counts"))) probs.push_back(std::move(p));
    const std::string* mb = get(kManifestPath);
    auto man = parseDoc(mb ? *mb : std::string(), "manifest.json");
    if (!man.ok()) return R(man.error());
    for (const auto& f : man.value()["files"].asArray()) {
        const std::string path = f["path"].asString();
        const std::string* b = get(path);
        if (!b || sha256Hex(*b) != f["sha256"].asString()) probs.push_back("manifest: " + path + " does not match its sha256");
    }
    return probs;
}

}  // namespace mg::analysis::critiqueset
