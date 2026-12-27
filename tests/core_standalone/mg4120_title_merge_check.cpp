// MG-4120: accepting or merging keeps the title. The merge takes the other version's title when only that version changed it and the
// merge covers the whole song ("title" in applied); both changed: the current title stays (title, both_changed); a part-merge: the
// title stays (title, outside_scope). The metre comes too when the current song has no notes; otherwise it is named as before.
// The doors: runMergeAction merge and promotion (midigenesis_ws, MCP song.merge/song.promote) and stageMerge + commitMerge on the
// person's DocumentBridge (the studio window). Contract: specs/4120-mg-4120-accepted-version-keeps-title/contracts/title-and-metre.md.
// Qt-free: links only mg_core. Planted versions only.
// Planted fault PF-1 ("today's merge"): the staged merge with the current title put back and "title" not in applied must fail the
// title check.
#include "mg_test_main.h"
#include <algorithm>
#include <cstdio>
#include <optional>
#include <string>

#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/merge_action.h"
#include "midigenesis/workspace/selective_merge.h"
#include "midigenesis/core/json.h"
#include "midigenesis/workspace/workbench_bridge.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg::ws;
using mg::Composition;
using mg::Json;
using mg::Status;

constexpr const char* kTitle = "Glass Harbour";

Composition song(bool notes = true) {
    Composition c;
    for (int k = 0; k < 2; ++k) {
        mg::Track t;
        t.id = c.allocateId();
        t.name = k == 0 ? "Bass" : "Lead";
        t.channel = k;
        for (int i = 0; notes && i < 8; ++i) {
            mg::Note n;
            n.id = c.allocateId();
            n.start = i * 1920;
            n.duration = 480;
            n.pitch = 40 + 24 * k + i;
            t.notes.push_back(n);
        }
        c.tracks.push_back(t);
    }
    return c;
}
RevisionEnvelope env(const Composition& c) { return envelopeFromScore(c).take(); }
void setMetre(Composition& c, int num, int den) { c.timeMap.setMeters({mg::MeterChange{0, num, den}}); }
bool isMetre(const Composition& c, int num, int den) {
    const auto& m = c.timeMap.meters();
    return m.size() == 1 && m[0].bar == 0 && m[0].numerator == num && m[0].denominator == den;
}
bool applied(const StagedMerge& s, const std::string& part) { return std::find(s.applied.begin(), s.applied.end(), part) != s.applied.end(); }
std::string reasonOf(const StagedMerge& s, const std::string& part) {
    for (const auto& l : s.leftOut)
        if (l.part == part) return l.reason;
    return "";
}
// The title check of AC-1: the merged song has the draft's title and the merge says it took it.
bool titleCame(const StagedMerge& s) { return s.proposed.score.title == kTitle && applied(s, "title"); }

bool commitOn(WorkspaceService& svc, const std::string& branch, const Composition& c, ChangeKind kind = ChangeKind::ManualEdit) {
    auto head = svc.snapshot(branch);
    if (!head.ok()) return false;
    ChangeRequest r;
    r.branch = branch;
    r.baseToken = head->token.str();
    r.proposed = envelopeFromScore(c).value();
    r.kind = kind;
    r.reason = "fixture";
    auto done = svc.commit(r, Actor::user());
    if (!done.ok()) std::fprintf(stderr, "fixture commit refused: %s %s\n", done.error().code.c_str(), done.error().message.c_str());
    return done.ok();
}

// AC-1 on mergeEnvelopes, PF-1, the same title and AC-2/AC-3.
int checkRule() {
    const Composition base = song();
    Composition draft = base;
    draft.title = kTitle;
    draft.tracks[1].notes[2].pitch += 1;
    const RevisionEnvelope b = env(base);
    const auto s = mergeEnvelopes(&b, env(base), env(draft), {});
    CHECK(s.ok() && s->clean());
    CHECK(titleCame(s.value()));
    CHECK(reasonOf(s.value(), "title").empty());
    // PF-1: today's merge (the current title, nothing taken) fails the title check.
    {
        StagedMerge planted = s.value();
        planted.proposed.score.title = base.title;
        std::erase(planted.applied, std::string("title"));
        CHECK(!titleCame(planted));
        std::printf("PF-1 today's merge: title %s (caught)\n", planted.proposed.score.title.c_str());
    }
    // Same title on both sides: nothing taken, nothing named.
    {
        Composition named = base;
        named.title = kTitle;
        const RevisionEnvelope nb = env(named);
        const auto same = mergeEnvelopes(&nb, env(named), env(draft), {});
        CHECK(same.ok() && !applied(same.value(), "title") && reasonOf(same.value(), "title").empty());
        // The song renamed itself after the draft parted; the draft has the common title: the song's title stays, nothing named.
        Composition renamed = base;
        renamed.title = "Harbour Lights";
        const auto kept = mergeEnvelopes(&b, env(renamed), env(base), {});
        CHECK(kept.ok() && kept->proposed.score.title == "Harbour Lights" && reasonOf(kept.value(), "title").empty());
    }
    // AC-2: both changed it.
    {
        Composition renamed = base;
        renamed.title = "Harbour Lights";
        const auto both = mergeEnvelopes(&b, env(renamed), env(draft), {});
        CHECK(both.ok() && both->proposed.score.title == "Harbour Lights" && reasonOf(both.value(), "title") == "both_changed");
        CHECK(!applied(both.value(), "title"));
        std::printf("AC-2: both changed: title stays Harbour Lights, named both_changed\n");
    }
    // AC-3: one track, then a bar range.
    {
        MergeScope oneTrack;
        oneTrack.tracks = {base.tracks[1].id};
        const auto t = mergeEnvelopes(&b, env(base), env(draft), oneTrack);
        CHECK(t.ok() && t->proposed.score.title == base.title && reasonOf(t.value(), "title") == "outside_scope");
        MergeScope bars;
        bars.begin = 0;
        bars.end = 4 * 1920;
        const auto r = mergeEnvelopes(&b, env(base), env(draft), bars);
        CHECK(r.ok() && r->proposed.score.title == base.title && reasonOf(r.value(), "title") == "outside_scope");
        std::printf("AC-3: 2 of 2 part-merges keep the title and name it outside_scope\n");
    }
    // Locked music never stops the title.
    {
        Composition locked = base;
        locked.tracks[0].locked = true;
        Composition lockedDraft = locked;
        lockedDraft.title = kTitle;
        const RevisionEnvelope lb = env(locked);
        const auto l = mergeEnvelopes(&lb, env(locked), env(lockedDraft), {});
        CHECK(l.ok() && l->proposed.score.title == kTitle && applied(l.value(), "title"));
    }
    std::printf("AC-1: title taken and listed; same title and renamed song add nothing\n");
    return 0;
}

// AC-5: the metre of an empty song.
// The same tracks with notes added (new ids from the song's own counter).
Composition withNotes(Composition c) {
    for (auto& t : c.tracks)
        for (int i = 0; i < 8; ++i) {
            mg::Note n;
            n.id = c.allocateId();
            n.start = i * 960;
            n.duration = 480;
            n.pitch = 60 + i;
            t.notes.push_back(n);
        }
    return c;
}

int checkMetre() {
    const Composition empty = song(false);
    Composition jig = withNotes(empty);
    setMetre(jig, 6, 8);
    const RevisionEnvelope eb = env(empty);
    const auto taken = mergeEnvelopes(&eb, env(empty), env(jig), {});
    CHECK(taken.ok() && taken->clean() && isMetre(taken->proposed.score, 6, 8) && applied(taken.value(), "metre"));
    CHECK(reasonOf(taken.value(), "metre").empty());
    // The tempo of the song stays when only the metre comes.
    CHECK(taken->proposed.score.timeMap.tempos().size() == empty.timeMap.tempos().size());
    // Empty song, part-merge: outside_scope.
    MergeScope oneTrack;
    oneTrack.tracks = {jig.tracks[0].id};
    const auto part = mergeEnvelopes(&eb, env(empty), env(jig), oneTrack);
    CHECK(part.ok() && isMetre(part->proposed.score, 4, 4) && reasonOf(part.value(), "metre") == "outside_scope");
    // Empty song, both changed: both_changed.
    Composition waltz = empty;
    setMetre(waltz, 3, 4);
    const auto both = mergeEnvelopes(&eb, env(waltz), env(jig), {});
    CHECK(both.ok() && isMetre(both->proposed.score, 3, 4) && reasonOf(both.value(), "metre") == "both_changed");
    // A song with notes keeps its metre, named metre_not_merged, as before.
    const Composition full = song();
    Composition fullJig = full;
    setMetre(fullJig, 6, 8);
    const RevisionEnvelope fb = env(full);
    const auto kept = mergeEnvelopes(&fb, env(full), env(fullJig), {});
    CHECK(kept.ok() && isMetre(kept->proposed.score, 4, 4) && reasonOf(kept.value(), "metre") == "metre_not_merged");
    CHECK(!applied(kept.value(), "metre"));
    Composition fullWaltz = full;
    setMetre(fullWaltz, 3, 4);
    const auto fullBoth = mergeEnvelopes(&fb, env(fullWaltz), env(fullJig), {});
    CHECK(fullBoth.ok() && reasonOf(fullBoth.value(), "metre") == "both_changed");
    std::printf("AC-5: empty song takes 6/8; part-merge outside_scope; with notes 4/4 and metre_not_merged; both_changed\n");
    return 0;
}

// The doors: main (Untitled, notes) and a draft that is titled and raises a note.
struct Fixture {
    MemoryWorkspaceStore store;
    std::optional<WorkspaceService> svc;
    bool built = false;
    Fixture() {
        svc.emplace(WorkspaceService::create(store, "Song 1").take());
        if (!commitOn(*svc, "main", song())) return;
        if (!svc->createBranch("draft", BranchKind::Draft, "main", Actor::user()).ok()) return;
        Composition titled = svc->snapshot("draft").take().envelope.score;
        titled.title = kTitle;
        titled.tracks[1].notes[3].pitch += 2;
        built = commitOn(*svc, "draft", titled);
    }
    std::string mainTitle() { return svc->snapshot("main").take().envelope.score.title; }
};
bool tookTitle(const Json& report) {
    for (const auto& t : report["taken"].asArray())
        if (t.asString() == "title") return true;
    return false;
}

int checkDoors() {
    {
        Fixture f;
        CHECK(f.built && f.mainTitle() == "Untitled");
        MergeActionRequest req;
        req.into = "main";
        req.from = "draft";
        const auto preview = runMergeAction(*f.svc, req);
        CHECK(preview.ok() && preview.report.has_value());
        if (!tookTitle(*preview.report)) std::fprintf(stderr, "preview report: %s\n", preview.report->dump().c_str());
        CHECK(tookTitle(*preview.report));
        CHECK(f.mainTitle() == "Untitled");  // the preview stores nothing
        req.apply = true;
        req.baseToken = (*preview.report)["target"]["token"].asString();
        req.label = "merge draft";
        const auto done = runMergeAction(*f.svc, req);
        if (!done.ok()) std::fprintf(stderr, "merge refused: %s %s\n", done.error->code.c_str(), done.error->message.c_str());
        CHECK(done.ok() && done.committed.has_value() && f.mainTitle() == kTitle);
    }
    {
        Fixture f;
        CHECK(f.built);
        auto staged = stageMerge(*f.svc, "main", "draft", {});
        CHECK(staged.ok() && staged->clean() && titleCame(staged.value()));
        auto person = DocumentBridge::attach(*f.svc, "main");
        CHECK(person.ok());
        CHECK(commitMerge(person.value(), staged.value(), "merge draft").ok());
        CHECK(f.mainTitle() == kTitle);
    }
    {
        Fixture f;
        CHECK(f.built);
        auto head = f.svc->snapshot("draft").take();
        Composition cand = head.envelope.score;
        cand.tracks[1].notes[5].velocity = 70;
        auto saved = saveCandidate(*f.svc, head, "assistant/title", env(cand), "assistant", "candidate on the draft");
        CHECK(saved.ok());
        MergeActionRequest req;
        req.promote = true;
        req.into = "main";
        req.candidate = saved->revision.str();
        req.candidateHash = saved->hash;
        req.apply = true;
        req.baseToken = f.svc->snapshot("main").take().token.str();
        req.label = "promote";
        const auto out = runMergeAction(*f.svc, req);
        if (!out.ok()) std::fprintf(stderr, "promotion refused: %s %s\n", out.error->code.c_str(), out.error->message.c_str());
        CHECK(out.ok() && out.report.has_value() && tookTitle(*out.report));
        CHECK(f.mainTitle() == kTitle);
    }
    std::printf("doors: merge action, studio window and promotion store a main song titled %s\n", kTitle);
    return 0;
}

}  // namespace

MG_TEST_MAIN(mg4120_title_merge_check) {
    if (checkRule()) return 1;
    if (checkMetre()) return 1;
    if (checkDoors()) return 1;
    std::printf("mg4120_title_merge_check: OK\n");
    return 0;
}
