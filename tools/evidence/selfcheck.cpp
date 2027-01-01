// See selfcheck.h. Python: scripts/experiments/evidence.py lines 583-731 and run_experiment.py version_json,
// qt_path_env and check_evidence_build. One deliberate difference (MG-908 FR-006): the outbound probe runs under the
// repository's observer `mg_repo_check offline-probe watch --allow-loopback` (a separate program, so mg_evidence links
// no network library) instead of the Python endpoint poller; selfcheck-probe.json holds the observer record, and an
// observer that is missing or reports an error fails the check ("observer error: ...").
#include "selfcheck.h"

#include "canonjson.h"
#include "cli.h"
#include "experiments.h"
#include "proc.h"
#include "registry.h"

#include <algorithm>
#include <cstdlib>
#include <set>

namespace mgevidence {

namespace {

const std::vector<std::string> kStudioClis = {"midigenesis", "midigenesis_ws", "midigenesis_ws_mcp",
                                              "midigenesis_studio_core"};
const std::vector<std::pair<std::string, std::string>> kVersionFields = {
    {"sourceCommit", "source_commit"}, {"buildType", "build_type"}, {"fpMode", "fp_mode"}, {"qt", "qt"},
    {"compiler", "compiler"}};
const std::set<std::string> kPipelineFiles = {"plan.json",     "summary.json",         "run.log",
                                              "journal.jsonl", "resume.json",          "selfcheck.json",
                                              "selfcheck-probe.json", "bundle.zip",    "bundle-manifest.json"};

const mg::Json* member(const mg::Json& o, const std::string& k) {
    if (!o.isObject()) return nullptr;
    const auto it = o.asObject().find(k);
    return it == o.asObject().end() ? nullptr : &it->second;
}
mg::Json get(const mg::Json& o, const std::string& k) {
    const auto* v = member(o, k);
    return v ? *v : mg::Json();
}
bool truthy(const mg::Json& v) {
    switch (v.type()) {
        case mg::Json::Type::Null: return false;
        case mg::Json::Type::Bool: return v.asBool();
        case mg::Json::Type::Int: return v.asInt() != 0;
        case mg::Json::Type::Double: return v.asDouble() != 0.0;
        case mg::Json::Type::String: return !v.asString().empty();
        case mg::Json::Type::Array: return !v.asArray().empty();
        default: return !v.asObject().empty();
    }
}
bool same(const mg::Json& a, const mg::Json& b) { return dumps(a, Form::Compact) == dumps(b, Form::Compact); }
std::string pyStr(const mg::Json& v) { return v.isString() ? v.asString() : pyRepr(v); }
std::string join(const std::vector<std::string>& v, const char* sep) {
    std::string out;
    for (std::size_t i = 0; i < v.size(); ++i) out += (i ? sep : "") + v[i];
    return out;
}
std::string folderOf(const std::string& id) {
    std::string n = id.size() > 1 ? id.substr(1) : std::string();
    while (n.size() < 2) n = "0" + n;
    return "E-" + n;
}

mg::Json line(const char* phase, const char* check, bool ok, const std::string& detail,
              const std::optional<mg::Json>& observed = std::nullopt) {
    mg::Json o = mg::Json::object();
    o["phase"] = mg::Json(phase);
    o["check"] = mg::Json(check);
    o["status"] = mg::Json(ok ? "pass" : "fail");
    o["detail"] = mg::Json(detail);
    if (observed && !observed->isNull()) o["observed"] = *observed;
    return o;
}

std::optional<mg::Json> previous(const fs::path& run, const std::string& check) {
    const auto old = readJson(run / "selfcheck.json");
    if (!old) return std::nullopt;
    if (const auto* checks = member(*old, "checks"); checks && checks->isArray())
        for (const auto& c : checks->asArray())
            if (get(c, "check").isString() && get(c, "check").asString() == check) return get(c, "observed");
    return std::nullopt;
}

// run_experiment.qt_path_env: the Qt bin folder appended to PATH when a CMakeCache.txt beside or above names Qt6_DIR.
void addQtPath(const fs::path& folder) {
    for (const fs::path& cache : {folder.parent_path() / "CMakeCache.txt", folder / "CMakeCache.txt"}) {
        std::error_code ec;
        if (!fs::is_regular_file(cache, ec)) continue;
        const auto text = readBytes(cache);
        if (!text) continue;
        for (std::string l : splitLf(crlfToLf(*text))) {
            if (l.rfind("Qt6_DIR:", 0) != 0) continue;
            const std::size_t eq = l.find('=');
            std::string v = eq == std::string::npos ? std::string() : l.substr(eq + 1);
            while (!v.empty() && (v.back() == ' ' || v.back() == '\r' || v.back() == '\t')) v.pop_back();
            while (!v.empty() && (v.front() == ' ' || v.front() == '\t')) v.erase(0, 1);
            fs::path bin = pathFromUtf8(v).parent_path().parent_path().parent_path() / "bin";
            const char* old = std::getenv("PATH");
#if defined(_WIN32)
            const std::string sep = ";";
            const std::string value = std::string(old ? old : "") + sep + bin.make_preferred().string();
            _putenv_s("PATH", value.c_str());
#else
            const std::string value = std::string(old ? old : "") + ":" + bin.string();
            setenv("PATH", value.c_str(), 1);
#endif
            return;
        }
    }
}

// run_experiment.version_json: (document or nullopt, detail).
std::pair<std::optional<mg::Json>, std::string> versionJson(const fs::path& exe) {
    const auto r = runProgram(pathToUtf8(exe), {"--version", "--json"}, fs::current_path());
    if (r.rc == -1) return {std::nullopt, "could not run: OSError"};
    if (r.rc != 0) return {std::nullopt, "exit " + std::to_string(r.rc)};
    std::vector<std::string> lines;
    for (auto& l : splitLf(crlfToLf(r.out))) {
        std::string t = l;
        while (!t.empty() && (t.back() == ' ' || t.back() == '\t' || t.back() == '\r')) t.pop_back();
        lines.push_back(t);
    }
    while (!lines.empty() && lines.back().empty()) lines.pop_back();
    if (lines.empty()) return {std::nullopt, "output is not JSON"};
    std::string why;
    const auto doc = parseJson(lines.back(), &why);
    if (!doc) return {std::nullopt, "output is not JSON"};
    if (!doc->isObject()) return {std::nullopt, "output is not a JSON object"};
    return {*doc, "ok"};
}

// run_experiment.check_evidence_build for the release configuration: (ok, reason, the clis' version documents).
std::tuple<bool, std::string, mg::Json> checkEvidenceBuild(const std::optional<mg::Json>& record, const fs::path& binRoot) {
    mg::Json fields = mg::Json::object();
    const auto* cfgs = record ? member(*record, "configurations") : nullptr;
    if (!record || !record->isObject() || !cfgs || !cfgs->isObject())
        return {false, "wrong_build: evidence-build record missing or without configurations", fields};
    const auto* rec = member(*cfgs, "release");
    if (!rec || !rec->isObject()) return {false, "wrong_build: configuration release not in the evidence-build record", fields};
    const fs::path folder = binRoot / "release";
    std::error_code ec;
    if (!fs::is_directory(folder, ec)) return {false, "wrong_build: configuration folder release missing under --bin-root", fields};
    const auto* clis = member(*rec, "clis");
    if (!clis || !truthy(*clis)) return {false, "wrong_build: configuration release lists no CLI", fields};
    mg::Json want = *rec;
    want["source_commit"] = get(*record, "source_commit");
    std::vector<std::string> names;
    if (clis->isArray())
        for (const auto& n : clis->asArray()) names.push_back(pyStr(n));
    else if (clis->isObject())
        for (const auto& [n, v] : clis->asObject()) names.push_back(n);
    mg::Json done = mg::Json::object();
    for (const auto& name : names) {
        const fs::path p = exePath(folder, name);
        if (!fs::is_regular_file(p, ec)) return {false, "wrong_build: " + name + " missing in release", mg::Json::object()};
        const auto [doc, detail] = versionJson(p);
        if (!doc) return {false, "wrong_build: " + name + " release --version --json " + detail, mg::Json::object()};
        for (const auto& [gotKey, recKey] : kVersionFields)
            if (!same(get(*doc, gotKey), get(want, recKey)))
                return {false, "wrong_build: " + name + " release " + recKey + " " + pyRepr(get(*doc, gotKey)) + " != " +
                                   pyRepr(get(want, recKey)),
                        mg::Json::object()};
        done[name] = *doc;
    }
    return {true, "ok", done};
}

bool violates(const mg::Json& ep) {
    auto host = [](std::string e) {
        const std::size_t c = e.rfind(':');
        if (c != std::string::npos) e.erase(c);
        while (!e.empty() && (e.front() == '[' || e.front() == ']')) e.erase(0, 1);
        while (!e.empty() && (e.back() == '[' || e.back() == ']')) e.pop_back();
        return e;
    };
    auto loop = [](const std::string& h) { return h.rfind("127.", 0) == 0 || h == "::1" || h.rfind("::ffff:127.", 0) == 0; };
    const mg::Json r = get(ep, "remote"), l = get(ep, "local");
    const std::string remote = host(r.isString() ? r.asString() : "");
    if (!remote.empty() && remote != "0.0.0.0" && remote != "::" && !loop(remote)) return true;
    std::string proto = get(ep, "proto").asString(), state = get(ep, "state").asString();
    for (char& c : state) c = static_cast<char>(c >= 'A' && c <= 'Z' ? c - 'A' + 'a' : c);
    const bool listening = proto.rfind("udp", 0) == 0 || state == "listen" || state == "bound";
    return listening && !loop(host(l.isString() ? l.asString() : ""));
}

std::vector<mg::Json> preflight(const fs::path& root, const mg::Json& reg, const SelfcheckOptions& o, const fs::path& run,
                                bool save) {
    std::vector<mg::Json> lines;
    const mg::Json res = checkRegistry(root, reg);
    std::vector<std::string> bad;
    for (const auto& p : res["problems"].asArray()) bad.push_back(p.asString());
    for (const auto& e : res["entry_hash_mismatch"].asArray())
        bad.push_back(e.asString() + ": entry sha256 differs from the preregistered text");
    mg::Json obs1 = mg::Json::object();
    obs1["problems"] = mg::Json(static_cast<std::int64_t>(res["problems"].asArray().size()));
    obs1["stale"] = res["entry_hash_mismatch"];
    lines.push_back(line("pre", "entry_hashes", bad.empty(),
                         bad.empty() ? std::to_string(res["entries"].asInt()) + " entries match" : join(bad, "; "), obs1));

    const fs::path fmPath = root / kFixtureManifestFile;
    const auto fm = readJson(fmPath);
    std::error_code ec;
    mg::Json obs = mg::Json::object();
    const auto fmSha = fs::is_regular_file(fmPath, ec) ? fileSha256Lf(fmPath) : std::nullopt;
    obs["sha256"] = fmSha ? mg::Json(*fmSha) : mg::Json();
    obs["set_sha256"] = fm ? get(*fm, "set_sha256") : mg::Json();
    std::optional<mg::Json> record = o.binRoot ? readJson(root / kEvidenceBuildFile) : std::nullopt;
    if (o.binRoot && o.cleanroomRecord) {  // MG-769 amendment 001 ruling (b)
        const auto cr = readJson(*o.cleanroomRecord);
        record = cr && cr->isObject() ? std::optional<mg::Json>((*cr)["evidence_build"]) : std::nullopt;
    }
    const auto old = previous(run, "fixture_manifest");
    std::string why;
    if (!fm || !fm->isObject()) why = "manifest missing or not JSON";
    else if (record && record->isObject() && !same(get(*record, "fixture_set_sha256"), obs["set_sha256"]))
        why = "set " + pyStr(obs["set_sha256"]) + " != evidence build " + pyStr(get(*record, "fixture_set_sha256"));
    else if (old && old->isObject() && !same(get(*old, "sha256"), obs["sha256"]))
        why = "manifest sha256 differs from the one this run recorded (" + pyStr(get(*old, "sha256")) + ")";
    lines.push_back(line("pre", "fixture_manifest", why.empty(), why.empty() ? "manifest present and unchanged" : why, obs));

    const fs::path folder = o.binRoot ? fs::absolute(*o.binRoot).lexically_normal() / "release"
                                      : fs::absolute(*o.devBin).lexically_normal();
    bool ok = false;
    mg::Json fields = mg::Json::object();
    if (o.binRoot) {
        auto [k, w, f] = checkEvidenceBuild(record, fs::absolute(*o.binRoot).lexically_normal());
        ok = k;
        why = w;
        fields = f;
        addQtPath(folder);
    } else {
        addQtPath(folder);
        why.clear();
        for (const auto& name : kStudioClis) {
            const fs::path p = exePath(folder, name);
            if (!fs::is_regular_file(p, ec)) continue;
            const auto [doc, detail] = versionJson(p);
            std::vector<std::string> missing;
            for (const auto& [k, _] : kVersionFields)
                if (!doc || !member(*doc, k)) missing.push_back(k);
            fields[name] = doc ? *doc : mg::Json();
            if ((!doc || !missing.empty()) && why.empty())
                why = "wrong_build: " + name + " --version --json " + (!doc ? detail : "lacks " + join(missing, ", "));
        }
        const auto prior = readJson(run / "selfcheck.json");
        const bool devPrior = prior && get(*prior, "mode").isString() && get(*prior, "mode").asString() == "dev";
        const auto oldFields = devPrior ? previous(run, "evidence_build") : std::nullopt;
        if (why.empty() && oldFields && oldFields->isObject() && !same(*oldFields, fields))
            why = "wrong_build: --version --json fields differ from the ones this run recorded";
        ok = why.empty() && !fields.asObject().empty();
        if (why.empty() && fields.asObject().empty()) why = "wrong_build: no studio CLI in the binary folder";
    }
    lines.push_back(line("pre", "evidence_build", ok, ok ? "version fields match (binary sha256 informational)" : why, fields));

    // Outbound probe under the observer.
    std::vector<std::string> cmd;
    if (o.probeCmd) {
        std::string err;
        const auto parsed = parseJson(*o.probeCmd, &err);
        if (!parsed || !parsed->isArray() || parsed->asArray().empty())
            throw EvidenceError(kExitUsage, "evidence.usage.probe_cmd", "--probe-cmd must be a JSON list of strings");
        for (const auto& a : parsed->asArray()) cmd.push_back(pyStr(a));
    } else {
        cmd = {pathToUtf8(exePath(folder, "midigenesis_studio_core")), "--version", "--json"};
    }
    const fs::path observer = o.observer ? *o.observer : exePath(programDir(), "mg_repo_check");
    // --root: mg_repo_check otherwise looks for CMakePresets.json above the current folder (a planted root has none);
    // the observer reads no repository file in watch mode.
    std::vector<std::string> args = {"offline-probe", "--root", pathToUtf8(root), "watch", "--allow-loopback",
                                     "--timeout", "120", "--"};
    args.insert(args.end(), cmd.begin(), cmd.end());
    mg::Json probe;
    std::string observerError;
    if (!fs::is_regular_file(observer, ec)) {
        observerError = "observer " + pathToUtf8(observer.filename()) + " not found";
    } else {
        const auto r = runProgram(pathToUtf8(observer), args, fs::current_path());
        std::string perr;
        const auto doc = r.rc == -1 ? std::nullopt : parseJson(r.out, &perr);
        if (!doc || !doc->isObject()) {
            std::string text = r.rc == -1 ? std::string("could not start the observer") : crlfToLf(r.out + r.err);
            while (!text.empty() && (text.back() == '\n' || text.back() == ' ')) text.pop_back();
            observerError = text.empty() ? "observer exit " + std::to_string(r.rc) : text;
        } else {
            probe = *doc;
            if (truthy(get(probe, "observer_error"))) observerError = pyStr(get(probe, "observer_error"));
        }
    }
    if (!probe.isObject()) {
        probe = mg::Json::object();
        probe["observer_error"] = mg::Json(observerError);
        probe["endpoints"] = mg::Json::array();
    }
    mg::Json command = mg::Json::array();
    command.push(mg::Json(pathToUtf8(pathFromUtf8(cmd[0]).filename())));
    probe["command"] = command;
    if (save && !atomicWrite(run / "selfcheck-probe.json", dumps(probe, Form::Pretty)))
        throw EvidenceError(kExitIo, "evidence.io.write", "cannot write selfcheck-probe.json");
    std::vector<std::string> hits;
    std::int64_t nHits = 0;
    if (const auto* eps = member(probe, "endpoints"); eps && eps->isArray())
        for (const auto& e : eps->asArray())
            if (violates(e)) {
                ++nHits;
                hits.push_back(pyStr(get(e, "local")) + "->" + (member(e, "remote") ? pyStr(get(e, "remote")) : ""));
            }
    const mg::Json undecided = get(probe, "undecided");  // the observer could not tell whose a forbidden endpoint was
    why = !observerError.empty() ? "observer error: " + observerError
          : truthy(undecided) ? pyStr(undecided)
          : nHits ? "non-loopback endpoint(s): " + join(hits, ", ")
                  : "";
    mg::Json obs4 = mg::Json::object();
    obs4["violations"] = mg::Json(nHits);
    lines.push_back(line("pre", "outbound_probe", why.empty(),
                         why.empty() ? "no non-loopback endpoint during the probe run" : why, obs4));
    return lines;
}

std::vector<mg::Json> postflight(const fs::path& root, const fs::path& run, const mg::Json* given = nullptr) {
    std::vector<std::string> incomplete, logs, devs;
    std::set<std::string> folders;
    const auto summary = given ? std::nullopt : readJson(run / "summary.json");
    const mg::Json* entriesP = given ? given : summary ? member(*summary, "entries") : nullptr;
    std::vector<mg::Json> entries;
    if (!entriesP || !entriesP->isArray()) {
        incomplete.push_back("no summary.json");
        if (const auto plan = readJson(run / "plan.json"))
            if (const auto* pe = member(*plan, "entries"); pe && pe->isArray())
                for (const auto& e : pe->asArray()) {
                    const auto* id = member(e, "id");
                    const std::string s = id ? pyStr(*id) : std::string();
                    if (e.isObject() && s.rfind("E", 0) == 0) folders.insert(folderOf(s));
                }
    } else {
        entries = entriesP->asArray();
    }
    for (const auto& s : entries) {
        const std::string eid = pyStr(get(s, "id"));
        const mg::Json stv = get(s, "status");
        const std::string st = stv.isString() ? stv.asString() : std::string();
        const mg::Json fv = get(s, "folder");
        const std::string fname = truthy(fv) ? pyStr(fv) : folderOf(eid);
        std::optional<mg::Json> res;
        const bool ranOrFailed = st == "ran" || st == "failed";
        if (ranOrFailed) {
            folders.insert(fname);
            res = readJson(run / pathFromUtf8(fname) / "result.json");
        } else if (st == "reused") {
            res = readJson(root / kResultsDir / folderOf(eid) / "result.json");
        } else {
            if (!truthy(get(s, "reason"))) incomplete.push_back(eid + ": status " + pyStr(stv) + " without a reason");
            continue;
        }
        const bool isDict = res && res->isObject();
        const mg::Json prim = isDict ? get(*res, "primary") : mg::Json();
        if (!isDict) incomplete.push_back(eid + ": no result.json");
        else if (!truthy(get(*res, "outcome"))) incomplete.push_back(eid + ": result without outcome");
        else if (get(*res, "outcome").isString() &&
                 (get(*res, "outcome").asString() == "not_run" || get(*res, "outcome").asString() == "not_estimable")) {
            if (!truthy(get(*res, "reason")))
                incomplete.push_back(eid + ": " + get(*res, "outcome").asString() + " without a reason");
        } else if (const mg::Json w = get(*res, "weight");
                   w.isString() && (w.asString() == "census" || w.asString() == "check" || w.asString() == "by_construction")) {
            // MG-3478: census, check and by_construction primaries are counts or pass/fail with no interval or MDE.
        } else if (!prim.isObject() || !member(prim, "interval"))
            incomplete.push_back(eid + ": result without interval");
        else if (get(prim, "mde").isNull())
            incomplete.push_back(eid + ": result without MDE");
        if (!ranOrFailed) continue;
        const fs::path folder = run / pathFromUtf8(fname);
        const auto raw = readBytes(folder / "attempts.jsonl");
        bool readable = raw.has_value();
        std::vector<mg::Json> recs;
        if (readable) {
            // str.splitlines: \n, \r\n and \r end a line (the pipeline writes no other separator)
            std::string t = *raw, cur;
            std::vector<std::string> ls;
            for (std::size_t i = 0; i < t.size(); ++i) {
                if (t[i] == '\n' || t[i] == '\r') {
                    ls.push_back(cur);
                    cur.clear();
                    if (t[i] == '\r' && i + 1 < t.size() && t[i + 1] == '\n') ++i;
                } else {
                    cur.push_back(t[i]);
                }
            }
            if (!cur.empty()) ls.push_back(cur);
            for (const auto& l : ls) {
                if (l.find_first_not_of(" \t\f\v") == std::string::npos) continue;
                std::string why;
                auto v = parseJson(l, &why);
                if (!v) {
                    readable = false;
                    break;
                }
                recs.push_back(*v);
            }
        }
        if (!readable) {
            logs.push_back(eid + ": attempt log missing or not JSON lines");
        } else {
            bool seqOk = true;
            for (std::size_t i = 0; i < recs.size(); ++i) {
                const mg::Json q = get(recs[i], "seq");
                if (!(q.isNumber() && !q.isNull() && q.asDouble() == static_cast<double>(i + 1))) seqOk = false;
            }
            if (!seqOk) logs.push_back(eid + ": attempt log sequence is not 1.." + std::to_string(recs.size()));
            std::int64_t n = 0;
            for (const auto& r : recs)
                if (get(r, "kind").isString() && get(r, "kind").asString() == "exclusion") ++n;
            if (isDict) {
                const mg::Json ex = member(*res, "exclusions") ? get(*res, "exclusions") : mg::Json(0);
                if (!(ex.isNumber() && ex.asDouble() == static_cast<double>(n)))
                    logs.push_back(eid + ": " + std::to_string(n) + " exclusion record(s), result counts " + pyRepr(ex));
            }
        }
        std::error_code ec;
        if (!fs::is_regular_file(folder / "deviations.md", ec)) devs.push_back(eid + ": deviations.md missing");
    }
    if (const auto resume = readJson(run / "resume.json"); resume && resume->isObject())
        if (truthy(get(*resume, "torn")) && !truthy(get(*resume, "deviations")))
            devs.push_back("resume.json: torn journal record not listed as a deviation");
    std::vector<std::string> stray;
    std::error_code ec;
    for (fs::directory_iterator it(run, ec), end; !ec && it != end; it.increment(ec)) {
        const std::string name = pathToUtf8(it->path().filename());
        const bool file = it->is_regular_file(ec), dir = it->is_directory(ec);
        if ((file && kPipelineFiles.count(name)) || (dir && folders.count(name))) continue;
        stray.push_back(name + (dir ? "/" : ""));
    }
    std::sort(stray.begin(), stray.end());
    std::string complete = std::to_string(entries.size()) + " entries complete";
    if (std::any_of(entries.begin(), entries.end(), [](const mg::Json& s) { return truthy(get(s, "skipped")); })) {
        const auto n = std::count_if(entries.begin(), entries.end(), [](const mg::Json& s) {  // MG-3811
            return s["status"].asString() == "ran" || s["status"].asString() == "reused";
        });
        complete = std::to_string(n) + " of " + std::to_string(entries.size()) + " entries complete, " +
                   std::to_string(static_cast<std::ptrdiff_t>(entries.size()) - n) + " not run";
    }
    return {line("post", "results_complete", incomplete.empty(),
                 incomplete.empty() ? complete : join(incomplete, "; ")),
            line("post", "attempt_logs", logs.empty(),
                 logs.empty() ? "attempt logs complete, exclusions counted" : join(logs, "; ")),
            line("post", "deviations_listed", devs.empty(), devs.empty() ? "deviations listed" : join(devs, "; ")),
            line("post", "outputs_declared", stray.empty(),
                 stray.empty() ? "no file outside the declared outputs" : "not declared: " + join(stray, ", "))};
}

}  // namespace

std::vector<mg::Json> selfcheckPreflight(const fs::path& root, const mg::Json& reg, const SelfcheckOptions& o,
                                         const fs::path& run) {
    return preflight(root, reg, o, run, true);
}

std::vector<mg::Json> selfcheckPostflight(const fs::path& root, const fs::path& run, const mg::Json& entries) {
    return postflight(root, run, &entries);
}

// The kinds and what happens to each: specs/5369-mg-5369-dev-selfcheck-keeps-record/data-model.md.
SelfcheckRecord selfcheckRecord(const fs::path& run, const SelfcheckOptions& o) {
    std::error_code ec;
    if (o.binRoot || (!fs::exists(run / "selfcheck.json", ec) && !ec)) return SelfcheckRecord::Written;
    const auto old = readJson(run / "selfcheck.json");
    const auto* m = old ? member(*old, "mode") : nullptr;
    const std::string mode = m && m->isString() ? m->asString() : std::string();
    if (mode == "dev" || mode == "none") return SelfcheckRecord::Written;
    return mode == "registered" ? SelfcheckRecord::KeptRegistered : SelfcheckRecord::KeptUnknown;
}

mg::Json selfcheck(const fs::path& root, const mg::Json& reg, const fs::path& run, const SelfcheckOptions& o, SelfcheckRecord record) {
    const bool save = record == SelfcheckRecord::Written;
    std::vector<mg::Json> lines;
    if (o.phase != "post") lines = preflight(root, reg, o, run, save);
    if (o.phase != "pre")
        for (auto& l : postflight(root, run)) lines.push_back(std::move(l));
    mg::Json checks = mg::Json::array();
    bool failed = false;
    for (auto& l : lines) {
        failed = failed || l["status"].asString() == "fail";
        checks.push(std::move(l));
    }
    mg::Json doc = mg::Json::object();
    doc["schema"] = mg::Json(kSelfcheckSchema);
    doc["phase"] = mg::Json(o.phase);
    doc["mode"] = mg::Json(o.binRoot ? "registered" : o.devBin ? "dev" : "none");
    doc["checks"] = std::move(checks);
    doc["outcome"] = mg::Json(failed ? "selfcheck_failed" : "pass");
    if (save && !atomicWrite(run / "selfcheck.json", dumps(doc, Form::Pretty)))
        throw EvidenceError(kExitIo, "evidence.io.write", "cannot write selfcheck.json");
    return doc;
}

}  // namespace mgevidence
