// MG-4089, MG-5003, MG-5004: no bundle, hash, record or check of mg_evidence is made from a part of a folder, and a lineage
// record holds the hash of the file it names. Made-up folders only, below a fresh temporary folder. Expected hashes are
// built here from the folders' written format or are fixed; evidence.py is not asked (it has the same fault).
//   mg_evidence_listing_test walks | bundle | lineage <fixture run> | zip64
#include "../../support/mg_temp_dir.h"
#include "bundle.h"
#include "cli.h"
#include "experiments.h"
#include "files.h"
#include "journal.h"
#include "kit/recipes/recipes.h"
#include "kit/records/record.h"
#include "kit/run/run.h"
#include "lineage.h"
#include "release.h"
#include "run.h"
#include "zipstore.h"

#include <algorithm>
#include <functional>
#include <iostream>
#include <map>
#include <string>
#include <vector>

using namespace mgevidence;
using mg::Json;

namespace {

int failures = 0;

void check(bool ok, const std::string& what) {
    std::cout << (ok ? "ok   " : "FAIL ") << what << "\n";
    if (!ok) ++failures;
}

void put(const fs::path& p, const std::string& bytes) {
    std::error_code ec;
    fs::create_directories(p.parent_path(), ec);
    if (!writeBytes(p, bytes)) check(false, "setup: cannot write " + pathToUtf8(p));
}

struct Refused {
    int exit = 0;
    std::string code, text;
    bool names(const std::string& want, const std::string& part) const {
        return exit == kExitIo && code == want && text.find(part) != std::string::npos;
    }
    std::string shown() const { return " (got " + std::to_string(exit) + " " + code + ": " + text + ")"; }
};

Refused refusal(const std::function<void()>& f) {
    try {
        f();
    } catch (const EvidenceError& e) {
        return {e.exit, e.code, e.what()};
    }
    return {};
}

// A disk fault at one name: the folder that holds it can't be listed to its end.
std::string g_faultAt;
bool faultHook(const fs::path& entry) { return pathToUtf8(entry.filename()) == g_faultAt; }
struct Fault {
    explicit Fault(const std::string& name) {
        g_faultAt = name;
        setListFaultHook(&faultHook);
    }
    ~Fault() { setListFaultHook(nullptr); }
};

// a.txt, sub/b.txt, sub/deep/c.txt, z.txt
void tree(const fs::path& d) {
    put(d / "a.txt", "one");
    put(d / "sub" / "b.txt", "two");
    put(d / "sub" / "deep" / "c.txt", "three");
    put(d / "z.txt", "");
}

void walks(const fs::path& tmp) {
    const fs::path d = tmp / "tree";
    tree(d);
    struct Walk {
        std::string name;
        std::function<std::string()> value;
        std::string want;
    };
    const auto hash = [](const std::string& s) { return sha256(s); };
    const std::string one = hash("one"), two = hash("two"), three = hash("three"), none = hash("");
    put(tmp / "repo" / "scripts" / "experiments" / "a.py", "x\r\n");
    put(tmp / "repo" / "scripts" / "experiments" / "sub" / "deep" / "c.txt", "y\n");
    put(tmp / "repo" / "scripts" / "experiments" / "__pycache__" / "a.pyc", "cache");
    Json rel = Json::object();
    rel["a.txt"] = one;
    rel["sub/b.txt"] = two;
    rel["sub/deep/c.txt"] = three;
    rel["z.txt"] = none;
    const std::vector<Walk> all = {
        {"the folder hash of a run's inputs", [&] { return run::sha256Path(d); },
         hash(one + "  a.txt\n" + two + "  sub/b.txt\n" + three + "  sub/deep/c.txt\n" + none + "  z.txt")},
        {"the listing hash of a kit run", [&] { return kit::rec::listingSha256(d); },
         hash("a.txt\t3\t" + one + "\nsub/b.txt\t3\t" + two + "\nsub/deep/c.txt\t5\t" + three + "\nz.txt\t0\t" + none + "\n")},
        {"the listing hash of a cell's workspace", [&] { return kit::workspaceListingSha256(d); },
         hash("a.txt\t3\t" + one + "\nsub\tdir\t-\nsub/b.txt\t3\t" + two + "\nsub/deep\tdir\t-\nsub/deep/c.txt\t5\t" + three + "\nz.txt\t0\t" + none + "\n")},
        {"the outputs of a run-all stage", [&] { return runall::outputsOf(d, runall::filesUnder(d)).dump(); }, rel.dump()},
        {"the output list of a release", [&] { return releaseOutputs(d).dump(); }, rel.dump()},
        {"the hash of the experiment scripts", [&] { return scriptsSha256(tmp / "repo").value_or("none"); },
         hash(hash("x\n") + "  scripts/experiments/a.py\n" + hash("y\n") + "  scripts/experiments/sub/deep/c.txt")},
        {"the stray files of a kit run",
         [&] {
             std::string s;
             for (const auto& f : kit::filesOutside(d)) s += f + ";";
             return s;
         },
         "a.txt;sub/b.txt;sub/deep/c.txt;z.txt;"},
    };
    for (const auto& w : all) {
        const std::string got = w.value();
        check(got == w.want, w.name + ": unchanged without a fault" + (got == w.want ? "" : " (got " + got + ", want " + w.want + ")"));
        const Fault fault("c.txt");
        const Refused r = refusal([&] { (void)w.value(); });
        check(r.names("evidence.io.list", "sub/deep"), w.name + ": a fault below is refused by name" + r.shown());
    }
    {
        const Fault fault("a.txt");  // the walked folder itself
        const Refused r = refusal([&] { (void)run::sha256Path(d); });
        check(r.names("evidence.io.list", "the folder tree"), "a fault in the folder itself is refused" + r.shown());
    }
    const Refused r = refusal([&] { (void)sha256OrRefuse(d / "sub", "sub"); });
    check(r.names("evidence.io.read", "sub"), "a listed file that can't be read is refused" + r.shown());
    check(listAll(tmp / "nowhere").empty(), "a folder that is not there lists nothing");
}

// These two commands list the folder twice, for its hash and for their own list: a fault in either is refused.
int g_visits = 0, g_failAt = 0;
bool nthHook(const fs::path& entry) { return pathToUtf8(entry.filename()) == "c.txt" && ++g_visits == g_failAt; }

void twoLists(const fs::path& tmp) {
    const fs::path d = tmp / "twice", out = tmp / "made";
    tree(d);
    const auto run = [](const std::vector<Command>& commands, const std::string& name, const std::map<std::string, std::string>& values) {
        for (const auto& c : commands)
            if (c.name == name) {
                Args a;
                a.values = values;
                (void)c.run(a);
                return;
            }
        check(false, "setup: no command " + name);
    };
    struct Made {
        std::string name;
        std::function<void()> make;
        fs::path file;
        std::string holds;
    };
    const std::vector<Made> all = {
        {"kit sanitize", [&] { run(kit::rec::recordCommands(), "kit sanitize", {{"run-dir", pathToUtf8(d)}, {"out", pathToUtf8(out)}}); }, out / "view.json", "sub/deep/c.txt"},
        {"kit recipe-callers",
         [&] { run(kit::recipes::recipeCommands(), "kit recipe-callers", {{"root", pathToUtf8(d)}, {"recipe", "r1"}, {"version", "1"}, {"out", pathToUtf8(out)}}); }, out,
         "\"scanned\": 0"},
    };
    std::error_code ec;
    for (const auto& m : all) {
        for (g_failAt = 1; g_failAt <= 2; ++g_failAt) {
            g_visits = 0;
            setListFaultHook(&nthHook);
            const Refused r = refusal(m.make);
            setListFaultHook(nullptr);
            check(r.names("evidence.io.list", "sub/deep") && !fs::exists(out), m.name + ": a fault in list " + std::to_string(g_failAt) + " is refused and leaves nothing" + r.shown());
            fs::remove_all(out, ec);
        }
        m.make();
        check(readBytes(m.file).value_or("").find(m.holds) != std::string::npos, m.name + ": written without a fault");
        fs::remove_all(out, ec);
    }
    // Ruling 644c: the files that a list of songs does not name are listed whole, or the check is refused.
    put(d / "SHA256SUMS", sha256("one") + "  a.txt\n");
    const auto verify = [&] { run(kit::rec::recordCommands(), "kit verify", {{"index", pathToUtf8(d / "SHA256SUMS")}, {"root", pathToUtf8(d)}}); };
    const Refused whole = refusal(verify);
    check(whole.exit == kExitValidation && whole.text.find("unlisted sub/deep/c.txt") != std::string::npos, "kit verify: names the unlisted files" + whole.shown());
    for (const auto& [at, folder] : std::map<std::string, std::string>{{"c.txt", "sub/deep"}, {"z.txt", "twice"}}) {
        const Fault fault(at);
        const Refused r = refusal(verify);
        check(r.names("evidence.io.list", folder), "kit verify: a fault at " + at + " is refused by name" + r.shown());
    }
}

void bundle(const fs::path& tmp) {
    const fs::path run = tmp / "run";
    for (const char* e : {"E-01", "E-02", "E-03"})
        for (const char* f : {"attempts.jsonl", "manifest.json", "notes.txt", "result.json"}) put(run / e / f, std::string(f) == "notes.txt" ? e : "{}\n");
    put(run / "environment.json", "{}\n");
    const Json good = bundleWrite(run, run / "bundle.zip");
    check(good["outcome"].asString() == "bundled", "the readable run is bundled");
    const std::string zip = readBytes(run / "bundle.zip").value_or(""), man = readBytes(run / "bundle-manifest.json").value_or("");
    const auto same = [&] {
        return readBytes(run / "bundle.zip").value_or("") == zip && readBytes(run / "bundle-manifest.json").value_or("") == man;
    };
    {
        const Fault fault("notes.txt");
        const Refused r = refusal([&] { (void)bundleWrite(run, run / "bundle.zip"); });
        check(r.names("evidence.io.list", "E-0") && r.text.find("from an earlier run") != std::string::npos, "a part of the run is refused by name" + r.shown());
        check(same(), "the earlier bundle stays byte for byte");
        const fs::path other = tmp / "other" / "bundle.zip";
        put(tmp / "other" / "keep.txt", "");
        const Refused r2 = refusal([&] { (void)bundleWrite(run, other); });
        check(r2.names("evidence.io.list", "no bundle was written") && r2.text.find("earlier") == std::string::npos, "without an earlier bundle none is named" + r2.shown());
        check(!fs::exists(other) && !fs::exists(tmp / "other" / "bundle-manifest.json"), "no bundle is left");
    }
    std::error_code ec;
    fs::create_symlink(run / "nothing", run / "E-01" / "link", ec);
    if (!ec) {
        const Refused r = refusal([&] { (void)bundleWrite(run, run / "bundle.zip"); });
        check(r.names("evidence.io.list", "E-01/link") && same(), "a link to nothing is refused by name" + r.shown());
        fs::remove(run / "E-01" / "link", ec);
    } else {
        std::cout << "note: this account can't make symbolic links; the link case did not run\n";
    }
    (void)bundleWrite(run, run / "bundle.zip");
    check(same(), "without the fault the bundle is the same as before");
}

std::string tables(const std::vector<std::string>& files) {
    std::string s;
    for (const auto& f : files) s += (s.empty() ? "\"" : ", \"") + f + "\"";
    return "{\"schema\": \"midigenesis.r6.table_list.v1\", \"tables\": [{\"id\": \"T1\", \"results\": [" + s + "]}]}\n";
}

void change(const fs::path& p, const std::string& from, const std::string& to) {
    std::string s = readBytes(p).value_or("");
    const auto at = s.find(from);
    check(at != std::string::npos, "setup: " + pathToUtf8(p.filename()) + " holds " + from);
    if (at != std::string::npos) put(p, s.replace(at, from.size(), to));
}

void lineage(const fs::path& tmp, const fs::path& fixture) {
    const auto fresh = [&](const std::string& name) {
        const fs::path run = tmp / name;
        std::error_code ec;
        fs::copy(fixture, run, fs::copy_options::recursive, ec);
        check(!ec, "setup: the fixture run is copied");
        put(run / "E-81" / "notes.txt", "notes of the run\n");
        put(run / "E-81" / "logs" / "a.txt", "a log\n");
        (void)bundleWrite(run, run / "bundle.zip");
        return run;
    };
    const auto write = [&](const fs::path& run, const std::vector<std::string>& files) {
        put(tmp / "tables.json", tables(files));
        (void)lineageWrite(run / "bundle.zip", tmp / "tables.json", run / "lineage");
        return Json::parse(readBytes(run / "lineage" / "T1.prov.json").value_or("")).value();
    };
    const auto outcome = [&](const fs::path& run) {
        const Json r = lineageCheck(run / "bundle.zip", run / "lineage");
        return r["outcome"].asString() + (r["broken"].size() ? " " + r["broken"].asArray()[0]["reason"].asString() : std::string());
    };
    const fs::path run = fresh("ok");
    const std::string res = "E-81/result.json", notes = "E-81/notes.txt", log = "E-81/logs/a.txt";
    const std::string notesSha = sha256("notes of the run\n"), logSha = sha256("a log\n");
    const std::string onlyResult = write(run, {res}).dump();
    const std::string resSha = Json::parse(onlyResult).value()["entity"]["r6:result/E-81"]["r6:sha256"].asString();
    check(!resSha.empty() && resSha != notesSha, "result.json keeps its entry name");
    for (const auto& files : std::vector<std::vector<std::string>>{{notes}, {res, notes}, {notes, res}, {log, notes, res}}) {
        std::string label;
        for (const auto& f : files) label += "[" + f + "]";
        const Json ents = write(run, files)["entity"];
        std::size_t results = 0;
        for (const auto& [k, v] : ents.asObject()) results += v["prov:type"].isString() && v["prov:type"].asString() == "r6:Result" ? 1 : 0;
        check(results == files.size(), label + ": one entry for each named file");
        for (const auto& f : files) {
            const Json& e = ents[f == res ? "r6:result/E-81" : "r6:result/" + f];
            const std::string want = f == res ? resSha : f == notes ? notesSha : logSha;
            check(e.isObject() && e["r6:path"].isString() && e["r6:path"].asString() == f && e["r6:sha256"].asString() == want, label + ": " + f + " with its own hash");
        }
        const Json doc = Json::parse(readBytes(run / "lineage" / "T1.prov.json").value_or("")).value();
        std::size_t manifests = 0;
        for (const auto& [k, v] : doc["wasGeneratedBy"].asObject()) manifests += v["prov:entity"].asString() == "r6:manifest/E-81" ? 1 : 0;
        check(manifests == 1, label + ": the run is recorded once");
        check(outcome(run) == "lineage_ok", label + ": write, then check, is lineage_ok (got " + outcome(run) + ")");
    }
    check(write(run, {res}).dump() == onlyResult, "a list of result.json only gives the same record again");

    // the file behind the entry changes
    (void)write(run, {res, notes});
    put(run / "E-81" / "notes.txt", "changed\n");
    (void)bundleWrite(run, run / "bundle.zip");
    check(outcome(run) == "lineage_broken hash: r6:result/E-81/notes.txt r6:sha256", "a changed notes file is named (got " + outcome(run) + ")");

    // a part of the records: the second record of three can't be listed
    {
        const fs::path r3 = fresh("three");
        (void)write(r3, {res});
        fs::copy_file(r3 / "lineage" / "T1.prov.json", r3 / "lineage" / "T2.prov.json");
        fs::copy_file(r3 / "lineage" / "T1.prov.json", r3 / "lineage" / "T3.prov.json");
        check(outcome(r3) == "lineage_ok", "three good records are lineage_ok");
        const Fault fault("T2.prov.json");
        std::string got;
        const Refused r = refusal([&] { got = outcome(r3); });
        check(r.names("evidence.io.list", "lineage") && got.empty(), "a part of the records gives no outcome" + r.shown());
    }
    const auto after = [&](const std::string& name, const std::function<void(const fs::path&)>& edit) {
        const fs::path r = fresh(name);
        (void)write(r, {res});
        edit(r);
        (void)bundleWrite(r, r / "bundle.zip");
        return outcome(r);
    };
    std::string got = after("seeds", [&](const fs::path& r) { change(r / "E-81" / "manifest.json", "20261204", "20261205"); });
    check(got.rfind("lineage_broken hash:", 0) == 0, "changed seeds are found (got " + got + ")");
    got = after("commands", [&](const fs::path& r) { change(r / "E-81" / "attempts.jsonl", "song.json", "tune.json"); });
    check(got == "lineage_broken hash: r6:run/E-81 r6:commands", "a changed command line is found (got " + got + ")");
    got = after("notjson", [&](const fs::path& r) { put(r / "lineage" / "T1.prov.json", "{\"entity\": "); });
    check(got.rfind("lineage_broken structure: not JSON", 0) == 0, "a record that is no JSON is broken (got " + got + ")");
    {
        const fs::path r = fresh("noexe");
        change(r / "E-81" / "manifest.json", "\"configurations\"", "\"no_configurations\"");
        (void)bundleWrite(r, r / "bundle.zip");
        (void)write(r, {res});
        got = outcome(r);
        check(got == "lineage_broken incomplete: r6:run/E-81 used no Executable", "a run without an executable is incomplete (got " + got + ")");
    }
    put(tmp / "twice.json", "{\"schema\": \"midigenesis.r6.table_list.v1\", \"tables\": [{\"id\": \"T1\", \"results\": [\"E-81/result.json\"]}, "
                            "{\"id\": \"T1\", \"results\": [\"E-82/result.json\"]}]}\n");
    const Refused twice = refusal([&] { (void)lineageWrite(run / "bundle.zip", tmp / "twice.json", tmp / "twice"); });
    check(twice.exit == kExitValidation && twice.code == "evidence.validation.tables" && twice.text.find("'T1'") != std::string::npos && !fs::exists(tmp / "twice"),
          "a repeated table id is refused and nothing is written" + twice.shown());
}

void zip64() {
    ZipEntries e;
    for (int i = 0; i < 65535; ++i) e.emplace_back("f" + std::to_string(i), "");
    const auto fits = zipStore(e);
    check(fits.has_value() && zipRead(*fits).first.has_value() && zipRead(*fits).first->entries.size() == 65535, "65,535 files fit and are read back");
    e.emplace_back("f65535", "");
    check(!zipStore(e).has_value(), "65,536 files are refused");
}

}  // namespace

int main(int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    mgtest::ScopedTempDir dir("mg4089-");
    if (!dir.ok()) {
        std::cout << "FAIL no temporary folder\n";
        return 1;
    }
    try {
        if (mode == "walks") walks(dir.path()), twoLists(dir.path());
        else if (mode == "bundle") bundle(dir.path());
        else if (mode == "lineage" && argc > 2) lineage(dir.path(), pathFromUtf8(argv[2]));
        else if (mode == "zip64") zip64();
        else check(false, "unknown mode " + mode);
    } catch (const std::exception& e) {
        check(false, std::string("not expected: ") + e.what());
    }
    std::cout << "failures " << failures << "\n";
    return failures ? 1 : 0;
}
