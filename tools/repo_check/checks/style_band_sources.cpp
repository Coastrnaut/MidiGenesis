// style-band-sources (MG-866, port of tests/r6/style_bands/check_style_band_sources.py of MG-661, R6-049; CTest
// governance.r6_style_band_sources). Checks the frozen human-reference band file
// docs/lab/engineering/rounds/round6/style-bands-sources.json against the verified paper literature records
// (C13.json, C15.json, C16.json; MG-1117: read from the byte-unchanged copies in tests/fixtures/style-bands/literature/,
// each checked against the sha256 and source commit in its pins.json, exit 2 on a mismatch or a missing copy, never
// from docs/lab/paper/evidence/literature/), the metric registry (docs/metrics/metric-registry.json) and the
// built-in C++ table (src/analysis/metric_style.cpp):
// - every listed source key exists in the lit records and keys are unique; a band's source must still carry the same
//   finding (quote) and locator as its lit record (strict); for literature-only sources, quote or locator drift and lit
//   links with numbers added after the freeze are printed as WARN lines, not failures;
// - mapping rows name listed sources and registered metric ids (or none);
// - every band cites a listed source, has a mapping row with definition_match true, quoted_low/quoted_high occur in the
//   source quote and low/high equal the quoted value divided by scale; statuses agree with the bands;
// - the C++ table lists the same source keys and mapping rows and the same number of bands.
// A self-test first applies the checks to mutated in-memory copies (changed band number, unlisted source, band on a
// mismatched mapping row, missing lit link, edited band-source quote, literature-only drift, band missing from the C++
// table) and requires each to be detected. Output: `SELF-TEST FAIL: ...`, `WARN ...`, `FAIL ...`, then
// `style band sources: OK` (exit 0) or `style band sources: N problems` (exit 1); exit 2 when an input cannot be read.
#include <array>
#include <cmath>
#include <iostream>
#include <map>
#include <regex>
#include <set>

#include "helpers/py_json.h"
#include "midigenesis/core/project.h"
#include "repo_check.h"

namespace mg::repo_check {
namespace {

using py::Value;

constexpr const char* kFrozen = "docs/lab/engineering/rounds/round6/style-bands-sources.json";
constexpr const char* kRegistry = "docs/metrics/metric-registry.json";
constexpr const char* kCpp = "src/analysis/metric_style.cpp";
constexpr const char* kSchema = "mg.style_bands_sources.v1";
constexpr const char* kLitOnly = "literature-only, not transcribed";

// Insertion-ordered dict of lit links (Python dict semantics: a repeated key keeps its first position).
struct Lit {
    std::vector<std::string> order;
    std::map<std::string, Value> links;
    const Value* get(const Value& key) const {
        if (!key.isStr()) return nullptr;
        const auto it = links.find(key.str());
        return it == links.end() ? nullptr : &it->second;
    }
};

struct InputError : std::runtime_error {
    using std::runtime_error::runtime_error;
};

Value loadJson(const fs::path& p) {
    const auto t = py::readText(p);
    if (!t) throw InputError("cannot read " + utf8(p));
    std::string err;
    auto v = py::loads(*t, &err);
    if (!v) throw InputError(utf8(p) + " is not JSON: " + err);
    return *v;
}

constexpr const char* kLitDir = "tests/fixtures/style-bands/literature/";

// MG-1117: the pinned copy of one literature record; its bytes must hash to the pin before use.
Value loadPinnedLit(const fs::path& root, const Value& pins, const std::string& name) {
    const std::string rel = kLitDir + name;
    for (const auto& pin : pins["pins"].items()) {
        if (!pin["name"].isStr() || pin["name"].str() != name) continue;
        const auto bytes = py::readText(root / pathFromUtf8(rel));
        if (!bytes) throw InputError("cannot read " + rel + " (pinned copy of " + pin["commit"].str() + ":" + pin["path"].str() + ")");
        if (mg::sha256Hex(*bytes) != pin["sha256"].str())
            throw InputError(rel + " sha256 differs from its pin (" + pin["commit"].str() + ":" + pin["path"].str() + ")");
        std::string err;
        auto v = py::loads(*bytes, &err);
        if (!v) throw InputError(rel + " is not JSON: " + err);
        return *v;
    }
    throw InputError(std::string(kLitDir) + "pins.json has no pin for " + name);
}

Lit loadLit(const fs::path& root) {
    Lit lit;
    const Value pins = loadJson(root / pathFromUtf8(std::string(kLitDir) + "pins.json"));
    if (!pins["schema"].isStr() || pins["schema"].str() != "mg.style_band_lit_pins.v1" || pins["pins"].size() != 3)
        throw InputError(std::string(kLitDir) + "pins.json is not mg.style_band_lit_pins.v1 with 3 pins");
    for (const char* c : {"C13", "C15", "C16"}) {
        const Value d = loadPinnedLit(root, pins, std::string(c) + ".json");
        for (const auto& r : d["reasons"].items()) {
            const Value links = r.get("links", Value::array());
            for (const auto& link : links.items()) {
                const std::string key = r["id"].str() + ":" + link["work_key"].str();
                if (!lit.links.count(key)) lit.order.push_back(key);
                lit.links[key] = link;
            }
        }
    }
    return lit;
}

// Hashable identity of a value for set membership (strings by content, others by repr).
std::string keyOf(const Value& v) { return v.isStr() ? "s:" + v.str() : "r:" + py::repr(v); }

bool hasDigit(const Value& v) {
    if (!v.isStr()) return false;
    for (char ch : v.str())
        if (ch >= '0' && ch <= '9') return true;
    return false;
}

std::string between(const std::string& text, const std::string& open, const std::string& close, bool* found) {
    const auto a = text.find(open);
    if (a == std::string::npos) {
        *found = false;
        return {};
    }
    const auto b = text.find(close, a + open.size());
    if (b == std::string::npos) {
        *found = false;
        return {};
    }
    *found = true;
    return text.substr(a + open.size(), b - a - open.size());
}

std::vector<std::string> problems(const Value& doc, const Lit& lit, const std::vector<Value>& metricIds,
                                  const std::string& cppText, std::vector<std::string>* warnings = nullptr) {
    std::vector<std::string> out;
    std::vector<std::string> scratch;
    std::vector<std::string>& warn = warnings ? *warnings : scratch;
    const Value bandsV = doc.get("bands", Value::array());
    const auto& bands = bandsV.items();
    std::set<std::string> bandedKeys;
    for (const auto& b : bands) bandedKeys.insert(keyOf(b.get("source_key")));
    if (!py::eq(doc.get("schema"), Value::string(kSchema))) out.push_back(std::string("schema is not ") + kSchema);
    const Value sourcesV = doc.get("sources", Value::array());
    const auto& sources = sourcesV.items();
    std::vector<Value> keys;
    std::set<std::string> keySet;
    for (const auto& s : sources) {
        keys.push_back(s.get("source_key", Value::string("")));
        keySet.insert(keyOf(keys.back()));
    }
    if (keySet.size() != keys.size()) out.push_back("duplicate source keys");
    for (const auto& s : sources) {
        const Value k = s.get("source_key", Value::string(""));
        const Value* link = lit.get(k);
        if (!link) {
            out.push_back("source " + py::str(k) + ": no such link in the lit records");
            continue;
        }
        std::vector<std::string>& sink = bandedKeys.count(keyOf(k)) ? out : warn;
        if (!py::eq(s.get("quote"), link->get("finding")))
            sink.push_back("source " + py::str(k) + ": quote differs from the lit finding");
        if (!py::eq(s.get("locator"), link->get("locator")))
            sink.push_back("source " + py::str(k) + ": locator differs from the lit record");
        const Value st = s.get("status");
        if (!py::eq(st, Value::string("band")) && !py::eq(st, Value::string(kLitOnly)))
            out.push_back("source " + py::str(k) + ": bad status " + py::repr(st));
    }
    for (const auto& k : lit.order)
        if (hasDigit(lit.links.at(k).get("finding", Value::string(""))) && !keySet.count("s:" + k))
            warn.push_back("lit link " + k + " quotes numbers but is not listed (added after the freeze)");
    const Value mappingV = doc.get("mapping", Value::array());
    const auto& mapping = mappingV.items();
    std::set<std::string> metricSet;
    for (const auto& m : metricIds) metricSet.insert(keyOf(m));
    for (const auto& m : mapping) {
        if (!keySet.count(keyOf(m.get("source_key"))))
            out.push_back("mapping row " + py::repr(m.get("measure")) + ": source " + py::str(m.get("source_key")) +
                          " not listed");
        const Value mid = m.get("metric_id");
        if (!mid.isNull() && !metricSet.count(keyOf(mid)))
            out.push_back("mapping row " + py::repr(m.get("measure")) + ": metric " + py::str(mid) + " not registered");
        if (!m.get("reason").truthy()) out.push_back("mapping row " + py::repr(m.get("measure")) + ": no reason");
    }
    std::set<std::string> banded, seen;
    std::map<std::string, Value> byKey;
    for (const auto& s : sources) byKey[keyOf(s.get("source_key"))] = s;
    for (const auto& b : bands) {
        const std::string name = "band " + py::str(b.get("style")) + "/" + py::str(b.get("metric_id"));
        const Value k = b.get("source_key", Value::string(""));
        if (!k.truthy() || !b.get("measure").truthy() || !b.get("locator").truthy() || !b.get("quote").truthy()) {
            out.push_back(name + ": missing citation");
            continue;
        }
        const auto src = byKey.find(keyOf(k));
        if (src == byKey.end()) {
            out.push_back(name + ": source " + py::str(k) + " not listed");
            continue;
        }
        const Value* row = nullptr;
        for (const auto& m : mapping)
            if (py::eq(m.get("source_key"), k) && py::eq(m.get("measure"), b.get("measure")) &&
                py::eq(m.get("metric_id"), b.get("metric_id"))) {
                row = &m;
                break;
            }
        if (!row) out.push_back(name + ": unmapped measure");
        else if (!row->get("definition_match").truthy()) out.push_back(name + ": mismatched measure definition");
        const Value quoteV = src->second.get("quote", Value::string(""));
        const std::string quote = quoteV.isStr() ? quoteV.str() : py::str(quoteV);
        if (!py::eq(b.get("quote"), quoteV)) out.push_back(name + ": quote differs from the source quote");
        const Value scale = b.get("scale", Value::integer(1));
        for (const char* bound : {"low", "high"}) {
            const std::string q = py::str(b.get(std::string("quoted_") + bound, Value::string("")));
            if (q.empty() || quote.find(q) == std::string::npos) {
                out.push_back(name + ": quoted_" + bound + " " + py::reprString(q) + " not in the source quote");
                continue;
            }
            // abs(number(q) / scale - float(b.get(bound))) > 1e-9, with ValueError/TypeError/ZeroDivisionError caught.
            const auto qn = py::parseFloat(py::replaceAll(q, ",", ""));
            const Value bv = b.get(bound);
            std::optional<double> bn;
            if (bv.isNumber()) bn = bv.real();
            else if (bv.isStr()) bn = py::parseFloat(bv.str());
            if (!qn || !scale.isNumber() || scale.real() == 0.0 || !bn) {
                out.push_back(name + ": quoted_" + bound + " " + py::reprString(q) + " is not a number");
                continue;
            }
            if (std::abs(*qn / scale.real() - *bn) > 1e-9)
                out.push_back(name + ": " + bound + " " + py::str(bv) + " != " + q + " / " + py::str(scale));
        }
        const std::string pair = keyOf(b.get("style")) + "\n" + keyOf(b.get("metric_id"));
        if (seen.count(pair)) out.push_back(name + ": duplicate");
        seen.insert(pair);
        banded.insert(keyOf(k));
    }
    for (const auto& s : sources)
        if (py::eq(s.get("status"), Value::string("band")) != (banded.count(keyOf(s.get("source_key"))) > 0))
            out.push_back("source " + py::str(s.get("source_key")) + ": status " + py::repr(s.get("status")) +
                          " disagrees with the bands");
    // C++ table
    bool found = false;
    const std::string body = between(cppText, "// BEGIN MG-661 frozen table", "// END MG-661 frozen table", &found);
    if (!found) {
        out.push_back("metric_style.cpp: frozen table markers missing");
        return out;
    }
    bool skFound = false;
    const std::string sk = between(body, "kFrozenSourceKeys[] = {", "};", &skFound);
    std::vector<std::string> cppKeys;
    if (skFound) {
        static const std::regex rxQuoted(R"re("([^"]*)")re");
        for (std::sregex_iterator it(sk.begin(), sk.end(), rxQuoted), end; it != end; ++it) cppKeys.push_back((*it)[1].str());
    }
    bool keysEqual = cppKeys.size() == keys.size();
    for (std::size_t i = 0; keysEqual && i < keys.size(); ++i) keysEqual = py::eq(Value::string(cppKeys[i]), keys[i]);
    if (!keysEqual)
        out.push_back("metric_style.cpp: source keys differ from the file (" + std::to_string(cppKeys.size()) + " vs " +
                      std::to_string(keys.size()) + ")");
    bool mpFound = false;
    const std::string mp = between(body, "kFrozenMapping[] = {", "\n};", &mpFound);
    std::vector<std::array<std::string, 4>> rows;
    if (mpFound) {
        static const std::regex rxRow(R"re(\{"([^"]*)", "([^"]*)", "([^"]*)", (true|false),)re");
        for (std::sregex_iterator it(mp.begin(), mp.end(), rxRow), end; it != end; ++it)
            rows.push_back({(*it)[1].str(), (*it)[2].str(), (*it)[3].str(), (*it)[4].str()});
    }
    bool rowsEqual = rows.size() == mapping.size();
    for (std::size_t i = 0; rowsEqual && i < mapping.size(); ++i) {
        const Value& r = mapping[i];
        const Value mid = r.get("metric_id");
        rowsEqual = py::eq(Value::string(rows[i][0]), r.get("source_key")) &&
                    py::eq(Value::string(rows[i][1]), r.get("measure")) &&
                    py::eq(Value::string(rows[i][2]), mid.truthy() ? mid : Value::string("")) &&
                    rows[i][3] == (r.get("definition_match").truthy() ? "true" : "false");
    }
    if (!rowsEqual)
        out.push_back("metric_style.cpp: mapping rows differ from the file (" + std::to_string(rows.size()) + " vs " +
                      std::to_string(mapping.size()) + ")");
    // body.split("kFrozenBands")[1]: the text between the first and the second occurrence.
    std::string bandText;
    if (const auto first = body.find("kFrozenBands"); first != std::string::npos) {
        const auto start = first + std::string("kFrozenBands").size();
        const auto second = body.find("kFrozenBands", start);
        bandText = body.substr(start, second == std::string::npos ? std::string::npos : second - start);
    }
    static const std::regex rxBand(R"re(^[ \t\r\f\v]*\{"[^"]*", "[a-z_]+\.[a-z0-9_]+", [0-9.]+, [0-9.]+,)re");
    std::size_t cppBands = 0;
    for (const auto& line : splitLines(bandText))
        if (std::regex_search(line, rxBand)) ++cppBands;
    if (cppBands != bands.size())
        out.push_back("metric_style.cpp: " + std::to_string(cppBands) + " bands vs " + std::to_string(bands.size()) +
                      " in the file");
    return out;
}

bool anyContains(const std::vector<std::string>& lines, std::string_view needle) {
    for (const auto& l : lines)
        if (l.find(needle) != std::string::npos) return true;
    return false;
}

struct Mutation {
    std::string name;
    bool detected = false;
};

// Each mutation must be detected; returns every mutation with its outcome.
std::vector<Mutation> mutations(const Value& doc, const Lit& lit, const std::vector<Value>& metricIds,
                                const std::string& cppText) {
    const Value* src = nullptr;
    for (const auto& s : doc["sources"].items())
        if (py::eq(s["source_key"], Value::string("C15-R1:doi:10.1109/access.2021.3065831"))) {
            src = &s;
            break;
        }
    if (!src) throw py::Error(py::ErrorKind::Value, "StopIteration: source C15-R1:doi:10.1109/access.2021.3065831 not listed");
    Value good = Value::object();
    good.set("style", Value::string("pop_rock"));
    good.set("metric_id", Value::string("song.melody_chord_tone_time"));
    good.set("low", Value::real(0.7142));
    good.set("high", Value::real(0.7253));
    good.set("source_key", (*src)["source_key"]);
    good.set("measure", Value::string("chord tone ratio"));
    good.set("quoted_low", Value::string("71.42"));
    good.set("quoted_high", Value::string("72.53"));
    good.set("scale", Value::integer(100));
    good.set("locator", (*src)["locator"]);
    good.set("quote", (*src)["quote"]);

    auto withBand = [&](const Value& band, bool match) {
        Value d = doc;
        for (auto& m : d["mapping"].items())
            if (py::eq(m["source_key"], band["source_key"]) && py::eq(m["measure"], band["measure"]) &&
                py::eq(m["metric_id"], band["metric_id"]))
                m.set("definition_match", Value::boolean(match));
        for (auto& s : d["sources"].items())
            if (py::eq(s["source_key"], band["source_key"])) s.set("status", Value::string("band"));
        d.set("bands", Value::array({band}));
        return d;
    };
    auto detected = [&](const Value& d, std::string_view needle) {
        return anyContains(problems(d, lit, metricIds, cppText), needle);
    };
    std::vector<Mutation> out;
    {
        Value b = good;
        b.set("low", Value::real(0.70));
        out.push_back({"changed band number", detected(withBand(b, true), "low 0.7 != 71.42")});
    }
    {
        Value b = good;
        b.set("source_key", Value::string("C99-R9:doi:unlisted"));
        out.push_back({"unlisted source", detected(withBand(b, true), "not listed")});
    }
    out.push_back({"mismatched mapping row", detected(withBand(good, false), "mismatched measure definition")});
    {
        Value d = doc;
        d["sources"].items()[0]["source_key"] = Value::string("C13-R1:doi:no-such-link");
        out.push_back({"source key not in the lit records", detected(d, "no such link in the lit records")});
    }
    {
        Value d = withBand(good, true);
        for (auto& s : d["sources"].items())
            if (py::eq(s["source_key"], good["source_key"])) s["quote"] = Value::string(s["quote"].str() + " (edited)");
        auto& band = d["bands"].items()[0];
        band["quote"] = Value::string(band["quote"].str() + " (edited)");
        out.push_back({"edited quote of a band source", detected(d, "quote differs from the lit finding")});
    }
    {
        Value d = doc;
        auto& s0 = d["sources"].items()[0];
        s0["quote"] = Value::string(s0["quote"].str() + " (edited)");
        std::vector<std::string> w;
        problems(d, lit, metricIds, cppText, &w);
        out.push_back({"drift of a literature-only source not warned", anyContains(w, "quote differs from the lit finding")});
    }
    // the C++ count check sees a band the table lacks
    out.push_back({"band missing from the C++ table", detected(withBand(good, true), "bands vs 1 in the file")});
    return out;
}

struct Inputs {
    Value doc;
    Lit lit;
    std::vector<Value> metricIds;
    std::string cpp;
};

Inputs loadInputs(const fs::path& root) {
    Inputs in;
    in.doc = loadJson(root / pathFromUtf8(kFrozen));
    in.lit = loadLit(root);
    const Value reg = loadJson(root / pathFromUtf8(kRegistry));
    for (const auto& m : reg["metrics"].items()) in.metricIds.push_back(m["id"]);
    const auto cpp = py::readText(root / pathFromUtf8(kCpp));
    if (!cpp) throw InputError("cannot read " + utf8(root / pathFromUtf8(kCpp)));
    in.cpp = *cpp;
    return in;
}

int run(const Context& ctx) {
    if (!ctx.args.empty()) {
        std::cout << "style-band-sources: takes no arguments\n";
        return kExitError;
    }
    try {
        const Inputs in = loadInputs(ctx.root);
        int missed = 0;
        for (const auto& m : mutations(in.doc, in.lit, in.metricIds, in.cpp))
            if (!m.detected) {
                std::cout << "SELF-TEST FAIL: mutation not detected: " << m.name << "\n";
                ++missed;
            }
        std::vector<std::string> warnings;
        const auto probs = problems(in.doc, in.lit, in.metricIds, in.cpp, &warnings);
        for (const auto& w : warnings) std::cout << "WARN " << w << "\n";
        for (const auto& p : probs) std::cout << "FAIL " << p << "\n";
        if (missed || !probs.empty()) {
            std::cout << "style band sources: " << missed + probs.size() << " problems\n";
            return kExitDefects;
        }
        std::cout << in.doc["sources"].size() << " sources, " << in.doc["mapping"].size() << " mapping rows, "
                  << in.doc["bands"].size() << " bands\n";
        std::cout << "style band sources: OK\n";
        return kExitOk;
    } catch (const std::exception& e) {
        std::cout << "style band sources: input error: " << e.what() << "\n";
        return kExitError;
    }
}

void selfTest(Cases& cases, const Context& ctx) {
    try {
        const Inputs in = loadInputs(ctx.root);
        for (const auto& m : mutations(in.doc, in.lit, in.metricIds, in.cpp))
            cases.expect("mutation/" + m.name, m.detected, "mutation not detected");
        cases.expect("current-tree", problems(in.doc, in.lit, in.metricIds, in.cpp).empty(), "the real band file has problems");
        // A planted tree: a mutated band file must fail through run() too.
        TempTree t("style-bands");
        Value d = in.doc;
        d.set("schema", Value::string("mg.style_bands_sources.v0"));
        t.write(kFrozen, py::dumps(d));
        for (const char* c : {"C13.json", "C15.json", "C16.json", "pins.json"}) {
            const std::string rel = std::string(kLitDir) + c;
            t.write(rel, *py::readText(ctx.root / pathFromUtf8(rel)));
        }
        t.write(kRegistry, *py::readText(ctx.root / pathFromUtf8(kRegistry)));
        t.write(kCpp, in.cpp);
        Context planted;
        planted.root = t.root();
        const Outcome o = runCaptured(run, planted);
        cases.expect("planted/schema", o.exit == kExitDefects && o.contains("FAIL schema is not mg.style_bands_sources.v1"),
                     "a wrong schema was not reported");
        // MG-1117: a changed byte in a pinned literature copy is an input error naming the file and the pin commit.
        const std::string c13 = std::string(kLitDir) + "C13.json";
        t.write(c13, *py::readText(ctx.root / pathFromUtf8(c13)) + " ");
        const Outcome m = runCaptured(run, planted);
        cases.expect("planted/lit-pin", m.exit == kExitError && m.contains(c13 + " sha256 differs from its pin") &&
                                            m.contains(":docs/lab/paper/evidence/literature/C13.json"),
                     "a changed literature copy was not refused");
    } catch (const std::exception& e) {
        cases.expect("inputs", false, e.what());
    }
}

}  // namespace

MG_REPO_CHECK(style_band_sources, "style-band-sources",
              "frozen style-band sources vs the lit records, the metric registry and metric_style.cpp (MG-661)", run,
              selfTest);

}  // namespace mg::repo_check
