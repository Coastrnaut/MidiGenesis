// MG-971 (Round 7 HB): governance.r6_journal_resume, converted from tests/r6/pipeline/resume/test_journal_resume.py.
// A run killed after its first entry stage completed resumes with that stage reused and the same content root as an
// uninterrupted run; a finished run resumed reuses every stage; an output altered after completion re-runs its stage
// and every later one (named in resume.json), unless the test-only --test-no-verify option is given; a registry change
// re-runs every stage; --resume usage and io errors exit 2 and 3. Assertion ids:
// specs/971-mg-971-convert-orchestrator-journal-release/evidence/map-test_journal_resume.md.
#include "files.h"
#include "journal_common.h"
#include "mg_test_main.h"
#include "report.h"

#include <algorithm>

namespace {

namespace fs = std::filesystem;
using Strings = std::vector<std::string>;
const Strings kStages = {"plan", "E81", "E82", "E83", "summary", "bundle"};

void copyTree(const fs::path& from, const fs::path& to) {
    std::error_code ec;
    fs::create_directories(to.parent_path(), ec);
    fs::copy(from, to, fs::copy_options::recursive | fs::copy_options::overwrite_existing, ec);
}

bool contains(const Strings& v, const std::string& s) { return std::find(v.begin(), v.end(), s) != v.end(); }

fs::path firstMd(const fs::path& folder) {
    std::vector<fs::path> all;
    std::error_code ec;
    for (auto it = fs::recursive_directory_iterator(folder, ec); !ec && it != fs::recursive_directory_iterator();
         it.increment(ec))
        if (it->path().extension() == ".md") all.push_back(it->path());
    std::sort(all.begin(), all.end());
    return all.empty() ? fs::path() : all.front();
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_journal_resume, int argc, char** argv) {
    mgh::Report rep("r6_journal_resume");
    const hb::Bins bins = hb::parseBins(argc, argv);
    if (!rep.check(bins.error.empty() && !bins.studioCore.empty() && !bins.python.empty(), "ARGS", bins.error))
        return rep.finish();
    auto p = hb::three(bins);
    if (!rep.check(p->ok(), "JRS-000", "planted root: " + p->error())) return rep.finish();
    const auto ref = journal::reference(*p, "ref");
    if (!rep.check(ref.ok, "JRS-000", ref.error)) return rep.finish();
    // 1. killed at the kill point right after E81's completion record was written
    std::size_t at = 0;
    for (std::size_t i = 0; i < ref.labels.size(); ++i)
        if (ref.labels[i] == "done:E81") at = i + 2;
    const auto kr = journal::killed(*p, "killed", at);
    rep.check(kr.label.has_value(), "JRS-001", "run did not pause at point " + std::to_string(at) + " " + kr.error);
    {
        const auto r = journal::resume(*p, kr.folder);
        const auto rec = journal::resumeDoc(kr.folder);
        const auto reused = hb::strings(rec.find("reused"));
        rep.check(r.code() == 0 && r.str("outcome") == "complete", "JRS-002",
                  "resume after " + journal::rootText(kr.label) + ": " + r.brief());
        rep.check(reused.size() >= 2 && reused[0] == "plan" && reused[1] == "E81" &&
                      contains(hb::strings(rec.find("rerun")), "E82"),
                  "JRS-003", "reused " + hb::text(rec.find("reused")) + " rerun " + hb::text(rec.find("rerun")));
        const std::string log = hb::readText(kr.folder / "run.log");
        const auto cut = log.rfind("resume:");
        const std::string after = cut == std::string::npos ? log : log.substr(cut + 7);
        rep.check(after.find("start E81") == std::string::npos, "JRS-004",
                  "a runner was started again for the reused stage E81");
        rep.check(hb::contentRoot(kr.folder) == ref.root, "JRS-005",
                  "resumed content root " + journal::rootText(hb::contentRoot(kr.folder)) + " != reference " +
                      journal::rootText(ref.root));
    }
    // 2. altered output copies are taken before the finished run is resumed
    for (const char* parent : {"altered", "noverify"}) copyTree(ref.folder, p->tmp() / parent / "run");
    // 3. a finished run resumed reuses every stage
    {
        const auto r = journal::resume(*p, ref.folder);
        const auto rec = journal::resumeDoc(ref.folder);
        rep.check(r.code() == 0 && hb::strings(rec.find("reused")) == kStages && hb::strings(rec.find("rerun")).empty(),
                  "JRS-006", "finished run resume: " + r.brief() + " reused " + hb::text(rec.find("reused")));
        rep.check(hb::contentRoot(ref.folder) == ref.root, "JRS-007", "resuming a finished run changed its content root");
    }
    // 4. an output altered after completion re-runs its stage and every later one
    for (const bool noVerify : {false, true}) {
        const fs::path out = p->tmp() / (noVerify ? "noverify" : "altered") / "run";
        const fs::path victim = firstMd(out / "E-82");
        const std::string rel = fs::relative(victim, out).generic_string();
        mgh::writeBytes(victim, hb::readText(victim) + "altered\n");
        const auto r = journal::resume(*p, out, noVerify ? Strings{"--test-no-verify"} : Strings{});
        const auto rec = journal::resumeDoc(out);
        const bool stillAltered = [&] {
            const std::string t = hb::readText(victim);
            return t.size() >= 8 && t.compare(t.size() - 8, 8, "altered\n") == 0;
        }();
        rep.check(r.code() == 0, "JRS-008", std::string(noVerify ? "noverify" : "altered") + ": " + r.brief());
        if (!noVerify) {
            const mgh::JsonValue* first = rec.find("first_rerun");
            const std::string stage = first ? hb::text(first->find("stage")) : std::string();
            const std::string reason = first ? hb::text(first->find("reason")) : std::string();
            rep.check(stage == "E82" && reason.find(rel) != std::string::npos &&
                          hb::strings(rec.find("rerun")) == Strings{"E82", "E83", "summary", "bundle"},
                      "JRS-009", "altered " + rel + ": first_rerun " + hb::text(first) + " rerun " + hb::text(rec.find("rerun")));
            rep.check(hb::contentRoot(out) == ref.root && !stillAltered, "JRS-010", "altered output not restored by the re-run");
        } else {
            rep.check(contains(hb::strings(rec.find("reused")), "E82") && stillAltered, "JRS-011",
                      "--test-no-verify did not reuse the altered output: reused " + hb::text(rec.find("reused")));
            const auto again = hb::runEvidence(bins, {"bundle", "write", out.string(), "--out", (p->tmp() / "noverify.zip").string()}, {}, p->tmp());  // bundle write takes no --root
            const std::string cr = again.str("content_root");
            rep.check(!cr.empty() && (!ref.root || cr != *ref.root), "JRS-012",
                      "--test-no-verify: re-bundled content root unchanged although an altered output was reused");
        }
    }
    // 5. a registry change since the run: the plan stage's inputs differ, so every stage re-runs
    {
        const fs::path changed = p->tmp() / "registry" / "run";
        copyTree(ref.folder, changed);
        const fs::path reg = p->root() / "scripts/experiments/evidence_registry.json";
        const std::string saved = hb::readText(reg);
        std::string edited = saved;
        const std::string from = "\"depends_reason\": \"planted\"";
        const auto pos = edited.find(from);
        if (pos != std::string::npos) edited.replace(pos, from.size(), "\"depends_reason\": \"planted again\"");
        mgh::writeBytes(reg, edited);
        const auto r = journal::resume(*p, changed);
        mgh::writeBytes(reg, saved);
        const auto rec = journal::resumeDoc(changed);
        const mgh::JsonValue* first = rec.find("first_rerun");
        const bool firstOk = first && first->kind == mgh::JsonValue::Kind::Object && first->members.size() == 2 &&
                             hb::text(first->find("stage")) == "plan" && hb::text(first->find("reason")) == "inputs differ";
        rep.check(pos != std::string::npos && r.code() == 0 && firstOk && hb::strings(rec.find("rerun")) == kStages &&
                      hb::strings(rec.find("reused")).empty(),
                  "JRS-013", "registry change: " + r.brief() + " first_rerun " + hb::text(first) + " rerun " +
                                 hb::text(rec.find("rerun")));
    }
    // 6. usage and io errors
    {
        bool usage = true;
        for (const Strings& extra : {Strings{"--out", (p->tmp() / "x").string()}, Strings{"--dry-run"}, Strings{"--rerun-all"}})
            usage = journal::resume(*p, ref.folder, extra).code() == 2 && usage;
        rep.check(usage, "JRS-014", "--resume with --out, --dry-run or --rerun-all: not exit 2");
        std::error_code ec;
        fs::create_directories(p->tmp() / "nojournal", ec);
        bool io = true;
        for (const char* folder : {"absent", "nojournal"}) io = journal::resume(*p, p->tmp() / folder).code() == 3 && io;
        rep.check(io, "JRS-015", "--resume on an absent folder or a folder without a journal: not exit 3");
    }
    // JRS-016 (equivalent of the MG-950 cross-tool agreement): an independent planting reaches the same reference root.
    {
        auto q = hb::three(bins);
        const auto ref2 = q->ok() ? journal::reference(*q, "ref") : journal::Reference{};
        rep.check(ref2.ok && ref2.root == ref.root, "JRS-016",
                  "reference content roots differ between two plantings: " + journal::rootText(ref.root) + " vs " +
                      journal::rootText(ref2.root) + " " + ref2.error);
    }
    return rep.finish();
}
