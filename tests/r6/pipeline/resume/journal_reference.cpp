// MG-1200 (gate time): governance.r6_journal_reference, the setup test (FIXTURES_SETUP r6_journal_reference) of the
// journal kill-point shards and governance.r6_journal_atomic. It plants the three-entry root once, keeps it as the
// template <work>/template/root, runs the uninterrupted reference run once on a copy of it (proving the copy as every
// shard does: freeze manifest hash and git HEAD), and runs KPT-005 exactly as journal_kill_points.cpp did in every shard:
// a second, independent planting, its own reference run and the comparison of the two reference content roots. It
// writes labels.txt, root.txt and kpt005.txt (journal_common.h, Fixture) and fails itself on a failed KPT-005 (so its
// dependents are Not Run); the shards only read and print the verdict.
//   mg_core_tests r6_journal_reference <hb args> --work <dir>
#include "files.h"
#include "journal_common.h"
#include "mg_test_main.h"
#include "report.h"

MG_TEST_MAIN_ARGS(r6_journal_reference, int argc, char** argv) {
    namespace fs = std::filesystem;
    mgh::Report rep("r6_journal_reference");
    const hb::Bins bins = hb::parseBins(argc, argv);
    if (!rep.check(bins.error.empty() && !bins.studioCore.empty() && !bins.python.empty(), "ARGS", bins.error))
        return rep.finish();
    const auto workOpt = hb::option(argc, argv, "--work");
    if (!rep.check(workOpt.has_value() && !workOpt->empty(), "ARGS", "--work <dir> is required")) return rep.finish();
    const fs::path work = *workOpt;
    std::error_code ec;
    fs::remove_all(work, ec);
    fs::create_directories(work, ec);
    auto p = hb::three(bins);
    if (!rep.check(p->ok(), "KPT-000", "planted root: " + p->error())) return rep.finish();
    std::string err;
    if (!rep.check(p->copyRootTo(work / "template" / "root", err), "KPT-000", "template: " + err)) return rep.finish();
    // The reference runs on a copy, as every dependent does.
    auto c = hb::PipelineRoot::adoptCopy(bins, work / "template" / "root");
    if (!rep.check(c->ok(), "KPT-000", "template copy: " + c->error())) return rep.finish();
    const auto ref = journal::reference(*c, "ref");
    if (!rep.check(ref.ok, "KPT-000", ref.error)) return rep.finish();
    std::string labels;
    for (const auto& l : ref.labels) labels += l + "\n";
    mgh::writeBytes(work / "labels.txt", labels);
    mgh::writeBytes(work / "root.txt", journal::rootText(ref.root) + "\n");
    // KPT-005 (equivalent of the MG-950 cross-tool agreement): an independent planting reaches the same reference root.
    auto q = hb::three(bins);
    const auto ref2 = q->ok() ? journal::reference(*q, "ref") : journal::Reference{};
    const bool same = ref2.ok && ref2.root == ref.root;
    const std::string message = "reference content roots differ between two plantings " + ref2.error;
    mgh::writeBytes(work / "kpt005.txt", same ? std::string("pass\n") : "fail: " + message + "\n");
    rep.check(same, "KPT-005", message);
    std::printf("journal reference: %zu kill points, template %s\n", ref.labels.size(),
                (work / "template" / "root").generic_string().c_str());
    return rep.finish();
}
