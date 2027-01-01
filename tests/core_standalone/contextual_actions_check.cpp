// Qt-free MG-594 contextual AI actions check: links only mg_core, runs in every preset including core-only. Over the
// 20-bar mode song plus a locked Keys track and a Lead track (memory store): editor contexts resolve to exact targets
// (locked tracks excluded and named), requests are validated, previews write nothing and equal what is stored, every
// action creates candidates held in the approval inbox while the branch head stays unchanged, approving equals the
// preview, stale / agent / read-only / no-change / unavailable-provider refusals store nothing, the provider route uses
// only a scripted mock seam (labelled mock) with the dispatch record written before the call, out-of-region replies are
// refused and seam errors recorded as failed, records replay as interrupted / uncertain without resending, and locked
// notes never change. Nothing is sent to any provider.
#include "mg_test_main.h"
#include <algorithm>
#include <cstdio>
#include <string>

#include "midigenesis/core/region_locks.h"
#include "midigenesis/orchestration/approval_inbox.h"
#include "midigenesis/orchestration/candidate_store.h"
#include "midigenesis/orchestration/contextual_actions.h"
#include "midigenesis/orchestration/parallel_roles.h"
#include "session_mode_fixture.h"

using namespace mg;
using namespace mg::orch;
using namespace mg::ws;

#define CA_CHECK(x) do { if (!(x)) return std::string("check failed: ") + #x + " (line " + std::to_string(__LINE__) + ")"; } while (0)

namespace {

constexpr Tick kBar = mgtest::kModeBar;

Composition actionSong() {
    Composition c = mgtest::modeSong();
    Track keys;
    keys.id = c.allocateId();
    keys.name = "Keys";
    keys.role = TrackRole::Chords;
    keys.locked = true;
    for (int b = 4; b < 8; ++b) {
        Note n;
        n.id = c.allocateId();
        n.start = b * kBar;
        n.duration = kBar;
        n.pitch = 60;
        keys.notes.push_back(n);
    }
    c.tracks.push_back(keys);
    Track lead;
    lead.id = c.allocateId();
    lead.name = "Lead";
    lead.role = TrackRole::Lead;
    lead.channel = 1;
    for (int b = 4; b < 8; ++b) {
        Note n;
        n.id = c.allocateId();
        n.start = b * kBar + kBar / 4;
        n.duration = kBar / 4;
        n.pitch = 72;
        n.velocity = b == 7 ? 127 : 80;
        lead.notes.push_back(n);
    }
    c.tracks.push_back(lead);
    return c;
}

const Track& trackNamed(const Composition& c, const std::string& name) {
    for (const auto& t : c.tracks)
        if (t.name == name) return t;
    return c.tracks.front();
}

struct World {
    MemoryWorkspaceStore store;
    IdGenerator ids;
    std::optional<WorkspaceService> song;
    std::optional<SessionService> sessions;
    std::optional<ContextActionService> actions;
    Composition base;
    std::string error;
    World() {
        song.emplace(WorkspaceService::create(store, "actions", ids).take());
        auto person = DocumentBridge::attach(*song).take();
        if (!person.edit(actionSong(), "seed").ok()) error = "seed edit";
        base = song->snapshot("main").value().envelope.score;
        sessions.emplace(store, ids, mgtest::StepClock{});
        actions.emplace(*song, *sessions, ids, mgtest::StepClock{});
    }
    std::string head() { return song->snapshot("main").value().revision.id.str(); }
    std::size_t events() { return store.read().value()->events(100000).value().size(); }
    std::vector<StableId> notesIn(const std::string& track, int fromBar, int toBar) const {
        std::vector<StableId> out;
        for (const auto& n : trackNamed(base, track).notes)
            if (n.start >= (fromBar - 1) * kBar && n.start < toBar * kBar) out.push_back(n.id);
        return out;
    }
};

ContextActionRequest selectionRequest(const World& w, ContextActionKind action) {
    ContextActionRequest r;
    r.action = action;
    r.target = ContextTargetKind::Selection;
    r.context.surface = ContextSurface::LayeredRoll;
    r.context.notes = w.notesIn("Bass", 5, 6);
    r.seed = 7;
    return r;
}

bool inInbox(World& w, const std::string& candidate) {
    auto inbox = buildApprovalInbox(*w.song, *w.sessions);
    if (!inbox.ok()) return false;
    for (const auto& i : inbox.value().items)
        if (i.kind == InboxItemKind::Patch && i.candidate == candidate) return true;
    return false;
}

std::string targets() {
    World w;
    CA_CHECK(w.error.empty());
    const Composition& s = w.base;
    EditorContext ctx;
    ctx.notes = w.notesIn("Bass", 5, 6);
    auto sel = resolveContextTarget(s, ctx, ContextTargetKind::Selection);
    CA_CHECK(sel.ok());
    CA_CHECK(sel.value().fromBar == 5 && sel.value().toBar == 6);
    CA_CHECK(sel.value().tracks == std::vector<std::string>{"Bass"});
    CA_CHECK(sel.value().notes.size() == 2);
    CA_CHECK(sel.value().label.find("bars 5-6") != std::string::npos);

    // A selection with a locked note: the locked track is excluded and named.
    EditorContext mixed = ctx;
    for (auto id : w.notesIn("Keys", 5, 5)) mixed.notes.push_back(id);
    auto m = resolveContextTarget(s, mixed, ContextTargetKind::Selection);
    CA_CHECK(m.ok());
    CA_CHECK(m.value().tracks == std::vector<std::string>{"Bass"});
    CA_CHECK(m.value().lockedTracks == std::vector<std::string>{"Keys"});
    CA_CHECK(m.value().notes.size() == 2);

    EditorContext onlyLocked;
    onlyLocked.notes = w.notesIn("Keys", 5, 6);
    auto l = resolveContextTarget(s, onlyLocked, ContextTargetKind::Selection);
    CA_CHECK(!l.ok() && l.error().code == "ctx.locked");
    auto e = resolveContextTarget(s, EditorContext{}, ContextTargetKind::Selection);
    CA_CHECK(!e.ok() && e.error().code == "ctx.empty");

    EditorContext section;
    section.surface = ContextSurface::Timeline;
    section.fromBar = 5;
    section.toBar = 12;
    auto sec = resolveContextTarget(s, section, ContextTargetKind::Section);
    CA_CHECK(sec.ok());
    CA_CHECK(sec.value().fromBar == 5 && sec.value().toBar == 12);
    CA_CHECK((sec.value().tracks == std::vector<std::string>{"Bass", "Lead"}));
    CA_CHECK(sec.value().lockedTracks == std::vector<std::string>{"Keys"});
    auto noSection = resolveContextTarget(s, ctx, ContextTargetKind::Section);
    CA_CHECK(noSection.ok());  // the selection's bars stand in for a section when no range is given
    auto badBars = resolveContextTarget(s, EditorContext{ContextSurface::Timeline, {}, {}, 0, 7, 3}, ContextTargetKind::Section);
    CA_CHECK(!badBars.ok() && badBars.error().code == "ctx.bars");

    EditorContext track;
    track.activeTrack = trackNamed(s, "Bass").id;
    auto t = resolveContextTarget(s, track, ContextTargetKind::Track);
    CA_CHECK(t.ok());
    CA_CHECK(t.value().fromBar == 1 && t.value().toBar == 20);
    CA_CHECK(t.value().tracks == std::vector<std::string>{"Bass"});
    track.activeTrack = trackNamed(s, "Keys").id;
    auto lt = resolveContextTarget(s, track, ContextTargetKind::Track);
    CA_CHECK(!lt.ok() && lt.error().code == "ctx.locked");

    auto avail = contextTargets(s, ctx);
    CA_CHECK(avail.size() == 3);
    CA_CHECK(avail[0].kind == ContextTargetKind::Selection && avail[0].available);
    CA_CHECK(avail[2].kind == ContextTargetKind::Track && avail[2].available);  // the selection's track
    auto none = contextTargets(s, EditorContext{});
    CA_CHECK(none.size() == 3 && !none[0].available && none[0].code == "ctx.empty" && !none[0].reason.empty());
    CA_CHECK(contextActionLabel(ContextActionKind::Vary, ContextTargetKind::Section) == "Vary section");
    return {};
}

std::string validation() {
    World w;
    auto code = [](const ContextActionRequest& r) { return validateContextRequest(r).ok() ? std::string("ok") : validateContextRequest(r).error().code; };
    auto r = selectionRequest(w, ContextActionKind::Regenerate);
    CA_CHECK(code(r) == "ok");
    r.count = 2;
    CA_CHECK(code(r) == "ctx.count");
    r = selectionRequest(w, ContextActionKind::Vary);
    r.count = 8;
    CA_CHECK(code(r) == "ok");
    r.count = 9;
    CA_CHECK(code(r) == "ctx.count");
    r.count = 0;
    CA_CHECK(code(r) == "ctx.count");
    r = selectionRequest(w, ContextActionKind::Regenerate);
    r.seed = kMaxContextSeed + 1;
    CA_CHECK(code(r) == "ctx.seed");
    r = selectionRequest(w, ContextActionKind::Revise);
    CA_CHECK(code(r) == "ctx.edit");
    r.edit = NativeCorrection{NativeCorrectionKind::Transpose, 2};
    CA_CHECK(code(r) == "ok");
    r.route = ContextRoute::Provider;
    r.providerProfile = "pp_0011223344556677";
    r.text = "higher";
    CA_CHECK(code(r) == "ctx.edit");
    r.edit.reset();
    CA_CHECK(code(r) == "ok");
    r.text.clear();
    CA_CHECK(code(r) == "ctx.text");
    r.text = std::string(kMaxContextTextBytes + 1, 'a');
    CA_CHECK(code(r) == "ctx.text");
    r.text = "higher";
    r.providerProfile = "offline";
    CA_CHECK(code(r) == "ctx.profile");
    r.providerProfile = "sk-ant-fake-not-a-profile";
    CA_CHECK(code(r) == "ctx.profile");
    r = selectionRequest(w, ContextActionKind::Regenerate);
    r.providerProfile = "pp_0011223344556677";
    CA_CHECK(code(r) == "ctx.profile");  // offline route names no provider
    return {};
}

std::string regenerateSelection() {
    World w;
    CA_CHECK(w.error.empty());
    const auto req = selectionRequest(w, ContextActionKind::Regenerate);
    const std::string head = w.head();
    const std::size_t before = w.events();
    auto p = w.actions->preview("main", req, false);
    CA_CHECK(p.ok());
    CA_CHECK(w.events() == before && w.head() == head);  // the preview writes nothing
    CA_CHECK(p.value().alternatives.size() == 1);
    CA_CHECK(p.value().alternatives[0].outcome == "change");
    CA_CHECK(p.value().changing() == 1);
    CA_CHECK(p.value().routeText.find("offline") != std::string::npos);
    CA_CHECK(p.value().engine.find("MG-113") != std::string::npos);
    CA_CHECK(p.value().text().find("bars 5-6") != std::string::npos);
    CA_CHECK(p.value().digest.size() == 64);
    CA_CHECK(p.value().base.str() == head);
    // Deterministic: the same request previews the same.
    auto p2 = w.actions->preview("main", req, false);
    CA_CHECK(p2.ok() && p2.value().digest == p.value().digest && p2.value().alternatives[0].patch == p.value().alternatives[0].patch);

    // Refusals before anything is stored.
    auto agent = w.actions->create("main", req, p.value().digest, TaskActor::agent("bass_specialist"));
    CA_CHECK(!agent.ok() && agent.error().code == "ctx.not_permitted");
    auto stale = w.actions->create("main", req, std::string(64, '0'), TaskActor::user());
    CA_CHECK(!stale.ok() && stale.error().code == "ctx.stale");
    auto other = req;
    other.seed = 8;
    auto changed = w.actions->create("main", other, p.value().digest, TaskActor::user());
    CA_CHECK(!changed.ok() && changed.error().code == "ctx.stale");
    w.store.setReadOnly(true);
    auto ro = w.actions->create("main", req, p.value().digest, TaskActor::user());
    CA_CHECK(!ro.ok() && ro.error().code == "ws.service.read_only");
    w.store.setReadOnly(false);
    CA_CHECK(w.events() == before);

    auto v = w.actions->create("main", req, p.value().digest, TaskActor::user());
    CA_CHECK(v.ok());
    CA_CHECK(v.value().state == ContextActionState::Stored);
    CA_CHECK(v.value().candidates.size() == 1);
    CA_CHECK(w.head() == head);  // never a direct write to main
    auto loaded = loadCandidate(*w.song, v.value().candidates[0]);
    CA_CHECK(loaded.ok());
    CA_CHECK(loaded.value().patch == p.value().alternatives[0].patch);  // what was previewed is what is stored
    CA_CHECK(loaded.value().record.candidateBranch.rfind("candidate/", 0) == 0);
    CA_CHECK(!loaded.value().record.provenance.mock && loaded.value().record.provenance.providerProfile == "offline");
    CA_CHECK(inInbox(w, v.value().candidates[0]));
    // Locked Keys notes are byte-identical in the candidate.
    CA_CHECK(trackNamed(loaded.value().envelope.score, "Keys").notes == trackNamed(w.base, "Keys").notes);
    // Notes outside bars 5-6 are unchanged.
    for (const auto& add : loaded.value().patch.add) CA_CHECK(add.start >= 4 * kBar && add.start < 6 * kBar && add.track == "Bass");

    // The person approves it in the inbox: main gets exactly the candidate.
    auto inbox = buildApprovalInbox(*w.song, *w.sessions).take();
    const InboxItem* item = nullptr;
    for (const auto& i : inbox.items)
        if (i.candidate == v.value().candidates[0]) item = &i;
    CA_CHECK(item);
    ApprovalInboxActions decide(*w.song, *w.sessions, w.ids, mgtest::StepClock{});
    auto d = decide.decide(*item, DecisionChoice::Approve, TaskActor::user(), "sounds right");
    CA_CHECK(d.ok());
    auto after = w.song->snapshot("main").value();
    CA_CHECK(after.revision.id.str() != head);
    CA_CHECK(after.revision.envelopeHash == loaded.value().record.candidateHash);

    // Listing from records.
    auto all = w.actions->list();
    CA_CHECK(all.ok() && all.value().size() == 1);
    CA_CHECK(all.value()[0].id == v.value().id && all.value()[0].state == ContextActionState::Stored);
    CA_CHECK(all.value()[0].candidates == v.value().candidates);
    CA_CHECK(!all.value()[0].instruction.empty());
    CA_CHECK(all.value()[0].stateText().find("stored") != std::string::npos);
    auto one = w.actions->load(v.value().id);
    CA_CHECK(one.ok() && one.value().task == v.value().task);
    CA_CHECK(!w.actions->load("evt_missing").ok() && w.actions->load("evt_missing").error().code == "ctx.unknown");
    return {};
}

std::string varySection() {
    World w;
    ContextActionRequest r;
    r.action = ContextActionKind::Vary;
    r.target = ContextTargetKind::Section;
    r.context.surface = ContextSurface::Timeline;
    r.context.fromBar = 5;
    r.context.toBar = 8;
    r.count = 3;
    r.seed = 40;
    const std::string head = w.head();
    auto p = w.actions->preview("main", r, false);
    CA_CHECK(p.ok());
    CA_CHECK(p.value().alternatives.size() == 3);
    CA_CHECK(p.value().alternatives[0].seed == 40 && p.value().alternatives[2].seed == 42);
    CA_CHECK(p.value().target.lockedTracks == std::vector<std::string>{"Keys"});
    CA_CHECK(p.value().text().find("Keys") != std::string::npos);
    auto v = w.actions->create("main", r, p.value().digest, TaskActor::user());
    CA_CHECK(v.ok());
    CA_CHECK(v.value().state == ContextActionState::Stored);
    CA_CHECK(!v.value().candidates.empty() && v.value().candidates.size() <= 3);
    CA_CHECK(w.head() == head);
    for (const auto& c : v.value().candidates) {
        auto l = loadCandidate(*w.song, c);
        CA_CHECK(l.ok());
        CA_CHECK(trackNamed(l.value().envelope.score, "Keys").notes == trackNamed(w.base, "Keys").notes);
        CA_CHECK(inInbox(w, c));
    }
    return {};
}

std::string reviseSelection() {
    World w;
    ContextActionRequest r;
    r.action = ContextActionKind::Revise;
    r.target = ContextTargetKind::Selection;
    r.context.surface = ContextSurface::ClassicRoll;
    r.context.notes = w.notesIn("Lead", 5, 6);
    for (auto id : w.notesIn("Keys", 5, 5)) r.context.notes.push_back(id);
    r.edit = NativeCorrection{NativeCorrectionKind::Transpose, 2};
    r.text = "lift the lead line";
    auto p = w.actions->preview("main", r, false);
    CA_CHECK(p.ok());
    CA_CHECK(p.value().alternatives.size() == 1);
    CA_CHECK(p.value().alternatives[0].modified == 2 && p.value().alternatives[0].added == 0);
    CA_CHECK(p.value().engine.find("MG-456") != std::string::npos);
    const std::string head = w.head();
    auto v = w.actions->create("main", r, p.value().digest, TaskActor::user());
    CA_CHECK(v.ok() && v.value().state == ContextActionState::Stored && v.value().candidates.size() == 1);
    auto l = loadCandidate(*w.song, v.value().candidates[0]);
    CA_CHECK(l.ok());
    CA_CHECK(l.value().patch.modify.size() == 2);
    for (const auto& m : l.value().patch.modify) CA_CHECK(m.pitch && *m.pitch == 74);
    CA_CHECK(trackNamed(l.value().envelope.score, "Keys").notes == trackNamed(w.base, "Keys").notes);
    CA_CHECK(w.head() == head);

    // Nothing changes: velocity +10 on a note already at 127.
    ContextActionRequest flat = r;
    flat.context.notes = w.notesIn("Lead", 8, 8);
    flat.edit = NativeCorrection{NativeCorrectionKind::Velocity, 10};
    auto fp = w.actions->preview("main", flat, false);
    CA_CHECK(fp.ok() && fp.value().changing() == 0);
    const std::size_t before = w.events();
    auto none = w.actions->create("main", flat, fp.value().digest, TaskActor::user());
    CA_CHECK(!none.ok() && none.error().code == "ctx.no_change");
    CA_CHECK(w.events() == before);
    return {};
}

// MG-5404: the first bass note of bar 5 starts 2 ticks early. Bars 5-6 made again take it with them and the person can keep the result;
// a correction of bar 4 leaves it alone and works.
std::string earlyFirstNote() {
    World w;
    CA_CHECK(w.error.empty());
    Composition c = w.base;
    StableId early = 0;
    for (auto& t : c.tracks)
        for (auto& n : t.notes)
            if (t.name == "Bass" && n.start == 4 * kBar) {
                n.start -= 2;
                n.duration += 2;
                early = n.id;
            }
    CA_CHECK(early);
    auto person = DocumentBridge::attach(*w.song);
    CA_CHECK(person.ok() && person.value().edit(c, "a little early").ok());
    ContextActionRequest r;
    r.action = ContextActionKind::Regenerate;
    r.target = ContextTargetKind::Section;
    r.context.surface = ContextSurface::Timeline;
    r.context.fromBar = 5;
    r.context.toBar = 6;
    for (const auto& t : c.tracks)
        if (t.name == "Bass") r.context.tracks = {t.id};
    r.seed = 7;
    auto p = w.actions->preview("main", r, false);
    CA_CHECK(p.ok() && p.value().alternatives.size() == 1);
    std::printf("early first note: %s %s\n", p.value().alternatives[0].outcome.c_str(), p.value().alternatives[0].reason.c_str());
    CA_CHECK(p.value().alternatives[0].outcome == "change");
    auto v = w.actions->create("main", r, p.value().digest, TaskActor::user());
    CA_CHECK(v.ok() && v.value().state == ContextActionState::Stored && v.value().candidates.size() == 1);
    auto l = loadCandidate(*w.song, v.value().candidates[0]);
    CA_CHECK(l.ok());
    const auto& gone = l.value().patch.remove;
    CA_CHECK(std::find(gone.begin(), gone.end(), early) != gone.end());

    ContextActionRequest softer = r;
    softer.action = ContextActionKind::Revise;
    softer.context.fromBar = softer.context.toBar = 4;
    softer.edit = NativeCorrection{NativeCorrectionKind::Velocity, -10};
    auto s = w.actions->preview("main", softer, false);
    CA_CHECK(s.ok() && s.value().alternatives.size() == 1);
    CA_CHECK(s.value().alternatives[0].outcome == "change" && s.value().alternatives[0].modified == 1);
    return {};
}

ContextActionRequest providerRequest(const World& w) {
    auto r = selectionRequest(w, ContextActionKind::Regenerate);
    r.route = ContextRoute::Provider;
    r.providerProfile = "pp_0011223344556677";
    r.model = "mock-model";
    r.mock = true;
    r.text = "a busier bass in bars 5-6";
    return r;
}

ContextProviderSeam addingSeam(World& w, int& calls, bool& dispatchFirst, int bar) {
    return [&w, &calls, &dispatchFirst, bar](const ContextProviderCall& call) -> Result<ContextProviderReply> {
        ++calls;
        // The dispatch record exists before the call.
        auto evs = w.store.read().value()->events(100000).value();
        dispatchFirst = !evs.empty() && evs.front().kind == kContextDispatchEvent;
        if (call.payload.empty() || call.payloadHash.size() != 64 || !call.mock) return Error{"test.call", "bad call"};
        NotePatch p;
        p.add = {NoteAdd{"Bass", 47, (bar - 1) * kBar + kBar / 2, kBar / 4, 90}};
        ContextProviderReply reply;
        reply.roleResults = {roleResultDocument("scripted mock reply", {}, p)};
        reply.requests = 1;
        reply.tokens = std::nullopt;
        return reply;
    };
}

// MG-5098: region locks that cannot be read; with every chosen track locked too, an earlier refusal answers. Planted faults:
// 5098-part-says-unlock, 5098-locked-tracks-say-unlock.
std::string unreadableRegionLocks() {
    const std::string words = "the region locks of this song cannot be read, so nobody can tell what is protected. Remove them in the Region locks panel, or go back to a "
                              "version whose locks can be read, then ask again";
    World w;
    auto person = DocumentBridge::attach(*w.song).take();
    Composition broken = w.base;
    broken.metadata[kRegionLocksKey] = "{";
    CA_CHECK(person.edit(broken, "damaged").ok());
    const auto p = w.actions->preview("main", providerRequest(w), true);
    CA_CHECK(!p.ok() && p.error().code == "ctx.locked" && p.error().message == words);

    EditorContext keys;
    keys.activeTrack = trackNamed(broken, "Keys").id;
    const auto locked = resolveContextTarget(broken, keys, ContextTargetKind::Track);
    CA_CHECK(!locked.ok() && locked.error().code == "ctx.locked" && locked.error().message == words);
    const auto readable = resolveContextTarget(w.base, keys, ContextTargetKind::Track);
    CA_CHECK(!readable.ok() && readable.error().message.find("unlock one to use AI actions") != std::string::npos);
    return {};
}

std::string providerRoute() {
    World w;
    auto r = providerRequest(w);
    auto unavailable = w.actions->preview("main", r, false);
    CA_CHECK(!unavailable.ok() && unavailable.error().code == "ctx.provider_unavailable");
    auto p = w.actions->preview("main", r, true);
    CA_CHECK(p.ok());
    CA_CHECK(p.value().alternatives.empty());
    CA_CHECK(p.value().payloadHash.size() == 64 && !p.value().payload.empty());
    CA_CHECK(p.value().routeText.find("mock") != std::string::npos);
    // Only the in-scope notes travel: no Lead or Keys notes in the payload.
    CA_CHECK(p.value().payload.find("\"Lead\"") == std::string::npos);
    const std::size_t before = w.events();
    auto noSeam = w.actions->create("main", r, p.value().digest, TaskActor::user());
    CA_CHECK(!noSeam.ok() && noSeam.error().code == "ctx.provider_unavailable");
    CA_CHECK(w.events() == before);

    int calls = 0;
    bool dispatchFirst = false;
    const std::string head = w.head();
    auto v = w.actions->create("main", r, p.value().digest, TaskActor::user(), addingSeam(w, calls, dispatchFirst, 5));
    CA_CHECK(v.ok());
    CA_CHECK(calls == 1 && dispatchFirst);
    CA_CHECK(v.value().state == ContextActionState::Stored && v.value().dispatched);
    CA_CHECK(v.value().candidates.size() == 1);
    CA_CHECK(!v.value().tokens.has_value() && v.value().requests == 1);
    auto l = loadCandidate(*w.song, v.value().candidates[0]);
    CA_CHECK(l.ok() && l.value().record.provenance.mock && l.value().record.provenance.model == "mock-model");
    CA_CHECK(inInbox(w, v.value().candidates[0]));
    CA_CHECK(w.head() == head);

    // A reply outside the region is refused; the task fails; nothing waits.
    auto r2 = r;
    r2.seed = 99;
    auto p2 = w.actions->preview("main", r2, true).take();
    auto refused = w.actions->create("main", r2, p2.digest, TaskActor::user(), addingSeam(w, calls, dispatchFirst, 15));
    CA_CHECK(refused.ok() && refused.value().state == ContextActionState::Refused);
    CA_CHECK(refused.value().candidates.empty() && !refused.value().code.empty());
    auto sv = w.sessions->load(refused.value().session).value();
    CA_CHECK(sv.task(refused.value().task)->state == TaskState::Failed);

    // A seam error is recorded as failed.
    auto r3 = r;
    r3.seed = 100;
    auto p3 = w.actions->preview("main", r3, true).take();
    auto failing = [](const ContextProviderCall&) -> Result<ContextProviderReply> { return Error{"provider.unreachable", "mock: unreachable"}; };
    auto failed = w.actions->create("main", r3, p3.digest, TaskActor::user(), failing);
    CA_CHECK(failed.ok() && failed.value().state == ContextActionState::Failed && failed.value().code == "provider.unreachable");
    CA_CHECK(w.head() == head);
    return {};
}

std::string replay() {
    World w;
    auto req = selectionRequest(w, ContextActionKind::Regenerate);
    auto p = w.actions->preview("main", req, false).take();
    auto v = w.actions->create("main", req, p.digest, TaskActor::user());
    CA_CHECK(v.ok());
    // Simulate a stop after the action record (copy of the stored request) and after a dispatch record.
    std::string payload;
    for (const auto& e : w.store.read().value()->events(100000).value())
        if (e.kind == kContextActionEvent) payload = e.payload;
    CA_CHECK(!payload.empty());
    auto append = [&](const char* kind, const std::string& body) -> std::string {
        auto tx = w.store.write().take();
        auto id = w.ids.next<IdKind::Event>().take();
        (void)tx->appendEvent(EventRecord{id, kind, w.song->info().id.str(), body, UtcTime{1800000000000}});
        (void)tx->commit();
        return id.str();
    };
    const std::string interrupted = append(kContextActionEvent, payload);
    const std::string uncertain = append(kContextActionEvent, payload);
    Json d = Json::object();
    d["schema"] = Json(kContextDispatchSchema);
    d["action"] = Json(uncertain);
    d["payloadHash"] = Json(std::string(64, 'a'));
    append(kContextDispatchEvent, d.dump());
    auto all = w.actions->list();
    CA_CHECK(all.ok() && all.value().size() == 3);
    CA_CHECK(all.value()[1].id == interrupted && all.value()[1].state == ContextActionState::Interrupted);
    CA_CHECK(all.value()[2].id == uncertain && all.value()[2].state == ContextActionState::Uncertain && all.value()[2].dispatched);
    CA_CHECK(all.value()[2].stateText().find("never resent") != std::string::npos);
    // Damaged record.
    append(kContextResultEvent, "{not json");
    auto bad = w.actions->list();
    CA_CHECK(!bad.ok() && bad.error().code == "ctx.record");
    return {};
}

}  // namespace

MG_TEST_MAIN(contextual_actions_check) {
    struct Case {
        const char* name;
        std::string (*run)();
    };
    static const Case cases[] = {
        {"targets", targets},
        {"validation", validation},
        {"regenerate selection", regenerateSelection},
        {"vary section", varySection},
        {"revise selection", reviseSelection},
        {"early first note", earlyFirstNote},
        {"provider route (mock seam)", providerRoute},
        {"unreadable region locks", unreadableRegionLocks},
        {"replay", replay},
    };
    int failed = 0;
    for (const auto& c : cases) {
        std::string err;
        try {
            err = c.run();
        } catch (const std::exception& e) {
            err = std::string("exception: ") + e.what();
        }
        std::printf("%s: %s\n", c.name, err.empty() ? "ok" : err.c_str());
        if (!err.empty()) ++failed;
    }
    if (failed) {
        std::printf("contextual_actions_check: %d case(s) failed\n", failed);
        return 1;
    }
    std::printf("contextual_actions_check: OK\n");
    return 0;
}
