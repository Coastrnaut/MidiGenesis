// MG-2084: the sealed/paid guard of `mg_evidence run-all` and `mg_evidence run` on planted roots
// (specs/2084-mg-2084-evidence-checks-mg-evidence-system-guard). Each case plants a registry (E01; E02 depends on E01;
// E03 alone) and a status records file in its own work folder and calls the command line in process. Synthetic only:
// nothing outside the work folder is read, and no entry ever starts (a planted root has no preregistered entries).
//
//   test_status_guard <sealed|paid|single|malformed> <work folder>      exit 0 when every check holds
#include "cli.h"
#include "files.h"

#include <iostream>
#include <string>
#include <system_error>
#include <vector>

using namespace mgevidence;

namespace {

int failures = 0;

void check(bool good, const std::string& what) {
    if (good) return;
    ++failures;
    std::cout << "FAIL: " << what << "\n";
}

struct Run {
    int exit = 0;
    std::string code;  // the error code of the envelope, empty on success
    std::string message;
};

Run cli(std::vector<std::string> words) {
    words.push_back("--json");
    std::string text, error;
    Run r;
    r.exit = runCli(words, text, error);
    if (const auto doc = mg::Json::parse(text); doc.ok() && doc.value()["error"].isObject()) {
        r.code = doc.value()["error"]["code"].asString();
        r.message = doc.value()["error"]["message"].asString();
    }
    return r;
}

void write(const fs::path& f, const std::string& text) {
    std::error_code ec;
    fs::create_directories(f.parent_path(), ec);
    check(writeBytes(f, text), "write " + pathToUtf8(f.filename()));
}

// The planted root: a registry only (no preregistered entries, so an unrefused run-all ends at its registry check).
fs::path plantRoot(const fs::path& work) {
    const fs::path root = work / "root";
    write(root / "registry.json",
          R"({"schema": "midigenesis.r6.evidence_registry.v1", "entries": [)"
          R"({"id": "E01", "cost": "offline", "depends_on": []},)"
          R"({"id": "E02", "cost": "offline", "depends_on": ["E01"]},)"
          R"({"id": "E03", "cost": "offline", "depends_on": []}]})");
    return root;
}

fs::path records(const fs::path& work, const std::string& name, const std::string& entries) {
    const fs::path f = work / (name + ".json");
    write(f, R"({"schema": "mg.r6.results_registry/1", "entries": [)" + entries + "]}");
    return f;
}

Run runAll(const fs::path& root, const fs::path& rec, const fs::path& out, const std::string& only) {
    std::vector<std::string> w = {"run-all", "--root", pathToUtf8(root), "--registry", pathToUtf8(root / "registry.json"),
                                  "--dev-bin", pathToUtf8(root), "--out", pathToUtf8(out), "--status-records", pathToUtf8(rec)};
    if (!only.empty()) w.insert(w.end(), {"--only", only});
    return cli(w);
}

bool absent(const fs::path& p) {
    std::error_code ec;
    return !fs::exists(p, ec);
}

const char* kSealedE01 = R"({"id": "E01", "status": "not_run", "reason": "holdout_sealed"})";

void sealed(const fs::path& work) {
    const fs::path root = plantRoot(work);
    const fs::path rec = records(work, "sealed", kSealedE01);
    Run r = runAll(root, rec, work / "out-only", "E02");
    check(r.exit == 7 && r.code == "evidence.refused.sealed", "--only E02 refused as sealed (got " + r.code + ")");
    check(r.message.find("[E01]") != std::string::npos, "the refusal names E01: " + r.message);
    check(absent(work / "out-only"), "nothing written for --only E02");
    r = runAll(root, rec, work / "out-all", "");
    check(r.exit == 7 && r.code == "evidence.refused.sealed", "all entries refused as sealed (got " + r.code + ")");
    check(absent(work / "out-all"), "nothing written for all entries");
    r = runAll(root, rec, work / "out-e03", "E03");
    check(r.code.rfind("evidence.refused.", 0) != 0, "--only E03 (closure without E01) is not refused (got " + r.code + ")");
    const fs::path other = records(work, "other", R"({"id": "E01", "status": "not_run", "reason": "cost_class"},)"
                                                  R"({"id": "E02", "status": "not_run", "reason": null})");
    r = runAll(root, other, work / "out-other", "E02");
    check(r.code.rfind("evidence.refused.", 0) != 0, "not_run with another reason is not sealed (got " + r.code + ")");
    // the --resume path is guarded as well
    std::vector<std::string> w = {"run-all", "--root", pathToUtf8(root), "--registry", pathToUtf8(root / "registry.json"),
                                  "--dev-bin", pathToUtf8(root), "--resume", pathToUtf8(work / "resume"),
                                  "--status-records", pathToUtf8(rec)};
    r = cli(w);
    check(r.exit == 7 && r.code == "evidence.refused.sealed", "--resume refused as sealed (got " + r.code + ")");
    check(absent(work / "resume"), "nothing written on --resume");
    // --dry-run only prints the plan: not guarded
    w = {"run-all", "--root", pathToUtf8(root), "--registry", pathToUtf8(root / "registry.json"), "--dry-run",
         "--status-records", pathToUtf8(rec)};
    r = cli(w);
    check(r.code.rfind("evidence.refused.", 0) != 0, "--dry-run is not refused (got " + r.code + ")");
}

void paid(const fs::path& work) {
    const fs::path root = plantRoot(work);
    Run r = runAll(root, records(work, "paid", R"({"id": "E01", "status": "run", "provider_spend_usd": 0.42})"),
                   work / "out-paid", "E02");
    check(r.exit == 7 && r.code == "evidence.refused.paid", "paid E01 refuses --only E02 (got " + r.code + ")");
    check(absent(work / "out-paid"), "nothing written for a paid closure");
    r = runAll(root, records(work, "zero", R"({"id": "E01", "status": "run", "provider_spend_usd": 0})"), work / "out-zero", "E02");
    check(r.code.rfind("evidence.refused.", 0) != 0, "spend 0 is not paid (got " + r.code + ")");
    r = runAll(root,
               records(work, "both", std::string(kSealedE01) + R"(, {"id": "E02", "status": "run", "provider_spend_usd": 3})"),
               work / "out-both", "E02");
    check(r.exit == 7 && r.code == "evidence.refused.sealed", "sealed wins over paid (got " + r.code + ")");
    check(r.message.find("sealed entries [E01]") != std::string::npos && r.message.find("paid entries [E02]") != std::string::npos,
          "the refusal names both lists: " + r.message);
}

void single(const fs::path& work) {
    const fs::path root = plantRoot(work);
    const fs::path rec = records(work, "sealed", kSealedE01);
    Run r = cli({"run", "--entry", "E01", "--root", pathToUtf8(root), "--dry-run", "--out", pathToUtf8(work / "single-e01"),
                 "--status-records", pathToUtf8(rec)});
    check(r.exit == 7 && r.code == "evidence.refused.sealed", "run --entry E01 (sealed) refused (got " + r.code + ")");
    check(absent(work / "single-e01"), "nothing written for the sealed single entry");
    const fs::path both = records(work, "paid", R"({"id": "E01", "status": "run", "provider_spend_usd": 1.5})");
    r = cli({"run", "--entry", "E01", "--root", pathToUtf8(root), "--dry-run", "--out", pathToUtf8(work / "single-paid"),
             "--status-records", pathToUtf8(both)});
    check(r.exit == 7 && r.code == "evidence.refused.paid", "run --entry E01 (paid) refused (got " + r.code + ")");
    for (const fs::path& f : {rec, both}) {
        r = cli({"run", "--entry", "E02", "--root", pathToUtf8(root), "--dry-run", "--out", pathToUtf8(work / "single-e02"),
                 "--status-records", pathToUtf8(f)});
        check(r.code.rfind("evidence.refused.", 0) != 0, "a sealed or paid dependency does not refuse E02 (got " + r.code + ")");
    }
}

void malformed(const fs::path& work) {
    const fs::path root = plantRoot(work);
    Run r = runAll(root, work / "missing.json", work / "out-missing", "E02");
    check(r.exit == 3 && r.code == "evidence.io.status_records", "a missing named file is exit 3 (got " + r.code + ")");
    r = runAll(root, records(work, "nan", R"({"id": "E01", "status": "run", "provider_spend_usd": "0.42"})"), work / "out-nan", "E02");
    check(r.exit == 3 && r.code == "evidence.io.status_records", "a non-numeric spend is exit 3 (got " + r.code + ")");
    r = runAll(root, records(work, "dup", std::string(kSealedE01) + R"(, {"id": "E01", "status": "run"})"), work / "out-dup", "E02");
    check(r.exit == 3 && r.code == "evidence.io.status_records", "conflicting duplicates are exit 3 (got " + r.code + ")");
    write(work / "noentries.json", R"({"schema": "x"})");
    r = runAll(root, work / "noentries.json", work / "out-noentries", "E02");
    check(r.exit == 3 && r.code == "evidence.io.status_records", "no entries list is exit 3 (got " + r.code + ")");
    for (const char* d : {"out-missing", "out-nan", "out-dup", "out-noentries"}) check(absent(work / d), std::string("nothing written: ") + d);
    // no records file at the default place: nothing is sealed or paid
    r = cli({"run-all", "--root", pathToUtf8(root), "--registry", pathToUtf8(root / "registry.json"), "--dev-bin",
             pathToUtf8(root), "--out", pathToUtf8(work / "out-default"), "--only", "E02"});
    check(r.code.find("status_records") == std::string::npos && r.code.rfind("evidence.refused.", 0) != 0,
          "an absent default records file is not an error (got " + r.code + ")");
}

}  // namespace

int main(int argc, char** argv) {
    if (argc != 3) return 2;
    const std::string name = argv[1];
    const fs::path work = pathFromUtf8(argv[2]);
    std::error_code ec;
    fs::remove_all(work, ec);
    fs::create_directories(work, ec);
    if (name == "sealed") sealed(work);
    else if (name == "paid") paid(work);
    else if (name == "single") single(work);
    else if (name == "malformed") malformed(work);
    else return 2;
    if (failures == 0) std::cout << "status guard " << name << ": OK\n";
    return failures == 0 ? 0 : 1;
}
