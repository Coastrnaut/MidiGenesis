// MG-970 (Round 7 HB): governance.r6_cleanroom_planted_diff, converted from
// tests/r6/pipeline/cleanroom/test_cleanroom_planted_diff.py. `mg_evidence cleanroom` (and `bundle write`, `run-all`) as
// subprocesses: a planted content byte is named with its file and first differing offset, a removed and an added content
// file with the side they are missing from, an edited bundle gives `invalid_bundle`; exit codes 2 (bad arguments), 3
// (missing or non-zip bundle) and 5 (no manifest); the development clean room on a planted git root (fresh detached
// worktree, pipeline run, bundle, compare) reports `identical`, removes its worktree and leaves the main checkout's HEAD,
// branches, worktrees and status unchanged; a commit that does not exist gives `cleanroom_failed` at worktree_add and
// leaves only the report. Planted zips are written with the test-only tests/r6/hb/hb_zip writer.
// Assertion ids: specs/970-mg-970-convert-bundle-cleanroom-selfcheck/evidence/map-test_cleanroom_planted_diff.md.
//   mg_core_tests r6_cleanroom_planted_diff --mg-evidence EXE --midigenesis EXE --studio-core EXE --python EXE --source DIR
#include "cleanroom_common.h"
#include "hb_pipeline_root.h"
#include "hb_zip.h"
#include "mg_temp_dir.h"
#include "mg_test_main.h"
#include "report.h"

#include <algorithm>
#include <set>

namespace {

namespace fs = std::filesystem;
using hb::Bins;

void rewrite(const fs::path& src, const fs::path& dst, const std::string& change, const std::string& drop) {
    const auto a = hb::zip::read(src);
    std::vector<hb::zip::Entry> out;
    for (auto e : a.entries) {
        if (e.name == drop) continue;
        if (!change.empty() && e.name == change) {
            const auto at = e.data.find("run");
            if (at != std::string::npos) e.data.replace(at, 3, "rUn");
        }
        out.push_back(e);
    }
    mgh::writeBytes(dst, hb::zip::write(out));
}

mgh::JsonValue diff(const std::string& path, const std::string& kind, const std::string& offset = "") {
    mgh::JsonValue d = hb::jobject();
    d.members["path"] = hb::jstring(path);
    d.members["kind"] = hb::jstring(kind);
    if (!offset.empty()) d.members["offset"] = hb::jnumber(offset);
    return d;
}

struct Pass {
    mgh::Report& rep;
    const Bins& bins;
    fs::path tmp;
    std::string outcomes, diffs;  // the two sites of the old compare helper, accumulated over its calls

    hb::EvidenceRun compare(const std::string& label, const fs::path& ref, const fs::path& cand, const std::string& want,
                            const mgh::JsonValue* wantDiffs) {
        const auto r = cleanroom::run(bins, {"--reference", ref.string(), "--candidate", cand.string(), "--report-dir",
                                             (ref.parent_path().parent_path() / "report").string()},
                                      tmp);
        if (r.code() != 0 || r.str("outcome") != want)
            outcomes += label + ": outcome " + r.str("outcome") + ", want " + want + " " + r.brief() + "; ";
        if (wantDiffs) {
            const auto* got = r.doc.find("content_differences");
            if (!got || mgh::canonical(*got) != mgh::canonical(*wantDiffs))
                diffs += label + ": content differences " + (got ? mgh::canonical(*got) : "None") + ", want " +
                         mgh::canonical(*wantDiffs) + "; ";
        }
        return r;
    }
};

mgh::JsonValue arr(std::vector<mgh::JsonValue> items) {
    mgh::JsonValue a;
    a.kind = mgh::JsonValue::Kind::Array;
    a.items = std::move(items);
    return a;
}

std::string gitOut(const fs::path& root, std::vector<std::string> args) {
    args.insert(args.begin(), {"-C", root.string()});
    mgh::RunSpec s;
    s.program = "git";
    s.args = args;
    s.timeoutSeconds = 120;
    return mgh::run(s).out;
}

std::vector<std::string> gitState(const fs::path& root) {
    return {gitOut(root, {"rev-parse", "HEAD"}), gitOut(root, {"branch", "--list"}), gitOut(root, {"worktree", "list"}),
            gitOut(root, {"status", "--porcelain"})};
}

std::set<std::string> names(const fs::path& dir) {
    std::set<std::string> s;
    std::error_code ec;
    for (auto it = fs::directory_iterator(dir, ec); !ec && it != fs::directory_iterator(); it.increment(ec))
        s.insert(it->path().filename().string());
    return s;
}

// The dev clean room on a planted git root that carries its own copy of scripts/experiments.
void lifecycle(mgh::Report& rep, const Bins& bins, const fs::path& tmp) {
    hb::PlantOptions o;
    o.git = false;
    hb::PipelineRoot p(bins, {"E81"}, {}, o);
    if (!rep.check(p.ok(), "CRP-015", "planted root: " + p.error())) return;
    const fs::path root = p.root();
    std::error_code ec;
    for (auto it = fs::directory_iterator(bins.source / "scripts/experiments", ec); !ec && it != fs::directory_iterator();
         it.increment(ec))
        if (it->path().extension() == ".py")
            fs::copy_file(it->path(), root / "scripts/experiments" / it->path().filename(),
                          fs::copy_options::overwrite_existing, ec);
    p.commit();
    const std::string dev = p.devBin().string();
    const fs::path ref = tmp / "life" / "run";
    const auto r = p.run({"run-all", "--out", ref.string(), "--dev-bin", dev});
    if (!rep.check(r.code() == 0 && fs::is_regular_file(ref / "bundle.zip", ec), "CRP-006", "reference run failed: " + r.brief()))
        return;
    const auto before = gitState(root);
    const auto c = cleanroom::run(bins, {"--root", root.string(), "--commit", "HEAD", "--reference",
                                         (ref / "bundle.zip").string(), "--dev-bin", dev},
                                  tmp);
    const auto* steps = c.doc.find("steps");
    const auto* cd = c.doc.find("content_differences");
    rep.check(c.code() == 0 && c.str("outcome") == "identical", "CRP-007",
              "dev clean room: outcome " + c.str("outcome") + " steps " + (steps ? mgh::canonical(*steps) : "None") +
                  " diffs " + (cd ? mgh::canonical(*cd) : "None") + " " + c.brief());
    std::string head = before[0];
    while (!head.empty() && (head.back() == '\n' || head.back() == '\r' || head.back() == ' ')) head.pop_back();
    rep.check(c.str("mode") == "dev" && c.str("commit") == head, "CRP-008",
              "dev clean room: mode " + c.str("mode") + " commit " + c.str("commit"));
    const auto* removed = c.doc.find("worktree_removed");
    const auto* mainCo = c.doc.find("main_checkout");
    const auto* unchanged = mainCo ? mainCo->find("unchanged") : nullptr;
    rep.check(removed && removed->kind == mgh::JsonValue::Kind::Bool && removed->boolean && unchanged &&
                  unchanged->kind == mgh::JsonValue::Kind::Bool && unchanged->boolean,
              "CRP-009", "dev clean room: worktree_removed / main_checkout " + (mainCo ? mgh::canonical(*mainCo) : "None"));
    rep.check(gitState(root) == before, "CRP-010", "main checkout changed");
    const std::string wt = c.str("worktree");
    rep.check(wt.empty() || !fs::exists(root / wt, ec), "CRP-011", "clean-room worktree folder left behind");
    const fs::path cr = root / "out" / "cleanroom";
    const auto kept = names(cr);
    const auto bad = cleanroom::run(bins, {"--root", root.string(), "--commit", std::string(40, '0'), "--reference",
                                           (ref / "bundle.zip").string(), "--dev-bin", dev},
                                    tmp);
    rep.check(bad.code() == 0 && bad.str("outcome") == "cleanroom_failed" && bad.str("failed_step") == "worktree_add",
              "CRP-012", "bad commit: " + bad.str("outcome") + " " + bad.str("failed_step") + " " + bad.brief());
    std::string left;
    for (const auto& n : names(cr))
        if (!kept.count(n) && !(n.size() >= 7 && n.compare(n.size() - 7, 7, "-report") == 0)) left += n + " ";
    rep.check(left.empty(), "CRP-013", "clean-room folders left besides reports: " + left);
    const auto afterBad = gitState(root);
    rep.check(afterBad[3] == before[3] && afterBad[2] == before[2], "CRP-014", "bad commit changed the main checkout");
}

void planted(mgh::Report& rep, const Bins& bins, const fs::path& tmp) {
    Pass ps{rep, bins, tmp, {}, {}};
    auto [ref, cand] = cleanroom::pair(bins, tmp, "byte",
                                       [](const fs::path& d) { cleanroom::replace(d / "E-81/result.md", "# E81", "# E87"); });
    auto want = arr({diff("E-81/result.md", "bytes", "4")});
    ps.compare("changed byte", ref, cand, "content_differs", &want);
    std::tie(ref, cand) = cleanroom::pair(bins, tmp, "removed", [](const fs::path& d) {
        std::error_code ec;
        fs::remove(d / "E-81/deviations.md", ec);
    });
    want = arr({diff("E-81/deviations.md", "missing_in_candidate")});
    ps.compare("removed file", ref, cand, "content_differs", &want);
    std::tie(ref, cand) = cleanroom::pair(bins, tmp, "added",
                                          [](const fs::path& d) { mgh::writeBytes(d / "E-81/extra.txt", "planted\n"); });
    want = arr({diff("E-81/extra.txt", "missing_in_reference")});
    ps.compare("added file", ref, cand, "content_differs", &want);
    std::tie(ref, cand) = cleanroom::pair(bins, tmp, "invalid");
    const fs::path edited = cand.parent_path() / "edited.zip";
    rewrite(cand, edited, "content/plan.json", "");
    const auto doc = ps.compare("edited bundle", ref, edited, "invalid_bundle", nullptr);
    const auto* inv = doc.doc.find("invalid");
    rep.check(inv && !inv->items.empty() && hb::text(inv->items[0].find("bundle")) == "candidate", "CRP-003",
              "edited bundle not named: " + (inv ? mgh::canonical(*inv) : "None"));
    mgh::writeBytes(tmp / "text.zip", "not a zip\n");
    rewrite(cand, tmp / "nomanifest.zip", "", "bundle-manifest.json");
    struct Exit {
        std::string label;
        std::vector<std::string> args;
        int want;
    };
    const std::vector<Exit> exits = {
        {"no arguments", {}, 2},
        {"no reference", {"--candidate", cand.string()}, 2},
        {"candidate and commit", {"--reference", ref.string(), "--candidate", cand.string(), "--commit", "HEAD"}, 2},
        {"dev-bin without commit", {"--reference", ref.string(), "--candidate", cand.string(), "--dev-bin", tmp.string()}, 2},
        {"missing bundle", {"--reference", ref.string(), "--candidate", (tmp / "absent.zip").string()}, 3},
        {"not a zip", {"--reference", ref.string(), "--candidate", (tmp / "text.zip").string()}, 3},
        {"no manifest", {"--reference", ref.string(), "--candidate", (tmp / "nomanifest.zip").string()}, 5},
    };
    std::string wrong;
    for (const auto& e : exits) {
        auto args = e.args;
        args.push_back("--report-dir");
        args.push_back((tmp / "rep").string());
        const auto r = cleanroom::run(bins, args, tmp);
        if (r.code() != e.want)
            wrong += e.label + ": exit " + std::to_string(r.code()) + ", want " + std::to_string(e.want) + "; ";
    }
    rep.check(wrong.empty(), "CRP-004", wrong);
    rep.check(ps.outcomes.empty(), "CRP-001", ps.outcomes);
    rep.check(ps.diffs.empty(), "CRP-002", ps.diffs);
    const fs::path dev = bins.studioCore.parent_path();
    std::error_code ec;
    if (!rep.check(!bins.studioCore.empty(), "CRP-005", "no --studio-core binary given: the clean-room lifecycle was not run"))
        return;
    if (!fs::is_regular_file(dev / hb::exeName("midigenesis_ws", bins.studioCore), ec)) {
        // the Qt-free core build has no midigenesis_ws; the pipeline run of the lifecycle needs the studio CLI
        std::printf("skip: the dev clean-room lifecycle needs midigenesis_ws, which this build (Qt-free core) does not have\n");
        return;
    }
    lifecycle(rep, bins, tmp);
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_cleanroom_planted_diff, int argc, char** argv) {
    mgh::Report rep("r6_cleanroom_planted_diff");
    const Bins bins = hb::parseBins(argc, argv);
    if (!rep.check(bins.error.empty() && !bins.mgEvidence.empty() && !bins.python.empty(), "CRP-000",
                   "usage: r6_cleanroom_planted_diff --mg-evidence --midigenesis --studio-core --python --source (" +
                       bins.error + ")"))
        return rep.finish();
    try {
        mgtest::ScopedTempDir dir("mg795p-");
        if (rep.check(dir.ok(), "CRP-016", "no scratch folder")) planted(rep, bins, dir.path());
    } catch (const std::exception& e) {  // a crash is a failure, never an OK
        rep.check(false, "CRP-017", std::string("exception: ") + e.what());
    }
    return rep.finish();
}
