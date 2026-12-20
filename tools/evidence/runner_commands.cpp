// Registrations of the MG-915 commands: preflight, result check, result wording, deviations, deviation-summary (the
// runner checks of run_experiment.py and evidence.py wording).
#include "canonjson.h"
#include "cli.h"
#include "deviations.h"
#include "experiments.h"
#include "freeze.h"
#include "pyvalue.h"
#include "run_preflight.h"
#include "runner_checks.h"

#include <algorithm>

namespace mgevidence {

namespace {

fs::path rootOf(const Args& a) { return fs::absolute(pathFromUtf8(a.value("root").value_or("."))).lexically_normal(); }
fs::path argPath(const std::string& s) { return fs::absolute(pathFromUtf8(s)).lexically_normal(); }

// str(Path(x)) as Python prints it on this platform
std::string shownPath(const fs::path& p) {
#if defined(_WIN32)
    std::string s = pathToUtf8(p);
    std::replace(s.begin(), s.end(), '/', '\\');
    return s;
#else
    return pathToUtf8(p);
#endif
}

mg::Json strings(const std::vector<std::string>& v) {
    mg::Json a = mg::Json::array();
    for (const auto& s : v) a.push(mg::Json(s));
    return a;
}

Command preflightCommand() {
    Command c;
    c.name = "preflight";
    c.summary = "the runner's checks of one entry before its analysis (run_experiment.py steps entry_hash .. method_gate)";
    c.schema = kPreflightSchema;
    c.usage = "--entry Exx [--root DIR] [--bin-root DIR [--cleanroom-record FILE] | --dev-bin DIR] [--dry-run] [--mock] [--use-fallback]";
    c.valueOptions = {"root", "entry", "bin-root", "dev-bin", "cleanroom-record"};
    c.flagOptions = {"dry-run", "mock", "use-fallback"};
    c.run = [](const Args& a) {
        PreflightOptions o;
        const auto e = a.value("entry");
        if (!e) throw EvidenceError(kExitUsage, "evidence.usage.entry", "--entry Exx is required");
        o.entry = *e;
        if (auto b = a.value("bin-root")) o.binRoot = argPath(*b);
        if (auto cr = a.value("cleanroom-record")) o.cleanroomRecord = argPath(*cr);
        if (auto d = a.value("dev-bin")) o.devBin = argPath(*d);
        o.dryRun = a.flag("dry-run");
        o.mock = a.flag("mock");
        o.useFallback = a.flag("use-fallback");
        Preflight p = runPreflight(rootOf(a), o);
        Outcome out = Outcome::ok(p.report);
        out.exit = p.exit;
        return out;
    };
    return c;
}

Command resultCheckCommand() {
    Command c;
    c.name = "result check";
    c.summary = "validate an analysis result (run_experiment.validate) and the cluster-count gate";
    c.schema = kResultCheckSchema;
    c.usage = "--entry Exx --result FILE [--clusters N[,N...]] [--root DIR]";
    c.valueOptions = {"root", "entry", "result", "clusters"};
    c.run = [](const Args& a) {
        const auto e = a.value("entry");
        const auto file = a.value("result");
        if (!e || !file) throw EvidenceError(kExitUsage, "evidence.usage.argument", "--entry Exx and --result FILE are required");
        std::vector<long long> counts;
        if (auto cl = a.value("clusters")) {
            std::string cur;
            for (char ch : *cl + ",") {
                if (ch == ',') {
                    if (!cur.empty()) {
                        try {
                            std::size_t used = 0;
                            counts.push_back(std::stoll(cur, &used));
                            if (used != cur.size()) throw std::invalid_argument(cur);
                        } catch (const std::exception&) {
                            throw EvidenceError(kExitUsage, "evidence.usage.clusters", "--clusters takes comma-separated integers");
                        }
                    }
                    cur.clear();
                } else if (ch != ' ') cur.push_back(ch);
            }
        }
        const fs::path root = rootOf(a);
        std::string eid = *e;
        for (char& ch : eid)
            if (ch >= 'a' && ch <= 'z') ch = static_cast<char>(ch - 'a' + 'A');
        const FreezeLoad l = loadFreezeEntries(root);
        const FreezeEntry* entry = l.find(eid);
        if (!entry)
            throw EvidenceError(kExitUsage, "evidence.usage.entry", "entry " + eid + " is not registered in " + kExperimentsFile);
        const auto bytes = readBytes(argPath(*file));
        if (!bytes) throw EvidenceError(kExitIo, "evidence.io.read", "cannot read the result file");
        std::string why;
        const auto res = parseJson(*bytes, &why);
        if (!res) throw EvidenceError(kExitValidation, "evidence.validation.json", "result file: " + why);
        const auto reg = readJson(root / pathFromUtf8(kMultiplicityFile));
        const auto cluster = clusterCountReason(root, entry->confirmatory, counts);
        const auto problems = validateResult(*res, eid, entry->confirmatory, reg ? *reg : mg::Json());
        mg::Json r = mg::Json::object();
        r["schema"] = mg::Json(kResultCheckSchema);
        r["entry"] = mg::Json(eid);
        r["outcome"] = mg::Json(problems.empty() && !cluster ? "valid" : "invalid");
        r["problems"] = strings(problems);
        r["cluster_reason"] = cluster ? mg::Json(*cluster) : mg::Json();
        return Outcome::ok(r);
    };
    return c;
}

Command wordingCommand() {
    Command c;
    c.name = "result wording";
    c.summary = "the MG-708 wording guard over result.md files (evidence.py wording); exit 5 on a violation";
    c.schema = kWordingSchema;
    c.usage = "[FILE...] [--root DIR]";
    c.valueOptions = {"root"};
    c.maxPositional = 100000;
    c.run = [](const Args& a) {
        const fs::path root = rootOf(a);
        std::vector<fs::path> files;
        for (const auto& p : a.positional) files.push_back(argPath(p));
        if (files.empty()) {
            std::error_code ec;
            const fs::path base = root / pathFromUtf8(kResultsFolder);
            for (fs::recursive_directory_iterator it(base, ec), end; !ec && it != end; it.increment(ec))
                if (it->is_regular_file(ec) && it->path().filename() == "result.md") files.push_back(it->path());
            std::sort(files.begin(), files.end(), [&](const fs::path& x, const fs::path& y) {
                std::string sx = pathToUtf8(x), sy = pathToUtf8(y);
#if defined(_WIN32)
                for (auto* s : {&sx, &sy})
                    for (char& ch : *s)
                        if (ch >= 'A' && ch <= 'Z') ch = static_cast<char>(ch - 'A' + 'a');
#endif
                return sx < sy;
            });
        }
        std::string text;
        mg::Json rows = mg::Json::array();
        mg::Json unreadable = mg::Json::array();
        long long violations = 0;
        for (const auto& f : files) {
            const auto bytes = readBytes(f);
            if (!bytes) {
                unreadable.push(mg::Json(relativeUtf8(f, root)));
                continue;
            }
            mg::Json probs = mg::Json::array();
            for (const auto& v : wordingProblems(*bytes)) {
                text += shownPath(f) + ":" + std::to_string(v.line) + ": " + v.rule + " (" + v.text + ")\n";
                mg::Json x = mg::Json::object();
                x["line"] = mg::Json(v.line);
                x["rule"] = mg::Json(v.rule);
                x["text"] = mg::Json(v.text);
                probs.push(x);
                ++violations;
            }
            mg::Json fr = mg::Json::object();
            fr["file"] = mg::Json(relativeUtf8(f, root));
            fr["problems"] = probs;
            rows.push(fr);
        }
        text += "{\"schema\": \"midigenesis.r6.wording_guard.v1\", \"files\": " + std::to_string(files.size()) +
                ", \"violations\": " + std::to_string(violations) + ", \"unreadable\": " + std::to_string(unreadable.size()) + "}\n";
        mg::Json r = mg::Json::object();
        r["schema"] = mg::Json(kWordingSchema);
        r["files"] = rows;
        r["violations"] = mg::Json(static_cast<std::int64_t>(violations));
        r["unreadable"] = unreadable;
        Outcome o = Outcome::ok(r);
        o.exit = unreadable.size() > 0 ? kExitIo : (violations > 0 ? kExitValidation : kExitOk);
        o.text = text;
        return o;
    };
    return c;
}

Command deviationsCommand() {
    Command c;
    c.name = "deviations";
    c.summary = "the generated deviation report of one run folder (run_experiment.py deviations); --write merges it into deviations.md";
    c.schema = "midigenesis.r6.deviations.v1";
    c.usage = "RUN_DIR [--write] [--root DIR]";
    c.valueOptions = {"root"};
    c.flagOptions = {"write"};
    c.minPositional = 1;
    c.maxPositional = 1;
    c.run = [](const Args& a) {
        const fs::path dir = argPath(a.positional[0]);
        const mg::Json rep = deviationReportOf(dir, rootOf(a));
        if (a.flag("write")) {
            const fs::path p = dir / "deviations.md";
            const std::string old = readBytes(p).value_or("");
            if (!writeBytes(p, mergeDeviationSection(old, renderDeviationSection(rep))))
                throw EvidenceError(kExitIo, "evidence.io.write", "cannot write deviations.md");
        }
        Outcome o = Outcome::ok(rep);
        o.text = dumps(rep, Form::Pretty);
        return o;
    };
    return c;
}

Command summaryCommand() {
    Command c;
    c.name = "deviation-summary";
    c.summary = "the round deviation summary over run folders (run_experiment.py deviation-summary)";
    c.schema = "mg.evidence.deviation_summary/1";
    c.usage = "RUN_DIR... [--out FILE] [--root DIR]";
    c.valueOptions = {"root", "out"};
    c.minPositional = 1;
    c.maxPositional = 100000;
    c.run = [](const Args& a) {
        std::vector<mg::Json> reports;
        for (const auto& d : a.positional) reports.push_back(deviationReportOf(argPath(d), rootOf(a)));
        const std::string text = renderDeviationSummary(reports);
        mg::Json r = mg::Json::object();
        r["text"] = mg::Json(text);
        Outcome o = Outcome::ok(r);
        if (auto out = a.value("out")) {
            if (!writeBytes(argPath(*out), text)) throw EvidenceError(kExitIo, "evidence.io.write", "cannot write --out");
            o.text = std::string();
        } else {
            o.text = text;
        }
        return o;
    };
    return c;
}

Command runPreflightCommand() {
    Command c;
    c.name = "run-preflight";
    c.summary = "the one registered-run preflight for start, retry and resume (owner decision 97; see run_preflight.h)";
    c.schema = kRunPreflightSchema;
    c.usage = "--entry Exx --bin-root DIR [--cleanroom-record FILE] | --evidence-record FILE --revision REV | --profile FILE [--phase start|retry|resume] "
              "[--run-dir DIR] [--spend-journal FILE] [--cell FILE --previous-cell FILE] [--root DIR]";
    c.valueOptions = {"root", "entry", "bin-root", "dev-bin", "cleanroom-record", "evidence-record", "phase", "revision", "profile", "run-dir",
                      "spend-journal", "cell", "previous-cell"};
    c.flagOptions = {"dry-run", "mock"};
    c.run = [](const Args& a) {
        RunPreflightOptions o;
        const auto e = a.value("entry");
        if (!e) throw EvidenceError(kExitUsage, "evidence.usage.entry", "--entry Exx is required");
        o.base.entry = *e;
        if (auto b = a.value("bin-root")) o.base.binRoot = argPath(*b);
        if (auto cr = a.value("cleanroom-record")) o.base.cleanroomRecord = argPath(*cr);
        if (auto d = a.value("dev-bin")) o.base.devBin = argPath(*d);
        o.base.dryRun = a.flag("dry-run");
        o.base.mock = a.flag("mock");
        o.phase = a.value("phase").value_or("start");
        o.revision = a.value("revision");
        if (auto v = a.value("profile")) o.profile = argPath(*v);
        if (auto v = a.value("run-dir")) o.runDir = argPath(*v);
        if (auto v = a.value("spend-journal")) o.spendJournal = argPath(*v);
        if (auto v = a.value("cell")) o.cell = argPath(*v);
        if (auto v = a.value("previous-cell")) o.previousCell = argPath(*v);
        mg::Json r = mg::Json::object();
        r["schema"] = mg::Json(kRunPreflightSchema);
        r["phase"] = mg::Json(o.phase);
        // MG-1743: a future freeze's record outside the root; --bin-root comes from it when not given
        if (auto er = a.value("evidence-record")) {
            if (o.base.cleanroomRecord)
                throw EvidenceError(kExitUsage, "evidence.usage.evidence_record",
                                    "--evidence-record and --cleanroom-record exclude each other");
            const EvidenceRecordCheck chk = checkEvidenceRecord(rootOf(a), argPath(*er), o.base.binRoot);
            if (!chk.code.empty()) {
                r["entry"] = mg::Json(*e);
                r["steps"] = mg::Json::array();
                r["outcome"] = mg::Json("refused");
                r["refusal"] = mg::Json::object();
                r["refusal"]["code"] = mg::Json(chk.code);
                r["refusal"]["reason"] = mg::Json(chk.code + ": " + chk.reason);
                Outcome out = Outcome::ok(r);
                out.exit = kExitRefused;
                return out;
            }
            o.base.evidenceRecord = argPath(*er);
            o.base.binRoot = chk.binRoot;
        }
        Preflight p;
        if (!o.base.binRoot || o.base.devBin || o.base.dryRun || o.base.mock) {
            // a dry, mock or development run never authorizes execution
            r["entry"] = mg::Json(*e);
            r["steps"] = mg::Json::array();
            r["outcome"] = mg::Json("refused");
            r["refusal"] = mg::Json::object();
            r["refusal"]["code"] = mg::Json("not_registered");
            r["refusal"]["reason"] =
                mg::Json("not_registered: only a registered run (--bin-root, no --dry-run, --mock or --dev-bin) is checked here");
            Outcome out = Outcome::ok(r);
            out.exit = kExitRefused;
            return out;
        }
        p = runSharedPreflight(rootOf(a), o);
        for (const auto& [k, v] : p.report.asObject())
            if (k != "schema") r[k] = v;
        Outcome out = Outcome::ok(r);
        out.exit = p.exit;
        return out;
    };
    return c;
}

}  // namespace

std::vector<Command> runnerCommands() {
    return {preflightCommand(), runPreflightCommand(), resultCheckCommand(), wordingCommand(), deviationsCommand(), summaryCommand()};
}

}  // namespace mgevidence
