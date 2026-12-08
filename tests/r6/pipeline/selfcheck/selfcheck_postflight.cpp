// MG-970 (Round 7 HB): governance.r6_selfcheck_postflight, converted from
// tests/r6/pipeline/selfcheck/test_selfcheck_postflight.py. `mg_evidence run-all` and `selfcheck --phase post` as
// subprocesses: a clean planted run passes every postflight check (inside run-all and standalone); a run folder without
// summary.json (killed run) fails results_complete with exit 0; an entry recorded not_run with a reason and no folder
// passes; a missing run folder exits 3, a bad phase or a preflight without binaries exits 2.
// Assertion ids: specs/970-mg-970-convert-bundle-cleanroom-selfcheck/evidence/map-test_selfcheck_postflight.md.
//   mg_core_tests r6_selfcheck_postflight --mg-evidence EXE --midigenesis EXE --studio-core EXE --python EXE --source DIR
#include "selfcheck_common.h"
#include "mg_test_main.h"
#include "report.h"

#include <system_error>

namespace {

namespace fs = std::filesystem;
using hb::Bins;

mgh::JsonValue readJson(const fs::path& p) {
    try {
        return mgh::parseJson(hb::readText(p));
    } catch (const std::exception&) {
        return mgh::JsonValue();
    }
}

std::string detail(const mgh::JsonValue& doc, const std::string& check) {
    if (const auto* cs = doc.find("checks"))
        for (const auto& c : cs->items)
            if (hb::text(c.find("check")) == check) return hb::text(c.find("detail"));
    return "";
}

void postflight(mgh::Report& rep, const Bins& bins) {
    auto p = selfcheck::planted(bins);
    if (!rep.check(p->ok(), "SPO-000", "planted root: " + p->error())) return;
    const auto [out, r] = selfcheck::cleanRun(*p);
    rep.check(r.code() == 0 && r.str("outcome") == "complete" && r.str("selfcheck") == "pass", "SPO-001",
              "clean run: " + r.str("outcome") + " " + r.str("selfcheck") + " " + selfcheck::failedDetails(r.doc) + r.brief());
    auto all = selfcheck::kPre;
    all.insert(all.end(), selfcheck::kPost.begin(), selfcheck::kPost.end());
    const auto inside = selfcheck::checkNames(readJson(out / "selfcheck.json"), false);
    rep.check(inside == all, "SPO-002", "run-all selfcheck.json checks " + selfcheck::list(inside));
    const auto post = selfcheck::run(*p, out, "post");
    rep.check(post.str("outcome") == "pass" && selfcheck::checkNames(post.doc, false) == selfcheck::kPost, "SPO-003",
              "standalone postflight on the clean run: " + selfcheck::list(selfcheck::failed(post.doc)));
    std::error_code ec;
    const fs::path killed = p->tmp() / "killed" / "run";
    fs::create_directories(killed.parent_path(), ec);
    fs::copy(out, killed, fs::copy_options::recursive, ec);
    fs::remove(killed / "summary.json", ec);
    const auto k = selfcheck::run(*p, killed, "post");
    rep.check(k.code() == 0 && selfcheck::failed(k.doc) == std::vector<std::string>{"results_complete"} &&
                  detail(k.doc, "results_complete").find("no summary") != std::string::npos,
              "SPO-004", "no summary.json: " + selfcheck::list(selfcheck::failed(k.doc)) + " " + k.brief());
    const fs::path skipped = p->tmp() / "skipped" / "run";
    fs::create_directories(skipped.parent_path(), ec);
    fs::copy(out, skipped, fs::copy_options::recursive, ec);
    auto summary = readJson(skipped / "summary.json");
    if (auto it = summary.members.find("entries"); it != summary.members.end() && it->second.items.size() > 1) {
        mgh::JsonValue e = hb::jobject();
        e.members["id"] = hb::jstring("E82");
        e.members["status"] = hb::jstring("not_run");
        e.members["reason"] = hb::jstring("planted decision");
        it->second.items[1] = e;
    }
    mgh::writeBytes(skipped / "summary.json", hb::pyDumps(summary));
    fs::remove_all(skipped / "E-82", ec);
    const auto s = selfcheck::run(*p, skipped, "post");
    rep.check(selfcheck::failed(s.doc).empty(), "SPO-005",
              "a not_run entry with a reason and no folder failed postflight " + selfcheck::list(selfcheck::failed(s.doc)));
    struct Bad {
        std::vector<std::string> args;
        int want;
    };
    const std::vector<Bad> bad = {{{"selfcheck", (p->tmp() / "absent").string(), "--phase", "post"}, 3},
                                  {{"selfcheck", out.string(), "--phase", "middle"}, 2},
                                  {{"selfcheck", out.string(), "--phase", "pre"}, 2}};
    std::string wrong;
    for (const auto& b : bad) {
        const auto x = p->run(b.args);
        if (x.code() != b.want) wrong += b.args[2] + " " + b.args[3] + ": not exit " + std::to_string(b.want) + "; ";
    }
    rep.check(wrong.empty(), "SPO-006", wrong);
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_selfcheck_postflight, int argc, char** argv) {
    mgh::Report rep("r6_selfcheck_postflight");
    const Bins bins = hb::parseBins(argc, argv);
    if (!rep.check(bins.error.empty() && !bins.midigenesis.empty() && !bins.studioCore.empty() && !bins.python.empty(),
                   "SPO-007",
                   "usage: r6_selfcheck_postflight --mg-evidence --midigenesis --studio-core --python --source (" +
                       bins.error + ")"))
        return rep.finish();
    try {
        postflight(rep, bins);
    } catch (const std::exception& e) {  // a crash is a failure, never an OK
        rep.check(false, "SPO-008", std::string("exception: ") + e.what());
    }
    return rep.finish();
}
