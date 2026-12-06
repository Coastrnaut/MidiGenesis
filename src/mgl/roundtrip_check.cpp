// MG-734 (R6-168): formatter idempotence and parse-format round-trip properties P1..P5, delta-debugging shrinker and
// report. Core module: no Qt, no I/O, no threads.
#include "midigenesis/mgl/roundtrip_check.h"

#include <algorithm>
#include <exception>
#include <tuple>

#include "midigenesis/core/project.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/editor.h"
#include "midigenesis/mgl/examples.h"
#include "midigenesis/mgl/grammar_fuzz.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/mgl/transaction.h"

namespace mg::mgl {
namespace {

std::string firstError(const std::vector<Diagnostic>& ds) {
    for (const auto& d : ds)
        if (d.severity == Severity::Error) return d.code;
    return ds.empty() ? std::string("refused") : ds.front().code;
}

std::string errorCodes(const std::vector<Diagnostic>& ds) {
    std::string out;
    for (const auto& d : ds)
        if (d.severity == Severity::Error) out += (out.empty() ? "" : ",") + d.code;
    return out;
}

FormatResult runFormatter(const RoundtripOptions& o, const Document& d) { return o.formatter ? o.formatter(d) : formatText(d); }

CompileResult compileWith(const Document& d, const RoundtripOptions& o) {
    CompileOptions co;
    co.seed = o.compileSeed;
    co.limits.maxNotes = o.maxNotes;
    return compile(d, co);
}

std::string smfSha(const Composition& c) { return sha256Hex(midi::writeSmf(midi::compositionToSmf(c))); }

// P5: the fixed patch on the project of a document; returns the formatted plan or "refused:<codes>".
std::string patchedPlan(const Document& d, const CompileResult& compiled, const RoundtripOptions& o) {
    Project p{d, *compiled.composition};
    Transaction tx;
    tx.baseRevision = revisionOf(p);
    TxOp op;
    op.kind = TxOpKind::AdjustTrack;
    op.track = d.tracks.front().name;
    op.program = 5;
    tx.ops.push_back(op);
    const TxReceipt r = applyTransaction(p, tx);
    if (!r.ok) return "refused:" + errorCodes(r.diagnostics);
    const FormatResult f = runFormatter(o, p.plan);
    return f.ok() ? *f.text : "unformattable:" + firstError(f.diagnostics);
}

// ---------------- JSON removal (shrinking) ----------------
struct Step {
    bool index = false;
    std::size_t i = 0;
    std::string key;
};

// A copy of `j` with the node at path[at..] removed; containers on the path are rebuilt, siblings are shared (never
// mutated).
Json without(const Json& j, const std::vector<Step>& path, std::size_t at) {
    const Step& s = path[at];
    const bool last = at + 1 == path.size();
    if (s.index) {
        JsonArray a = j.asArray();
        if (last) a.erase(a.begin() + static_cast<std::ptrdiff_t>(s.i));
        else a[s.i] = without(a[s.i], path, at + 1);
        return Json(std::move(a));
    }
    JsonObject o = j.asObject();
    if (last) o.erase(s.key);
    else o[s.key] = without(o.at(s.key), path, at + 1);
    return Json(std::move(o));
}

void collect(const Json& j, std::vector<Step>& path, std::vector<std::vector<Step>>& out) {
    if (j.isArray()) {
        for (std::size_t i = 0; i < j.asArray().size(); ++i) {
            path.push_back({true, i, {}});
            out.push_back(path);
            collect(j.asArray()[i], path, out);
            path.pop_back();
        }
    } else if (j.isObject()) {
        for (const auto& [k, v] : j.asObject()) {
            if (path.empty() && k == "mgl_version") continue;
            path.push_back({false, 0, k});
            out.push_back(path);
            collect(v, path, out);
            path.pop_back();
        }
    }
}

std::string jsonText(const Json& j) { return j.dump(2) + "\n"; }

}  // namespace

DocumentResult checkDocument(const std::string& text, const RoundtripOptions& o, int only) {
    DocumentResult r;
    const PlanLoad loaded = loadPlanSource(text);
    if (!loaded.document) return r;
    r.loaded = true;
    const Document& d = *loaded.document;
    auto want = [&](int p) { return only == 0 || only == p; };
    auto set = [&](int p, const char* outcome, std::string reason = {}) {
        r.outcome[static_cast<std::size_t>(p - 1)] = outcome;
        r.reason[static_cast<std::size_t>(p - 1)] = std::move(reason);
    };
    try {
        const FormatResult f = runFormatter(o, d);
        if (!f.ok()) {
            for (int p : {1, 2, 4})
                if (want(p)) set(p, "failed", "formatter refused: " + firstError(f.diagnostics));
            for (int p : {3, 5})
                if (want(p)) set(p, "skipped", "unformattable");
            return r;
        }
        const ParseResult pf = parseText(*f.text);
        if (!pf.ok()) {
            for (int p : {1, 2, 4})
                if (want(p)) set(p, "failed", "canonical text does not parse: " + firstError(pf.diagnostics));
            for (int p : {3, 5})
                if (want(p)) set(p, "skipped", "unparsable_canonical");
            return r;
        }
        const Document& d2 = *pf.document;
        if (want(1)) {
            const FormatResult f2 = runFormatter(o, d2);
            if (!f2.ok()) set(1, "failed", "second format refused: " + firstError(f2.diagnostics));
            else if (*f2.text != *f.text) set(1, "failed", "format(parse(format(x))) differs from format(x)");
            else set(1, "held");
        }
        if (want(2)) {
            if (sameAst(d2, d)) set(2, "held");
            else set(2, "failed", "parse(format(x)) differs from parse(x)");
        }
        if (want(4)) {
            const LoadResult back = fromJson(toJson(d));
            if (!back.ok()) set(4, "failed", "fromJson(toJson(x)) refused: " + firstError(back.diagnostics));
            else {
                const FormatResult f4 = runFormatter(o, *back.document);
                if (!f4.ok()) set(4, "failed", "format after JSON refused: " + firstError(f4.diagnostics));
                else if (*f4.text != *f.text) set(4, "failed", "text -> JSON -> text differs from the canonical text");
                else set(4, "held");
            }
        }
        if (want(3) || want(5)) {
            const CompileResult c1 = compileWith(d, o);
            const CompileResult c2 = compileWith(d2, o);
            if (want(3)) {
                if (!c1.ok() && !c2.ok()) set(3, "skipped", "compile_refused");
                else if (c1.ok() != c2.ok()) set(3, "failed", "only one of x and format(x) compiles");
                else if (smfSha(*c1.composition) != smfSha(*c2.composition)) set(3, "failed", "SMF sha256 differs");
                else set(3, "held");
            }
            if (want(5)) {
                if (d.tracks.empty()) set(5, "skipped", "no_track");
                else if (!c1.ok() && !c2.ok()) set(5, "skipped", "compile_refused");
                else if (c1.ok() != c2.ok()) set(5, "failed", "only one of x and format(x) compiles");
                else {
                    const std::string a = patchedPlan(d, c1, o), b = patchedPlan(d2, c2, o);
                    if (a == b) set(5, "held");
                    else set(5, "failed", "patch-then-format differs from format-then-patch");
                }
            }
        }
    } catch (const std::exception& e) {
        for (int p = 1; p <= kRoundtripProperties; ++p)
            if (want(p) && r.outcome[static_cast<std::size_t>(p - 1)].empty()) set(p, "failed", std::string("exception: ") + e.what());
    }
    return r;
}

Json Counterexample::json() const {
    JsonObject o;
    o["property"] = Json("P" + std::to_string(property));
    o["set"] = Json(set);
    o["seed"] = Json(static_cast<std::int64_t>(seed));
    o["input_sha256"] = Json(inputSha256);
    o["statements_before"] = Json(static_cast<std::int64_t>(statementsBefore));
    o["statements_after"] = Json(static_cast<std::int64_t>(statementsAfter));
    o["reason"] = Json(reason);
    o["text"] = Json(text);
    return Json(std::move(o));
}

std::size_t statementCount(const Json& canonical) {
    std::size_t n = 0;
    if (!canonical.isObject()) return 0;
    for (const auto& [k, v] : canonical.asObject()) {
        if (k == "mgl_version") continue;
        n += v.isArray() ? v.asArray().size() : 1;
    }
    return n;
}

std::vector<Json> singleRemovals(const Json& canonical) {
    std::vector<std::vector<Step>> paths;
    std::vector<Step> path;
    collect(canonical, path, paths);
    std::vector<Json> out;
    out.reserve(paths.size());
    for (const auto& p : paths) out.push_back(without(canonical, p, 0));
    return out;
}

std::optional<Counterexample> shrinkCounterexample(const std::string& text, int property, const std::string& set,
                                                   const RoundtripOptions& o) {
    const std::size_t idx = static_cast<std::size_t>(property - 1);
    const DocumentResult first = checkDocument(text, o, property);
    if (!first.loaded || first.outcome[idx] != "failed") return std::nullopt;
    const PlanLoad loaded = loadPlanSource(text);
    Json cur = toJson(*loaded.document);
    std::string reason = first.reason[idx];
    Counterexample cx;
    cx.property = property;
    cx.set = set;
    cx.seed = o.compileSeed;
    cx.inputSha256 = sha256Hex(text);
    cx.statementsBefore = statementCount(cur);
    for (bool changed = true; changed;) {
        changed = false;
        for (const Json& cand : singleRemovals(cur)) {
            const DocumentResult r = checkDocument(jsonText(cand), o, property);
            if (r.loaded && r.outcome[idx] == "failed") {
                cur = cand;
                reason = r.reason[idx];
                changed = true;
                break;
            }
        }
    }
    cx.statementsAfter = statementCount(cur);
    cx.reason = reason;
    const LoadResult back = fromJson(cur);
    std::optional<std::string> canonical;
    if (back.ok()) {
        const FormatResult f = formatText(*back.document);  // the stored text is always the product canonical form
        if (f.ok()) canonical = *f.text;
    }
    cx.text = canonical ? *canonical : jsonText(cur);
    return cx;
}

std::size_t RoundtripReport::failures() const {
    std::size_t n = 0;
    for (const auto& s : sets)
        for (const auto& p : s.properties) n += p.failed;
    return n;
}

Json RoundtripReport::json() const {
    JsonObject root;
    root["schema"] = Json(kRoundtripReportSchema);
    JsonObject setsJ;
    for (const auto& s : sets) {
        JsonObject sj;
        sj["documents"] = Json(static_cast<std::int64_t>(s.documents));
        sj["invalid"] = Json(static_cast<std::int64_t>(s.invalid));
        JsonObject props;
        for (int p = 0; p < kRoundtripProperties; ++p) {
            const PropertyCount& c = s.properties[static_cast<std::size_t>(p)];
            JsonObject pj;
            pj["checked"] = Json(static_cast<std::int64_t>(c.checked));
            pj["held"] = Json(static_cast<std::int64_t>(c.held));
            pj["failed"] = Json(static_cast<std::int64_t>(c.failed));
            pj["skipped"] = Json(static_cast<std::int64_t>(c.skipped));
            JsonObject reasons;
            for (const auto& [k, v] : c.skipReasons) reasons[k] = Json(static_cast<std::int64_t>(v));
            pj["skip_reasons"] = Json(std::move(reasons));
            props["P" + std::to_string(p + 1)] = Json(std::move(pj));
        }
        sj["properties"] = Json(std::move(props));
        setsJ[s.name] = Json(std::move(sj));
    }
    root["sets"] = Json(std::move(setsJ));
    JsonArray cxs;
    for (const auto& c : counterexamples) cxs.push_back(c.json());
    root["counterexamples"] = Json(std::move(cxs));
    return Json(std::move(root));
}

std::vector<RoundtripInput> generatedInputs(const RoundtripOptions& o) {
    GrammarFuzzOptions g;
    g.seed = o.fuzzSeed;
    g.k = 1000000;  // coverage never satisfied first: the case cap decides the count
    g.invalid = false;
    g.stability = false;
    g.maxCases = o.fuzzSentences;
    const GrammarFuzzReport rep = runGrammarFuzz(g);
    std::vector<RoundtripInput> out;
    for (const auto& c : rep.cases)
        if (c.mode == "valid" && out.size() < o.fuzzSentences) out.push_back({"generated", c.text});
    return out;
}

std::vector<RoundtripInput> exampleInputs() {
    std::vector<RoundtripInput> out;
    for (const auto& e : modelExamples()) out.push_back({"examples", e.text});
    return out;
}

RoundtripReport runRoundtripSuite(const std::vector<RoundtripInput>& inputs, const RoundtripOptions& o) {
    RoundtripReport rep;
    auto setFor = [&](const std::string& name) -> RoundtripSet& {
        for (auto& s : rep.sets)
            if (s.name == name) return s;
        rep.sets.push_back(RoundtripSet{name, 0, 0, {}});
        return rep.sets.back();
    };
    for (const auto& in : inputs) {
        RoundtripSet& s = setFor(in.set);
        ++s.documents;
        const DocumentResult r = checkDocument(in.text, o);
        if (!r.loaded) {
            ++s.invalid;
            continue;
        }
        for (int p = 0; p < kRoundtripProperties; ++p) {
            PropertyCount& c = s.properties[static_cast<std::size_t>(p)];
            const std::string& out = r.outcome[static_cast<std::size_t>(p)];
            if (out == "skipped") {
                ++c.skipped;
                ++c.skipReasons[r.reason[static_cast<std::size_t>(p)]];
                continue;
            }
            ++c.checked;
            if (out == "held") ++c.held;
            else {
                ++c.failed;
                // One counterexample per (set, property, input): repeated generated sentences are shrunk once.
                const std::string sha = sha256Hex(in.text);
                const bool seen = std::any_of(rep.counterexamples.begin(), rep.counterexamples.end(), [&](const Counterexample& x) {
                    return x.set == in.set && x.property == p + 1 && x.inputSha256 == sha;
                });
                if (o.shrink && !seen)
                    if (auto cx = shrinkCounterexample(in.text, p + 1, in.set, o)) rep.counterexamples.push_back(std::move(*cx));
            }
        }
    }
    std::sort(rep.sets.begin(), rep.sets.end(), [](const auto& a, const auto& b) { return a.name < b.name; });
    std::sort(rep.counterexamples.begin(), rep.counterexamples.end(), [](const Counterexample& a, const Counterexample& b) {
        return std::tie(a.set, a.property, a.inputSha256) < std::tie(b.set, b.property, b.inputSha256);
    });
    return rep;
}

}  // namespace mg::mgl
