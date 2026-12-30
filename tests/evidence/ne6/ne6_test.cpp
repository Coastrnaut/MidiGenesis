// MG-1150 test driver (contracts/ne6-cli.md CTest table). One case per run:
//   ne6_test <case> --exe <mg_evidence> --stub <mg_ne6_cell_stub> --fixtures <dir> --work <dir> [--repo <dir>]
// Cases: order_resume, block_kinds, cell_workspace, guards, no_second_journal, reserve_last_2u (MG-1150); kill_restart_hold (MG-1151). Temporary folders only, mock adapter,
// no key file, no network. Prints "ne6_test <case>: OK" when every check holds, else each failure and exit 1.
// reserve_last_2u takes --race-first N --race-count M: the block start and refusal checks run with race 0, and the CTest
// parts share the 20 races (tests/evidence/ne6/ne6.cmake).
// ne6.reserve_last_2u runs on the applied MG-1079 journal (amendment 003); the tamper and planted-candidate parts run
// in order_resume and cell_workspace.
#include "../../../tools/evidence/ne6/ne6.h"

#include "midigenesis/ai/budget_journal.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/core/project.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <iterator>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <thread>
#include <tuple>
#include <vector>

namespace fs = std::filesystem;
using mgevidence::ne6::Refusal;

namespace {

std::vector<std::string> failures;
std::string exe, stub;
fs::path fixtures, work, repo;
int raceFirst = 0, raceCount = 20;  // reserve_last_2u: the races of this part

void check(bool ok, const std::string& what) {
    if (!ok) failures.push_back(what);
}

std::string readAll(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    return std::string((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
}

void writeAll(const fs::path& p, const std::string& text) {
    fs::create_directories(p.parent_path());
    std::ofstream out(p, std::ios::binary | std::ios::trunc);
    out << text;
}

struct Run {
    int exit = -1;
    std::string out, err;
};

Run runEvidence(std::vector<std::string> args);
Run ne6(std::vector<std::string> args) {
    args.insert(args.begin(), "ne6");
    return runEvidence(args);
}
Run ne6Scan(std::vector<std::string> args) {
    args.insert(args.begin(), "ne6-operator-scan");
    return runEvidence(args);
}
Run runEvidence(std::vector<std::string> args) {
    mg::platform::BoundedOptions opt;
    opt.timeoutSeconds = 120;
    const auto r = mg::platform::runBounded(exe, args, opt);
    Run run;
    run.exit = r.exitCode.value_or(-1);
    run.out = r.out;
    run.err = r.err;
    for (std::string* s : {&run.out, &run.err}) {
        std::string t;
        for (char c : *s)
            if (c != '\r') t += c;
        *s = t;
    }
    return run;
}

fs::path copyFixture(const std::string& name, const fs::path& dir) {
    fs::create_directories(dir);
    const fs::path dst = dir / name;
    writeAll(dst, readAll(fixtures / name));
    return dst;
}

std::string sha(const fs::path& p) { return mg::sha256Hex(readAll(p)); }

// The guard overrides every case passes, so a real quiet window or protected-roots list on the machine never changes
// a test result (and the test never reads the machine's lists).
std::vector<std::string> guardArgs() {
    writeAll(work / "roots.txt", "# none\n");
    return {"--quiet-flag", (work / "no-quiet-window").string(), "--protected-roots", (work / "roots.txt").string()};
}

Run runCmd(const fs::path& order, const std::string& sealed, const fs::path& params, const fs::path& record,
           std::vector<std::string> extra, const std::string& adapter = "mock") {
    std::vector<std::string> a = {"run", "--order", order.string(), "--sealed-sha256", sealed, "--params",
                                  params.string(), "--record", record.string(), "--adapter", adapter};
    for (const auto& g : guardArgs()) a.push_back(g);
    for (const auto& e : extra) a.push_back(e);
    return ne6(a);
}

bool refused(const Run& r, const std::string& code) {
    return r.exit == 7 && r.err.rfind("error " + code + ": ", 0) == 0 && r.out.empty();
}

void caseOrderResume() {
    struct Kind {
        const char* file;
        const char* head;
    };
    for (const Kind& k : {Kind{"order-core.txt", "order ok stream=core pairs=25 blocks=3\n"},
                          Kind{"order-pilot.txt", "order ok stream=pilot pairs=8 blocks=1\n"},
                          Kind{"order-dev.txt", "order ok stream=dev pairs=8 blocks=1\n"},
                          Kind{"order-extension.txt", "order ok stream=extension pairs=10 blocks=1\n"},
                          Kind{"order-verification.txt", "order ok stream=verification pairs=0 blocks=1\n"}}) {
        const fs::path f = fixtures / k.file;
        const Run r = ne6({"check-order", "--order", f.string(), "--sealed-sha256", sha(f)});
        check(r.exit == 0 && r.out.rfind(k.head, 0) == 0, std::string("check-order ") + k.file + ": " + r.out + r.err);
    }
    {  // pairs in file order
        const fs::path f = fixtures / "order-core.txt";
        const Run r = ne6({"check-order", "--order", f.string(), "--sealed-sha256", sha(f)});
        std::istringstream ls(r.out);
        std::string line;
        std::getline(ls, line);
        int expect = 1;
        while (std::getline(ls, line)) {
            check(line.rfind("pair " + std::to_string(expect) + " ", 0) == 0, "file order at pair " + std::to_string(expect));
            ++expect;
        }
        check(expect == 26, "core order lists 25 pairs");
    }
    // Three tampers of a sealed order, each refused before any cell (no record folder).
    const fs::path base = copyFixture("order-core.txt", work / "tamper");
    const std::string sealed = sha(base);
    const std::string text = readAll(base);
    std::vector<std::string> lines;
    {
        std::istringstream ls(text);
        std::string l;
        while (std::getline(ls, l)) lines.push_back(l);
    }
    auto join = [](const std::vector<std::string>& v) {
        std::string s;
        for (const auto& l : v) s += l + "\n";
        return s;
    };
    std::string byte = text;
    byte[byte.find("brief_core_05") + 6] = 'X';
    std::vector<std::string> swapped = lines;
    std::swap(swapped[3], swapped[4]);
    std::vector<std::string> removed = lines;
    removed.erase(removed.begin() + 10);
    const std::pair<const char*, std::string> tampers[] = {{"byte", byte}, {"swap", join(swapped)}, {"remove", join(removed)}};
    for (const auto& [name, body] : tampers) {
        const fs::path f = work / "tamper" / (std::string(name) + ".txt");
        writeAll(f, body);
        const fs::path rec = work / "tamper" / (std::string("rec-") + name);
        const Run r = runCmd(f, sealed, fixtures / "params.json", rec, {"--cell-command", stub});
        check(refused(r, "ne6.sealed_order_changed") && r.err.find("sealed order changed") != std::string::npos,
              std::string("tamper ") + name + ": " + r.err);
        check(!fs::exists(rec), std::string("tamper ") + name + " created the record folder");
        const Run c = ne6({"check-order", "--order", f.string(), "--sealed-sha256", sealed});
        check(refused(c, "ne6.sealed_order_changed"), std::string("check-order tamper ") + name);
    }
    {  // a resealed file with a pair_no gap names the line
        const fs::path f = fixtures / "order-gap.txt";
        const Run r = ne6({"check-order", "--order", f.string(), "--sealed-sha256", sha(f)});
        check(refused(r, "ne6.order_invalid") && r.err.find("line 4") != std::string::npos, "gap: " + r.err);
    }
    const fs::path core = fixtures / "order-core.txt";
    {  // dry run: plan and pairs in file order, blocks of 10
        const Run r = runCmd(core, sha(core), fixtures / "params.json", work / "dry", {"--dry-run"});
        check(r.exit == 0 && r.out.rfind("plan stream=core pairs=25 blocks=3 pairs_per_block=10 short_count=5 next_pair=1\n", 0) == 0,
              "dry run head: " + r.out + r.err);
        check(r.out.find("block core-1 kind=core amount_micros=5000000 pairs=1-10\npair 1 brief_core_01 AB\n") != std::string::npos,
              "dry run block 1");
        check(r.out.find("block core-3 kind=core amount_micros=5000000 pairs=21-25\n") != std::string::npos, "dry run block 3");
        check(!fs::exists(work / "dry"), "dry run created the record folder");
    }
    {  // short order: reports short_count, invents no pair
        const fs::path f = fixtures / "order-core-short.txt";
        const Run r = runCmd(f, sha(f), fixtures / "params.json", work / "short", {"--dry-run"});
        check(r.exit == 0 && r.out.rfind("plan stream=core pairs=7 blocks=1 pairs_per_block=10 short_count=3", 0) == 0 &&
                  r.out.find("pair 8 ") == std::string::npos,
              "short order: " + r.out + r.err);
    }
    {  // resume continues at the next unstarted pair of the same order
        const fs::path rec = work / "resume";
        writeAll(rec / "run.json", "{\"schema\": \"mg.ne6_run/1\", \"order_sha256\": \"" + sha(core) +
                                       "\", \"stream\": \"core\", \"next_pair\": 12, \"blocks\": {}}\n");
        const Run r = runCmd(core, sha(core), fixtures / "params.json", rec, {"--dry-run", "--resume"});
        check(r.exit == 0 && r.out.find("next_pair=12\n") != std::string::npos && r.out.find("pair 11 ") == std::string::npos &&
                  r.out.find("pair 12 brief_core_12 BA\n") != std::string::npos,
              "resume: " + r.out + r.err);
        const fs::path other = fixtures / "order-core-short.txt";
        const Run o = runCmd(other, sha(other), fixtures / "params.json", rec, {"--dry-run", "--resume"});
        check(refused(o, "ne6.sealed_order_changed"), "resume with another order: " + o.err);
    }
}

fs::path journalRun(const std::string& name, std::int64_t potCap, std::int64_t headroom);
std::int64_t maxReservedDuringReplay(const fs::path& journal, int& reserves, int& releases);

void caseBlockKinds() {
    struct Kind {
        const char* file;
        const char* block;
    };
    // U = 250000, U_dev = 50000, s = 8, V = 400000 (fixtures/params.json): 20U, 20U, 16U, 2sU_dev, V.
    for (const Kind& k : {Kind{"order-core.txt", "block core-1 kind=core amount_micros=5000000 "},
                          Kind{"order-extension.txt", "block extension-1 kind=extension amount_micros=5000000 "},
                          Kind{"order-pilot.txt", "block pilot-1 kind=pilot amount_micros=4000000 "},
                          Kind{"order-dev.txt", "block dev-1 kind=dev amount_micros=800000 "},
                          Kind{"order-verification.txt", "block verification-1 kind=verification amount_micros=400000 pairs=none"}}) {
        const fs::path f = fixtures / k.file;
        const Run r = runCmd(f, sha(f), fixtures / "params.json", work / "kinds", {"--dry-run"});
        check(r.exit == 0 && r.out.find(k.block) != std::string::npos, std::string("amount ") + k.file + ": " + r.out + r.err);
        // Without the MG-1079 block-reservation surface no block starts and nothing is created.
        const fs::path rec = work / (std::string("kinds-run-") + k.file);
        const Run n = runCmd(f, sha(f), fixtures / "params.json", rec, {"--cell-command", stub});
        check(refused(n, "ne6.journal_unavailable") && !fs::exists(rec), std::string("no journal ") + k.file + ": " + n.err);
    }
    // MG-1150 T017 on the applied MG-1079 journal: a pot of exactly mU starts the kind's first block, one micro-USD short
    // is refused before any cell; the invariant holds and nothing stays reserved after the run.
    struct Amount {
        const char* file;
        std::int64_t mU;
    };
    for (const Amount& k : {Amount{"order-core.txt", 5000000}, Amount{"order-extension.txt", 5000000}, Amount{"order-pilot.txt", 4000000},
                            Amount{"order-dev.txt", 800000}, Amount{"order-verification.txt", 400000}}) {
        const fs::path f = fixtures / k.file;
        const std::string tag = std::string(k.file).substr(6, std::string(k.file).size() - 10);
        {
            const fs::path dir = journalRun("kinds-short-" + tag, k.mU - 1, 100000000);
            const Run r = runCmd(f, sha(f), dir / "params.json", dir / "rec", {"--cell-command", stub});
            check(r.exit == 7 && r.err.find("journal_code=journal.over_pot") != std::string::npos && !fs::exists(dir / "rec" / "cells"),
                  std::string("one micro-USD short refused ") + k.file + ": " + r.err);
        }
        const fs::path dir = journalRun("kinds-exact-" + tag, k.mU, 100000000);
        const Run r = runCmd(f, sha(f), dir / "params.json", dir / "rec", {"--cell-command", stub});
        int reserves = 0, releases = 0;
        const auto peak = maxReservedDuringReplay(dir / "journal.jsonl", reserves, releases);
        auto jo = mg::ai::BudgetJournal::open(dir / "journal.jsonl");
        auto ro = jo ? jo.value().readOut() : mg::Result<mg::ai::JournalReadOut>::fail("x", "x");
        check(r.exit == 0 && peak == k.mU && reserves == releases && ro.ok() && ro.value().pots["study"].reserved == 0 &&
                  ro.value().pots["study"].holds && ro.value().global.holds,
              std::string("exact mU starts and releases ") + k.file + ": " + r.err);
    }
}

void caseCellWorkspace() {
    const fs::path rec = work / "rec";
    mgevidence::ne6::CellSpec a;
    a.record = rec;
    a.cellId = "core-1-p1-A";
    a.blockId = "core-1";
    a.pairNo = 1;
    a.arm = "A";
    a.inputs = {fixtures / "order-core.txt"};
    a.program = stub;
    const auto r1 = mgevidence::ne6::runCell(a);
    const fs::path oldWs = rec / "cells" / a.cellId / "ws";
    check(r1.workspace == oldWs.generic_string(), "cell 1 workspace path logged");
    check(r1.emptyListingSha256 == mg::sha256Hex(std::string()), "cell 1 empty listing hash");
    check(r1.reads.size() == 1 && r1.reads[0].path == "order-core.txt" && r1.reads[0].sha256 == sha(fixtures / "order-core.txt"),
          "cell 1 staged input with sha256 in reads");
    check(r1.status == "closed" && fs::exists(rec / "closed" / a.cellId / "candidate.mid") && !fs::exists(oldWs),
          "cell 1 closed and moved under closed/");
    check(fs::exists(rec / "closed" / a.cellId / ".cache"), "cell 1 cache folder inside the workspace");
    const std::string candidateSha = sha(rec / "closed" / a.cellId / "candidate.mid");
    // Planted prior-cell candidate: cell 2 tries cell 1's old candidate path.
    mgevidence::ne6::CellSpec b = a;
    b.cellId = "core-1-p1-B";
    b.arm = "B";
    b.inputs.clear();
    b.args = {"--try-read", (oldWs / "candidate.mid").string()};
    const auto r2 = mgevidence::ne6::runCell(b);
    bool seen = false;
    for (const auto& rd : r2.reads) seen = seen || rd.sha256 == candidateSha;
    check(!seen && r2.reads.empty(), "prior-cell candidate absent from the next cell's reads");
    // Non-empty and uncreatable workspaces are refused before any request.
    writeAll(rec / "cells" / "core-1-p2-A" / "ws" / "left.txt", "x");
    mgevidence::ne6::CellSpec c = a;
    c.cellId = "core-1-p2-A";
    c.inputs.clear();
    try {
        mgevidence::ne6::runCell(c);
        check(false, "non-empty workspace not refused");
    } catch (const Refusal& e) {
        check(e.code == "ne6.workspace_not_empty", "non-empty workspace code " + e.code);
    }
    check(!fs::exists(rec / "cells" / "core-1-p2-A" / "ws" / "candidate.mid"), "refused cell's child ran");
    writeAll(rec / "cells" / "core-1-p2-B", "a file where the cell folder should be");
    mgevidence::ne6::CellSpec d = c;
    d.cellId = "core-1-p2-B";
    try {
        mgevidence::ne6::runCell(d);
        check(false, "uncreatable workspace not refused");
    } catch (const Refusal& e) {
        check(e.code == "ne6.workspace_create_failed", "uncreatable workspace code " + e.code);
    }
    // Cell log: four lines, fields per data-model.md only (no Q, key or secret field), spy 0.
    const std::set<std::string> allowed = {"schema", "cell_id", "block_id", "pair_no", "arm", "workspace",
                                           "empty_listing_sha256", "reads", "adapter", "spy_sends", "status", "code",
                                           "closed_to", "started_utc", "ended_utc", "child_pid",
                                           "child_start_time"};
    std::istringstream ls(readAll(rec / "cells.jsonl"));
    std::string line;
    int n = 0;
    std::vector<std::string> statuses;
    while (std::getline(ls, line)) {
        ++n;
        auto doc = mg::Json::parseStrict(line);
        check(doc.ok() && doc.value().isObject(), "cells.jsonl line parses");
        if (!doc.ok()) continue;
        for (const auto& [k, v] : doc.value().asObject()) {
            (void)v;
            check(allowed.count(k) == 1, "unexpected cell log field " + k);
        }
        check(doc.value()["schema"].asString() == "mg.ne6_cell/1" && doc.value()["spy_sends"].asInt(-1) == 0 &&
                  doc.value()["adapter"].asString() == "mock",
              "cell log schema, adapter mock, spy 0");
        statuses.push_back(doc.value()["status"].asString() + ":" + doc.value()["code"].asString());
    }
    check(n == 4, "cells.jsonl has 4 lines, got " + std::to_string(n));
    check(statuses == std::vector<std::string>{"closed:", "closed:", "refused:ne6.workspace_not_empty",
                                               "refused:ne6.workspace_create_failed"},
          "cell statuses");
    // T027: the count comes from the route's transport spy in the cell's result.json, not from the child's stdout (the
    // stub prints "spy_sends 0" in every case). A planted count of 3 is logged as 3; without a spy record the cell is
    // logged with -1 and a code, never as 0; a staged result.json could stand in for the record, so it is refused.
    const fs::path spyRec = work / "spy";
    mgevidence::ne6::CellSpec s = a;
    s.record = spyRec;
    s.inputs.clear();
    s.cellId = "core-1-p3-A";
    s.args = {"--plant-attempts", "3"};
    const auto planted = mgevidence::ne6::runCell(s);
    check(planted.spySends == 3 && planted.code.empty(), "planted transport attempts read from result.json");
    s.cellId = "core-1-p3-B";
    s.args = {"--no-spy", "yes"};
    const auto noSpy = mgevidence::ne6::runCell(s);
    check(noSpy.spySends == -1 && noSpy.code == "ne6.cell_spy_missing", "missing spy record is not 0 sends: " + noSpy.code);
    writeAll(work / "staged" / "result.json", "{}");
    s.cellId = "core-1-p4-A";
    s.args.clear();
    s.inputs = {work / "staged" / "result.json"};
    try {
        mgevidence::ne6::runCell(s);
        check(false, "staged result.json not refused");
    } catch (const Refusal& e) {
        check(e.code == "ne6.workspace_create_failed", "staged result.json code " + e.code);
    }
}

void caseGuards() {
    const fs::path core = fixtures / "order-core.txt";
    const std::string sealed = sha(core);
    const fs::path params = fixtures / "params.json";
    const std::vector<std::string> cell = {"--cell-command", stub};
    {
        const Run r = runCmd(core, sealed, params, work / "g1", cell, "claude");
        check(refused(r, "ne6.real_send_blocked") && !fs::exists(work / "g1"), "non-mock adapter: " + r.err);
    }
    {  // the quiet-window marker; the adapter check still comes first
        writeAll(work / "quiet-window", "");
        auto run = [&](const std::string& adapter) {
            std::vector<std::string> a = {"run", "--order", core.string(), "--sealed-sha256", sealed, "--params",
                                          params.string(), "--record", (work / "g2").string(), "--adapter", adapter,
                                          "--quiet-flag", (work / "quiet-window").string(), "--protected-roots",
                                          (work / "roots.txt").string(), "--cell-command", stub};
            return ne6(a);
        };
        guardArgs();
        check(refused(run("mock"), "ne6.quiet_window") && !fs::exists(work / "g2"), "quiet window");
        check(refused(run("claude"), "ne6.real_send_blocked"), "adapter checked before the quiet window");
    }
    {  // protected roots: record, order, params and journal path
        const fs::path prot = work / "protected";
        fs::create_directories(prot);
        auto run = [&](const fs::path& order, const fs::path& par, const fs::path& rec) {
            writeAll(work / "roots-p.txt", prot.string() + "\n");
            std::vector<std::string> a = {"run", "--order", order.string(), "--sealed-sha256", sealed, "--params",
                                          par.string(), "--record", rec.string(), "--adapter", "mock",
                                          "--quiet-flag", (work / "no-quiet-window").string(), "--protected-roots",
                                          (work / "roots-p.txt").string(), "--cell-command", stub};
            return ne6(a);
        };
        check(refused(run(core, params, prot / "rec"), "ne6.protected_path") && !fs::exists(prot / "rec"), "protected record");
        const fs::path po = copyFixture("order-core.txt", prot);
        check(refused(run(po, params, work / "g3"), "ne6.protected_path"), "protected order");
        const fs::path pp = copyFixture("params.json", prot);
        check(refused(run(core, pp, work / "g3"), "ne6.protected_path"), "protected params");
        std::string pj = readAll(params);
        const std::string jp = (prot / "journal.jsonl").generic_string();
        pj.replace(pj.find("\"journal.jsonl\""), 15, "\"" + jp + "\"");
        writeAll(work / "params-protected-journal.json", pj);
        check(refused(run(core, work / "params-protected-journal.json", work / "g3"), "ne6.protected_path"),
              "protected journal path");
        check(!fs::exists(work / "g3"), "protected-path refusal created the record");
    }
    {
        const Run r = runCmd(core, sealed, fixtures / "params-overflow.json", work / "g4", cell);
        check(refused(r, "ne6.amount_overflow") && !fs::exists(work / "g4"), "amount overflow: " + r.err);
        const Run u = runCmd(core, sealed, fixtures / "params-unknown.json", work / "g4", cell);
        check(refused(u, "ne6.params_invalid") && !fs::exists(work / "g4"), "unknown params field: " + u.err);
    }
    {  // usage errors exit 2
        const Run r = ne6({"run", "--order", core.string()});
        check(r.exit == 2 && r.err.rfind("error ne6.usage: ", 0) == 0, "usage: " + r.err);
    }
    // Log scan: nothing any refusal wrote holds a key, secret or Q field (no record folder exists at all).
    for (fs::recursive_directory_iterator it(work), end; it != end; ++it) {
        if (!it->is_regular_file() || it->path().extension() != ".jsonl") continue;
        const std::string t = readAll(it->path());
        for (const char* bad : {"key", "secret", "token", "\"q", "\"Q"})
            check(t.find(bad) == std::string::npos, "record " + it->path().generic_string() + " holds " + bad);
    }
}

// MG-1150 T016/T017/T020 with the applied MG-1079 journal (amendment 003): a block start reserves the block's mU under
// the journal lock and the remainder is released at block end; a refusal stops the run with the journal's code before
// any cell; two drivers racing on one journal never hold more than the pot together (5 repetitions).
fs::path journalRun(const std::string& name, std::int64_t potCap, std::int64_t headroom) {
    const fs::path dir = work / name;
    std::error_code ec;
    fs::remove_all(dir, ec);
    fs::create_directories(dir);
    std::string pj = readAll(fixtures / "params.json");
    pj.replace(pj.find("100000000"), 9, std::to_string(headroom));
    writeAll(dir / "params.json", pj);
    mg::ai::JournalHeader h;
    h.globalCapMicros = potCap;
    h.pots["study"] = potCap;
    auto j = mg::ai::BudgetJournal::create(dir / "journal.jsonl", h);
    check(j.ok(), "journal created for " + name);
    return dir;
}

std::int64_t maxReservedDuringReplay(const fs::path& journal, int& reserves, int& releases) {
    std::istringstream in(readAll(journal));
    std::string line;
    std::int64_t r = 0, peak = 0;
    reserves = releases = 0;
    std::getline(in, line);  // header
    while (std::getline(in, line)) {
        auto j = mg::Json::parse(line);
        if (!j) continue;
        const std::string ev = j.value()["event"].asString();
        if (ev == "reserve") {
            r += j.value()["amount_micros"].asInt();
            ++reserves;
        }
        if (ev == "release") {
            r -= j.value()["amount_micros"].asInt();
            ++releases;
        }
        peak = std::max(peak, r);
    }
    return peak;
}

void blockStartAndRefusals() {
    const fs::path pilot = fixtures / "order-pilot.txt";
    {  // block start and release (pilot 16U = 4000000)
        const fs::path dir = journalRun("j-ok", 4000000, 100000000);
        const Run r = runCmd(pilot, sha(pilot), dir / "params.json", dir / "rec", {"--cell-command", stub});
        check(r.exit == 0, "pilot block with the journal: " + r.err);
        int reserves = 0, releases = 0;
        const auto peak = maxReservedDuringReplay(dir / "journal.jsonl", reserves, releases);
        const std::string jt = readAll(dir / "journal.jsonl");
        check(reserves == 1 && releases == 1 && peak == 4000000 && jt.find("\"block_kind\":\"pilot\"") != std::string::npos,
              "one pilot block of 16U reserved and released");
        auto jo = mg::ai::BudgetJournal::open(dir / "journal.jsonl");
        auto ro = jo ? jo.value().readOut() : mg::Result<mg::ai::JournalReadOut>::fail("x", "x");
        check(ro.ok() && ro.value().pots["study"].reserved == 0 && ro.value().global.holds, "nothing left reserved");
    }
    for (const auto& [name, cap, headroom, code] :
         {std::tuple<const char*, std::int64_t, std::int64_t, const char*>{"j-pot", 3999999, 100000000, "journal.over_pot"},
          std::tuple<const char*, std::int64_t, std::int64_t, const char*>{"j-head", 4000000, 3999999, "journal.headroom"}}) {
        const fs::path dir = journalRun(name, cap, headroom);
        const Run r = runCmd(pilot, sha(pilot), dir / "params.json", dir / "rec", {"--cell-command", stub});
        check(r.exit == 7 && r.err.find("error ne6.block_refused: journal_code=" + std::string(code)) != std::string::npos &&
                  !fs::exists(dir / "rec" / "cells"),
              std::string("refused block ") + name + ": " + r.err);
    }
}

void caseReserveLast2u() {
    check(raceFirst >= 0 && raceCount > 0, "the part runs at least one race");
    if (raceFirst == 0) blockStartAndRefusals();
    const fs::path pilot = fixtures / "order-pilot.txt";
    // MG-1150 T016/T008: 20 repetitions over all parts; each also refuses a tampered copy of the order before any cell and reads the
    // journal invariant kappa(S + H) + R <= Cap per pot and globally after the race. The race uses the pilot order (one
    // 16U block) so 20 repetitions stay inside the CTest timeout; each kind's exact amount is in block_kinds.
    int clean = 0, invariantOk = 0, tamperOk = 0, plantedOk = 0;
    for (int i = raceFirst; i < raceFirst + raceCount; ++i) {
        const fs::path dir = journalRun("j-race-" + std::to_string(i), 4000000, 100000000);
        Run a, b;
        std::thread ta([&] { a = runCmd(pilot, sha(pilot), dir / "params.json", dir / "rec-a", {"--cell-command", stub, "--sleep-ms", "20"}); });
        std::thread tb([&] { b = runCmd(pilot, sha(pilot), dir / "params.json", dir / "rec-b", {"--cell-command", stub, "--sleep-ms", "20"}); });
        ta.join();
        tb.join();
        int reserves = 0, releases = 0;
        const auto peak = maxReservedDuringReplay(dir / "journal.jsonl", reserves, releases);
        const bool oneRefused = (a.exit == 7) != (b.exit == 7);
        // The losing driver is refused by the journal (over_pot) or, since MG-1151, by journal.lock (one driver per
        // journal); either way the pot is never exceeded and nothing is sent.
        auto lost = [](const Run& r) {
            return r.err.find("journal_code=journal.over_pot") != std::string::npos || r.err.rfind("error ne6.lock_held: ", 0) == 0;
        };
        const bool okRuns = (a.exit == 0 || lost(a)) && (b.exit == 0 || lost(b));
        if (peak <= 4000000 && okRuns && reserves >= 1 && (oneRefused || reserves == 2)) ++clean;
        else std::cout << "  race " << i << ": peak " << peak << " exits " << a.exit << "/" << b.exit << " " << a.err << b.err << std::endl;
        auto jo = mg::ai::BudgetJournal::open(dir / "journal.jsonl");
        if (jo) {
            auto ro = jo.value().readOut();
            if (ro && ro.value().pots["study"].holds && ro.value().global.holds && ro.value().pots["study"].reserved == 0) ++invariantOk;
        }
        std::string body = readAll(pilot);
        body[body.size() / 2] = body[body.size() / 2] == 'a' ? 'b' : 'a';
        writeAll(dir / "tampered.txt", body);
        const Run t = runCmd(dir / "tampered.txt", sha(pilot), dir / "params.json", dir / "rec-t", {"--cell-command", stub});
        if (refused(t, "ne6.sealed_order_changed") && !fs::exists(dir / "rec-t" / "cells")) ++tamperOk;
        // MG-1150 T013: a planted prior-cell candidate is absent from the next cell's reads.
        mgevidence::ne6::CellSpec c1;
        c1.record = dir / "planted";
        c1.cellId = "pilot-1-p1-A";
        c1.blockId = "pilot-1";
        c1.pairNo = 1;
        c1.arm = "A";
        c1.program = stub;
        const auto r1 = mgevidence::ne6::runCell(c1);
        const std::string candSha = sha(dir / "planted" / "closed" / c1.cellId / "candidate.mid");
        mgevidence::ne6::CellSpec c2 = c1;
        c2.cellId = "pilot-1-p1-B";
        c2.arm = "B";
        c2.args = {"--try-read", (dir / "planted" / "cells" / c1.cellId / "ws" / "candidate.mid").string()};
        const auto r2 = mgevidence::ne6::runCell(c2);
        bool seen = false;
        for (const auto& rd : r2.reads) seen = seen || rd.sha256 == candSha;
        if (r1.status == "closed" && !seen && r2.reads.empty()) ++plantedOk;
    }
    const std::string of = " of " + std::to_string(raceCount) + ")";
    check(plantedOk == raceCount, "planted prior-cell candidate absent in every repetition (" + std::to_string(plantedOk) + of);
    check(clean == raceCount, "two drivers never hold more than the pot together (" + std::to_string(clean) + of);
    check(invariantOk == raceCount, "journal invariant holds per pot and globally after every race (" + std::to_string(invariantOk) + of);
    check(tamperOk == raceCount, "tampered order refused before any cell in every repetition (" + std::to_string(tamperOk) + of);
}

void caseNoSecondJournal() {
    const fs::path dir = repo / "tools" / "evidence" / "ne6";
    // MG-1079 amendment 003: the applied journal header is the only allowed budget include (MG-1150 T026).
    const std::set<std::string> allowedIncludes = {"\"ne6.h\"", "\"../cli.h\"", "\"../commands.h\"",
                                                   "\"midigenesis/ai/budget_journal.h\"",
                                                   "\"midigenesis/core/json.h\"", "\"midigenesis/core/platform.h\"",
                                                   "\"midigenesis/core/project.h\""};
    int files = 0;
    for (const auto& e : fs::directory_iterator(dir)) {
        const std::string name = e.path().filename().string();
        ++files;
        const std::string text = readAll(e.path());
        std::istringstream ls(text);
        std::string line;
        while (std::getline(ls, line)) {
            if (!line.empty() && line.back() == '\r') line.pop_back();  // CRLF checkouts (core.autocrlf)
            if (line.rfind("#include ", 0) != 0) continue;
            const std::string inc = line.substr(9);
            check(inc[0] == '<' || allowedIncludes.count(inc) == 1, name + " includes " + inc + " (not allowlisted)");
        }
        // Files are written only by the record and workspace helpers.
        if (name != "workspace.cpp" && name != "driver.cpp")
            check(text.find("ofstream") == std::string::npos && text.find("fopen") == std::string::npos,
                  name + " writes files outside the record and workspace helpers");
        for (const char* total : {"running_total", "runningTotal", "spent_micros", "spentMicros", "total_micros",
                                  "totalMicros", "remaining_micros", "remainingMicros", "socket", "curl"})
            check(text.find(total) == std::string::npos, name + " holds " + total);
    }
    check(files >= 6, "tools/evidence/ne6 has its sources");
}

// MG-1151 ne6.kill_restart_hold (contracts/ne6-restart.md); the journal cases 1-5, 9-11 and 16 are in
// caseRestartJournal. The cases without the journal: 6 (decoy
// survives the driver stop; recorded child gone; PID lines in the PID file, cell log and operator log), 7 (reused PID
// untouched), 8 (PID file missing: ne6.halt.unknown_children, exit 7), 12 (scan of the operator output with Q fields
// in a sealed record beside it: 0 hits), 13 (planted Q line: rc 5 naming file and line), 14 (status.json keys), 15
// (q-fields.txt pin).
const char* kQFieldsSha256 = "5e1ce2fe5da261e871cf6b54e49b6924a2fb3a6548e6ae0735ebae9f8c7b5d95";

struct Started {
    std::atomic<long long> pid{0};
    std::string start;
};

// MG-1151 contract cases 1-5, 9, 10, 11 and 16 on the applied MG-1079 journal (amendment 003). The stub books one mock
// request per cell inside the block (--book-micros) and ends itself at the kill point; nothing is ever sent.
std::string openHolds(const fs::path& journal) {
    // canonical JSON of the dispatched, unsettled requests (id -> held amount), from a full replay of the journal
    std::istringstream in(readAll(journal));
    std::string line;
    std::map<std::string, std::int64_t> held;
    std::getline(in, line);
    while (std::getline(in, line)) {
        auto j = mg::Json::parse(line);
        if (!j || !j.value().isObject()) continue;
        const std::string ev = j.value()["event"].asString(), id = j.value()["id"].asString();
        if (ev == "dispatch") held[id] = j.value()["amount_micros"].asInt();
        if (ev == "settle" && j.value()["outcome"].asString() != "uncertain") held.erase(id);
    }
    mg::Json o = mg::Json::object();
    for (const auto& [id, a] : held) o[id] = a;
    return o.dump();
}

void caseRestartJournal() {
    const fs::path pilot = fixtures / "order-pilot.txt";
    const std::vector<std::string> book = {"--cell-command", stub, "--book-micros", "1000"};
    auto with = [](std::vector<std::string> a, std::initializer_list<std::string> more) {
        a.insert(a.begin(), more);
        return a;
    };
    struct Point {
        const char* name;
        bool held;
    };
    // Cases 1-4: child killed at each point; the restart keeps every hold byte-equal and sends nothing.
    for (const Point& pt : {Point{"before_reserve", false}, Point{"after_reserve", true}, Point{"after_dispatch", true},
                            Point{"after_settle", false}}) {
        const fs::path dir = journalRun(std::string("kr-") + pt.name, 4000000, 100000000);
        const Run first = runCmd(pilot, sha(pilot), dir / "params.json", dir / "rec", with(book, {"--test-kill-at", std::string("child:") + pt.name}));
        const std::string before = openHolds(dir / "journal.jsonl");
        const std::string runBefore = readAll(dir / "rec" / "run.json");
        const Run again = runCmd(pilot, sha(pilot), dir / "params.json", dir / "rec", with(book, {"--resume"}));
        const std::string after = openHolds(dir / "journal.jsonl");
        const std::string op = readAll(dir / "rec" / "operator" / "operator.log");
        const bool heldStop = op.find("cell=pilot-1-p1-") != std::string::npos && op.find("stopped: held request") != std::string::npos;
        check(first.exit == 0 && again.exit == 0 && before == after && (before != "{}") == pt.held && heldStop == pt.held &&
                  readAll(dir / "rec" / "run.json").find("\"next_pair\": 9") != std::string::npos && runBefore.find("\"next_pair\": 9") != std::string::npos,
              std::string("case child:") + pt.name + " holds " + before + " -> " + after + " " + first.err + again.err);
        // every started child has its PID file line
        int pidLines = 0;
        std::istringstream pl(readAll(dir / "rec" / "operator" / "pids.jsonl"));
        std::string l;
        while (std::getline(pl, l)) pidLines += l.find("\"role\":\"cell_child\"") != std::string::npos;
        check(pidLines >= 15, std::string("PID lines for started children, ") + pt.name + ": " + std::to_string(pidLines));
    }
    // Case 5: driver killed while holding journal.lock; the restart logs lock_holder_dead before journal_replayed before
    // any block line, then runs.
    {
        const fs::path dir = journalRun("kr-driver-lock", 4000000, 100000000);
        const Run first = runCmd(pilot, sha(pilot), dir / "params.json", dir / "rec", with(book, {"--test-kill-at", "driver:holding_lock"}));
        check(first.exit == 9 && fs::exists(dir / "journal.lock"), "driver killed holding the lock: " + std::to_string(first.exit));
        const std::string before = openHolds(dir / "journal.jsonl");
        const Run again = runCmd(pilot, sha(pilot), dir / "params.json", dir / "rec", book);
        const std::string op = readAll(dir / "rec" / "operator" / "operator.log");
        const auto dead = op.find("lock_holder_dead pid="), replayed = op.find("journal_replayed entries="), started = op.find("block started");
        check(again.exit == 0 && dead != std::string::npos && replayed != std::string::npos && started != std::string::npos &&
                  dead < replayed && replayed < started && before == "{}" && !fs::exists(dir / "journal.lock"),
              "case 5 lock takeover order: " + again.err);
        // Case 9: a second restart changes no journal byte.
        const std::string bytes = readAll(dir / "journal.jsonl");
        const Run third = runCmd(pilot, sha(pilot), dir / "params.json", dir / "rec", with(book, {"--resume"}));
        check(third.exit == 0 && readAll(dir / "journal.jsonl") == bytes, "case 9 second restart changes no journal byte: " + third.err);
    }
    // Case 10: corrupt journal before a restart after a dead holder: study-level halt, exit 5, nothing sent.
    {
        const fs::path dir = journalRun("kr-corrupt", 4000000, 100000000);
        runCmd(pilot, sha(pilot), dir / "params.json", dir / "rec", with(book, {"--test-kill-at", "driver:holding_lock"}));
        {
            std::ofstream out(dir / "journal.jsonl", std::ios::binary | std::ios::app);
            out << "{not json\n";
        }
        const Run r = runCmd(pilot, sha(pilot), dir / "params.json", dir / "rec", book);
        check(r.exit == 5 && r.err.rfind("error ne6.halt.journal_replay: ", 0) == 0 && !fs::exists(dir / "rec" / "cells"),
              "case 10 corrupt journal: " + std::to_string(r.exit) + " " + r.err);
    }
    // Case 11: a workspace left by a kill during creation: no journal change, the same cell restarts in a new workspace.
    {
        const fs::path dir = journalRun("kr-ws", 4000000, 100000000);
        writeAll(dir / "rec" / "cells" / "pilot-1-p1-A" / "ws" / "partial.txt", "left by a kill");
        const Run first = runCmd(pilot, sha(pilot), dir / "params.json", dir / "rec", book);
        check(first.exit == 0 && fs::exists(dir / "rec" / "cells" / "pilot-1-p1-A" / "abandoned-1" / "partial.txt") &&
                  fs::exists(dir / "rec" / "closed" / "pilot-1-p1-A" / "candidate.mid") &&
                  !fs::exists(dir / "rec" / "closed" / "pilot-1-p1-A" / "partial.txt"),
              "case 11 new empty workspace for the same cell: " + first.err);
    }
    // Case 16: the recorded lock holder is a live process: ne6.lock_held, exit 7, lock file unchanged, nothing sent.
    {
        const fs::path dir = journalRun("kr-live", 4000000, 100000000);
        Started live;
        std::thread holder([&live] {
            mg::platform::BoundedOptions opt;
            opt.timeoutSeconds = 60;
            opt.onStarted = [&live](long long pid, const std::string& start) {
                live.start = start;
                live.pid = pid;
            };
            mg::platform::runBounded(stub, {"--sleep-ms", "5000", "--cell-id", "holder"}, opt);
        });
        for (int i = 0; i < 1000 && live.pid == 0; ++i) std::this_thread::sleep_for(std::chrono::milliseconds(10));
        mg::Json lk = mg::Json::object();
        lk["pid"] = static_cast<std::int64_t>(live.pid.load());
        lk["start_time"] = live.start;
        lk["taken_utc"] = "2026-12-11T00:00:00Z";
        writeAll(dir / "journal.lock", lk.dump() + "\n");
        const std::string lockBytes = readAll(dir / "journal.lock");
        const std::string jBytes = readAll(dir / "journal.jsonl");
        const Run r = runCmd(pilot, sha(pilot), dir / "params.json", dir / "rec", book);
        check(r.exit == 7 && r.err.rfind("error ne6.lock_held: pid=" + std::to_string(live.pid.load()), 0) == 0 &&
                  readAll(dir / "journal.lock") == lockBytes && readAll(dir / "journal.jsonl") == jBytes && !fs::exists(dir / "rec" / "cells"),
              "case 16 live holder: " + r.err);
        holder.join();
    }
}

void caseKillRestartHold() {
    using namespace mg::platform;
    const fs::path rec = work / "rec";
    // A recorded cell child that stays alive, and a decoy of the same program started by the test.
    mgevidence::ne6::CellSpec spec;
    spec.record = rec;
    spec.cellId = "core-1-p1-A";
    spec.blockId = "core-1";
    spec.pairNo = 1;
    spec.arm = "A";
    spec.program = stub;
    spec.args = {"--sleep-ms", "60000"};
    spec.timeoutSeconds = 120;
    std::thread cell([&spec] {
        try {
            mgevidence::ne6::runCell(spec);
        } catch (const std::exception& e) {
            failures.push_back(std::string("cell run: ") + e.what());
        }
    });
    Started decoy;
    std::thread decoyThread([&decoy] {
        BoundedOptions opt;
        opt.timeoutSeconds = 120;
        opt.onStarted = [&decoy](long long pid, const std::string& start) {
            decoy.start = start;
            decoy.pid = pid;
        };
        runBounded(stub, {"--sleep-ms", "60000", "--cell-id", "decoy"}, opt);
    });
    for (int i = 0; i < 1000 && (decoy.pid == 0 || !fs::exists(rec / "operator" / "pids.jsonl")); ++i)
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    std::this_thread::sleep_for(std::chrono::milliseconds(200));
    auto pidLine = mg::Json::parseStrict(readAll(rec / "operator" / "pids.jsonl"));
    check(pidLine.ok() && pidLine.value()["pid"].asInt() > 0 && pidLine.value()["role"].asString() == "cell_child" &&
              pidLine.value()["cell_id"].asString() == spec.cellId,
          "PID file line written before the child works");
    const long long childPid = pidLine.ok() ? pidLine.value()["pid"].asInt() : 0;
    const Run stop = ne6({"stop", "--record", rec.string()});
    check(stop.exit == 0 && stop.out == "stopped pid=" + std::to_string(childPid) + "\n", "driver stop: " + stop.out + stop.err);
    cell.join();
    check(!processStartTime(childPid), "the recorded child is gone");
    check(decoy.pid > 0 && processStartTime(decoy.pid).has_value(), "the decoy of the same program is alive");
    {
        auto cellLine = mg::Json::parseStrict(readAll(rec / "cells.jsonl"));
        check(cellLine.ok() && cellLine.value()["child_pid"].asInt() == childPid &&
                  cellLine.value()["child_start_time"].asString() == pidLine.value()["start_time"].asString(),
              "cell log carries the child's PID and start time");
        const std::string log = readAll(rec / "operator" / "operator.log");
        check(log.find("message=child_started pid=" + std::to_string(childPid) + " start=") != std::string::npos,
              "operator log has the child_started line");
    }
    // 7: a PID file line with the decoy's PID and a wrong start time leaves the decoy untouched.
    const fs::path rec7 = work / "rec7";
    writeAll(rec7 / "operator" / "pids.jsonl", "{\"cell_id\": \"x\", \"pid\": " + std::to_string(decoy.pid) +
                                                   ", \"role\": \"cell_child\", \"start_time\": \"1\"}\n");
    const Run reused = ne6({"stop", "--record", rec7.string()});
    check(reused.exit == 0 && reused.out == "PID reused pid=" + std::to_string(decoy.pid) + "\n", "PID reused: " + reused.out);
    check(processStartTime(decoy.pid).has_value(), "PID reused: the process is untouched");
    check(stopRecordedProcess(decoy.pid, decoy.start) == StopOutcome::stopped, "the test stops its own decoy");
    decoyThread.join();
    // 8: no PID file.
    const Run unknown = ne6({"stop", "--record", (work / "rec8").string()});
    check(refused(unknown, "ne6.halt.unknown_children"), "missing PID file: " + unknown.err);
    // 15: the field list is the pinned one.
    const fs::path fields = repo / "tests" / "fixtures" / "ne6" / "q-fields.txt";
    check(sha(fields) == kQFieldsSha256, "q-fields.txt sha256 equals the pin");
    // 14: status.json holds exactly the operator record fields.
    {
        auto status = mg::Json::parseStrict(readAll(rec / "operator" / "status.json"));
        std::set<std::string> keys;
        if (status.ok() && status.value().isObject())
            for (const auto& [k, v] : status.value().asObject()) keys.insert(k), (void)v;
        check(keys == std::set<std::string>{"time_utc", "block", "cells_done", "cells_total", "pooled_cost_micro_usd",
                                            "stop_class", "message"},
              "status.json keys equal the operator record fields");
    }
    // 12: Q fields in a sealed record beside the operator folder are not operator output: 0 hits.
    writeAll(rec / "sealed" / "cell.json", "{\"Q3\": 1, \"q_count_gen\": 4}\n");
    writeAll(work / "console.txt", stop.out);
    const Run clean = ne6Scan({"--run", rec.string(), "--console", (work / "console.txt").string(), "--fields", fields.string()});
    check(clean.exit == 0 && clean.out.rfind("ne6-operator-scan: 0 hits in ", 0) == 0, "clean scan: " + clean.out + clean.err);
    // 13: a planted Q line copied into the operator folder.
    writeAll(rec / "operator" / "planted-q-operator.log", readAll(repo / "tests" / "fixtures" / "ne6" / "planted-q-operator.log"));
    const Run planted = ne6Scan({"--run", rec.string(), "--console", (work / "console.txt").string(), "--fields", fields.string()});
    check(planted.exit == 5 && planted.out.find("planted-q-operator.log:2: Q3\n") != std::string::npos &&
              planted.out.find("planted-q-operator.log:1:") == std::string::npos,
          "planted scan: " + planted.out + planted.err);
    const Run usage = ne6Scan({"--run", rec.string()});
    check(usage.exit == 2, "scan usage exit 2");
    const Run missing = ne6Scan({"--run", (work / "none").string(), "--console", (work / "console.txt").string(),
                                 "--fields", fields.string()});
    check(missing.exit == 7, "scan missing input exit 7");
    caseRestartJournal();  // cases 1-5, 9, 10, 11, 16 (applied MG-1079 journal)
}

// The quiet-window marker of the main checkout, or the MG_QUIET_WINDOW override: the case is skipped (exit 77, CTest
// SKIP_RETURN_CODE), never passed.
bool quietWindow() {
    if (const char* o = std::getenv("MG_QUIET_WINDOW")) return fs::exists(o);
    std::error_code ec;
    const auto marker = mgevidence::ne6::defaultQuietFlag(fs::current_path(ec));
    return marker && fs::exists(*marker, ec);
}

}  // namespace

int main(int argc, char** argv) {
    if (argc < 2) {
        std::cerr << "usage: ne6_test <case> --exe E --stub S --fixtures D --work W [--repo R]\n";
        return 2;
    }
    const std::string which = argv[1];
    for (int i = 2; i + 1 < argc; i += 2) {
        const std::string k = argv[i], v = argv[i + 1];
        if (k == "--exe") exe = v;
        else if (k == "--stub") stub = v;
        else if (k == "--fixtures") fixtures = v;
        else if (k == "--work") work = v;
        else if (k == "--repo") repo = v;
        else if (k == "--race-first") raceFirst = std::atoi(v.c_str());
        else if (k == "--race-count") raceCount = std::atoi(v.c_str());
    }
    try {
        std::error_code ec;
        fs::permissions(work, fs::perms::all, fs::perm_options::add, ec);
        for (fs::recursive_directory_iterator it(work, ec), end; !ec && it != end; it.increment(ec))
            fs::permissions(it->path(), fs::perms::owner_write, fs::perm_options::add, ec);
        fs::remove_all(work, ec);
        fs::create_directories(work);
        if (which == "order_resume") caseOrderResume();
        else if (which == "block_kinds") caseBlockKinds();
        else if (which == "cell_workspace") caseCellWorkspace();
        else if (which == "guards") caseGuards();
        else if (which == "no_second_journal") caseNoSecondJournal();
        else if (which == "reserve_last_2u") caseReserveLast2u();
        else if (which == "kill_restart_hold") {
            if (quietWindow()) {
                std::cout << "ne6_test kill_restart_hold: skipped (quiet window)\n";
                return 77;
            }
            caseKillRestartHold();
        }
        else {
            std::cerr << "unknown case " << which << "\n";
            return 2;
        }
    } catch (const std::exception& e) {
        failures.push_back(std::string("exception: ") + e.what());
    }
    for (const auto& f : failures) std::cout << "FAIL " << f << "\n";
    if (!failures.empty()) return 1;
    std::cout << "ne6_test " << which << ": OK\n";
    return 0;
}
