// MG-2084: the sealed/paid guard of `mg_evidence run-all` and `mg_evidence run` on planted roots
// (specs/2084-mg-2084-evidence-checks-mg-evidence-system-guard). Each case plants a registry (E01; E02 depends on E01;
// E03 alone) and a status records file in its own work folder and calls the command line in process. Synthetic only:
// nothing outside the work folder is read, and no entry ever starts (a planted root has no preregistered entries).
//
//   test_status_guard <sealed|paid|single|malformed> <work folder>      exit 0 when every check holds
#include "cli.h"
#include "files.h"

#include <iostream>
#include <map>
#include <string>
#include <system_error>
#include <utility>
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

const char* kSealedListPath = "docs/lab/engineering/rounds/round6/results/sealed-entries-2026-12-20.json";

std::string sealedList(const std::string& ids) {
    return R"({"schema": "mg.evidence.sealed_entries/1", "reason": "holdout_sealed", "ids": [)" + ids + "]}";
}

// The planted root: a registry (no preregistered entries, so an unrefused run-all ends at its registry check) and
// an empty sealed list at the default place (the guard fails closed without one).
fs::path plantRoot(const fs::path& work) {
    const fs::path root = work / "root";
    write(root / "registry.json",
          R"({"schema": "midigenesis.r6.evidence_registry.v1", "entries": [)"
          R"({"id": "E01", "cost": "offline", "depends_on": []},)"
          R"({"id": "E02", "cost": "offline", "depends_on": ["E01"]},)"
          R"({"id": "E03", "cost": "offline", "depends_on": []},)"
          R"({"id": "E43", "cost": "offline", "depends_on": []},)"
          R"({"id": "E63", "cost": "offline", "depends_on": []}]})");
    write(root / kSealedListPath, sealedList(""));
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
    // MG-3811 replaces the refusal of the full set: such a run skips the sealed entry (tests evidence.run_all_*)
    check(r.code.rfind("evidence.refused.", 0) != 0, "a run of all entries is not refused (got " + r.code + ")");
    r = runAll(root, rec, work / "out-e03", "E03");
    check(r.code.rfind("evidence.refused.", 0) != 0, "--only E03 (closure without E01) is not refused (got " + r.code + ")");
    const fs::path other = records(work, "other", R"({"id": "E01", "status": "not_run", "reason": "cost_class"},)"
                                                  R"({"id": "E02", "status": "not_run", "reason": null})");
    r = runAll(root, other, work / "out-other", "E02");
    check(r.code.rfind("evidence.refused.", 0) != 0, "not_run with another reason is not sealed (got " + r.code + ")");
    // the --resume path is guarded as well
    std::vector<std::string> w = {"run-all", "--root", pathToUtf8(root), "--registry", pathToUtf8(root / "registry.json"),
                                  "--dev-bin", pathToUtf8(root), "--resume", pathToUtf8(work / "resume"), "--only", "E02",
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

// Every file under `dir` with its bytes.
std::map<std::string, std::string> filesOf(const fs::path& dir) {
    std::map<std::string, std::string> m;
    std::error_code ec;
    for (fs::recursive_directory_iterator it(dir, ec), end; !ec && it != end; it.increment(ec))
        if (it->is_regular_file(ec)) m[pathToUtf8(it->path().lexically_relative(dir))] = readBytes(it->path()).value_or("(unreadable)");
    return m;
}

// MG-5356: a run that isn't registered never touches the folder of a registered one. The folders are made up.
void outHoldsRun(const fs::path& work) {
    const fs::path root = plantRoot(work);
    const fs::path rec = records(work, "none", "");
    const std::string registered = R"({"entry": "E01", "mode": "registered"})", dry = R"({"entry": "E01", "mode": "dry"})";
    using Files = std::vector<std::pair<std::string, std::string>>;
    struct Case {
        std::string name;
        Files files;
        std::string held;  // the file that the refusal names; empty: the dry run goes on
    };
    const std::vector<Case> cases = {
        {"finished", {{"result.json", registered}, {"manifest.json", registered}, {"attempts.jsonl", "{}\n"}, {"result.md", "# Result"}, {"deviations.md", "none"}}, "result.json"},
        {"no-result", {{"manifest.json", registered}, {"attempts.jsonl", "{}\n"}}, "manifest.json"},
        {"stopped", {{".mg-run/state.json", registered}, {"attempts.jsonl", "{}\n"}}, "state.json"},
        {"mixed", {{"result.json", dry}, {"manifest.json", registered}}, "manifest.json"},
        {"broken", {{"result.json", "{not json"}}, "result.json"},
        {"no-mode", {{"result.json", R"({"entry": "E01"})"}}, "result.json"},
        {"only-attempts", {{"attempts.jsonl", "{}\n"}}, "attempts.jsonl"},
        {"only-text", {{"result.md", "# Result"}}, "result.md"},
        {"only-runner", {{"runner-run.json", "{}"}}, "runner-run.json"},
        {"dry", {{"result.json", dry}, {"manifest.json", dry}, {"attempts.jsonl", "{}\n"}, {"result.md", "# Result"}}, ""},
        {"dry-stopped", {{".mg-run/state.json", dry}, {"attempts.jsonl", "{}\n"}}, ""},
        {"empty", {{"attempts.jsonl", ""}}, ""},
    };
    for (const Case& c : cases)
        for (const std::string how : {"--dry-run", "--mock", "--dev-bin"}) {
            const fs::path out = work / ("held-" + c.name + how);
            for (const auto& [name, text] : c.files) write(out / pathFromUtf8(name), text);
            const auto before = filesOf(out);
            std::vector<std::string> w = {"run", "--entry", "E01", "--root", pathToUtf8(root), how};
            if (how == "--dev-bin") w.push_back(pathToUtf8(root));
            w.insert(w.end(), {"--out", pathToUtf8(out), "--status-records", pathToUtf8(rec)});
            const Run r = cli(w);
            const std::string at = c.name + " " + how + " (got " + r.code + ")";
            if (c.held.empty()) {  // the planted root has no entry to run, so it ends right after the check
                check(r.code != "evidence.refused.out_holds_run", "a dry run's own folder goes on: " + at);
                continue;
            }
            check(r.exit == 7 && r.code == "evidence.refused.out_holds_run", "refused: " + at);
            check(r.message.find(" holds the " + c.held + " of a registered run") != std::string::npos, "the refusal names the file: " + r.message);
            check(filesOf(out) == before, "nothing changed: " + at);
        }
    // The same for the folder that gets a copy of the files; the output folder is free.
    for (const Case& c : cases) {
        if (c.name == "stopped" || c.name == "dry-stopped") continue;  // a copy holds no running state
        const fs::path copy = work / ("copy-" + c.name), out = work / ("copy-" + c.name + "-out");
        for (const auto& [name, text] : c.files) write(copy / pathFromUtf8(name), text);
        const auto before = filesOf(copy);
        const Run r = cli({"run", "--entry", "E01", "--root", pathToUtf8(root), "--dry-run", "--out", pathToUtf8(out), "--evidence-dir", pathToUtf8(copy),
                           "--status-records", pathToUtf8(rec)});
        const std::string at = "copy " + c.name + " (got " + r.code + ")";
        if (c.held.empty()) {
            check(r.code != "evidence.refused.out_holds_run", "a dry run's own copy goes on: " + at);
            continue;
        }
        check(r.exit == 7 && r.code == "evidence.refused.out_holds_run", "refused: " + at);
        check(r.message.find(" holds the " + c.held + " of a registered run") != std::string::npos && r.message.find("--evidence-dir") != std::string::npos,
              "the refusal names the file and the option: " + r.message);
        check(filesOf(copy) == before && !fs::exists(out), "nothing changed or made: " + at);
    }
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

// The dated sealed list (a planted copy of the committed file, named with --sealed-list): E43 and E63 are refused,
// a normal entry is not; a missing, unreadable or malformed list refuses every guarded run (fails closed).
void list(const fs::path& work, const fs::path& committed) {
    const fs::path root = plantRoot(work);
    const auto bytes = readBytes(committed);
    check(bytes.has_value(), "read the committed sealed list");
    const fs::path copy = work / "sealed-copy.json";
    write(copy, bytes.value_or(""));
    const fs::path rec = records(work, "none", "");
    auto runAllWith = [&](const fs::path& listFile, const std::string& only, const std::string& out) {
        return cli({"run-all", "--root", pathToUtf8(root), "--registry", pathToUtf8(root / "registry.json"), "--dev-bin",
                    pathToUtf8(root), "--out", pathToUtf8(work / out), "--status-records", pathToUtf8(rec), "--only", only,
                    "--sealed-list", pathToUtf8(listFile)});
    };
    auto runWith = [&](const fs::path& listFile, const std::string& eid, const std::string& out) {
        return cli({"run", "--entry", eid, "--root", pathToUtf8(root), "--dry-run", "--out", pathToUtf8(work / out),
                    "--status-records", pathToUtf8(rec), "--sealed-list", pathToUtf8(listFile)});
    };
    for (const char* eid : {"E43", "E63"}) {
        Run r = runAllWith(copy, eid, std::string("all-") + eid);
        check(r.exit == 7 && r.code == "evidence.refused.sealed", std::string("run-all --only ") + eid + " refused (got " + r.code + ")");
        check(r.message.find(std::string("[") + eid + "]") != std::string::npos, "the refusal names " + std::string(eid));
        r = runWith(copy, eid, std::string("one-") + eid);
        check(r.exit == 7 && r.code == "evidence.refused.sealed", std::string("run --entry ") + eid + " refused (got " + r.code + ")");
        check(absent(work / (std::string("all-") + eid)) && absent(work / (std::string("one-") + eid)), "nothing written for " + std::string(eid));
    }
    Run r = runAllWith(copy, "E01", "all-E01");
    check(r.code.rfind("evidence.refused.", 0) != 0, "run-all --only E01 is not refused (got " + r.code + ")");
    r = runWith(copy, "E01", "one-E01");
    check(r.code.rfind("evidence.refused.", 0) != 0, "run --entry E01 is not refused (got " + r.code + ")");
    // a named list only adds: an empty one does not unseal E43 and E63, on this root (whose own list is empty too)
    write(work / "empty.json", sealedList(""));
    write(work / "adds-e03.json", sealedList(R"("E03")"));
    for (const char* eid : {"E43", "E63"}) {
        for (const char* named : {"empty.json", "adds-e03.json"}) {
            const std::string tag = std::string(eid) + "-" + named;
            r = runAllWith(work / named, eid, "add-all-" + tag);
            check(r.exit == 7 && r.code == "evidence.refused.sealed", "run-all " + tag + " still refused (got " + r.code + ")");
            r = runWith(work / named, eid, "add-one-" + tag);
            check(r.exit == 7 && r.code == "evidence.refused.sealed", "run " + tag + " still refused (got " + r.code + ")");
            check(absent(work / ("add-all-" + tag)) && absent(work / ("add-one-" + tag)), "nothing written: " + tag);
        }
        r = cli({"run", "--entry", eid, "--root", pathToUtf8(root), "--dry-run", "--out", pathToUtf8(work / (std::string("own-") + eid)),
                 "--status-records", pathToUtf8(rec)});
        check(r.exit == 7 && r.code == "evidence.refused.sealed",
              std::string("a root with an empty list of its own does not unseal ") + eid + " (got " + r.code + ")");
    }
    r = runAllWith(work / "adds-e03.json", "E03", "add-e03");
    check(r.exit == 7 && r.code == "evidence.refused.sealed", "a named list adds E03 (got " + r.code + ")");
    // the root's own list still counts beside a named one
    write(root / kSealedListPath, sealedList(R"("E02")"));
    r = runWith(work / "empty.json", "E02", "own-e02");
    check(r.exit == 7 && r.code == "evidence.refused.sealed", "an empty named list does not drop the root's E02 (got " + r.code + ")");
    write(root / kSealedListPath, sealedList(""));
    // fails closed: missing, a folder in its place, not JSON, wrong reason or schema, ids not a list, a non-string id
    std::error_code ec;
    fs::create_directories(work / "a-folder.json", ec);
    write(work / "notjson.json", "{not json");
    write(work / "reason.json", R"({"schema": "mg.evidence.sealed_entries/1", "reason": "other", "ids": ["E43"]})");
    write(work / "schema.json", R"({"schema": "x", "reason": "holdout_sealed", "ids": ["E43"]})");
    write(work / "noids.json", R"({"schema": "mg.evidence.sealed_entries/1", "reason": "holdout_sealed", "ids": "E43"})");
    write(work / "badid.json", sealedList("43"));
    int n = 0;
    for (const char* bad : {"missing.json", "a-folder.json", "notjson.json", "reason.json", "schema.json", "noids.json", "badid.json"}) {
        const std::string tag = std::to_string(n++);
        r = runAllWith(work / bad, "E01", "bad-all-" + tag);
        check(r.exit == 7 && r.code == "evidence.refused.sealed_list",
              std::string("run-all refuses with sealed list ") + bad + " (got " + r.code + ")");
        r = runWith(work / bad, "E01", "bad-one-" + tag);
        check(r.exit == 7 && r.code == "evidence.refused.sealed_list",
              std::string("run refuses with sealed list ") + bad + " (got " + r.code + ")");
        check(absent(work / ("bad-all-" + tag)) && absent(work / ("bad-one-" + tag)), std::string("nothing written: ") + bad);
    }
    // the default place under --root: a listed id is sealed; no list there refuses
    write(root / kSealedListPath, sealedList(R"("E43")"));
    r = cli({"run-all", "--root", pathToUtf8(root), "--registry", pathToUtf8(root / "registry.json"), "--dev-bin",
             pathToUtf8(root), "--out", pathToUtf8(work / "def-sealed"), "--status-records", pathToUtf8(rec), "--only", "E43"});
    check(r.exit == 7 && r.code == "evidence.refused.sealed", "the default list seals E43 (got " + r.code + ")");
    fs::remove(root / kSealedListPath, ec);
    // an older revision without a list runs under a named one (clean-room), with E43 and E63 still sealed
    r = runWith(work / "empty.json", "E01", "old-e01");
    check(r.code.rfind("evidence.refused.", 0) != 0, "no root list, a named one: E01 is not refused (got " + r.code + ")");
    r = runWith(work / "empty.json", "E43", "old-e43");
    check(r.exit == 7 && r.code == "evidence.refused.sealed", "no root list, an empty named one: E43 refused (got " + r.code + ")");
    r = cli({"run-all", "--root", pathToUtf8(root), "--registry", pathToUtf8(root / "registry.json"), "--dev-bin",
             pathToUtf8(root), "--out", pathToUtf8(work / "def-missing"), "--status-records", pathToUtf8(rec), "--only", "E01"});
    check(r.exit == 7 && r.code == "evidence.refused.sealed_list", "no default list refuses (got " + r.code + ")");
    r = cli({"run", "--entry", "E01", "--root", pathToUtf8(root), "--dry-run", "--out", pathToUtf8(work / "def-one"),
             "--status-records", pathToUtf8(rec)});
    check(r.exit == 7 && r.code == "evidence.refused.sealed_list", "no default list refuses run (got " + r.code + ")");
    check(absent(work / "def-sealed") && absent(work / "def-missing") && absent(work / "def-one"), "nothing written at the default place");
}

}  // namespace

int main(int argc, char** argv) {
    if (argc != 3 && argc != 4) return 2;
    const std::string name = argv[1];
    const fs::path work = pathFromUtf8(argv[2]);
    std::error_code ec;
    fs::remove_all(work, ec);
    fs::create_directories(work, ec);
    if (name == "sealed") sealed(work);
    else if (name == "paid") paid(work);
    else if (name == "single") {
        single(work);
        outHoldsRun(work);
    }
    else if (name == "malformed") malformed(work);
    else if (name == "list" && argc == 4) list(work, pathFromUtf8(argv[3]));
    else return 2;
    if (failures == 0) std::cout << "status guard " << name << ": OK\n";
    return failures == 0 ? 0 : 1;
}
