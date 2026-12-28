// Qt-free read model check (MG-326): links only mg_core, runs in every preset including core-only.
// Held models stay byte-identical after later commits; stale renders are detected; publication is forward-only and
// happens only after successful commits through the writer queue; subscribers are isolated; concurrent loading during
// publication always yields complete, verifiable models.
#include "mg_test_main.h"
#include <atomic>
#include <cstdio>
#include <exception>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

#include "midigenesis/workspace/cli_driver.h"
#include "midigenesis/workspace/read_model.h"
#include "midigenesis/workspace/writer_queue.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg::ws;

mg::Composition score(int pitch, bool lockFirst = false) {
    mg::Composition c;
    c.title = "Read model";
    mg::Track lead;
    lead.id = c.allocateId();
    lead.name = "Lead";
    lead.role = mg::TrackRole::Lead;
    for (int i = 0; i < 3; ++i) {
        mg::Note n;
        n.id = c.allocateId();
        n.start = i * 240;
        n.duration = 240;
        n.pitch = pitch + i;
        n.locked = lockFirst && i == 0;
        lead.notes.push_back(n);
    }
    mg::Track bass;
    bass.id = c.allocateId();
    bass.name = "Bass";
    bass.role = mg::TrackRole::Bass;
    bass.channel = 1;
    bass.muted = true;
    mg::Note b;
    b.id = c.allocateId();
    b.duration = 960;
    b.pitch = 36;
    bass.notes.push_back(b);
    c.tracks.push_back(lead);
    c.tracks.push_back(bass);
    return c;
}

ChangeRequest change(const Snapshot& base, mg::Composition s) {
    ChangeRequest r;
    r.branch = base.branch.name;
    r.baseToken = base.token.str();
    r.proposed = envelopeFromScore(std::move(s)).value();
    r.reason = "edit";
    return r;
}

std::string serialize(const ReadModel& m) {
    std::string out = m.token.str() + "|" + m.revision.str() + "|" + mg::toJson(m.envelope.score).dump() + "|" +
                      mg::orch::lockSummaryToJson(m.envelope.locks).dump() + "|" + std::to_string(m.tracks.size());
    for (const auto& t : m.tracks) out += "|" + t.name + ":" + std::to_string(t.notes);
    return out;
}

int checkImmutabilityAndStaleRender() {
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "rm").value();
    ReadModelPublisher pub;
    CHECK(!pub.current("main"));  // never published
    CHECK(svc.commit(change(svc.snapshot("main").value(), score(60)), Actor::user()).ok());
    auto a = buildReadModel(svc.snapshot("main").value());
    CHECK(pub.publish(a));
    CHECK(pub.current("main") == a);
    // Track summaries agree with the score.
    CHECK(a->tracks.size() == 2 && a->tracks[0].name == "Lead" && a->tracks[0].notes == 3 && a->tracks[0].role == "lead");
    CHECK(a->tracks[1].muted && a->tracks[1].channel == 1 && a->totalNotes == 4);
    const std::string before = serialize(*a);
    const RenderTicket ticket = pub.beginRender(a);
    CHECK(pub.isCurrent(ticket));
    // A later commit is published; the held model is unchanged and still verifies; the old render is stale.
    auto lockChange = change(svc.snapshot("main").value(), score(70, true));
    lockChange.kind = ChangeKind::LockChange;
    CHECK(svc.commit(lockChange, Actor::user()).ok());
    auto b = buildReadModel(svc.snapshot("main").value());
    CHECK(pub.publish(b));
    CHECK(serialize(*a) == before);
    CHECK(envelopeHash(a->envelope) == a->token.contentHash);
    CHECK(a->envelope.score.tracks[0].notes[0].pitch == 60 && !a->envelope.score.tracks[0].notes[0].locked);
    CHECK(!pub.isCurrent(ticket));
    CHECK(pub.isCurrent(pub.beginRender(b)));
    CHECK(b->envelope.locks.notes.size() == 1 && b->tracks[0].locked == false);
    // Out-of-order publication is ignored; equal-content restore still makes older tickets stale (new sequence).
    CHECK(!pub.publish(a));
    CHECK(pub.current("main") == b);
    const RenderTicket onB = pub.beginRender(b);
    // MG-4688: the undo changes the note locked now (pitch 70 -> 60), so it is the command line's override going back here
    // (the person in the studio would be refused).
    auto r = svc.restore("main", b->token.str(), a->revision.str(), ChangeKind::Undo, "undo", Actor::cli(true, CliDriver::Script));
    CHECK(r.ok() && r->token.contentHash == a->token.contentHash);
    auto c = buildReadModel(svc.snapshot("main").value());
    CHECK(pub.publish(c));
    CHECK(!pub.isCurrent(onB) && !pub.isCurrent(ticket));
    CHECK(!pub.publish(nullptr));
    CHECK(pub.publications() == 3);
    return 0;
}

int checkSubscribers() {
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "subs").value();
    ReadModelPublisher pub;
    std::vector<std::uint64_t> seen;
    const auto id = pub.subscribe([&](const ReadModelPtr& m) { seen.push_back(m->sequence); });
    pub.subscribe([](const ReadModelPtr&) { throw std::runtime_error("bad subscriber"); });
    std::atomic<bool> reentrant{false};
    pub.subscribe([&](const ReadModelPtr& m) { reentrant = pub.current(m->branch.name) == m; });  // no deadlock
    CHECK(pub.publish(buildReadModel(svc.snapshot("main").value())));
    CHECK(seen.size() == 1 && seen[0] == 1 && reentrant);
    pub.unsubscribe(id);
    CHECK(svc.commit(change(svc.snapshot("main").value(), score(50)), Actor::user()).ok());
    CHECK(pub.publish(buildReadModel(svc.snapshot("main").value())));
    CHECK(seen.size() == 1);
    return 0;
}

int checkWriterQueuePublishesAfterCommit() {
    auto mem = std::make_shared<MemoryWorkspaceStore>();
    CHECK(WorkspaceService::create(*mem, "queue").ok());
    ReadModelPublisher pub;
    std::vector<std::uint64_t> published;
    std::mutex m;
    pub.subscribe([&](const ReadModelPtr& model) {
        std::lock_guard g(m);
        published.push_back(model->sequence);
    });
    StoreFactory factory = [mem]() -> mg::Result<std::shared_ptr<WorkspaceStore>> { return std::shared_ptr<WorkspaceStore>(mem); };
    auto queue = WriterQueue::start(factory).take();
    queue->setPublisher(&pub);
    auto head = queue->snapshot("main").get().value();
    auto ok = queue->commit(change(head, score(55)), Actor::user()).get();
    CHECK(ok.ok());
    CHECK(pub.current("main") && pub.current("main")->sequence == ok->sequence);  // published before the future resolved
    // A refused (stale) commit publishes nothing.
    CHECK(!queue->commit(change(head, score(56)), Actor::user()).get().ok());
    {
        std::lock_guard g(m);
        CHECK(published.size() == 1);
    }
    auto br = queue->createBranch("alt", BranchKind::Alternative, "main", Actor::user()).get();
    CHECK(br.ok() && pub.current("alt") && pub.current("alt")->revision == *br->head);
    auto undo = queue->restore("main", ok->token.str(), head.revision.id.str(), ChangeKind::Undo, "undo", Actor::user()).get();
    CHECK(undo.ok() && pub.current("main")->token == undo->token);
    queue->setPublisher(nullptr);
    queue->stop();
    return 0;
}

int checkConcurrentLoadAndPublish() {
    auto mem = std::make_shared<MemoryWorkspaceStore>();
    CHECK(WorkspaceService::create(*mem, "concurrent").ok());
    ReadModelPublisher pub;
    StoreFactory factory = [mem]() -> mg::Result<std::shared_ptr<WorkspaceStore>> { return std::shared_ptr<WorkspaceStore>(mem); };
    auto queue = WriterQueue::start(factory).take();
    queue->setPublisher(&pub);
    std::atomic<bool> done{false};
    std::atomic<int> problems{0}, loads{0}, running{0}, failedCommits{0};
    std::vector<std::thread> readers;
    for (int i = 0; i < 4; ++i)
        readers.emplace_back([&] {
            ++running;
            std::uint64_t last = 0;
            // Each reader loads until the writer is done and then once more, so a reader that a loaded host (CI runs
            // ctest -j 4 on few cores) schedules only after the last publication still verifies the final model.
            for (;;) {
                const bool finished = done;
                auto model = pub.current("main");
                if (model) {
                    if (model->sequence < last || envelopeHash(model->envelope) != model->token.contentHash ||
                        model->tracks.size() != model->envelope.score.tracks.size())
                        ++problems;
                    last = model->sequence;
                    ++loads;
                }
                if (finished) break;
            }
        });
    // Publish only once every reader runs, so loading really overlaps publication.
    while (running < 4) std::this_thread::yield();
    for (int i = 0; i < 60; ++i) {
        auto head = queue->snapshot("main").get().value();
        if (!queue->commit(change(head, score(30 + i)), Actor::user()).get().ok()) ++failedCommits;
    }
    done = true;
    for (auto& t : readers) t.join();
    if (problems != 0 || failedCommits != 0 || loads < 4)
        std::fprintf(stderr, "concurrent read models: %d problems, %d failed commits, %d loads\n",
                     problems.load(), failedCommits.load(), loads.load());
    CHECK(failedCommits == 0);
    CHECK(problems == 0);
    CHECK(loads >= 4);
    CHECK(pub.current("main")->sequence == 61);
    std::printf("concurrent read models: %d loads during 60 publications\n", loads.load());
    queue->setPublisher(nullptr);
    return 0;
}

int runAll() {
    if (checkImmutabilityAndStaleRender()) return 1;
    if (checkSubscribers()) return 1;
    if (checkWriterQueuePublishesAfterCommit()) return 1;
    if (checkConcurrentLoadAndPublish()) return 1;
    return 0;
}
}  // namespace

MG_TEST_MAIN(workspace_read_model_core_check) {
    try {
        if (runAll()) return 1;
    } catch (const std::exception& e) {
        std::fprintf(stderr, "unexpected exception: %s\n", e.what());
        return 1;
    }
    std::printf("workspace_read_model_check: OK\n");
    return 0;
}
