// MG-970 (Round 7 HB): governance.r6_selfcheck_preflight, converted from
// tests/r6/pipeline/selfcheck/test_selfcheck_preflight.py. `mg_evidence selfcheck --phase pre` and `run-all` as
// subprocesses on a planted root with an evidence-build record: every preflight check passes with its observed values
// (entry problems 0, fixture manifest sha256, version fields per CLI, 0 probe violations) and selfcheck-probe.json holds
// the probe samples; a development preflight records the version fields; a probe command that cannot start fails
// outbound_probe (never a silent pass); a run-all whose preflight fails runs no entry and reports selfcheck_failed with
// exit 0. Assertion ids: specs/970-mg-970-convert-bundle-cleanroom-selfcheck/evidence/map-test_selfcheck_preflight.md.
//   mg_core_tests r6_selfcheck_preflight --mg-evidence EXE --midigenesis EXE --studio-core EXE --python EXE --source DIR
#include "selfcheck_common.h"
#include "mg_test_main.h"
#include "report.h"

#include <system_error>

namespace {

namespace fs = std::filesystem;
using hb::Bins;

std::string lf(const std::string& s) {
    std::string o;
    for (std::size_t i = 0; i < s.size(); ++i)
        if (!(s[i] == '\r' && i + 1 < s.size() && s[i + 1] == '\n')) o += s[i];
    return o;
}

const mgh::JsonValue* observed(const mgh::JsonValue& doc, const std::string& check) {
    if (const auto* cs = doc.find("checks"))
        for (const auto& c : cs->items)
            if (hb::text(c.find("check")) == check) return c.find("observed");
    return nullptr;
}

std::string canon(const mgh::JsonValue* v) { return v ? mgh::canonical(*v) : "None"; }

void preflight(mgh::Report& rep, const Bins& bins) {
    auto p = selfcheck::planted(bins);
    if (!rep.check(p->ok(), "SPR-000", "planted root: " + p->error())) return;
    const fs::path run = p->tmp() / "pre" / "run";
    std::error_code ec;
    fs::create_directories(run, ec);
    const auto r = selfcheck::run(*p, run, "pre");
    const bool clean = r.code() == 0 && r.str("outcome") == "pass" && selfcheck::checkNames(r.doc, false) == selfcheck::kPre;
    if (rep.check(clean, "SPR-001",
                  "clean preflight: outcome " + r.str("outcome") + " " + selfcheck::failedDetails(r.doc) + " " +
                      r.brief())) {
        const std::string fm = lf(hb::readText(p->root() / "tests/fixtures/r6/manifest.json"));
        rep.check(canon(observed(r.doc, "entry_hashes")) == R"({"problems":0,"stale":[]})", "SPR-002",
                  "entry_hashes observed " + canon(observed(r.doc, "entry_hashes")));
        const auto* fmo = observed(r.doc, "fixture_manifest");
        rep.check(fmo && hb::text(fmo->find("sha256")) == mgh::sha256Hex(fm), "SPR-003",
                  "fixture_manifest observed sha256 is not the manifest's");
        const auto* fields = observed(r.doc, "evidence_build");
        bool good = fields && fields->kind == mgh::JsonValue::Kind::Object && fields->members.size() == 2 &&
                    fields->find("midigenesis") && fields->find("midigenesis_studio_core");
        if (good)
            for (const auto& [k, v] : fields->members)
                good = good && v.kind == mgh::JsonValue::Kind::Object && v.find("sourceCommit");
        rep.check(good, "SPR-004", "evidence_build observed " + canon(fields));
        rep.check(canon(observed(r.doc, "outbound_probe")) == R"({"violations":0})", "SPR-005",
                  "outbound_probe observed " + canon(observed(r.doc, "outbound_probe")));
    }
    // selfcheck-probe.json holds the probe samples. The old subject's endpoint poller recorded interval_ms 100; the
    // migrated subject records the observer's watch record instead (MG-908 FR-006): samples taken, no observer error.
    mgh::JsonValue probe;
    try {
        probe = mgh::parseJson(hb::readText(run / "selfcheck-probe.json"));
    } catch (const std::exception&) {
    }
    const std::string samples = hb::text(probe.find("samples"));
    const auto* oerr = probe.find("observer_error");
    rep.check(!samples.empty() && samples != "0" && (!oerr || oerr->kind == mgh::JsonValue::Kind::Null) &&
                  probe.find("endpoints"),
              "SPR-006", "selfcheck-probe.json missing or without probe samples: " + canon(&probe));
    rep.check(fs::is_regular_file(run / "selfcheck.json", ec), "SPR-007", "selfcheck.json not written");
    const std::string text = hb::readText(run / "selfcheck.json");
    rep.check(text.find("Users") == std::string::npos && text.find("duration") == std::string::npos, "SPR-008",
              "selfcheck.json holds a home path or timing");
    const auto dev = p->run({"selfcheck", run.string(), "--phase", "pre", "--dev-bin", p->devBin().string()});
    const auto devFailed = selfcheck::failed(dev.doc);
    rep.check(dev.str("mode") == "dev" &&
                  std::find(devFailed.begin(), devFailed.end(), "evidence_build") == devFailed.end(),
              "SPR-009", "development preflight: " + dev.str("mode") + " " + selfcheck::list(devFailed));
    const auto bad = selfcheck::run(*p, run, "pre",
                                    {"--probe-cmd", mgh::canonical(hb::jarray({(p->tmp() / "no-such-program.exe").string()}))});
    rep.check(selfcheck::failed(bad.doc) == std::vector<std::string>{"outbound_probe"}, "SPR-010",
              "unstartable probe: failed " + selfcheck::list(selfcheck::failed(bad.doc)));
    const fs::path out = p->tmp() / "blocked" / "run";
    const auto b = p->run({"run-all", "--bin-root", p->binRoot().string(), "--out", out.string(), "--test-probe-cmd",
                           selfcheck::outboundCmd(*p)});
    bool allNotRun = true;
    if (const auto* es = b.doc.find("entries"))
        for (const auto& e : es->items) allNotRun = allNotRun && hb::text(e.find("status")) == "not_run";
    bool noFolder = true;
    for (auto it = fs::directory_iterator(out, ec); !ec && it != fs::directory_iterator(); it.increment(ec))
        if (it->path().filename().string().rfind("E-", 0) == 0) noFolder = false;
    const auto* counts = b.doc.find("counts");
    rep.check(b.code() == 0 && b.str("outcome") == "selfcheck_failed" && counts && hb::text(counts->find("ran")) == "0" &&
                  allNotRun && noFolder,
              "SPR-011", "failed preflight in run-all: " + b.str("outcome") + " " + canon(counts) + " " + b.brief());
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_selfcheck_preflight, int argc, char** argv) {
    mgh::Report rep("r6_selfcheck_preflight");
    const Bins bins = hb::parseBins(argc, argv);
    if (!rep.check(bins.error.empty() && !bins.midigenesis.empty() && !bins.studioCore.empty() && !bins.python.empty(),
                   "SPR-012",
                   "usage: r6_selfcheck_preflight --mg-evidence --midigenesis --studio-core --python --source (" +
                       bins.error + ")"))
        return rep.finish();
    try {
        preflight(rep, bins);
    } catch (const std::exception& e) {  // a crash is a failure, never an OK
        rep.check(false, "SPR-013", std::string("exception: ") + e.what());
    }
    return rep.finish();
}
