// Qt-free reject, accept and undo check (MG-1060, the refactor plan F14-b): links only mg_core.
// US1: two proposals (seeds 1, 2) on revision A are auditioned and all rejected: head id, token, content hash, canonical
// event hash, history length and undo state are unchanged; a cancelled preview writes nothing; dropping the service with
// proposals pending and reopening the same store shows A exactly; accepting a rejected proposal is refused.
// US2: accepting a proposal gives B (one version, base A, the other pending proposal stale and refused); undo gives a head
// whose content hash and canonical event hash equal A's and whose recorded target is A (history U, B, A); redo gives B;
// a planted out-of-scope result is refused by the workspace with nothing stored.
// US3: an owned synthetic 4-bar hook is written, imported (source smf-import) and locked; empty Bass and Drums tracks are
// regenerated in bars 1-4 with role defaults and accepted; the hook stays exact and the song is not study-eligible after
// import, accept and undo. This flow has its own hash control: rejecting a proposal writes nothing, and undo of the
// accepted one restores the score, envelope and canonical event hashes of the imported song. With "--write DIR" it writes hook.mid and out.mid for RegenImportOracle.cmake.
#include "mg_test_main.h"
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/core/provenance_rights.h"
#include "midigenesis/generators/edit.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/theory/theory.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/scoped_accept.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CODE(r, c) ([&](const auto& res_) { if (res_.ok()) std::fprintf(stderr, "unexpected success\n"); else if (res_.error().code != (c)) std::fprintf(stderr, "code %s: %s\n", res_.error().code.c_str(), res_.error().message.c_str()); return !res_.ok() && res_.error().code == (c); }(r))

namespace {
using namespace mg;
using namespace mg::midi;
constexpr Tick kBar = 1920;

struct Identity {
    std::string revision, token, envelopeHash, scoreHash, eventHash;
    std::size_t versions = 0, undoDepth = 0;
    bool operator==(const Identity&) const = default;
};

Result<Identity> identity(ws::WorkspaceService& s) {
    auto h = s.snapshot("main");
    if (!h) return h.error();
    auto hist = s.history("main", 1000);
    if (!hist) return hist.error();
    auto u = s.undoState("main");
    if (!u) return u.error();
    Identity id;
    id.revision = h.value().revision.id.str();
    id.token = h.value().token.str();
    id.envelopeHash = h.value().revision.envelopeHash;
    id.scoreHash = h.value().revision.scoreHash;
    id.eventHash = edit::canonicalEventHash(h.value().envelope.score);
    id.versions = hist.value().size();
    id.undoDepth = u.value().undoDepth;
    return id;
}

Composition song() {
    Composition c;
    c.title = "regen undo";
    for (int b = 0; b < 8; ++b) {
        ChordEvent ch;
        ch.start = b * kBar; ch.duration = kBar; ch.symbol = "C"; ch.roman = "I"; ch.root = 0; ch.pitchClasses = {0, 4, 7};
        c.chords.push_back(ch);
    }
    Track lead; lead.id = c.allocateId(); lead.name = "Lead"; lead.role = TrackRole::Lead; lead.channel = 0;
    Track bass; bass.id = c.allocateId(); bass.name = "Bass"; bass.role = TrackRole::Bass; bass.channel = 1; bass.engine = "bass_root_fifth";
    for (int b = 0; b < 8; ++b) {
        Note n; n.id = c.allocateId(); n.start = b * kBar; n.duration = 960; n.pitch = 64 + b % 3; n.velocity = 90;
        lead.notes.push_back(n);
        Note m; m.id = c.allocateId(); m.start = b * kBar; m.duration = 960; m.pitch = 36; m.velocity = 100;
        bass.notes.push_back(m);
    }
    c.tracks = {lead, bass};
    return c;
}

edit::RegenSpec spec(const Composition& c, std::uint64_t seed) {
    edit::RegenSpec s;
    s.tracks = {c.tracks[1].id};
    s.startBar = 2;
    s.endBar = 6;
    s.seed = seed;
    return s;
}

int us1() {
    ws::MemoryWorkspaceStore store;
    Identity a;
    {
        auto created = ws::WorkspaceService::create(store, "Undo");
        CHECK(created.ok());
        auto& s = created.value();
        auto person = ws::DocumentBridge::attach(s).take();
        CHECK(person.edit(song(), "seed").ok());
        a = identity(s).take();
        auto head = s.snapshot("main").take();
        edit::ProposalSet set;
        for (std::uint64_t seed : {1u, 2u}) {
            auto p = edit::proposeRegeneration(head.envelope.score, head.token.str(), spec(head.envelope.score, seed));
            CHECK(p.ok());
            set.add(std::move(p).take(), seed);
        }
        CHECK(set.size() == 2 && set.seed(1) == 1u && set.seed(2) == 2u);
        // Audition: read each result; nothing is written.
        for (edit::ProposalId id : {1u, 2u}) CHECK(!edit::canonicalEventHash(set.get(id)->result).empty());
        CHECK(identity(s).take() == a);
        CHECK(set.rejectAll() == 2);
        CHECK(identity(s).take() == a);
        CHECK(set.state(1) == edit::ProposalState::Rejected && set.state(2) == edit::ProposalState::Rejected);
        CHECK(CODE(ws::acceptFromSet(s, set, 1, "main", ws::Actor::user()), "regen.proposal_rejected"));
        CHECK(CODE(set.reject(1), "regen.proposal_state"));
        CHECK(CODE(set.reject(9), "regen.proposal_unknown"));
        CHECK(CODE(ws::acceptFromSet(s, set, 9, "main", ws::Actor::user()), "regen.proposal_unknown"));
        CHECK(identity(s).take() == a);
        // A cancelled preview: a proposal is made and dropped; nothing is written.
        { auto p = edit::proposeRegeneration(head.envelope.score, head.token.str(), spec(head.envelope.score, 3)); CHECK(p.ok()); }
        CHECK(identity(s).take() == a);
        // Stop before the commit: a pending proposal exists when the service object goes away.
        edit::ProposalSet pending;
        pending.add(edit::proposeRegeneration(head.envelope.score, head.token.str(), spec(head.envelope.score, 4)).take(), 4);
    }
    auto reopened = ws::WorkspaceService::open(store);
    CHECK(reopened.ok());
    CHECK(identity(reopened.value()).take() == a);
    std::printf("us1: audition, reject-all, cancel and stop wrote nothing (head %s)\n", a.revision.c_str());
    return 0;
}

int us2() {
    ws::MemoryWorkspaceStore store;
    auto created = ws::WorkspaceService::create(store, "Undo");
    CHECK(created.ok());
    auto& s = created.value();
    auto person = ws::DocumentBridge::attach(s).take();
    CHECK(person.edit(song(), "seed").ok());
    const Identity a = identity(s).take();
    auto head = s.snapshot("main").take();
    edit::ProposalSet set;
    for (std::uint64_t seed : {1u, 2u})
        set.add(edit::proposeRegeneration(head.envelope.score, head.token.str(), spec(head.envelope.score, seed)).take(), seed);
    auto acc = ws::acceptFromSet(s, set, 1, "main", ws::Actor::user());
    if (!acc) std::fprintf(stderr, "%s: %s\n", acc.error().code.c_str(), acc.error().message.c_str());
    CHECK(acc.ok());
    const Identity b = identity(s).take();
    CHECK(b.versions == a.versions + 1);
    CHECK(b.eventHash == edit::canonicalEventHash(set.get(1)->result));
    {
        auto bh = s.snapshot("main").take();
        CHECK(bh.revision.parents.size() == 1 && bh.revision.parents[0].str() == a.revision);
    }
    CHECK(set.state(1) == edit::ProposalState::Accepted && set.state(2) == edit::ProposalState::Stale);
    auto stale = ws::acceptFromSet(s, set, 2, "main", ws::Actor::user());
    CHECK(CODE(stale, "ws.service.stale"));
    CHECK(stale.error().message.find("regenerate on the current version") != std::string::npos);
    // The same proposal outside the set (base token of A) is refused by the workspace itself.
    CHECK(CODE(ws::acceptScopedProposal(s, *set.get(2), "main", ws::Actor::user()), "ws.service.stale"));
    CHECK(identity(s).take() == b);
    // Planted out-of-scope result on B: refused, nothing stored.
    {
        auto h = s.snapshot("main").take();
        edit::ScopedProposal bad;
        bad.baseToken = h.token.str();
        bad.base = h.envelope.score;
        bad.result = h.envelope.score;
        bad.scope = set.get(1)->scope;
        bad.result.tracks[0].notes[0].velocity = 50;  // Lead is not in the scope
        CHECK(CODE(ws::acceptScopedProposal(s, bad, "main", ws::Actor::user()), "ws.service.out_of_scope"));
        CHECK(identity(s).take() == b);
    }
    // Undo: content and canonical events of A, target A, history U, B, A.
    CHECK(person.refresh().ok());
    CHECK(person.canUndo());
    auto u = person.undo();
    if (!u) std::fprintf(stderr, "%s: %s\n", u.error().code.c_str(), u.error().message.c_str());
    CHECK(u.ok());
    const Identity ua = identity(s).take();
    CHECK(ua.scoreHash == a.scoreHash && ua.envelopeHash == a.envelopeHash && ua.eventHash == a.eventHash);
    auto meta = s.revisionMetadata(ua.revision);
    CHECK(meta.ok() && meta.value().target.has_value() && meta.value().target->str() == a.revision);
    auto hist = s.history("main", 3).take();
    CHECK(hist.size() == 3 && hist[0].record.id.str() == ua.revision && hist[1].record.id.str() == b.revision &&
          hist[2].record.id.str() == a.revision);
    // Redo: B exactly.
    CHECK(person.redo().ok());
    const Identity rb = identity(s).take();
    CHECK(rb.scoreHash == b.scoreHash && rb.envelopeHash == b.envelopeHash && rb.eventHash == b.eventHash);
    std::printf("us2: accept, stale refusal, out-of-scope refusal, undo to A (%s) and redo to B exact\n", a.eventHash.c_str());
    return 0;
}

// The hand-written hook of hook_golden.txt.
Composition hookSong() {
    Composition c;
    c.title = "owned hook";
    c.timeMap.setTempo(0, 120.0);
    Track lead; lead.id = c.allocateId(); lead.name = "Lead"; lead.role = TrackRole::Lead; lead.channel = 0; lead.program = 80;
    const int rows[][4] = {{72, 0, 480, 96},   {74, 480, 480, 90},  {76, 960, 960, 100}, {79, 1920, 240, 88},
                           {77, 2160, 240, 88}, {76, 2400, 960, 92}, {74, 3840, 960, 90}, {72, 5760, 1440, 96}};
    for (const auto& r : rows) {
        Note n; n.id = c.allocateId(); n.pitch = r[0]; n.start = r[1]; n.duration = r[2]; n.velocity = r[3];
        lead.notes.push_back(n);
    }
    c.tracks = {lead};
    return c;
}

int us3(const char* dir) {
    const std::vector<std::uint8_t> hookBytes = writeSmf(compositionToSmf(hookSong()));
    auto smf = readSmf(hookBytes);
    CHECK(smf.ok());
    ImportReport rep;
    auto imported = smfToComposition(smf.value(), rep);
    CHECK(imported.ok());
    Composition c = std::move(imported).take();
    CHECK(c.metadata["source"] == "smf-import");
    CHECK(!studyEligibility(c).eligible && studyEligibility(c).reason == "imported_without_rights");
    CHECK(c.tracks.size() == 1 && c.tracks[0].notes.size() == 8);
    const std::vector<Note> hookNotes = c.tracks[0].notes;
    c.tracks[0].name = "Lead";
    c.tracks[0].locked = true;
    if (c.chords.empty())
        for (int b = 0; b < 4; ++b) {
            ChordEvent ch;
            ch.start = b * kBar; ch.duration = kBar; ch.symbol = b % 2 ? "G" : "C"; ch.roman = b % 2 ? "V" : "I";
            ch.root = b % 2 ? 7 : 0; ch.pitchClasses = b % 2 ? std::vector<int>{7, 11, 2} : std::vector<int>{0, 4, 7};
            c.chords.push_back(ch);
        }
    Track bass; bass.id = c.allocateId(); bass.name = "Bass"; bass.role = TrackRole::Bass; bass.channel = 1; bass.program = 33;
    Track drums; drums.id = c.allocateId(); drums.name = "Drums"; drums.role = TrackRole::Drums; drums.channel = 9;
    c.tracks.push_back(bass);
    c.tracks.push_back(drums);

    ws::MemoryWorkspaceStore store;
    auto created = ws::WorkspaceService::create(store, "Import");
    CHECK(created.ok());
    auto& s = created.value();
    auto person = ws::DocumentBridge::attach(s).take();
    CHECK(person.edit(c, "imported hook").ok());
    auto head = s.snapshot("main").take();
    const Identity a = identity(s).take();
    edit::RegenSpec rs;
    rs.tracks = {bass.id, drums.id};
    rs.startBar = 0;
    rs.endBar = 4;
    rs.seed = 11;
    auto p = edit::proposeRegeneration(head.envelope.score, head.token.str(), rs);
    if (!p) std::fprintf(stderr, "%s: %s\n", p.error().code.c_str(), p.error().message.c_str());
    CHECK(p.ok());
    CHECK(p.value().report.strategies.size() == 2);
    for (const auto& st : p.value().report.strategies) CHECK(st.second.origin == edit::StrategyOrigin::RoleDefault);
    edit::ProposalSet set;
    // Reject: head, token, content and event hashes, history and undo depth stay as they were.
    {
        edit::RegenSpec other = rs;
        other.seed = 12;
        auto q = edit::proposeRegeneration(head.envelope.score, head.token.str(), other);
        CHECK(q.ok());
        const auto rejected = set.add(std::move(q).take(), 12);
        CHECK(edit::canonicalEventHash(set.get(rejected)->result) != a.eventHash);
        CHECK(set.reject(rejected).ok());
        CHECK(identity(s).take() == a);
        CHECK(CODE(ws::acceptFromSet(s, set, rejected, "main", ws::Actor::user()), "regen.proposal_rejected"));
        CHECK(identity(s).take() == a);
    }
    const auto id = set.add(std::move(p).take(), 11);
    CHECK(ws::acceptFromSet(s, set, id, "main", ws::Actor::user()).ok());
    const Identity b = identity(s).take();
    CHECK(b.scoreHash != a.scoreHash && b.eventHash != a.eventHash && b.versions == a.versions + 1);
    const Composition out = s.snapshot("main").take().envelope.score;
    CHECK(out.tracks[0].notes == hookNotes);
    CHECK(!out.tracks[1].notes.empty() && !out.tracks[2].notes.empty());
    const auto& inst = theory::defaultInstrumentFor(TrackRole::Bass);
    for (const auto& n : out.tracks[1].notes) CHECK(n.pitch >= inst.low && n.pitch <= inst.high && n.start + n.duration <= 4 * kBar);
    for (const auto& n : out.tracks[2].notes) CHECK(n.start + n.duration <= 4 * kBar);
    CHECK(out.metadata.at("source") == "smf-import");
    CHECK(!studyEligibility(out).eligible);
    CHECK(person.refresh().ok());
    CHECK(person.undo().ok());
    // Undo: the imported song again, by hash and by notes.
    const Identity ua = identity(s).take();
    CHECK(ua.scoreHash == a.scoreHash && ua.envelopeHash == a.envelopeHash && ua.eventHash == a.eventHash);
    const Composition undone = s.snapshot("main").take().envelope.score;
    CHECK(undone.tracks.size() == 3 && undone.tracks[0].notes == hookNotes);
    CHECK(undone.tracks[1].notes.empty() && undone.tracks[2].notes.empty());
    CHECK(!studyEligibility(undone).eligible);
    {
        Composition marked = out;
        marked.metadata[kSourceRightsKey] = kOwnedShareable;
        CHECK(studyEligibility(marked).eligible);
        CHECK(studyEligibility(song()).eligible);
    }
    if (dir) {
        const std::string d(dir);
        auto w1 = writeFileAtomic(d + "/hook.mid", hookBytes);
        auto w2 = writeFileAtomic(d + "/out.mid", writeSmf(compositionToSmf(out)));
        CHECK(w1.ok() && w2.ok());
        std::printf("wrote hook.mid out.mid\n");
    }
    std::printf("us3: hook exact, %zu bass and %zu drum notes, not study-eligible after import, accept and undo\n",
                out.tracks[1].notes.size(), out.tracks[2].notes.size());
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(regen_undo_core_check, int argc, char** argv) {
    if (argc >= 3 && std::string(argv[1]) == "--write") return us3(argv[2]);
    if (int rc = us1()) return rc;
    if (int rc = us2()) return rc;
    if (int rc = us3(nullptr)) return rc;
    std::printf("regen_undo_check: OK\n");
    return 0;
}
