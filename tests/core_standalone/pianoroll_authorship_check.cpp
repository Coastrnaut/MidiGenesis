// MG-1567 (CAP-0200 AC-1): who wrote each note. A person writes 16 notes; a model's version changes 2 and adds 1; the
// person then changes 1 of the model's notes. Only the touched notes change author (never "all notes by the last
// editor"). Also: restore/undo brings back earlier authors, a lock-only change keeps authors, system versions are
// unknown, the pending (not yet stored) person edit, the track line and the text marks. Qt-free; reads a real in-memory
// song workspace through its read calls only.
#include "mg_test_main.h"
#include <cstdio>
#include <functional>
#include <string>

#include "midigenesis/pianoroll/authorship.h"
#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
using namespace mg::roll;

Composition song16() {
    Composition c;
    c.title = "Authors";
    Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    for (int i = 0; i < 16; ++i) t.notes.push_back({c.allocateId(), i * 480, 480, 60 + (i % 8), 90});
    c.tracks.push_back(t);
    return c;
}

int count(const NoteAuthorship& a, NoteAuthor who) {
    int n = 0;
    for (const auto& [id, w] : a.notes) n += w == who ? 1 : 0;
    return n;
}

Result<ws::CommitResult> apply(ws::WorkspaceService& s, const std::string& branch, const ws::Actor& who, ws::ChangeKind kind,
                               std::optional<ws::ProviderRef> provider, const std::function<void(Composition&)>& change) {
    auto snap = s.snapshot(branch);
    if (!snap.ok()) return snap.error();
    Composition score = snap.value().envelope.score;
    change(score);
    ws::ChangeRequest r;
    r.branch = branch;
    r.baseToken = snap.value().token.str();
    auto env = ws::envelopeFromScore(score, snap.value().envelope.constraints);
    if (!env.ok()) return env.error();
    r.proposed = std::move(env).take();
    r.kind = kind;
    r.reason = "edit";
    r.provider = std::move(provider);
    return s.commit(r, who);
}

int checkFold() {
    const Composition a = song16();
    Composition b = a;
    b.tracks[0].notes[3].pitch += 2;                                // model changes note 4
    b.tracks[0].notes[9].velocity = 50;                             // and note 10
    b.tracks[0].notes.push_back({b.allocateId(), 16 * 480, 480, 67, 80});  // and adds one
    Composition c = b;
    c.tracks[0].notes[3].duration = 240;                            // person changes one of the model's notes
    Composition d = c;
    d.tracks[0].notes[0].locked = true;                             // lock only: no author change
    NoteAuthorship x = noteAuthorship({{a, NoteAuthor::Person, {}}, {b, NoteAuthor::Model, {}}});
    CHECK(x.known && x.notes.size() == 17);
    CHECK(count(x, NoteAuthor::Model) == 3 && count(x, NoteAuthor::Person) == 14);  // not "all by the last editor"
    CHECK(x.of(a.tracks[0].notes[0].id) == NoteAuthor::Person && x.of(b.tracks[0].notes[3].id) == NoteAuthor::Model);
    NoteAuthorship y = noteAuthorship({{a, NoteAuthor::Person, {}}, {b, NoteAuthor::Model, {}}, {c, NoteAuthor::Person, {}},
                                       {d, NoteAuthor::Model, {}}});
    CHECK(count(y, NoteAuthor::Model) == 2 && count(y, NoteAuthor::Person) == 15);
    CHECK(y.of(c.tracks[0].notes[3].id) == NoteAuthor::Person && y.of(a.tracks[0].notes[0].id) == NoteAuthor::Person);
    // Undo by the person back to `a`'s content: the model's changed notes return to the person; the added note is gone.
    NoteAuthorship z = noteAuthorship({{a, NoteAuthor::Person, {}}, {b, NoteAuthor::Model, {}}, {a, NoteAuthor::Person, 0}});
    CHECK(z.notes.size() == 16 && count(z, NoteAuthor::Person) == 16);
    // Undo by the person back to `b` after the person's edit: the model's notes are the model's again.
    NoteAuthorship r = noteAuthorship({{a, NoteAuthor::Person, {}}, {b, NoteAuthor::Model, {}}, {c, NoteAuthor::Person, {}},
                                       {b, NoteAuthor::Person, 1}});
    CHECK(count(r, NoteAuthor::Model) == 3);
    // System (import) version: unknown until someone edits.
    NoteAuthorship u = noteAuthorship({{a, NoteAuthor::Unknown, {}}, {b, NoteAuthor::Model, {}}});
    CHECK(count(u, NoteAuthor::Unknown) == 14 && count(u, NoteAuthor::Model) == 3);
    // No history.
    CHECK(!noteAuthorship({}).known);
    // Words and marks.
    CHECK(authorMark(NoteAuthor::Model) == "AI" && authorMark(NoteAuthor::Unknown) == "?" && authorMark(NoteAuthor::Person).empty());
    CHECK(authorWords(NoteAuthor::Model) == "written by a model" && authorWords(NoteAuthor::Person) == "written by a person");
    const std::string line = trackAuthorshipText(x, b, b.tracks[0].id);
    std::printf("track line: %s\n", line.c_str());
    CHECK(line == "Track Lead: 14 notes by a person, 3 by a model");
    CHECK(trackAuthorshipText(noteAuthorship({}), b, b.tracks[0].id) == "Authorship unknown: the song has no version history");
    NoteAuthorship t = x;
    t.truncated = true;
    CHECK(trackAuthorshipText(t, b, b.tracks[0].id) == "Track Lead: 14 notes by a person, 3 by a model (read from the newest 1000 versions)");
    Composition empty = b;
    empty.tracks[0].notes.clear();
    CHECK(trackAuthorshipText(x, empty, b.tracks[0].id) == "Track Lead: no notes");
    return 0;
}

int checkWorkspace() {
    ws::MemoryWorkspaceStore store;
    auto created = ws::WorkspaceService::create(store, "Authors");
    CHECK(created.ok());
    auto& s = created.value();
    CHECK(apply(s, "main", ws::Actor::user(), ws::ChangeKind::ManualEdit, {}, [](Composition& c) { c = song16(); }).ok());
    CHECK(s.createBranch("assist", ws::BranchKind::Draft, "main", ws::Actor::user()).ok());
    AuthorshipTracker tracker;
    auto a1 = tracker.update(s, "assist");
    CHECK(a1.ok() && a1.value().known && count(a1.value(), NoteAuthor::Person) == 16);
    const Composition before = s.snapshot("assist").value().envelope.score;
    const StableId n4 = before.tracks[0].notes[3].id, n10 = before.tracks[0].notes[9].id, n1 = before.tracks[0].notes[0].id;
    const ws::ProviderRef claude{"claude-main", "claude-x"};
    auto m = apply(s, "assist", ws::Actor::agent("melody"), ws::ChangeKind::AgentPatch, claude, [&](Composition& c) {
        c.tracks[0].notes[3].pitch += 2;
        c.tracks[0].notes[9].velocity = 50;
        c.tracks[0].notes.push_back({c.allocateId(), 16 * 480, 480, 67, 80});
    });
    if (!m.ok()) std::fprintf(stderr, "%s: %s\n", m.error().code.c_str(), m.error().message.c_str());
    CHECK(m.ok());
    auto a2 = tracker.update(s, "assist");
    CHECK(a2.ok());
    std::printf("after the model's version: %d by a person, %d by a model\n", count(a2.value(), NoteAuthor::Person),
                count(a2.value(), NoteAuthor::Model));
    CHECK(count(a2.value(), NoteAuthor::Model) == 3 && count(a2.value(), NoteAuthor::Person) == 14);
    CHECK(a2.value().of(n4) == NoteAuthor::Model && a2.value().of(n10) == NoteAuthor::Model && a2.value().of(n1) == NoteAuthor::Person);
    auto p = apply(s, "assist", ws::Actor::user(), ws::ChangeKind::ManualEdit, {}, [&](Composition& c) {
        for (auto& n : c.tracks[0].notes)
            if (n.id == n4) n.duration = 240;
    });
    CHECK(p.ok());
    auto a3 = tracker.update(s, "assist");
    CHECK(a3.ok());
    std::printf("after the person's edit: %d by a person, %d by a model\n", count(a3.value(), NoteAuthor::Person),
                count(a3.value(), NoteAuthor::Model));
    CHECK(count(a3.value(), NoteAuthor::Model) == 2 && a3.value().of(n4) == NoteAuthor::Person && a3.value().of(n10) == NoteAuthor::Model);
    // A fresh tracker (no cache) reads the same.
    AuthorshipTracker fresh;
    auto f = fresh.update(s, "assist");
    CHECK(f.ok() && f.value() == a3.value());
    // The pending person edit (not stored yet) on screen: note 10 becomes the person's, nothing else changes.
    Composition shown = s.snapshot("assist").value().envelope.score;
    for (auto& n : shown.tracks[0].notes)
        if (n.id == n10) n.pitch += 1;
    auto pend = tracker.update(s, "assist", &shown);
    CHECK(pend.ok() && pend.value().of(n10) == NoteAuthor::Person && count(pend.value(), NoteAuthor::Model) == 1);
    // Undo the person's edit: note 4 is the model's again.
    auto head = s.snapshot("assist").value();
    auto undo = s.restore("assist", head.token.str(), m.value().revision.str(), ws::ChangeKind::Undo, "undo", ws::Actor::user());
    if (!undo.ok()) std::fprintf(stderr, "%s: %s\n", undo.error().code.c_str(), undo.error().message.c_str());
    CHECK(undo.ok());
    auto a4 = tracker.update(s, "assist");
    CHECK(a4.ok() && a4.value().of(n4) == NoteAuthor::Model && count(a4.value(), NoteAuthor::Model) == 3);
    // Lock-only change by the agent's role would need rights; a person's lock change keeps every author.
    auto lock = apply(s, "assist", ws::Actor::user(), ws::ChangeKind::LockChange, {}, [&](Composition& c) {
        for (auto& n : c.tracks[0].notes)
            if (n.id == n4) n.locked = true;
    });
    CHECK(lock.ok());
    auto a5 = tracker.update(s, "assist");
    CHECK(a5.ok() && a5.value() == a4.value());
    // Track line for the shown song.
    const Composition now = s.snapshot("assist").value().envelope.score;
    CHECK(trackAuthorshipText(a5.value(), now, now.tracks[0].id) == "Track Lead: 14 notes by a person, 3 by a model");
    return 0;
}

}  // namespace

MG_TEST_MAIN(pianoroll_authorship_check) {
    if (int r = checkFold(); r != 0) return r;
    if (int r = checkWorkspace(); r != 0) return r;
    std::printf("pianoroll_authorship_check: OK\n");
    return 0;
}
