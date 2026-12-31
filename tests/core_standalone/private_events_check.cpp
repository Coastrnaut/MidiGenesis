// MG-4303: a read that can't tell whether something private is or was in the song counts as closed to an AI, never as "nothing private" (Qt-free).
//   cut       the song's events or its branches can only be read up to a point, or not at all
//   many      a closing among more events than any list shows at once
//   unknown   an event of a kind this program doesn't know, as from a newer one: closed until the person opens the song
//   newer     a song document of a newer form
#include "mg_test_main.h"
#include <cstdio>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/ai/private_gate.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"
#include "midigenesis/workspace/private_present.h"
#include "midigenesis/workspace/service.h"
#include "pass_through_reader.h"
#include "private_canary.h"
#include "private_closed_copy.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
using namespace mg::ws;
namespace pc = private_canary;

constexpr const char* kDamagedWords = "history record of this song is damaged";  // of the sentence the person reads
constexpr const char* kHarmless = "judge.pair.result";  // a kind this program writes itself

struct Song {
    MemoryWorkspaceStore store;
    std::optional<WorkspaceService> service;
    WorkspaceService& s() { return *service; }
    bool commit(const Composition& c, const std::string& branch = "main") {
        ChangeRequest r;
        r.branch = branch;
        r.baseToken = s().snapshot(branch)->token.str();
        r.proposed = envelopeFromScore(c).value();
        r.reason = "test";
        return s().commit(r, Actor::user()).ok();
    }
    bool make() {
        auto made = WorkspaceService::create(store, "Yard");
        if (!made.ok()) return false;
        service.emplace(std::move(made).take());
        return commit(pc::song());
    }
    bool events(const std::string& kind, int n = 1) {
        auto tx = store.write();
        if (!tx.ok()) return false;
        for (int i = 0; i < n; ++i)
            if (!tx.value()->appendEvent({processIdGenerator().next<IdKind::Event>().value(), kind, s().info().id.str(), "{}", utcNow()}).ok()) return false;
        return tx.value()->commit().ok();
    }
    PrivateMarks marks() { return s().presentPrivateMarks().marks; }
    std::string said() { return ai::privateSendLine(marks()); }
    bool open() {
        PrivateMarksChange step;
        step.openCopy = true;
        return s().changePrivateMarks(step, Actor::user()).ok();
    }
};
bool closed(const PrivateMarks& m) { return ai::privateRefusal(m).has_value(); }

// The song's store, where one list ends early or fails. As the SQLite store does it, only whole() tells of the early end.
class CutReader final : public PassThroughReader {
public:
    std::optional<std::size_t> eventsLeft, branchesLeft;
    std::optional<Error> eventsFail;
    std::optional<std::string> document;  // hash of another document under every version
    Result<std::vector<EventRecord>> eventsFor(std::string_view subject) override {
        if (eventsFail) return *eventsFail;
        auto all = in->eventsFor(subject);
        if (all.ok() && eventsLeft && all->size() > *eventsLeft) all->erase(all->begin() + static_cast<std::ptrdiff_t>(*eventsLeft), all->end()), broke_ = true;
        return all;
    }
    Result<std::vector<BranchRecord>> branches() override {
        auto all = in->branches();
        if (all.ok() && branchesLeft && all->size() > *branchesLeft) all->erase(all->begin() + static_cast<std::ptrdiff_t>(*branchesLeft), all->end()), broke_ = true;
        return all;
    }
    Result<std::optional<RevisionRecord>> revision(const RevisionId& id) override {
        auto r = in->revision(id);
        if (document && r.ok() && r.value()) r.value()->scoreHash = *document;
        return r;
    }
    Result<std::optional<std::string>> viewPreference(std::string_view scope, std::string_view key) override { return in->viewPreference(scope, key); }
    Status whole() override { return broke_ ? Status::fail(kPartReadCode, "part of the song's records could not be read") : in->whole(); }

private:
    bool broke_ = false;
};
std::unique_ptr<CutReader> cutReader(Song& y) {
    auto r = std::make_unique<CutReader>();
    r->in = y.store.read().take();
    return r;
}

int cut() {
    Song y;
    CHECK(y.make() && !closed(y.marks()));
    const auto id = y.s().info().id;
    const std::size_t before = y.store.read().value()->eventsFor(id.str())->size();
    CHECK(y.events(kHarmless) && pc::closeAsRestoredCopy(y.store) && y.events(kHarmless));
    CHECK(closed(presentPrivateMarks(*cutReader(y), id).marks));
    for (std::size_t left = 0; left < before + 3; ++left) {  // the closing is in the part that wasn't read, or it is read and something after it isn't
        auto r = cutReader(y);
        r->eventsLeft = left;
        const auto p = presentPrivateMarks(*r, id);
        if (!closed(p.marks) || !p.marks.damagedHistory) std::fprintf(stderr, "open with %zu events\n", left);
        CHECK(closed(p.marks) && p.marks.damagedHistory);
        CHECK(ai::privateSendLine(p.marks).find(kDamagedWords) != std::string::npos);
    }
    for (const char* why : {"ws.store.io", "ws.store.busy", "ws.store.corrupt"}) {
        auto r = cutReader(y);
        r->eventsFail = Error{why, "no"};
        CHECK(closed(presentPrivateMarks(*r, id).marks));
    }
    {  // a mark on a branch that the list doesn't reach: closed, and no change of the marks goes on from there
        CHECK(y.open() && !closed(y.marks()));
        CHECK(y.s().createBranch("Later", BranchKind::Alternative, "main", Actor::user()).ok() && y.commit(pc::withParts(), "Later") && closed(y.marks()));
        auto r = cutReader(y);
        r->branchesLeft = 1;
        const auto p = presentPrivateMarks(*r, id);
        CHECK(closed(p.marks) && p.fault && p.fault->code == kPartReadCode);
        auto again = cutReader(y);
        again->branchesLeft = 1;
        const auto follows = withMarksThatFollow(*again, id, pc::song(), "");
        CHECK(!follows.ok() && follows.error().code == kPartReadCode);
    }
    std::puts("private_events_check cut: OK");
    return 0;
}

int many() {
    Song y;
    CHECK(y.make() && y.events(kHarmless, 6000) && !closed(y.marks()));
    CHECK(pc::closeAsRestoredCopy(y.store) && y.events(kHarmless, 6000));
    CHECK(y.marks().uncheckedCopy && y.said().find(pc::kClosedCopyWords) != std::string::npos);
    CHECK(y.open() && !closed(y.marks()));
    std::puts("private_events_check many: OK");
    return 0;
}

int unknown() {
    for (const char* kind : {"private.marks_shared", "private.marks_followed2", "workspace.restored ", "Workspace.restored", "tempo.painted", "x"}) {
        Song y;
        CHECK(y.make() && y.events(kind));
        if (y.said().find(kDamagedWords) == std::string::npos) std::fprintf(stderr, "open with the kind: %s\n", kind);
        CHECK(closed(y.marks()) && y.marks().damagedHistory && y.said().find(kDamagedWords) != std::string::npos);
        CHECK(y.open() && !closed(y.marks()) && !y.open());  // one step of the person
    }
    {  // What this program does know still counts: a closed copy isn't opened by its own program's comparison, and its marks stay.
        Song y;
        CHECK(y.make() && y.commit(pc::withParts()) && y.events("private.marks_shared") && pc::closeAsRestoredCopy(y.store));
        const auto shut = y.marks();
        CHECK(shut.damagedHistory && !shut.marks.empty());
        CHECK(!y.s().openRestoredCopy().ok() && y.marks().damagedHistory);
        CHECK(y.open() && y.marks().state == PrivateState::Some && y.marks().marks == shut.marks);
    }
    {  // Opened once, a restore afterwards closes it again.
        Song y;
        CHECK(y.make() && y.events("tempo.painted") && y.open() && !closed(y.marks()));
        CHECK(pc::closeAsRestoredCopy(y.store) && y.marks().uncheckedCopy);
    }
    {  // As an original it proves nothing about a copy, also after the person opened it.
        Song y;
        CHECK(y.make() && y.events("tempo.painted") && y.open());
        const auto taken = y.s().takePrivateMarksOf(y.store, Actor::user());
        CHECK(!taken.ok() && taken.error().code == "private.unreadable");
    }
    std::puts("private_events_check unknown: OK");
    return 0;
}

int newer() {
    Song y;
    CHECK(y.make());
    std::string text = toJson(pc::song()).dump();
    const std::string one = "\"schemaVersion\":1";
    const auto at = text.find(one);
    CHECK(at != std::string::npos && text.find(kPrivateMarksKey) == std::string::npos);
    text.insert(at + one.size(), "0");  // version 10, which may keep its marks elsewhere
    auto tx = y.store.write();
    CHECK(tx.ok());
    const auto put = tx.value()->writeBlobs().put(BlobKind::Score, text);
    CHECK(put.ok() && tx.value()->commit().ok());
    auto r = cutReader(y);
    r->document = put->ref.hash;
    CHECK(closed(presentPrivateMarks(*r, y.s().info().id).marks));
    std::puts("private_events_check newer: OK");
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(private_events_check, int argc, char** argv) {
    const std::string which = argc > 1 ? argv[1] : "";
    if (which == "cut") return cut();
    if (which == "many") return many();
    if (which == "unknown") return unknown();
    if (which == "newer") return newer();
    std::fprintf(stderr, "unknown case\n");
    return 2;
}
