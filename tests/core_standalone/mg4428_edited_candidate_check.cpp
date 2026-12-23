// MG-4428: a person edits a kept candidate of a model and applies it. The notes they wrote or changed carry the person's
// mark, the untouched ones the model's (specs/4428-mg-4428-edited-candidate-marks). Qt-free, in-memory song workspaces,
// planted candidates of a stand-in model; no provider, no network.
//   mg4428_edited_candidate_check rule     which notes a version gives to the person, the model and nobody
//   mg4428_edited_candidate_check edits    one edit, two in a row, undo and redo, new opening, discarded parent and child
//   mg4428_edited_candidate_check stored   records and approvals of before, offline engines, damaged and missing records
#include "mg_test_main.h"
#include <algorithm>
#include <cstdio>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "damaged_candidate_plant.h"
#include "midigenesis/generators/edit.h"
#include "midigenesis/orchestration/candidate_flow.h"
#include "midigenesis/pianoroll/authorship.h"
#include "midigenesis/workspace/ai_provenance.h"
#include "midigenesis/workspace/approval_author.h"
#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
using roll::NoteAuthor;

constexpr const char* kModel = "stand-in-model";

// 8 notes, one on each beat.
Composition song8() {
    Composition c;
    c.title = "Two authors";
    Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    for (int i = 0; i < 8; ++i) t.notes.push_back({c.allocateId(), i * 480, 200, 60 + i, 90});
    c.tracks.push_back(t);
    return c;
}

Note& noteAt(Composition& c, Tick start) {
    for (auto& n : c.tracks[0].notes)
        if (n.start == start) return n;
    return c.tracks[0].notes.front();
}
void addNote(Composition& c, Tick start, int pitch) { c.tracks[0].notes.push_back({c.allocateId(), start, 100, pitch, 80}); }

// The marks of the song's notes in the order of their start: P person, A model, ? unknown.
std::string letters(const roll::NoteAuthorship& a, const Composition& c) {
    std::vector<Note> notes = c.tracks[0].notes;
    std::sort(notes.begin(), notes.end(), [](const Note& x, const Note& y) { return x.start < y.start; });
    std::string out;
    for (const auto& n : notes) out += a.of(n.id) == NoteAuthor::Model ? 'A' : a.of(n.id) == NoteAuthor::Person ? 'P' : '?';
    return out;
}

struct Song {
    ws::MemoryWorkspaceStore store;
    std::optional<ws::WorkspaceService> svc;
    roll::AuthorshipTracker kept;  // reads after every change, as the piano roll does

    bool make() {
        auto made = ws::WorkspaceService::create(store, "Two authors");
        if (!made.ok()) return false;
        svc.emplace(std::move(made).take());
        auto head = svc->snapshot("main").value();
        auto env = ws::envelopeFromScore(song8(), head.envelope.constraints);
        if (!env.ok()) return false;
        ws::ChangeRequest r;
        r.branch = "main";
        r.baseToken = head.token.str();
        r.proposed = std::move(env).take();
        r.kind = ws::ChangeKind::ManualEdit;
        r.reason = "the person's song";
        return svc->commit(r, ws::Actor::user()).ok() && marks() == "PPPPPPPP";
    }
    ws::Snapshot head() { return svc->snapshot("main").value(); }
    Composition score() { return head().envelope.score; }
    // The marks of the head; a reader that kept its state and a new one must agree.
    std::string marks() {
        const Composition now = score();
        const auto a = kept.update(*svc, "main", nullptr, orch::approvalAuthorLookup(*svc));
        roll::AuthorshipTracker fresh;
        const auto b = fresh.update(*svc, "main", nullptr, orch::approvalAuthorLookup(*svc));
        if (!a.ok() || !b.ok()) return "not read";
        if (!(a.value() == b.value())) return "the two readers differ";
        return letters(a.value(), now);
    }
    // The model named by the export's AI mark; empty: no mark.
    std::string exportMark() {
        const auto m = ws::aiProvenanceMark(*svc, head(), orch::approvalAuthorLookup(*svc));
        if (!m) return {};
        return m->models.size() == 1 ? m->models.front() : "several";
    }
    orch::CandidateFlow flow() { return orch::CandidateFlow::open(*svc, "main").value(); }
    // A candidate on the head: notes 3 to 6 a tone up and one note added after note 1.
    std::string keepCandidate(orch::CandidateSource source, bool named, edit::CandidateDetails d = {}) {
        const auto h = head();
        Composition r = h.envelope.score;
        for (Tick t : {960, 1440, 1920, 2400}) noteAt(r, t).pitch += 2;
        addNote(r, 240, 72);
        edit::RegenScope s;
        s.tracks = {r.tracks[0].id};
        s.begin = 0;
        s.end = 3840;
        auto p = edit::makeScopedProposal(h.envelope.score, h.token.str(), r, s);
        if (!p.ok()) return {};
        if (d.tool.empty()) d.tool = "planted.section_edit";
        if (named) d.parameters["provider"] = kModel;
        auto id = flow().keep(p.value(), d, source);
        if (!id.ok()) std::fprintf(stderr, "keep: %s\n", id.error().message.c_str());
        return id.ok() ? id.value() : std::string();
    }
    // The person's edit of a kept candidate, as the window and the command line keep it.
    std::string keepEdit(const std::string& parent, const std::function<void(Composition&)>& change) {
        auto f = flow();
        const Composition* from = f.resultOf(parent);
        if (!from) return {};
        Composition r = *from;
        change(r);
        edit::CandidateDetails d;
        d.tool = "person.edit";
        d.parameters = {{"surface", "command line"}};
        auto id = f.keepEdit(parent, r, d, orch::CandidateSource::Tool);
        if (!id.ok()) std::fprintf(stderr, "keepEdit: %s\n", id.error().message.c_str());
        return id.ok() ? id.value() : std::string();
    }
    bool apply(const std::string& id) {
        auto done = flow().apply(id, ws::Actor::user(), "apply candidate");
        if (!done.ok()) std::fprintf(stderr, "apply: %s\n", done.error().message.c_str());
        return done.ok();
    }
    std::string provider() {
        const auto m = svc->revisionMetadata(head().revision.id.str());
        if (!m.ok()) return "not read";
        return m->provider ? m->provider->profile + " " + m->provider->model : std::string();
    }
    bool back(const std::string& revision, ws::ChangeKind kind) {
        return svc->restore("main", head().token.str(), revision, kind, "back", ws::Actor::user()).ok();
    }
    std::string recordOf(const std::string& id) {
        const auto f = flow();
        const auto* c = f.find(id);
        return c ? test4186::recordBytes(*svc, c->blobHash) : std::string();
    }
};

void firstEdit(Composition& c) {
    noteAt(c, 1440).pitch += 1;  // a note of the model
    addNote(c, 720, 50);
}

// ------------------------------------------------------------------------------------------------------------ rule

int checkRule() {
    const Composition a = song8();
    Composition b = a;
    noteAt(b, 480).pitch += 2;
    noteAt(b, 960).velocity = 40;
    noteAt(b, 1440).locked = true;  // a lock is no change of a note
    addNote(b, 100, 70);
    const StableId pitch = noteAt(b, 480).id, loud = noteAt(b, 960).id, lock = noteAt(b, 1440).id, added = noteAt(b, 100).id;
    CHECK((roll::changedNotes(a, b) == std::vector<StableId>{pitch, loud, added}));  // ascending: the added note has the highest number
    CHECK(roll::changedNotes(b, b).empty());
    CHECK(roll::changedNotes(Composition{}, a).size() == 8);

    roll::AuthoredVersion first{a, NoteAuthor::Unknown, {}};
    roll::AuthoredVersion edited{b, NoteAuthor::Model, {}, {pitch, lock}};
    const auto m = roll::noteAuthorship({first, edited});
    CHECK(m.of(pitch) == NoteAuthor::Person && m.of(loud) == NoteAuthor::Model && m.of(added) == NoteAuthor::Model);
    CHECK(m.of(lock) == NoteAuthor::Unknown);  // the version did not change it: its earlier author, whatever is recorded
    // The version before comes back, and then this one again.
    roll::AuthoredVersion undone{a, NoteAuthor::Person, 0}, redone{b, NoteAuthor::Person, 1};
    CHECK(roll::noteAuthorship({first, edited, undone}).of(pitch) == NoteAuthor::Unknown);
    CHECK(roll::noteAuthorship({first, edited, undone, redone}) == m);
    return 0;
}

// ----------------------------------------------------------------------------------------------------------- edits

int checkEdits() {
    {  // without an edit: as before
        Song s;
        CHECK(s.make());
        const auto p = s.keepCandidate(orch::CandidateSource::AiVerb, true);
        CHECK(!p.empty() && s.apply(p));
        CHECK(s.marks() == "PAPAAAAPP" && s.provider() == std::string("candidate.ai_verb ") + kModel && s.exportMark() == kModel);
    }
    {  // one edit; then undo, redo, undo of the candidate, discard and restore
        Song s;
        CHECK(s.make());
        const auto p = s.keepCandidate(orch::CandidateSource::AiVerb, true);
        const auto child = s.keepEdit(p, firstEdit);
        CHECK(!child.empty() && s.marks() == "PPPPPPPP");  // the song is not changed yet
        const std::string before = s.head().revision.id.str();
        CHECK(s.apply(child));
        const std::string applied = s.head().revision.id.str();
        CHECK(s.marks() == "PAPPAPAAPP");
        CHECK(s.provider() == std::string("candidate.edited ") + kModel && s.exportMark() == kModel);
        CHECK(s.svc->revisionMetadata(applied)->authorType == ws::ActorKind::User);
        CHECK(s.back(before, ws::ChangeKind::Undo) && s.marks() == "PPPPPPPP");
        CHECK(s.back(applied, ws::ChangeKind::Redo) && s.marks() == "PAPPAPAAPP");
        auto f = s.flow();
        CHECK(f.undo(child, ws::Actor::user()).ok() && f.discard(child).ok() && !s.flow().find(child));
        CHECK(s.marks() == "PPPPPPPP");
        CHECK(s.back(applied, ws::ChangeKind::Restore) && s.marks() == "PAPPAPAAPP");  // the discarded child is still read
        auto again = ws::WorkspaceService::open(s.store);  // a new opening
        CHECK(again.ok());
        s.svc.emplace(std::move(again).take());
        s.kept.reset();
        CHECK(s.marks() == "PAPPAPAAPP" && s.exportMark() == kModel);
    }
    {  // two edits in a row: the notes of both are the person's, also one set back to the model's value
        Song s;
        CHECK(s.make());
        const auto p = s.keepCandidate(orch::CandidateSource::AiVerb, true);
        const auto child = s.keepEdit(p, firstEdit);
        const auto second = s.keepEdit(child, [](Composition& c) {
            noteAt(c, 1440).pitch -= 1;
            noteAt(c, 1920).duration = 120;
        });
        CHECK(!second.empty() && s.apply(second));
        CHECK(s.marks() == "PAPPAPPAPP" && s.provider() == std::string("candidate.edited ") + kModel);
    }
    {  // the parent is discarded before the child is applied
        Song s;
        CHECK(s.make());
        const auto p = s.keepCandidate(orch::CandidateSource::AiVerb, true);
        const auto child = s.keepEdit(p, firstEdit);
        CHECK(s.flow().discard(p).ok() && s.apply(child) && s.marks() == "PAPPAPAAPP");
    }
    {  // the person removes a note of the model and copies another one to a new place
        Song s;
        CHECK(s.make());
        const auto p = s.keepCandidate(orch::CandidateSource::AiVerb, true);
        const auto child = s.keepEdit(p, [](Composition& c) {
            std::erase_if(c.tracks[0].notes, [](const Note& n) { return n.start == 240; });
            Note copy = noteAt(c, 960);
            copy.id = c.allocateId();
            copy.start = 1200;
            c.tracks[0].notes.push_back(copy);
        });
        CHECK(!child.empty() && s.apply(child) && s.marks() == "PPAPAAAPP");
    }
    {  // the person only removes a note of the model: the ones that remain are the model's
        Song s;
        CHECK(s.make());
        const auto p = s.keepCandidate(orch::CandidateSource::AiVerb, true);
        const auto child = s.keepEdit(p, [](Composition& c) { std::erase_if(c.tracks[0].notes, [](const Note& n) { return n.start == 240; }); });
        CHECK(!child.empty() && s.recordOf(child).find("\"personNotes\":[]") != std::string::npos);
        CHECK(s.apply(child) && s.marks() == "PPAAAAPP" && s.exportMark() == kModel);
    }
    {  // no note of the model is left: the marks show the person, the version still names the model
        Song s;
        CHECK(s.make());
        const auto p = s.keepCandidate(orch::CandidateSource::AiVerb, true);
        const auto child = s.keepEdit(p, [](Composition& c) {
            for (Tick t : {240, 960, 1440, 1920, 2400}) noteAt(c, t).velocity = 33;
        });
        CHECK(!child.empty() && s.apply(child) && s.marks() == "PPPPPPPPP" && s.exportMark() == kModel);
    }
    {  // a model that is not named
        Song s;
        CHECK(s.make());
        const auto child = s.keepEdit(s.keepCandidate(orch::CandidateSource::AiVerb, false), firstEdit);
        CHECK(!child.empty() && s.apply(child));
        CHECK(s.marks() == "PAPPAPAAPP" && s.provider() == "candidate.edited unknown-model" && s.exportMark() == "unknown model");
    }
    return 0;
}

// ---------------------------------------------------------------------------------------------------------- stored

// `record` with `editedBy` replaced; nullopt leaves the field out.
std::string withEdit(const std::string& record, const std::optional<Json>& edit) {
    const Json from = Json::parse(record).value();
    Json to = Json::object();
    for (const auto& [k, v] : from.asObject())
        if (k != "editedBy") to[k] = v;
    if (edit) to["editedBy"] = *edit;
    return to.dump();
}

int checkStored() {
    {  // an offline engine's candidate: no model, no field, no mark
        Song s;
        CHECK(s.make());
        const auto p = s.keepCandidate(orch::CandidateSource::Variant, false);
        const auto child = s.keepEdit(p, firstEdit);
        CHECK(!child.empty() && s.recordOf(p).find("editedBy") == std::string::npos && s.recordOf(child).find("editedBy") == std::string::npos);
        CHECK(s.apply(child) && s.marks() == "PPPPPPPPPP" && s.provider().empty() && s.exportMark().empty());
    }
    {  // a child kept before this feature (no field) is applied and read as before; so is its approval
        Song s;
        CHECK(s.make());
        const auto p = s.keepCandidate(orch::CandidateSource::AiVerb, true);
        CHECK(s.recordOf(p).find("editedBy") == std::string::npos);
        edit::CandidateDetails d;
        d.tool = "person.edit";
        d.parentIds = {p};
        d.parameters = {{"surface", "studio"}};
        const auto old = s.keepCandidate(orch::CandidateSource::Tool, false, d);
        CHECK(!old.empty() && s.recordOf(old).find("editedBy") == std::string::npos);
        CHECK(s.apply(old) && s.provider().empty() && s.marks() == "PPPPPPPPP" && s.exportMark().empty());
    }
    Song s;
    CHECK(s.make());
    const auto child = s.keepEdit(s.keepCandidate(orch::CandidateSource::AiVerb, true), firstEdit);
    const std::string record = s.recordOf(child);
    const auto parsed = orch::flowCandidateFromJson(Json::parse(record).value());
    CHECK(parsed.ok() && parsed->candidate.edit && parsed->candidate.edit->model == kModel && parsed->candidate.edit->personNotes.size() == 2);
    CHECK(orch::flowCandidateToJson(parsed->candidate, parsed->base, parsed->result).dump() == record);
    CHECK(orch::flowCandidateFromJson(Json::parse(withEdit(record, std::nullopt)).value()).ok());  // the rest is as before
    // Malformed: each is a damaged record.
    const std::string a = std::to_string(parsed->candidate.edit->personNotes[0]), b = std::to_string(parsed->candidate.edit->personNotes[1]);
    const std::string notes = "[\"" + a + "\",\"" + b + "\"]";
    const std::vector<std::string> malformed = {
        "17", "{}", "{\"model\":\"m\"}", "{\"personNotes\":" + notes + "}", "{\"model\":\"\",\"personNotes\":" + notes + "}",
        "{\"model\":\"two words\",\"personNotes\":" + notes + "}", "{\"model\":7,\"personNotes\":" + notes + "}",
        "{\"model\":\"m\",\"personNotes\":[\"999999\"]}", "{\"model\":\"m\",\"personNotes\":[\"" + b + "\",\"" + a + "\"]}",
        "{\"model\":\"m\",\"personNotes\":[\"" + a + "\",\"" + a + "\"]}", "{\"model\":\"m\",\"personNotes\":[" + a + "]}",
        "{\"model\":\"m\",\"personNotes\":" + notes + ",\"more\":1}"};
    for (const std::string& bad : malformed) {
        const auto r = orch::flowCandidateFromJson(Json::parse(withEdit(record, Json::parse(bad).value())).value());
        if (r.ok() || r.error().code != "candidate.record") std::fprintf(stderr, "accepted: %s\n", bad.c_str());
        CHECK(!r.ok() && r.error().code == "candidate.record");
    }
    {  // a damaged child is listed as such and not applied; a version that came from it has unknown authors
        Song d;
        CHECK(d.make());
        const std::string id = "edited-damaged";
        const std::string branch = d.head().branch.id.str();
        CHECK(test4186::plantKept(*d.svc, branch, id, withEdit(record, Json::parse("{\"model\":\"m\"}").value())));
        auto f = d.flow();
        CHECK(f.damaged().size() == 1 && f.damaged().front().code == "candidate.record" && !f.apply(id, ws::Actor::user(), "apply").ok());
        const auto events = test4186::eventIds(*d.svc);
        for (const std::string& from : {id, std::string("never-kept")}) {
            const auto h = d.head();
            Composition r = h.envelope.score;
            noteAt(r, 960).pitch += 1;
            ws::ChangeRequest req;
            req.branch = "main";
            req.baseToken = h.token.str();
            req.proposed = ws::applyManualEdit(h.envelope, r, "planted").value();
            req.kind = ws::ChangeKind::Approval;
            req.reason = orch::candidateChangeLabel("apply candidate", from);
            req.provider = ws::ProviderRef{ws::kEditedCandidateProfile, kModel};
            CHECK(d.svc->commit(req, ws::Actor::user()).ok());
            CHECK(d.marks() == "PP?PPPPP" && d.exportMark() == kModel);
        }
        CHECK(test4186::eventIds(*d.svc).size() == events.size() + 2);  // the two versions; reading wrote nothing
    }
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(mg4428_edited_candidate_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    const int failed = mode == "rule" ? checkRule() : mode == "edits" ? checkEdits() : mode == "stored" ? checkStored() : 2;
    if (failed) return failed;
    std::printf("mg4428_edited_candidate_check: OK %s\n", mode.c_str());
    return 0;
}
