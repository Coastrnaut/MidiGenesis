// MG-971 (Round 7 HB): governance.r6_journal_torn_record, converted from
// tests/r6/pipeline/resume/test_journal_torn_record.py. A torn last journal record (no line end, or a bad checksum) is
// ignored, listed as a deviation in resume.json and the run log, and its stage re-runs to the reference content root;
// a damaged record before the last gives outcome stale_journal (exit 0) with nothing run, written or removed.
// Assertion ids: specs/971-mg-971-convert-orchestrator-journal-release/evidence/map-test_journal_torn_record.md.
#include "files.h"
#include "journal_common.h"
#include "mg_test_main.h"
#include "report.h"

namespace {

namespace fs = std::filesystem;

void copyTree(const fs::path& from, const fs::path& to) {
    std::error_code ec;
    fs::create_directories(to.parent_path(), ec);
    fs::copy(from, to, fs::copy_options::recursive | fs::copy_options::overwrite_existing, ec);
}

std::string joined(const std::vector<std::string>& ls) {
    std::string s;
    for (const auto& l : ls) s += l + "\n";
    return s;
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_journal_torn_record, int argc, char** argv) {
    mgh::Report rep("r6_journal_torn_record");
    const hb::Bins bins = hb::parseBins(argc, argv);
    if (!rep.check(bins.error.empty() && !bins.studioCore.empty() && !bins.python.empty(), "ARGS", bins.error))
        return rep.finish();
    auto p = hb::three(bins);
    if (!rep.check(p->ok(), "JTR-000", "planted root: " + p->error())) return rep.finish();
    const auto ref = journal::reference(*p, "ref");
    if (!rep.check(ref.ok, "JTR-000", ref.error)) return rep.finish();
    std::vector<std::string> lines = journal::lines(hb::readText(ref.folder / "journal.jsonl"));
    while (!lines.empty() && lines.back().empty()) lines.pop_back();
    if (!rep.check(lines.size() >= 2, "JTR-000", "reference journal has fewer than 2 records")) return rep.finish();
    for (const std::string how : {"no line end", "checksum or JSON"}) {
        const fs::path out = p->tmp() / (how == "no line end" ? "cut" : "flip") / "run";
        copyTree(ref.folder, out);
        std::vector<std::string> head(lines.begin(), lines.end() - 1);
        std::string last = lines.back();
        std::string bytes;
        if (how == "no line end") {
            bytes = joined(head) + last.substr(0, last.size() / 2);
        } else {
            const std::string from = "\"event\":\"done\"";
            const auto at = last.find(from);
            if (at != std::string::npos) last.replace(at, from.size(), "\"event\":\"DONE\"");  // parses, checksum fails
            head.push_back(last);
            bytes = joined(head);
        }
        mgh::writeBytes(out / "journal.jsonl", bytes);
        const auto r = journal::resume(*p, out);
        const auto rec = journal::resumeDoc(out);
        const mgh::JsonValue* torn = rec.find("torn");
        rep.check(r.code() == 0 && r.str("outcome") == "complete", "JTR-001", how + ": " + r.brief());
        rep.check(torn && hb::text(torn->find("line")) == std::to_string(lines.size()) &&
                      hb::text(torn->find("reason")) == how,
                  "JTR-002", how + ": torn record " + hb::text(torn));
        bool dev = false;
        for (const auto& d : hb::strings(rec.find("deviations"))) dev = dev || d.find("torn") != std::string::npos;
        rep.check(dev, "JTR-003", how + ": no deviation in resume.json");
        rep.check(hb::readText(out / "run.log").find("torn last journal record") != std::string::npos, "JTR-004",
                  how + ": no deviation in run.log");
        const mgh::JsonValue* first = rec.find("first_rerun");
        rep.check(first && hb::text(first->find("stage")) == "bundle" &&
                      hb::strings(rec.find("rerun")) == std::vector<std::string>{"bundle"},
                  "JTR-005", how + ": the torn record's stage did not re-run alone: " + hb::text(first) + " " +
                                 hb::text(rec.find("rerun")));
        rep.check(hb::contentRoot(out) == ref.root, "JTR-006", how + ": content root differs from the reference");
    }
    const fs::path out = p->tmp() / "middle" / "run";
    copyTree(ref.folder, out);
    auto bad = lines;
    bad[1] = bad[1].substr(0, bad[1].size() >= 5 ? bad[1].size() - 5 : 0) + "xxxx}";
    mgh::writeBytes(out / "journal.jsonl", joined(bad));
    const auto before = hb::snapshot(out);
    const auto r = journal::resume(*p, out);
    rep.check(r.code() == 0 && r.str("outcome") == "stale_journal", "JTR-007", "damaged middle record: " + r.brief());
    rep.check(hb::snapshot(out) == before, "JTR-008", "damaged middle record: the run folder changed");
    return rep.finish();
}
