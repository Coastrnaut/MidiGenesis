// MG-970 (Round 7 HB): governance.r6_bundle_volatile_split, converted from
// tests/r6/pipeline/bundle/test_bundle_volatile_split.py. `mg_evidence bundle write` and `run-all` as subprocesses: no
// content entry of a planted run's bundle (and of the committed synthetic run folder's) holds a volatile key name, an
// ISO 8601 timestamp or an absolute path; the environment part holds the run log, the raw manifests with their start
// and end UTC and environment.json with the host and the runtime block (chore C30(b)); a volatile key nested in a list
// is absent from the content copy and present in the raw copy; a planted mg_job_run fallback line is recorded as
// job_desktop "fallback:<reason>". The volatile key names and the timestamp and path patterns are hand-written
// constants (the old harness imported them from evidence.py).
// Assertion ids: specs/970-mg-970-convert-bundle-cleanroom-selfcheck/evidence/map-test_bundle_volatile_split.md.
//   mg_core_tests r6_bundle_volatile_split --mg-evidence EXE --midigenesis EXE --studio-core EXE --python EXE --source DIR
#include "files.h"
#include "hb_evidence.h"
#include "hb_pipeline_root.h"
#include "hb_zip.h"
#include "mg_temp_dir.h"
#include "mg_test_main.h"
#include "report.h"

#include <fstream>
#include <regex>
#include <system_error>

namespace {

namespace fs = std::filesystem;
using hb::Bins;

// The volatile key names of the bundle's content/environment split (Paper v2 evidence bundle rules).
const char* const kVolatileKeys[] = {
    "started_utc", "ended_utc", "utc", "timestamp", "duration_s", "duration_ms", "elapsed_s", "elapsed_ms", "host",
    "hostname", "pid", "cwd", "binary_sha256_informational", "envelope_sha256", "manifest_sha256", "samples",
    "achieved_interval_ms", "bound_sweeps", "recorded_inputs", "run_environment"};
const std::regex kIso(R"(\d{4}-\d\d-\d\dT\d\d:\d\d(?::\d\d)?(?:\.\d+)?(?:Z|[+-]\d\d:?\d\d))");
const std::regex kAbs(R"((?:\b[A-Za-z]:[\\/]|\\\\[^\\\s])[^\s"'<>|*?]*)");
const std::regex kUnixAbs(R"("/[A-Za-z])");

mgh::JsonValue parsed(const hb::zip::Archive& z, const std::string& name) {
    const auto* e = z.find(name);
    if (!e) return mgh::JsonValue();
    try {
        return mgh::parseJson(e->data);
    } catch (const std::exception&) {
        return mgh::JsonValue();
    }
}

bool truthy(const mgh::JsonValue* v) {
    if (!v) return false;
    switch (v->kind) {
        case mgh::JsonValue::Kind::Null: return false;
        case mgh::JsonValue::Kind::Bool: return v->boolean;
        case mgh::JsonValue::Kind::String: return !v->text.empty();
        case mgh::JsonValue::Kind::Number: return v->text.find_first_not_of("0.-+eE") != std::string::npos;
        case mgh::JsonValue::Kind::Array: return !v->items.empty();
        case mgh::JsonValue::Kind::Object: return !v->members.empty();
    }
    return false;
}

// test_bundle_volatile_split.scan: content entries free of volatile keys, timestamps and paths; the environment part
// holds the host, the run log and the runtime block.
hb::zip::Archive scan(mgh::Report& rep, const fs::path& zpath, const std::string& label) {
    auto z = hb::zip::read(zpath);
    std::string found;
    for (const auto& e : z.entries) {
        if (e.name.rfind("content/", 0) != 0 || (e.name.size() >= 4 && e.name.compare(e.name.size() - 4, 4, ".mid") == 0))
            continue;
        std::string keys;
        for (const char* k : kVolatileKeys)
            if (e.data.find(std::string("\"") + k + "\"") != std::string::npos) keys += std::string(k) + " ";
        std::smatch iso, path;
        const bool hasIso = std::regex_search(e.data, iso, kIso);
        const bool hasPath = std::regex_search(e.data, path, kAbs) || std::regex_search(e.data, path, kUnixAbs);
        if (!keys.empty() || hasIso || hasPath)
            found += label + " " + e.name + ": keys [" + keys + "] timestamp " + (hasIso ? iso.str(0) : "None") +
                     " path " + (hasPath ? path.str(0) : "None") + "; ";
    }
    rep.check(z.ok && found.empty(), "BVS-001", found + z.error);
    const auto env = parsed(z, "environment/environment.json");
    rep.check(truthy(env.find("host")) && z.find("environment/raw/run.log"), "BVS-002",
              label + ": environment part lacks the host or the run log");
    const auto* rt = env.find("runtime");
    std::string keys;
    if (rt)
        for (const auto& [k, v] : rt->members) keys += k + ",";
    rep.check(rt && keys == "crt_mode,job_desktop,math_runtime,note,ucrtbase," && truthy(rt->find("math_runtime")),
              "BVS-003", label + ": environment.json runtime block " + (rt ? mgh::canonical(*rt) : "{}"));
    return z;
}

void fixture(mgh::Report& rep, const Bins& bins, const fs::path& tmp) {
    const fs::path run = tmp / "fixture-run";
    std::error_code ec;
    fs::copy(bins.source / "tests/r6/pipeline/bundle/fixture-run", run, fs::copy_options::recursive, ec);
    {
        std::ofstream log(run / "run.log", std::ios::binary | std::ios::app);  // C30(b) planted desktop fallback
        log << "mg_job_run: no private desktop (planted reason); children use the current desktop\n";
    }
    hb::runEvidence(bins, {"bundle", "write", run.string()}, {}, tmp, 300);
    const auto z = scan(rep, run / "bundle.zip", "fixture");
    const auto env = parsed(z, "environment/environment.json");
    const auto* rt = env.find("runtime");
    const std::string desk = rt ? hb::text(rt->find("job_desktop")) : "";
    rep.check(desk == "fallback:planted reason", "BVS-004", "planted desktop fallback recorded as '" + desk + "'");
    const auto content = parsed(z, "content/summary.json");
    const auto raw = parsed(z, "environment/raw/summary.json");
    const auto* cp = content.find("probe");
    const auto* rp = raw.find("probe");
    const bool contentPid = cp && !cp->items.empty() && cp->items[0].find("pid");
    const bool rawPid = rp && !rp->items.empty() && hb::text(rp->items[0].find("pid")) == "4242";
    rep.check(!contentPid && rawPid, "BVS-005",
              "nested list key: content " + (cp ? mgh::canonical(*cp) : "None") + " raw " + (rp ? mgh::canonical(*rp) : "None"));
    rep.check(parsed(z, "environment/raw/E-81/manifest.json").find("started_utc") != nullptr, "BVS-006",
              "raw manifest without its start time");
}

void planted(mgh::Report& rep, const Bins& bins) {
    auto p = hb::three(bins);
    if (!rep.check(p->ok(), "BVS-010", "planted root: " + p->error())) return;
    const fs::path out = p->tmp() / "run";
    const auto r = p->run({"run-all", "--dev-bin", p->devBin().string(), "--out", out.string()});
    std::error_code ec;
    if (!rep.check(r.code() == 0 && fs::is_regular_file(out / "bundle.zip", ec), "BVS-007", "planted run: " + r.brief()))
        return;
    const auto z = scan(rep, out / "bundle.zip", "planted");
    std::string missing;
    for (const char* e : {"E-81", "E-82", "E-83"}) {
        const auto m = parsed(z, std::string("environment/raw/") + e + "/manifest.json");
        if (!(truthy(m.find("started_utc")) && truthy(m.find("ended_utc"))))
            missing += std::string(e) + ": raw manifest without start and end UTC; ";
    }
    rep.check(missing.empty(), "BVS-008", missing);
    rep.check(z.find("environment/raw/journal.jsonl") && !z.find("content/journal.jsonl"), "BVS-009",
              "the journal is not an environment file");
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_bundle_volatile_split, int argc, char** argv) {
    mgh::Report rep("r6_bundle_volatile_split");
    const Bins bins = hb::parseBins(argc, argv);
    if (!rep.check(bins.error.empty() && !bins.midigenesis.empty() && !bins.studioCore.empty() && !bins.python.empty(),
                   "BVS-000",
                   "usage: r6_bundle_volatile_split --mg-evidence --midigenesis --studio-core --python --source (" +
                       bins.error + ")"))
        return rep.finish();
    try {
        mgtest::ScopedTempDir dir("mg791s-");
        if (rep.check(dir.ok(), "BVS-011", "no scratch folder")) {
            fixture(rep, bins, dir.path());
            planted(rep, bins);
        }
    } catch (const std::exception& e) {  // a crash is a failure, never an OK
        rep.check(false, "BVS-012", std::string("exception: ") + e.what());
    }
    return rep.finish();
}
