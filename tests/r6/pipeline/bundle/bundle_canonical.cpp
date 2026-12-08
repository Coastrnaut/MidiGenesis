// MG-970 (Round 7 HB): governance.r6_bundle_canonical, converted from tests/r6/pipeline/bundle/test_bundle_canonical.py.
// `mg_evidence bundle write` (and `run-all` for two planted runs) as subprocesses: the committed synthetic run folder
// bundles to byte-identical zips whose content part equals the sha256-pinned golden-manifest.json; two planted pipeline
// runs in folders of the same name under different parents give equal content roots; zip entries are sorted, dated
// 1980-01-01, stored and 0644 (read with the test-only tests/r6/hb/hb_zip reader); JSON content has sorted keys and LF.
// Assertion ids: specs/970-mg-970-convert-bundle-cleanroom-selfcheck/evidence/map-test_bundle_canonical.md.
//   mg_core_tests r6_bundle_canonical --mg-evidence EXE --midigenesis EXE --studio-core EXE --python EXE --source DIR
#include "files.h"
#include "hb_evidence.h"
#include "hb_pipeline_root.h"
#include "hb_zip.h"
#include "mg_temp_dir.h"
#include "mg_test_main.h"
#include "report.h"

#include <algorithm>
#include <system_error>

namespace {

namespace fs = std::filesystem;
using hb::Bins;

mgh::JsonValue goldenOf(const mgh::JsonValue& manifest) {
    mgh::JsonValue g = hb::jobject();
    g.members["run_id"] = manifest.find("run_id") ? *manifest.find("run_id") : mgh::JsonValue();
    g.members["content_root"] = manifest.find("content_root") ? *manifest.find("content_root") : mgh::JsonValue();
    mgh::JsonValue content;
    content.kind = mgh::JsonValue::Kind::Array;
    if (const auto* files = manifest.find("files"))
        for (const auto& r : files->items)
            if (hb::text(r.find("part")) == "content") content.items.push_back(r);
    g.members["content"] = content;
    return g;
}

void canonical(mgh::Report& rep, const Bins& bins, const fs::path& tmp) {
    const fs::path here = bins.source / "tests/r6/pipeline/bundle";
    const fs::path run = tmp / "fixture-run";
    std::error_code ec;
    fs::copy(here / "fixture-run", run, fs::copy_options::recursive, ec);
    const auto a = hb::runEvidence(bins, {"bundle", "write", run.string(), "--out", (tmp / "a.zip").string()}, {}, tmp, 300);
    const auto b = hb::runEvidence(bins, {"bundle", "write", run.string(), "--out", (tmp / "b.zip").string()}, {}, tmp, 300);
    const auto c = hb::runEvidence(bins, {"bundle", "write", run.string()}, {}, tmp, 300);
    if (!rep.check(!ec && a.code() == 0 && b.code() == 0 && c.code() == 0, "BCN-001",
                   "bundle exits " + std::to_string(a.code()) + " " + std::to_string(b.code()) + " " +
                       std::to_string(c.code()) + ": " + a.brief() + " " + c.brief()))
        return;
    const std::string za = hb::readText(tmp / "a.zip"), zb = hb::readText(tmp / "b.zip"),
                      zc = hb::readText(run / "bundle.zip");
    rep.check(!za.empty() && za == zb && zb == zc, "BCN-002", "two bundles of the same run folder differ");
    mgh::JsonValue manifest;
    try {
        manifest = mgh::parseJson(hb::readText(run / "bundle-manifest.json"));
    } catch (const std::exception&) {
    }
    mgh::JsonValue golden;
    try {
        golden = mgh::parseJson(hb::readText(here / "golden-manifest.json"));
    } catch (const std::exception&) {
    }
    const auto diff = mgh::firstDifference(golden, goldenOf(manifest));
    rep.check(golden.kind == mgh::JsonValue::Kind::Object && !diff, "BCN-003",
              "content part differs from golden-manifest.json: " + hb::text(manifest.find("content_root")) + " " +
                  diff.value_or(""));
    const auto z = hb::zip::read(tmp / "a.zip");
    auto names = z.names();
    auto sorted = names;
    std::sort(sorted.begin(), sorted.end());  // byte order, as sorted(key=utf-8 bytes)
    std::string shown;
    for (const auto& n : names) shown += n + " ";
    rep.check(z.ok && names == sorted, "BCN-004", "entries not in sorted order: " + shown + z.error);
    std::string odd;
    for (const auto& e : z.entries)
        if (e.year() != 1980 || e.month() != 1 || e.day() != 1 || e.hour() || e.minute() || e.second() ||
            e.method != 0 || e.mode() != 0100644)
            odd += e.name + " ";
    rep.check(z.ok && odd.empty(), "BCN-005", "entries with another date, compression or mode: " + odd);
    std::string bad;
    for (const auto& e : z.entries) {
        if (e.name.rfind("content/", 0) != 0 || e.name.size() < 5 || e.name.compare(e.name.size() - 5, 5, ".json") != 0)
            continue;
        std::string canon;
        try {
            canon = hb::pyDumps(mgh::parseJson(e.data), false) + "\n";
        } catch (const std::exception&) {
        }
        if (e.data.find('\r') != std::string::npos || e.data != canon) bad += e.name + " ";
    }
    rep.check(z.ok && bad.empty(), "BCN-006", bad + ": not sorted-key LF JSON");
    const auto* mid = z.find("content/E-81/song.mid");
    rep.check(mid && mid->data == hb::readText(here / "fixture-run/E-81/song.mid"), "BCN-007",
              "MIDI bytes changed in the content part");
}

void roots(mgh::Report& rep, const Bins& bins) {
    auto p = hb::three(bins);
    if (!rep.check(p->ok(), "BCN-000", "planted root: " + p->error())) return;
    std::vector<std::string> got;
    bool allRan = true;
    std::string why;
    for (const char* parent : {"first", "second"}) {
        const fs::path out = p->tmp() / parent / "run";
        const auto r = p->run({"run-all", "--dev-bin", p->devBin().string(), "--out", out.string()});
        if (r.code() != 0 || r.str("outcome") != "complete") {
            allRan = false;
            why += std::string("planted run ") + parent + ": " + r.brief() + " ";
        }
        got.push_back(hb::contentRoot(out).value_or(""));
    }
    rep.check(allRan, "BCN-008", why);
    rep.check(!got[0].empty() && got[0] == got[1], "BCN-009",
              "content roots of two uninterrupted runs differ: " + got[0] + " " + got[1]);
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_bundle_canonical, int argc, char** argv) {
    mgh::Report rep("r6_bundle_canonical");
    const Bins bins = hb::parseBins(argc, argv);
    if (!rep.check(bins.error.empty() && !bins.midigenesis.empty() && !bins.studioCore.empty() && !bins.python.empty(),
                   "BCN-000", "usage: r6_bundle_canonical --mg-evidence --midigenesis --studio-core --python --source (" +
                                  bins.error + ")"))
        return rep.finish();
    try {
        mgtest::ScopedTempDir dir("mg791-");
        if (rep.check(dir.ok(), "BCN-000", "no scratch folder")) {
            canonical(rep, bins, dir.path());
            roots(rep, bins);
        }
    } catch (const std::exception& e) {  // a crash is a failure, never an OK
        rep.check(false, "BCN-010", std::string("exception: ") + e.what());
    }
    return rep.finish();
}
