// MG-5369 (specs/5369-mg-5369-dev-selfcheck-keeps-record): `mg_evidence selfcheck` with development programs, or without any,
// keeps the self-check record of a registered run (selfcheck.json and selfcheck-probe.json) and only prints its result. A
// record whose kind can't be told is kept too. In every other case the result is saved as before.
// Made-up run folders in a temporary folder; mg_evidence runs as a subprocess; offline, no provider, no window program.
//   mg_core_tests selfcheck_keeps --mg-evidence EXE --midigenesis EXE --source DIR
#include "files.h"
#include "hb_evidence.h"
#include "hb_pipeline_root.h"
#include "mg_test_main.h"
#include "report.h"

#include <system_error>

namespace {

namespace fs = std::filesystem;
using Strings = std::vector<std::string>;

const std::string kNote = "mg_evidence selfcheck: note: ";
const std::string kRegistered = kNote + "the self-check record in this folder belongs to a registered run, so it was kept and "
                                        "nothing in the folder was changed. This result is only shown here.";
const std::string kUnknown = kNote + "the self-check record in this folder doesn't say whether it belongs to a registered run, so "
                                     "it was kept and nothing in the folder was changed. This result is only shown here.";

std::string recordOf(const std::string& mode) {
    return "{\"checks\": [], \"mode\": \"" + mode + "\", \"outcome\": \"pass\", \"phase\": \"all\"}\n";
}

std::size_t count(const std::string& text, const std::string& part) {
    std::size_t n = 0;
    for (auto at = text.find(part); at != std::string::npos; at = text.find(part, at + part.size())) ++n;
    return n;
}

class Lab {
public:
    Lab(mgh::Report& rep, const hb::Bins& bins) : rep_(rep), root_(bins, {"E81"}, {}, options()) {
        if (!rep_.check(root_.ok(), "SKR-000", "made-up root: " + root_.error())) return;
        programs_ = root_.tmp() / "programs";
        const fs::path studio = programs_ / hb::exeName("midigenesis", bins.midigenesis);
        std::error_code ec;
        fs::create_directories(programs_, ec);
        fs::copy_file(bins.midigenesis, studio, ec);
        ok = rep_.check(!ec, "SKR-000", "development programs: " + ec.message());
        probe_ = mgh::canonical(hb::jarray({studio.string(), "--version", "--json"}));
        development = {"--dev-bin", programs_.string()};
        registered = {"--bin-root", programs_.string()};  // no frozen programs there: the check fails, its result is saved
    }

    bool ok = false;
    Strings development, registered;

    // The result is printed as without a record, nothing in the folder changes, `note` stands on the error output once.
    void kept(const std::string& name, const std::string& record, const std::string& phase, const Strings& programs,
              const std::string& note, const char* idResult, const char* idFiles, const char* idNote) {
        const fs::path run = folder(record);
        const auto before = hb::digest(run);
        const auto r = check(run, phase, programs);
        rep_.check(printed(r, phase, programs.empty() ? "none" : "dev"), idResult, name + ": " + r.brief());
        const auto plain = check(folder(""), phase, programs);  // the same check where there is no record: the same result
        rep_.check(plain.code() == r.code() && mgh::canonical(plain.doc) == mgh::canonical(r.doc), idResult,
                   name + ": other than without a record: " + mgh::canonical(r.doc) + ", " + mgh::canonical(plain.doc));
        rep_.check(!before.empty() && hb::digest(run) == before, idFiles, name + ": a file was changed, added or removed");
        rep_.check(count(r.r.err, note) == 1 && count(r.r.err, kNote) == 1, idNote, name + ": the note, error output: " + r.r.err);
    }

    // The record holds the printed result, and there is no note. An empty `record`: there is none yet.
    void saved(const std::string& name, const std::string& record, const std::string& phase, const Strings& programs,
               const std::string& mode, const char* id) {
        const fs::path run = folder(record);
        const auto r = check(run, phase, programs);
        std::string file;
        try {
            file = mgh::canonical(mgh::parseJson(hb::readText(run / "selfcheck.json")));
        } catch (const std::exception& e) {
            file = e.what();
        }
        rep_.check(printed(r, phase, mode) && file == mgh::canonical(r.doc), id, name + ": record " + file + ", " + r.brief());
        rep_.check(count(r.r.err, kNote) == 0, id, name + ": a note: " + r.r.err);
        if (phase != "post")
            rep_.check(hb::readText(run / "selfcheck-probe.json").find("\"endpoints\"") != std::string::npos, "SKR-006",
                       name + ": the observation wasn't written");
    }

private:
    static hb::PlantOptions options() {
        hb::PlantOptions o;
        o.bins = false;
        return o;
    }

    fs::path folder(const std::string& record) {
        const fs::path run = root_.tmp() / ("case" + std::to_string(++cases_)) / "run";
        mgh::writeBytes(run / "run.log", "made up\n");
        if (record.empty()) return run;
        mgh::writeBytes(run / "selfcheck.json", record);
        mgh::writeBytes(run / "selfcheck-probe.json", "{\"made_up\": true}\n");
        return run;
    }

    hb::EvidenceRun check(const fs::path& run, const std::string& phase, const Strings& programs) const {
        Strings args = {"selfcheck", run.string(), "--phase", phase};
        args.insert(args.end(), programs.begin(), programs.end());
        if (!programs.empty()) args.insert(args.end(), {"--probe-cmd", probe_});
        return root_.run(args);
    }

    static bool printed(const hb::EvidenceRun& r, const std::string& phase, const std::string& mode) {
        const auto* checks = r.doc.find("checks");
        return r.code() == 0 && r.str("mode") == mode && r.str("phase") == phase && checks &&
               checks->items.size() == (phase == "all" ? 8u : 4u);
    }

    mgh::Report& rep_;
    hb::PipelineRoot root_;
    fs::path programs_;
    std::string probe_;
    int cases_ = 0;
};

void run(mgh::Report& rep, const hb::Bins& bins) {
    Lab lab(rep, bins);
    if (!lab.ok) return;
    const std::string reg = recordOf("registered");
    lab.kept("registered record, programs checked", reg, "pre", lab.development, kRegistered, "SKR-001", "SKR-002", "SKR-003");
    lab.kept("registered record, everything checked", reg, "all", lab.development, kRegistered, "SKR-001", "SKR-002", "SKR-003");
    lab.kept("registered record, results checked", reg, "post", {}, kRegistered, "SKR-001", "SKR-002", "SKR-003");
    lab.kept("record that can't be read", "{\"mode\": \"regis", "all", lab.development, kUnknown, "SKR-004", "SKR-004", "SKR-004");
    lab.kept("record without a kind", "{\"checks\": []}\n", "post", {}, kUnknown, "SKR-004", "SKR-004", "SKR-004");
    lab.kept("record of an unknown kind", recordOf("other"), "post", {}, kUnknown, "SKR-004", "SKR-004", "SKR-004");

    lab.saved("no record", "", "all", lab.development, "dev", "SKR-005");
    lab.saved("development record", recordOf("dev"), "pre", lab.development, "dev", "SKR-005");
    lab.saved("record of a check without programs", recordOf("none"), "post", {}, "none", "SKR-005");
    lab.saved("registered record, registered check", reg, "pre", lab.registered, "registered", "SKR-007");
}

}  // namespace

MG_TEST_MAIN_ARGS(selfcheck_keeps, int argc, char** argv) {
    mgh::Report rep("selfcheck_keeps");
    hb::Bins bins = hb::parseBins(argc, argv);
    if (!rep.check(bins.error.empty() && !bins.midigenesis.empty(), "SKR-000",
                   "usage: selfcheck_keeps --mg-evidence --midigenesis --source " + bins.error))
        return rep.finish();
    try {
        run(rep, bins);
    } catch (const std::exception& e) {
        rep.check(false, "SKR-000", std::string("exception: ") + e.what());
    }
    return rep.finish();
}
