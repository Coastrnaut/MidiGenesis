// MG-3053 backlog.mg3053.ac01_compile_recall_stored (Qt-free): an MGL compile that names its source identity records,
// with the version, the exact compiled text, the identity and the played-event digest; reading the version gives them
// back; a changed stored byte is reported; a compile without an identity is stored as before; invalid values and a
// recall on any other kind are refused with nothing stored; the digest counts what plays and nothing else.
#include "mg_test_main.h"
#include <cstdio>
#include <string>

#include "midigenesis/workspace/compile_recall.h"
#include "midigenesis/workspace/plan_bridge.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CODE(r, c) ([&](const auto& res_) { return !res_.ok() && res_.error().code == (c); }(r))

namespace {
using namespace mg::ws;

const char* kPlan =
    "MGL 1\nCOMPOSITION \"Recall\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS\n"
    "HARMONY { C | Am | F | G }\nTRACK BASS { ENGINE bass_root_fifth; ROLE bass }\n";

mg::Composition twoNotes() {
    mg::Composition c;
    mg::Track t;
    t.id = c.allocateId();
    t.name = "Bass";
    t.channel = 1;
    t.program = 33;
    for (int i = 0; i < 2; ++i) {
        mg::Note n;
        n.id = c.allocateId();
        n.start = i * 480;
        n.duration = 240;
        n.pitch = 40 + i;
        n.velocity = 90;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}

int digestCases() {
    const mg::Composition base = twoNotes();
    const std::string d0 = canonicalEventDigest(base);
    CHECK(d0.size() == 64);
    // Played-neutral edits keep the digest.
    mg::Composition renamed = base;
    renamed.tracks[0].name = "Low end";
    renamed.title = "Another title";
    CHECK(canonicalEventDigest(renamed) == d0);
    mg::Composition renumbered = base;
    renumbered.tracks[0].notes[0].id = renumbered.allocateId();
    std::swap(renumbered.tracks[0].notes[0], renumbered.tracks[0].notes[1]);  // note order inside a track does not count
    CHECK(canonicalEventDigest(renumbered) == d0);
    // Played edits change it: pitch, start, length, velocity, channel, program.
    int changed = 0;
    for (int k = 0; k < 6; ++k) {
        mg::Composition e = base;
        mg::Note& n = e.tracks[0].notes[0];
        if (k == 0) n.pitch += 1;
        if (k == 1) n.start += 1;
        if (k == 2) n.duration += 1;
        if (k == 3) n.velocity -= 1;
        if (k == 4) e.tracks[0].channel = 2;
        if (k == 5) e.tracks[0].program = 34;
        if (canonicalEventDigest(e) != d0) ++changed;
    }
    CHECK(changed == 6);
    CHECK(canonicalEventDigest(mg::Composition{}).size() == 64);  // a score with no notes still has a digest
    return 0;
}

int run() {
    if (digestCases() != 0) return 1;
    // Limits.
    CHECK(validateCompileRecall(CompileRecall{kPlan, "songs/recall.mgl"}).ok());
    CHECK(CODE(validateCompileRecall(CompileRecall{kPlan, ""}), "ws.service.recall"));
    CHECK(CODE(validateCompileRecall(CompileRecall{kPlan, std::string(129, 'a')}), "ws.service.recall"));
    CHECK(validateCompileRecall(CompileRecall{kPlan, std::string(128, 'a')}).ok());
    CHECK(CODE(validateCompileRecall(CompileRecall{kPlan, "a\nb"}), "ws.service.recall"));
    CHECK(CODE(validateCompileRecall(CompileRecall{"", "x"}), "ws.service.recall"));
    CHECK(CODE(validateCompileRecall(CompileRecall{std::string(kMaxRecallInputBytes + 1, ' '), "x"}), "ws.service.recall"));

    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "recall").take();
    auto bridge = DocumentBridge::attach(svc).take();
    auto versions = [&] { return svc.history("main", 100).value().size(); };

    // AC-1: a compile that names its source keeps the three values with the version.
    CompileRequest req{kPlan, 5, bridge.token(), "compile with source"};
    req.sourceId = "songs/recall.mgl";
    auto compiled = compilePlan(bridge, req);
    CHECK(compiled.ok());
    auto meta = svc.revisionMetadata(compiled->revision.str());
    CHECK(meta.ok() && meta->operation == "mgl_compile" && meta->recall.has_value());
    CHECK(meta->recall->input == kPlan && meta->recall->source == "songs/recall.mgl");
    const auto head = svc.snapshot("main").value();
    CHECK(meta->recall->eventDigest == canonicalEventDigest(head.envelope.score));  // recomputable from the stored score

    // New-songs-only: a compile without a source stores nothing new.
    CompileRequest plain{kPlan, 6, bridge.token(), "compile without source"};
    auto own = compilePlan(bridge, plain);
    CHECK(own.ok());
    auto ownMeta = svc.revisionMetadata(own->revision.str());
    CHECK(ownMeta.ok() && !ownMeta->recall.has_value());
    {
        auto rd = store.read();
        bool found = false, clean = true;
        for (const auto& e : rd.value()->events(10000).value()) {
            if (e.kind != "revision.committed" || !e.subject) continue;
            if (*e.subject == compiled->revision.str()) found = e.payload.find("\"recall\"") != std::string::npos;
            if (*e.subject == own->revision.str() && e.payload.find("\"recall\"") != std::string::npos) clean = false;
        }
        CHECK(found && clean);
    }

    // Refusals store nothing: a recall on another kind, an invalid identity.
    const std::size_t before = versions();
    auto snap = svc.snapshot("main").value();
    ChangeRequest manual;
    manual.branch = "main";
    manual.baseToken = snap.token.str();
    manual.proposed = snap.envelope;
    manual.proposed.score.title = "Edited";
    manual.kind = ChangeKind::ManualEdit;
    manual.reason = "edit";
    manual.recall = CompileRecall{kPlan, "songs/recall.mgl"};
    CHECK(CODE(svc.commit(manual, Actor::user()), "ws.service.recall"));
    CompileRequest bad{kPlan, 7, bridge.token(), "bad source"};
    bad.sourceId = std::string(129, 'x');
    CHECK(CODE(compilePlan(bridge, bad), "ws.service.recall"));
    CHECK(versions() == before);

    // A changed stored byte of the compiled input is reported, never returned.
    CHECK(store.corruptBlobForTest(meta->recall->inputHash, std::string(kPlan) + " "));
    auto damaged = svc.revisionMetadata(compiled->revision.str());
    CHECK(!damaged.ok());
    std::printf("mg3053_compile_recall ac01: OK\n");
    return 0;
}

}  // namespace

MG_TEST_MAIN(mg3053_compile_recall) { return run(); }
