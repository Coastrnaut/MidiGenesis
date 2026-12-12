// MG-971 (Round 7 HB): governance.r6_journal_atomic, converted from tests/r6/pipeline/resume/test_journal_atomic.py.
// A run killed inside each atomic write (after the temporary file is synced, before the rename) leaves the target
// absent or a complete earlier version and the partial bytes only in the temporary file; resume removes the temporary
// file (listed in resume.json), never reads it and reaches the reference content root. A stage with a start record and
// no completion record has its entry folder removed before it re-runs. Assertion ids:
// specs/971-mg-971-convert-orchestrator-journal-release/evidence/map-test_journal_atomic.md.
// MG-1200: `--fixture <dir>` reuses governance.r6_journal_reference (journal_common.h, Fixture).
#include "files.h"
#include "journal_common.h"
#include "mg_test_main.h"
#include "report.h"

#include <algorithm>

namespace {

namespace fs = std::filesystem;

// A zip is complete when its end-of-central-directory record is present (what zipfile.is_zipfile checks); a JSON file
// when it parses.
bool complete(const fs::path& path) {
    const std::string bytes = hb::readText(path);
    if (path.extension() == ".zip") {
        const std::size_t from = bytes.size() > 65557 ? bytes.size() - 65557 : 0;
        return bytes.find(std::string("PK\x05\x06", 4), from) != std::string::npos;
    }
    try {
        mgh::parseJson(bytes);
        return true;
    } catch (const std::exception&) {
        return false;
    }
}

bool anyTmp(const fs::path& out) {
    std::error_code ec;
    for (auto it = fs::recursive_directory_iterator(out, ec); !ec && it != fs::recursive_directory_iterator();
         it.increment(ec))
        if (it->path().extension() == ".tmp") return true;
    return false;
}

bool listed(const mgh::JsonValue& rec, const std::string& key, const std::string& item) {
    const auto v = hb::strings(rec.find(key));
    return std::find(v.begin(), v.end(), item) != v.end();
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_journal_atomic, int argc, char** argv) {
    mgh::Report rep("r6_journal_atomic");
    const hb::Bins bins = hb::parseBins(argc, argv);
    if (!rep.check(bins.error.empty() && !bins.studioCore.empty() && !bins.python.empty(), "ARGS", bins.error))
        return rep.finish();
    // MG-1200: with --fixture, a copy of governance.r6_journal_reference's template and its labels and reference root
    // instead of an own planting and reference run.
    const auto fixtureDir = hb::option(argc, argv, "--fixture");
    std::unique_ptr<hb::PipelineRoot> p;
    journal::Reference ref;
    if (fixtureDir) {
        const auto fx = journal::readFixture(*fixtureDir);
        if (!rep.check(fx.ok, "JAT-000", fx.error)) return rep.finish();
        p = hb::PipelineRoot::adoptCopy(bins, fx.templateRoot);
        if (!rep.check(p->ok(), "JAT-000", "template copy: " + p->error())) return rep.finish();
        ref = fx.ref;
    } else {
        p = hb::three(bins);
        if (!rep.check(p->ok(), "JAT-000", "planted root: " + p->error())) return rep.finish();
        ref = journal::reference(*p, "ref");
        if (!rep.check(ref.ok, "JAT-000", ref.error)) return rep.finish();
    }
    std::vector<std::pair<std::size_t, std::string>> atomic;
    for (std::size_t i = 0; i < ref.labels.size(); ++i)
        if (journal::startsWith(ref.labels[i], "atomic:")) atomic.emplace_back(i + 1, ref.labels[i]);
    // JAT-001: atomic writes of plan, selfcheck, summary, bundle and manifest (at least 5).
    rep.check(atomic.size() >= 5, "JAT-001", "expected at least 5 atomic writes, got " + std::to_string(atomic.size()));
    for (std::size_t k = 0; k < atomic.size(); ++k) {
        const auto [at, lab] = atomic[k];
        const auto kr = journal::killed(*p, "a" + std::to_string(k), at);
        const std::string name = lab.substr(lab.find(':') + 1);
        const fs::path target = kr.folder / name, tmp = kr.folder / ("." + name + ".tmp");
        // JAT-002: the run paused at the atomic point.
        if (!rep.check(kr.label && *kr.label == lab, "JAT-002",
                       "point " + std::to_string(at) + ": paused at " + journal::rootText(kr.label) + ", want " + lab +
                           (kr.error.empty() ? "" : " (" + kr.error + ")")))
            continue;
        rep.check(!journal::pathExists(target) || complete(target), "JAT-003", name + ": a partial target after the kill");
        rep.check(journal::pathExists(tmp), "JAT-004", name + ": no temporary file after the kill");
        const auto r = journal::resume(*p, kr.folder);
        const auto rec = journal::resumeDoc(kr.folder);
        rep.check(r.code() == 0 && r.str("outcome") == "complete", "JAT-005", name + ": resume " + r.brief());
        rep.check(listed(rec, "removed", tmp.filename().string()) && !anyTmp(kr.folder), "JAT-006",
                  name + ": temporary file not removed on resume: " + hb::text(rec.find("removed")));
        rep.check(hb::contentRoot(kr.folder) == ref.root, "JAT-007",
                  name + ": resumed content root differs from the reference");
    }
    // A start record without a completion record: the entry folder is removed before the re-run.
    std::size_t doneAt = 0;
    for (std::size_t i = 0; i < ref.labels.size(); ++i)
        if (ref.labels[i] == "done:E81") {
            doneAt = i + 1;
            break;
        }
    const auto kr = journal::killed(*p, "partial", doneAt);
    const fs::path planted = kr.folder / "E-81" / "partial-leftover.txt";
    if (rep.check(kr.label && *kr.label == "done:E81" && fs::is_directory(kr.folder / "E-81"), "JAT-008",
                  "partial: paused at " + journal::rootText(kr.label) + " without an E-81 folder"))
        mgh::writeBytes(planted, "partial\n");
    const auto r = journal::resume(*p, kr.folder);
    const auto rec = journal::resumeDoc(kr.folder);
    rep.check(r.code() == 0 && listed(rec, "removed", "E-81/") && !journal::pathExists(planted), "JAT-009",
              "partial: E-81 not removed before the re-run: " + hb::text(rec.find("removed")));
    rep.check(hb::contentRoot(kr.folder) == ref.root, "JAT-010", "partial: resumed content root differs from the reference");
    return rep.finish();
}
