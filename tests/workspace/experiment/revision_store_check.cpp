// MG-3632 (F23): the revision store and private pointer. Sections (first argument):
//   recovery  crash before and after each durable boundary of a first and of a later selection; corrupt child
//             receipt; a verified commit that fails revalidation; retry of a verified transaction; the append-only
//             correction record of a restored historical result (MG-3628 FR-4, MG-3632 amendment 001)
//   lease     sibling workspaces racing from one parent (exactly one wins, 20 runs); stale promotion after a rollback
//             that returned the pointer to the same bytes; rollback with digest equality
//   osf       the O-S-F lineage: the final pair selected against O through S; the private step never moves the trusted
//             pointer or the 9A allowance; the 001 wrong source fails with the right MIDI
// Every section hashes the installed reference before and after. Synthetic, offline, Qt-free.
#include "mg_test_main.h"

#include <atomic>
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <string>
#include <thread>
#include <vector>

#include "midigenesis/core/platform.h"
#include "midigenesis/core/project.h"
#include "midigenesis/workspace/experiment_controller.h"
#include "midigenesis/workspace/experiment_io.h"
#include "midigenesis/workspace/revision_store.h"
#include "midigenesis/workspace/title_memory.h"

#define CHECK(x) do { if (!(x)) { std::printf("revision_store_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace {
namespace fs = std::filesystem;
using namespace mg;
using namespace mg::rev;

double now() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }

struct World {
    fs::path root;
    std::string O, S, F, A, B, C;  // revision ids
    exper::DigestPair pO, pF;
};

Revision make(RevisionStore& st, const std::string& kind, const std::string& parent, const std::string& tag) {
    Revision r;
    r.title = "001";
    r.kind = kind;
    r.parent = parent;
    r.pair.source = st.putArtifact("source of " + tag).value();
    r.pair.midi = st.putArtifact("midi of " + tag).value();
    r.receipts.push_back(sha256Hex("receipt " + tag));
    return st.addRevision(r).value();
}

World build(const fs::path& root, StoreOptions opt = {}) {
    std::error_code ec;
    fs::remove_all(root, ec);
    World w;
    w.root = root;
    RevisionStore st(root, opt);
    auto o = make(st, "original", "", "O");
    w.O = o.id;
    w.pO = o.pair;
    (void)st.setTrusted("001", w.O);
    w.S = make(st, "step", w.O, "S").id;
    auto f = make(st, "final", w.S, "F");
    w.F = f.id;
    w.pF = f.pair;
    w.A = make(st, "sibling", w.O, "A").id;
    w.B = make(st, "sibling", w.O, "B").id;
    w.C = make(st, "sibling", w.A, "C").id;
    return w;
}

std::string bytes(const fs::path& f) {
    auto r = platform::readLimited(f, 1u << 24);
    return r.ok() ? r.value() : "<missing>";
}

int recovery(const fs::path& base, const fs::path& installed) {
    const std::string before = exper::fileDigest(installed);
    const char* bounds[] = {"receipts", "journal", "swap", "readback", "verified"};
    const char* expectFirst[] = {"none", "aborted", "rolled_back", "rolled_back", "kept"};
    for (int i = 0; i < 5; ++i) {
        const std::string b = bounds[i];
        // First selection (no previous private pointer).
        {
            StoreOptions o;
            o.crashAt = [b](const std::string& x) { return x == b; };
            World w = build(base / ("first-" + b), o);
            RevisionStore st(w.root, o);
            CHECK(exper::takeLease(w.root, "001", "worker-A", now(), 3600).ok());
            const std::string trustedBefore = bytes(w.root / "trusted" / "001.json");
            auto r = st.promote({"001", w.A, w.O, "worker-A", 0});
            CHECK(!r.ok() && r.error().code == "revision.crash_injected");
            RevisionStore clean(w.root);
            auto rec = clean.recover("001");
            CHECK(rec.ok() && rec.value()["state"].asString() == expectFirst[i]);
            auto ptr = clean.pointer("001").value();
            if (b == "verified") {
                CHECK(ptr && ptr->revision == w.A && ptr->verified);
                auto again = clean.promote({"001", w.A, w.O, "worker-A", 0});
                CHECK(again.ok() && again.value()["already"].asBool());  // no second promotion
                CHECK(clean.pointer("001").value()->generation == 1);
            } else {
                // Never a sibling, never a half switch: no pointer, or the trusted original under a new generation.
                CHECK(!ptr || (ptr->revision == w.O && ptr->verified));
                const std::int64_t gen = ptr ? ptr->generation : 0;
                auto again = clean.promote({"001", w.A, w.O, "worker-A", gen});
                CHECK(again.ok() && !again.value()["already"].asBool());
            }
            CHECK(bytes(w.root / "trusted" / "001.json") == trustedBefore);
        }
        // A later selection: the last verified pair (A) is restored, or the new one kept once verified.
        {
            StoreOptions o;
            World w = build(base / ("later-" + b), o);
            RevisionStore st(w.root);
            CHECK(exper::takeLease(w.root, "001", "worker-A", now(), 3600).ok());
            CHECK(st.promote({"001", w.A, w.O, "worker-A", 0}).ok());
            o.crashAt = [b](const std::string& x) { return x == b; };
            RevisionStore crashing(w.root, o);
            CHECK(!crashing.promote({"001", w.C, w.A, "worker-A", 1}).ok());
            auto rec = st.recover("001");
            CHECK(rec.ok());
            auto ptr = st.pointer("001").value();
            CHECK(ptr && ptr->verified && ptr->available);
            if (b == "verified") CHECK(ptr->revision == w.C);
            else CHECK(ptr->revision == w.A);
        }
    }
    // A corrupt child receipt is refused and the pointer is unchanged.
    {
        World w = build(base / "corrupt");
        RevisionStore st(w.root);
        CHECK(exper::takeLease(w.root, "001", "worker-A", now(), 3600).ok());
        CHECK(st.promote({"001", w.A, w.O, "worker-A", 0}).ok());
        const fs::path f = w.root / "revisions" / (w.C + ".json");
        std::string text = bytes(f);
        const auto at = text.find("\"receipts\"");
        CHECK(at != std::string::npos);
        text[at + 1] = 'R';  // still valid JSON, no longer the recorded revision
        CHECK(platform::saveAtomic(f, text).ok());
        auto r = st.promote({"001", w.C, w.A, "worker-A", 1});
        CHECK(!r.ok() && r.error().code == "revision.digest");
        CHECK(st.pointer("001").value()->revision == w.A);
    }
    // A verified commit whose evidence fails revalidation: the prior pair is restored; with no verifiable pair at all
    // the pointer is reported unavailable.
    {
        World w = build(base / "revalidate");
        RevisionStore st(w.root);
        CHECK(exper::takeLease(w.root, "001", "worker-A", now(), 3600).ok());
        CHECK(st.promote({"001", w.A, w.O, "worker-A", 0}).ok());
        CHECK(st.promote({"001", w.C, w.A, "worker-A", 1}).ok());
        auto c = st.revision(w.C).value();
        CHECK(platform::saveAtomic(w.root / "artifacts" / c.pair.midi, "damaged").ok());
        auto rec = st.recover("001");
        CHECK(rec.ok() && rec.value()["state"].asString() == "revalidated_restored" && rec.value()["revision"].asString() == w.A);
        auto a = st.revision(w.A).value();
        CHECK(platform::saveAtomic(w.root / "artifacts" / a.pair.midi, "damaged").ok());
        // A's commit is the latest verified entry now; its evidence fails and its prior (O) still verifies.
        auto rec2 = st.recover("001");
        CHECK(rec2.ok() && rec2.value()["revision"].asString() == w.O);
        auto o = st.revision(w.O).value();
        CHECK(platform::saveAtomic(w.root / "artifacts" / o.pair.source, "damaged").ok());
        auto rec3 = st.recover("001");
        CHECK(!rec3.ok() && rec3.error().code == "revision.unavailable");
        CHECK(!st.pointer("001").value()->available);
        auto blocked = st.promote({"001", w.C, w.A, "worker-A", 5});
        CHECK(!blocked.ok() && blocked.error().code == "revision.unavailable");
    }
    // MG-3628 FR-4 (MG-3632 amendment 001): a restored historical result is an append-only correction. A replay adds
    // nothing, another result for the title is refused, invalid input is refused, and no line is ever rewritten. The
    // pointer, the trusted original and the journal keep their bytes.
    {
        World w = build(base / "correction");
        RevisionStore st(w.root);
        CHECK(exper::takeLease(w.root, "001", "worker-A", now(), 3600).ok());
        CHECK(st.promote({"001", w.A, w.O, "worker-A", 0}).ok());
        const fs::path log = w.root / "corrections" / "001.jsonl";
        const std::string ptr = bytes(w.root / "pointers" / "001.json"), tr = bytes(w.root / "trusted" / "001.json");
        const std::string jr = bytes(w.root / "journal" / "001.jsonl");
        const std::string verdict = sha256Hex("historical strict pass verdict of F");
        CHECK(st.corrections("001").value().empty());
        auto first = st.recordCorrection({"001", w.F, verdict, "missed strict pass restored from the archive"});
        CHECK(first.ok() && !first.value()["already"].asBool());
        const Json& e = first.value()["correction"];
        CHECK(e["schema"].asString() == "mg.revision.correction/1" && e["revision"].asString() == w.F);
        CHECK(e["pair"]["midi_sha256"].asString() == w.pF.midi && e["verdict_sha256"].asString() == verdict);
        const std::string once = bytes(log);
        auto replay = st.recordCorrection({"001", w.F, verdict, "a replay"});
        CHECK(replay.ok() && replay.value()["already"].asBool() && bytes(log) == once);
        auto other = st.recordCorrection({"001", w.C, verdict, "a second result"});
        CHECK(!other.ok() && other.error().code == "revision.correction_held" && bytes(log) == once);
        auto otherVerdict = st.recordCorrection({"001", w.F, sha256Hex("another verdict"), "same revision"});
        CHECK(!otherVerdict.ok() && otherVerdict.error().code == "revision.correction_held");
        CHECK(!st.recordCorrection({"001", w.F, verdict, ""}).ok());
        CHECK(st.recordCorrection({"001", w.F, "ABC", "bad digest"}).error().code == "revision.correction_invalid");
        CHECK(st.recordCorrection({"002", w.F, verdict, "wrong title"}).error().code == "revision.correction_unverified");
        CHECK(st.recordCorrection({"001", sha256Hex("no such revision"), verdict, "missing"}).error().code ==
              "revision.correction_unverified");
        CHECK(st.corrections("001").value().size() == 1 && bytes(log) == once);
        CHECK(bytes(w.root / "pointers" / "001.json") == ptr && bytes(w.root / "trusted" / "001.json") == tr);
        CHECK(bytes(w.root / "journal" / "001.jsonl") == jr);
        // A damaged artifact makes the revision unverifiable for a new title's correction; the held line stays.
        World w2 = build(base / "correction-damaged");
        RevisionStore st2(w2.root);
        auto f2 = st2.revision(w2.F).value();
        CHECK(platform::saveAtomic(w2.root / "artifacts" / f2.pair.midi, "damaged").ok());
        CHECK(st2.recordCorrection({"001", w2.F, verdict, "damaged"}).error().code == "revision.correction_unverified");
        CHECK(st2.corrections("001").value().empty());
    }
    // MG-4774: a half line in the journal, then a selection that stops after the switch: recovery decides from the new
    // selection's entry and rolls it back (before: that entry was glued to the half line and an older one decided).
    {
        World w = build(base / "half-line");
        RevisionStore st(w.root);
        CHECK(exper::takeLease(w.root, "001", "worker-A", now(), 3600).ok());
        CHECK(st.promote({"001", w.A, w.O, "worker-A", 0}).ok());
        const fs::path log = w.root / "journal" / "001.jsonl";
        const std::string whole = bytes(log), half = "{\"phase\":\"prep";
        CHECK(platform::appendDurable(log, half).ok());
        StoreOptions o;
        o.crashAt = [](const std::string& x) { return x == "swap"; };
        RevisionStore stopping(w.root, o);
        CHECK(!stopping.promote({"001", w.C, w.A, "worker-A", 1}).ok());
        CHECK(st.pointer("001").value()->revision == w.C && !st.pointer("001").value()->verified);
        CHECK(bytes(log).rfind(whole + half + "\n", 0) == 0);  // the half line is unchanged
        auto rec = st.recover("001");
        CHECK(rec.ok() && rec.value()["state"].asString() == "rolled_back");
        CHECK(st.pointer("001").value()->revision == w.A && st.pointer("001").value()->verified);
    }
    // MG-4774: a stored correction that lost its end at any byte: the title never gets two. A correction that lacks only
    // its line end still counts.
    {
        World w = build(base / "correction-cut");
        RevisionStore st(w.root);
        const std::string verdict = sha256Hex("cut verdict");
        CHECK(st.recordCorrection({"001", w.F, verdict, "first"}).ok());
        const fs::path log = w.root / "corrections" / "001.jsonl";
        const std::string line = bytes(log);
        for (std::size_t n = 1; n <= line.size(); ++n) {
            CHECK(platform::saveAtomic(log, line.substr(0, n)).ok());
            auto other = st.recordCorrection({"001", w.C, verdict, "second"});
            const bool whole = n + 1 >= line.size();
            CHECK(whole ? !other.ok() && other.error().code == "revision.correction_held" : other.ok());
            const auto held = st.corrections("001").value();
            CHECK(held.size() == 1 && held.front()["revision"].asString() == (whole ? w.F : w.C));
        }
    }
    // MG-4774: two writers record different corrections for one title at the same moment: exactly one stays, 20 times.
    for (int i = 0; i < 20; ++i) {
        World w = build(base / "correction-race");
        const std::string verdict = sha256Hex("race verdict");
        std::atomic<int> ready{0}, stored{0}, held{0};
        const auto writer = [&](const std::string& revision) {
            RevisionStore st(w.root);
            ++ready;
            while (ready < 2) std::this_thread::yield();
            auto r = st.recordCorrection({"001", revision, verdict, "race"});
            if (r.ok() && !r.value()["already"].asBool()) ++stored;
            else if (!r.ok() && r.error().code == "revision.correction_held") ++held;
        };
        std::thread a(writer, w.F), b(writer, w.C);
        a.join();
        b.join();
        CHECK(stored == 1 && held == 1);
        CHECK(RevisionStore(w.root).corrections("001").value().size() == 1);
    }
    CHECK(exper::fileDigest(installed) == before);
    return 0;
}

int lease(const fs::path& base, const fs::path& installed) {
    const std::string before = exper::fileDigest(installed);
    // Two sibling workspaces race from one parent: exactly one selection wins, every run.
    for (int run = 0; run < 20; ++run) {
        World w = build(base / ("race" + std::to_string(run)));
        std::atomic<int> wins{0}, refusals{0};
        auto contender = [&](const std::string& holder, const std::string& cand) {
            RevisionStore st(w.root);
            auto l = exper::takeLease(w.root, "001", holder, now(), 3600);
            auto r = l.ok() ? st.promote({"001", cand, w.O, holder, 0}) : Result<Json>(l.error());
            if (r.ok() && !r.value()["already"].asBool()) ++wins;
            else ++refusals;
        };
        std::thread t1(contender, "worker-A", w.A);
        std::thread t2(contender, "worker-B", w.B);
        t1.join();
        t2.join();
        CHECK(wins == 1 && refusals == 1);
    }
    // Stale promotion after a rollback returned the pointer to the same bytes.
    {
        World w = build(base / "stale");
        RevisionStore st(w.root);
        CHECK(exper::takeLease(w.root, "001", "worker-A", now(), 3600).ok());
        CHECK(st.promote({"001", w.A, w.O, "worker-A", 0}).ok());
        CHECK(st.promote({"001", w.C, w.A, "worker-A", 1}).ok());
        const auto a = st.revision(w.A).value();
        auto rb = st.rollback("001", 2, "worker-A");
        CHECK(rb.ok() && rb.value()["revision"].asString() == w.A);
        auto ptr = st.pointer("001").value();
        CHECK(ptr->pair == a.pair && ptr->generation == 3);  // digest equality with the prior pair
        // A stale writer that last saw generation 1 (pointer on A then too) is refused although the bytes match.
        auto stale = st.promote({"001", w.C, w.A, "worker-A", 1});
        CHECK(!stale.ok() && stale.error().code == "revision.stale_generation");
        // Another workspace without the lease is refused.
        auto other = st.promote({"001", w.C, w.A, "worker-B", 3});
        CHECK(!other.ok() && other.error().code == "revision.lease");
        // A wrong expected parent is refused.
        auto wrong = st.promote({"001", w.C, w.O, "worker-A", 3});
        CHECK(!wrong.ok() && wrong.error().code == "revision.stale_parent");
        // A candidate that does not descend from the current revision is refused.
        auto side = st.promote({"001", w.B, w.A, "worker-A", 3});
        CHECK(!side.ok() && side.error().code == "revision.lineage");
    }
    CHECK(exper::fileDigest(installed) == before);
    return 0;
}

int osf(const fs::path& base, const fs::path& installed) {
    const std::string before = exper::fileDigest(installed);
    World w = build(base / "osf");
    RevisionStore st(w.root);
    // 9A allowance kept in MG-3609 title memory.
    memory::Store mem(base / "osf-memory");
    CHECK(mem.setOriginal("001", memory::Pair{w.pO.source, w.pO.midi}, "installed", "").ok());
    memory::CheckRequest q;
    q.title = "001";
    q.question = "answer phrase";
    q.parent = memory::Pair{w.pO.source, w.pO.midi};
    auto route = mem.openRoute(q);
    CHECK(route.ok() && route.value().decision == "allowed");
    const std::string memBefore = bytes(base / "osf-memory" / "journal.jsonl");
    const std::string trustedBefore = bytes(w.root / "trusted" / "001.json");
    CHECK(exper::takeLease(w.root, "001", "worker-A", now(), 3600).ok());
    // The private step alone: selected privately, the trusted pointer and the allowance do not move.
    CHECK(st.promote({"001", w.S, w.O, "worker-A", 0}).ok());
    CHECK(bytes(w.root / "trusted" / "001.json") == trustedBefore);
    CHECK(bytes(base / "osf-memory" / "journal.jsonl") == memBefore);
    // The final pair against S, then rolled back to S and to O with digest equality.
    CHECK(st.promote({"001", w.F, w.S, "worker-A", 1}).ok());
    auto ptr = st.pointer("001").value();
    CHECK(ptr->revision == w.F && ptr->pair == w.pF);
    auto rb = st.rollback("001", 2, "worker-A");
    CHECK(rb.ok() && st.pointer("001").value()->revision == w.S);
    auto rb2 = st.rollback("001", 3, "worker-A");
    CHECK(rb2.ok() && st.pointer("001").value()->pair == w.pO);
    // F straight against O at a fresh store: lineage F -> S -> O is accepted.
    World w2 = build(base / "osf2");
    RevisionStore st2(w2.root);
    CHECK(exper::takeLease(w2.root, "001", "worker-A", now(), 3600).ok());
    // 001: the wrong source fails even with the correct MIDI and score.
    auto f = st2.revision(w2.F).value();
    const std::string goodSource = bytes(w2.root / "artifacts" / f.pair.source);
    CHECK(platform::saveAtomic(w2.root / "artifacts" / f.pair.source, "comments and a blank line changed").ok());
    auto wrong = st2.promote({"001", w2.F, w2.O, "worker-A", 0});
    CHECK(!wrong.ok() && wrong.error().code == "revision.evidence_changed");
    CHECK(platform::saveAtomic(w2.root / "artifacts" / f.pair.source, goodSource).ok());
    auto right = st2.promote({"001", w2.F, w2.O, "worker-A", 0});
    CHECK(right.ok());
    CHECK(bytes(w2.root / "trusted" / "001.json") == bytes(w.root / "trusted" / "001.json"));
    CHECK(bytes(base / "osf-memory" / "journal.jsonl") == memBefore);
    CHECK(exper::fileDigest(installed) == before);
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(revision_store_check, int argc, char** argv) {
    if (argc < 3) return 2;
    const std::string section = argv[1];
    const fs::path root = fs::path(argv[2]) / ("revision-" + section);
    std::error_code ec;
    fs::remove_all(root, ec);
    fs::create_directories(root, ec);
    // The installed reference: a file the drills must never touch.
    const fs::path installed = root / "installed-reference.mgchart";
    if (!platform::saveAtomic(installed, "installed V3 reference bytes\n").ok()) return 1;
    int rc = 2;
    if (section == "recovery") rc = recovery(root, installed);
    else if (section == "lease") rc = lease(root, installed);
    else if (section == "osf") rc = osf(root, installed);
    if (rc == 0) std::printf("revision_store_check: OK %s\n", section.c_str());
    return rc;
}
