// The finish of `mg_evidence run` (MG-952): run_experiment.py Run.finish after the result exists, in its order:
// result.json, render_md, result.md, the MG-708 wording guard (MG-915 library), deviations.md with the Notes and the
// MG-706 generated report (MG-915 library over the in-memory manifest), raw_tables, manifest.json, the --evidence-dir
// copy with runner-run.json, and the outcome line. Python's repr/str/fmt of result values follow the analysis's dict
// order through the ordered value of run.h.
#include "run.h"

#include "canonjson.h"
#include "deviations.h"
#include "pyfmt.h"
#include "runner_checks.h"

#include <cmath>
#include <set>

namespace mgevidence::run {

namespace {

bool truthyO(const OValue* v) {
    if (!v) return false;
    switch (v->v.index()) {
        case 0: return false;
        case 1: return std::get<bool>(v->v);
        case 2: return std::get<long long>(v->v) != 0;
        case 3: return std::get<double>(v->v) != 0.0;
        case 4: return !std::get<std::string>(v->v).empty();
        case 5: return !std::get<OArray>(v->v).empty();
        default: return !std::get<OObject>(v->v).empty();
    }
}

std::string floatRepr(double d) {
    if (std::isnan(d)) return "nan";
    if (std::isinf(d)) return d > 0 ? "inf" : "-inf";
    return pyFloatRepr(d);
}

const OValue kNone{};
const OValue& orNone(const OValue* v) { return v ? *v : kNone; }
std::string strOf(const OValue* v) { return pyStrO(orNone(v)); }
std::string orDash(const OValue* v) { return truthyO(v) ? strOf(v) : "-"; }
bool isNoneO(const OValue* v) { return !v || v->isNull(); }

OValue strV(const std::string& s) {
    OValue v;
    v.v = s;
    return v;
}

}  // namespace

std::string pyReprO(const OValue& v) {
    switch (v.v.index()) {
        case 0: return "None";
        case 1: return std::get<bool>(v.v) ? "True" : "False";
        case 2: return std::to_string(std::get<long long>(v.v));
        case 3: return floatRepr(std::get<double>(v.v));
        case 4: return pyReprStr(std::get<std::string>(v.v));
        case 5: {
            std::string s = "[";
            bool first = true;
            for (const auto& x : std::get<OArray>(v.v)) {
                s += (first ? "" : ", ") + pyReprO(x);
                first = false;
            }
            return s + "]";
        }
        default: {
            std::string s = "{";
            bool first = true;
            for (const auto& [k, x] : std::get<OObject>(v.v)) {
                s += (first ? "" : ", ") + pyReprStr(k) + ": " + pyReprO(x);
                first = false;
            }
            return s + "}";
        }
    }
}

bool truthy(const OValue& v) { return truthyO(&v); }

std::string pyStrO(const OValue& v) { return v.v.index() == 4 ? std::get<std::string>(v.v) : pyReprO(v); }

std::string fmtO(const OValue& v) { return v.v.index() == 3 ? pyFormatG(std::get<double>(v.v), "%.6g") : pyStrO(v); }

std::string renderMd(const OValue& r) {
    const std::string outcome = strOf(r.get("outcome"));
    std::vector<std::string> lines = {"# Result " + strOf(r.get("entry")) + " (" + strOf(r.get("mode")) + " run)", "",
                                      "- Entry sha256: `" + strOf(r.get("entry_sha256")) + "`"};
    std::string moves;
    if (const OValue* m = r.get("moves"); truthyO(m) && m->isArray()) {
        bool first = true;
        for (const auto& x : std::get<OArray>(m->v)) {
            moves += (first ? "" : ", ") + pyStrO(x);
            first = false;
        }
    }
    lines.push_back("- Evidence weight: " + orDash(r.get("weight")) + "; claim family: " + orDash(r.get("family")) +
                    "; moves: " + (moves.empty() ? std::string("-") : moves));
    lines.push_back("- Support predicate: " + orDash(r.get("support_rule")));
    if (outcome == "not_run") {
        lines.push_back("- Outcome: not run (" + strOf(r.get("reason")) + ")");
        lines.push_back("");
        lines.push_back("The runner refused the analysis; no estimate was computed. This is a blocker naming what is "
                        "missing, not a finding about the effect.");
    } else if (outcome == "not_estimable") {
        lines.push_back("- Outcome: not estimable");
        lines.push_back("- Reason: " + strOf(r.get("reason")));
        lines.push_back("");
        lines.push_back("The data the primary needs do not exist; no estimate was computed and no effect size is implied.");
        lines.push_back("");
        lines.push_back("Coverage:");
        lines.push_back("");
        OArray cov;
        if (const OValue* c = r.get("coverage"); truthyO(c) && c->isArray()) cov = std::get<OArray>(c->v);
        std::set<std::string> colSet;
        for (const auto& row : cov)
            if (row.isObject())
                for (const auto& [k, x] : std::get<OObject>(row.v)) colSet.insert(k);
        const std::vector<std::string> cols(colSet.begin(), colSet.end());
        if (!cols.empty()) {
            std::string head = "| ", sep = "|";
            for (std::size_t i = 0; i < cols.size(); ++i) {
                head += (i ? " | " : "") + cols[i];
                sep += "---|";
            }
            lines.push_back(head + " |");
            lines.push_back(sep);
            for (const auto& row : cov) {
                std::string line = "| ";
                for (std::size_t i = 0; i < cols.size(); ++i) {
                    const OValue* cell = row.get(cols[i]);
                    line += (i ? " | " : "") + (cell ? fmtO(*cell) : std::string());
                }
                lines.push_back(line + " |");
            }
        } else {
            for (const auto& row : cov) lines.push_back("- " + fmtO(row));
        }
    } else {
        OValue p;
        p.v = OObject{};
        if (const OValue* pp = r.get("primary"); truthyO(pp)) p = *pp;
        const OValue* iv = p.get("interval");
        std::string interval = "none (census or check)";
        if (truthyO(iv) && iv->isArray() && std::get<OArray>(iv->v).size() >= 2) {
            const auto& a = std::get<OArray>(iv->v);
            interval = "[" + fmtO(a[0]) + ", " + fmtO(a[1]) + "]";
            if (truthyO(p.get("interval_method"))) interval += " (" + strOf(p.get("interval_method")) + ")";
        }
        std::string rawP = !isNoneO(p.get("p_raw")) ? fmtO(*p.get("p_raw")) : "-";
        if (truthyO(p.get("test"))) rawP += " (" + strOf(p.get("test")) + ", " + strOf(p.get("sided")) + ")";
        std::string mde = fmtO(orNone(p.get("mde"))) + (truthyO(p.get("mde_unit")) ? " " + strOf(p.get("mde_unit")) : "");
        if (!isNoneO(p.get("n"))) mde += " (n = " + strOf(p.get("n")) + ")";
        lines.push_back("- Outcome: " + outcome + " (support predicate evaluated on the raw p; Holm is applied once in R6-090)");
        lines.push_back("- Primary metric: " + (p.get("metric") ? pyStrO(*p.get("metric")) : std::string("-")));
        lines.push_back("- Estimate: " + fmtO(orNone(p.get("estimate"))));
        lines.push_back("- Interval: " + interval);
        lines.push_back("- Raw p: " + rawP);
        lines.push_back("- MDE at the achieved n: " + mde);
        const OValue* margin = r.get("margin");
        if (truthyO(iv) || !isNoneO(margin))
            lines.push_back(!isNoneO(margin) ? "- Equivalence margin: +/-" + fmtO(*margin)
                                             : "- Equivalence margin: not declared (the result is never labelled equivalent)");
        const OValue* eq = r.get("equivalence");
        if (eq && eq->isObject() && truthyO(eq->get("outcome"))) {
            OArray iv90;
            if (const OValue* x = eq->get("interval90"); truthyO(x) && x->isArray()) iv90 = std::get<OArray>(x->v);
            std::string detail = iv90.size() == 2 ? "90% interval [" + fmtO(iv90[0]) + ", " + fmtO(iv90[1]) + "]" : "no 90% interval";
            if (!isNoneO(eq->get("p_tost"))) detail += ", TOST p " + fmtO(*eq->get("p_tost"));
            lines.push_back("- Equivalence: " + strOf(eq->get("outcome")) + " (" + detail + "; " +
                            (eq->get("method") ? pyStrO(*eq->get("method")) : std::string("-")) + ")");
        }
        if (truthyO(r.get("paper_consequence"))) {
            lines.push_back("");
            lines.push_back("Back to the paper: \"" + strOf(r.get("paper_consequence")) + "\"");
        }
    }
    lines.push_back("");
    lines.push_back("Exclusions: " + (r.get("exclusions") ? pyStrO(*r.get("exclusions")) : std::string("0")) +
                    " (attempts.jsonl). Deviations: deviations.md.");
    lines.push_back("");
    std::string md;
    for (std::size_t i = 0; i < lines.size(); ++i) md += (i ? "\n" : "") + lines[i];
    return md;
}

int finish(FinishInput in, std::string& outText, std::string& errText) {
    OValue& res = in.result;
    for (const auto& k : in.addOrder) res.set(k, fromJson(in.addFields[k]));
    if (in.fallbackUsed) res.set("fallback_used", strV(*in.fallbackUsed));
    const mg::Json resJson = toJson(res);
    const std::string outcome = strOf(res.get("outcome"));
    auto relOut = [&](const fs::path& p) { return relativeUtf8(p, in.root); };
    std::string resText;
    try {
        resText = dumps(resJson, Form::Pretty);
    } catch (const CanonError&) {
        errText += "error: technical_failure: a non-finite number in the analysis result (result.json is never written "
                   "with NaN or Infinity)\n";
        return kExitValidation;
    }
    if (!writeBytes(in.out / "result.json", resText)) {
        errText += "error: output folder not writable: " + relOut(in.out) + "\n";
        return kExitIo;
    }
    const std::string md = renderMd(res);
    if (!writeBytes(in.out / "result.md", md)) {
        errText += "error: output folder not writable: " + relOut(in.out) + "\n";
        return kExitIo;
    }
    for (const auto& w : wordingProblems(md))
        in.deviations.push_back("wording guard: result.md line " + std::to_string(w.line) + " " + w.rule + " (" + w.text + ")");
    std::string dev = "# Deviations " + in.entryId + "\n";
    if (in.deviations.empty()) dev += "\nnone";
    for (const auto& d : in.deviations) dev += "\n- " + d;
    if (in.notes.size() > 0) {
        dev += "\n\n## Notes\n";
        for (const auto& n : in.notes.asArray()) dev += "\n- " + pyStrO(fromJson(n));
    }
    mg::Json man = in.manifest;
    man["outcome"] = mg::Json(outcome);
    man["exit_code"] = mg::Json(in.exitCode);
    if (const OValue* ov = res.get("overrides")) man["overrides"] = toJson(*ov);
    if (in.rawTables.isObject() && in.rawTables.size() > 0) man["raw_tables"] = in.rawTables;
    if (in.inputsRead.isArray() && in.inputsRead.size() > 0) man["inputs_read"] = in.inputsRead;  // MG-943 T003
    const std::string section = renderDeviationSection(deviationReportOf(in.out, in.root, &man));
    if (!writeBytes(in.out / "deviations.md", mergeDeviationSection(dev + "\n", section))) {
        errText += "error: output folder not writable: " + relOut(in.out) + "\n";
        return kExitIo;
    }
    std::string manText;
    try {
        manText = dumps(man, Form::Pretty);
    } catch (const CanonError&) {
        errText += "error: technical_failure: a non-finite number in the run manifest\n";
        return kExitValidation;
    }
    if (!writeBytes(in.out / "manifest.json", manText)) {
        errText += "error: output folder not writable: " + relOut(in.out) + "\n";
        return kExitIo;
    }
    if (in.evidenceDir) {
        const fs::path ev = resolvePath(*in.evidenceDir);
        std::error_code ec;
        fs::create_directories(ev, ec);
        mg::Json files = mg::Json::object();
        for (const char* name : kRunFiles) {
            fs::copy_file(in.out / name, ev / name, fs::copy_options::overwrite_existing, ec);
            if (ec) {
                errText += "error: evidence folder not writable: " + relOut(ev) + "\n";
                return kExitIo;
            }
            files[name] = mg::Json(fileSha256(ev / name).value_or(""));
        }
        mg::Json rr = mg::Json::object();
        rr["command"] = mg::Json("mg_evidence run --entry " + in.printableArgv);
        rr["exit_code"] = mg::Json(in.exitCode);
        rr["outcome"] = mg::Json(outcome);
        rr["files_sha256"] = files;
        rr["revision"] = in.drivingCommit.empty() ? mg::Json() : mg::Json(in.drivingCommit);
        if (!writeBytes(ev / "runner-run.json", dumps(rr, Form::Pretty))) {
            errText += "error: evidence folder not writable: " + relOut(ev) + "\n";
            return kExitIo;
        }
    }
    std::string reason;
    if (truthyO(res.get("reason")) && (outcome == "not_run" || outcome == "not_estimable")) reason = ": " + strOf(res.get("reason"));
    outText += "outcome: " + outcome + reason + "\n";
    return in.exitCode;
}

}  // namespace mgevidence::run
