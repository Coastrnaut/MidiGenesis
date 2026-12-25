// MG-2990 (backlog.mg_2990.ac01_anchor_fix_removed, backlog.mg_2990.ac01_planted): a finding keeps the anchor it was recorded
// at ("Bass, bar 6 (recorded at revision R)") through later edits, and its fix status says whether the cited notes are
// still in the song at the branch head: fact present, fact removed at the deleting revision, partly removed, or cannot
// tell with the reason. A planted status built without looking at the head is rejected. Nothing is measured or stored.
// Usage: findings_fix_status_check fixed|planted. Qt-free; the store is in memory.
#include "mg_test_main.h"
#include <chrono>
#include <cstdio>
#include <functional>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/orchestration/agent_findings.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/service.h"

using namespace mg;
using namespace mg::orch;

namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}
bool has(const std::string& t, const std::string& p) { return t.find(p) != std::string::npos; }

constexpr Tick kBar = 1920;

// Lead and Bass, 8 bars, one note per bar; noteIds[track][bar].
Composition song(std::vector<std::vector<StableId>>& ids) {
    Composition c;
    Section s;
    s.label = "Verse";
    s.type = "verse";
    s.bars = 8;
    c.sections.push_back(s);
    ids.assign(2, {});
    for (int t = 0; t < 2; ++t) {
        Track track;
        track.id = c.allocateId();
        track.name = t == 0 ? "Lead" : "Bass";
        track.role = t == 0 ? TrackRole::Lead : TrackRole::Bass;
        track.channel = t;
        for (int bar = 0; bar < 8; ++bar) {
            Note n;
            n.id = c.allocateId();
            n.start = bar * kBar;
            n.duration = kBar / 2;
            n.pitch = (t == 0 ? 64 : 40) + bar % 5;
            track.notes.push_back(n);
            ids[t].push_back(n.id);
        }
        c.tracks.push_back(track);
    }
    return c;
}

struct World {
    ws::MemoryWorkspaceStore store;
    std::optional<ws::WorkspaceService> svc;
    std::optional<ws::DocumentBridge> person;
    std::vector<std::vector<StableId>> ids;
    World() {
        svc.emplace(ws::WorkspaceService::create(store, "fix status").take());
        person.emplace(ws::DocumentBridge::attach(*svc).take());
        check(person->edit(song(ids), "song").ok(), "song stored");
    }
    std::string head() { return svc->history("main", 1).value().front().record.id.str(); }
    bool edit(const std::function<void(Composition&)>& e, const std::string& label) {
        Composition c = person->score();
        e(c);
        return person->edit(c, label).ok();
    }
    void eraseNote(StableId id) {
        check(edit([id](Composition& c) { for (auto& t : c.tracks) std::erase_if(t.notes, [id](const Note& n) { return n.id == id; }); }, "delete"),
              "note deleted");
    }
};

AgentFinding finding(const std::string& track, int bar, int bars, std::vector<StableId> notes, const std::string& revision) {
    AgentFinding f;
    f.track = track;
    f.bar = bar;
    f.bars = bars;
    f.noteIds = std::move(notes);
    f.target.revision = revision;
    return f;
}

FindingsView view(const std::string& revision, std::vector<AgentFinding> findings) {
    FindingsView v;
    v.branch = "main";
    v.revision = revision;
    v.findings = std::move(findings);
    return v;
}

FixStatus one(World& w, const FindingsView& v) {
    auto r = findingFixStatus(*w.svc, v);
    check(r.ok() && r.value().size() == v.findings.size(), "fix status built");
    return r.ok() && !r.value().empty() ? r.value().front() : FixStatus{};
}

// The planted oracle: a status that says "present" while the head lacks a cited note is wrong.
bool statusTrue(World& w, const FixStatus& st, const std::vector<StableId>& cited) {
    const Composition& now = w.person->score();
    bool allThere = true;
    for (StableId id : cited) {
        bool there = false;
        for (const auto& t : now.tracks)
            for (const auto& n : t.notes) there = there || n.id == id;
        allThere = allThere && there;
    }
    return (st.kind == FixKind::Present) == allThere;
}

void fixed() {
    World w;
    const std::string r = w.head();
    const StableId n12 = w.ids[1][5];  // Bass, bar 6
    const FindingsView v = view(r, {finding("Bass", 6, 1, {n12}, r)});
    const std::string anchor = "Bass, bar 6 (recorded at revision " + r.substr(0, 8) + ")";
    check(anchorText(v.findings[0]) == anchor, "anchor: " + anchorText(v.findings[0]));
    const std::string viewText = v.text();
    FixStatus st = one(w, v);
    check(st.kind == FixKind::Present && st.text() == anchor + ": fact present", "before the edit: fact present: " + st.text());
    check(w.edit([](Composition& c) { c.tracks[0].notes[0].pitch += 1; }, "lead"), "edit to another track");
    st = one(w, v);
    check(st.kind == FixKind::Present && st.anchor == anchor, "an edit to another track: still present, anchor unchanged");
    w.eraseNote(n12);
    const std::string deleting = w.head();
    st = one(w, v);
    check(st.kind == FixKind::Removed && st.anchor == anchor &&
              st.text() == anchor + ": fact removed at revision " + deleting.substr(0, 8) + ": cited note " + std::to_string(n12) + " no longer present",
          "after deleting the note: removed at the deleting revision: " + st.text());
    check(w.edit([](Composition& c) { c.tracks[1].notes[0].pitch += 1; }, "later"), "a later edit");
    st = one(w, v);
    check(st.kind == FixKind::Removed && st.removedAt == deleting, "a later edit keeps the deleting revision as removedAt");
    // Partly removed: 1 of 3 left.
    {
        World p;
        const std::string pr = p.head();
        const FindingsView pv = view(pr, {finding("Bass", 6, 2, {p.ids[1][5], p.ids[1][6], p.ids[1][7]}, pr)});
        p.eraseNote(p.ids[1][5]);
        p.eraseNote(p.ids[1][7]);
        const FixStatus ps = one(p, pv);
        check(ps.kind == FixKind::PartlyRemoved && ps.present == 1 && ps.cited == 3 && has(ps.text(), "(1 of 3 still present)") &&
                  has(ps.text(), "Bass, bars 6-7"),
              "partly removed: " + ps.text());
    }
    // Restored note: present again.
    {
        World q;
        const std::string qr = q.head();
        const StableId id = q.ids[1][5];
        const FindingsView qv = view(qr, {finding("Bass", 6, 1, {id}, qr)});
        const Composition before = q.person->score();
        q.eraseNote(id);
        check(q.edit([&](Composition& c) { c = before; }, "restore"), "note put back");
        check(one(q, qv).kind == FixKind::Present, "restored note: present");
    }
    // No cited notes: cannot tell.
    {
        const FixStatus ns = one(w, view(r, {finding("Lead", 3, 1, {}, r)}));
        check(ns.kind == FixKind::CannotTell && ns.text() == "Lead, bar 3 (recorded at revision " + r.substr(0, 8) + "): cannot tell: no cited notes",
              "no cited notes: " + ns.text());
    }
    // 64 findings x 50 revisions under 1 s.
    {
        World big;
        const std::string br = big.head();
        std::vector<AgentFinding> many;
        for (int i = 0; i < 64; ++i) many.push_back(finding("Bass", 1 + i % 8, 1, {big.ids[1][static_cast<std::size_t>(i % 8)]}, br));
        for (int k = 0; k < 50; ++k) check(big.edit([k](Composition& c) { c.tracks[0].notes[static_cast<std::size_t>(k % 8)].velocity = 60 + k; }, "v"), "edit");
        big.eraseNote(big.ids[1][0]);
        const auto t0 = std::chrono::steady_clock::now();
        auto all = findingFixStatus(*big.svc, view(br, many));
        const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - t0).count();
        check(all.ok() && all.value().size() == 64, "64 statuses");
        check(ms < 1000, "64 findings x 51 revisions in " + std::to_string(ms) + " ms (< 1000)");
    }
    check(v.text() == viewText, "the findings view text is unchanged by the status");
}

void planted() {
    World w;
    const std::string r = w.head();
    const StableId id = w.ids[1][5];
    const FindingsView v = view(r, {finding("Bass", 6, 1, {id}, r)});
    w.eraseNote(id);
    const FixStatus real = one(w, v);
    check(statusTrue(w, real, {id}), "the real status agrees with the head");
    // Planted: a status built from the recorded revision only (never the head) says "present".
    FixStatus headBlind;
    headBlind.anchor = anchorText(v.findings[0]);
    headBlind.kind = FixKind::Present;
    check(!statusTrue(w, headBlind, {id}), "planted head-blind status is rejected");
}
}  // namespace

MG_TEST_MAIN_ARGS(findings_fix_status_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[argc - 1] : "fixed";
    if (mode == "fixed") fixed();
    if (mode == "planted") planted();
    if (failures) {
        std::printf("findings_fix_status_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("findings_fix_status_check: OK %s\n", mode.c_str());
    return 0;
}
