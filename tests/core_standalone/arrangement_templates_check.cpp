// Qt-free arrangement templates check (MG-442): links only mg_core and runs in every preset incl. core-only.
// Catalog listing/filter/detail against the unchanged MG-251 catalog; adaptation of a four-section fixture to a
// six-section template against an independent per-bar oracle (target bar -> source bar), clipping, role silencing,
// key continuity, unique ids, tick-0 program changes; every catalog template x fixtures validates with exact sections;
// refusals (unknown, metre, locks, stale) store nothing; the workspace alternative is a new branch by the person while
// main is unchanged; the legacy file never overwrites; a 100,000-note adaptation is timed (measurement only).
#include "mg_test_main.h"
#include "mg_temp_dir.h"
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/arrange/template_alternative.h"
#include "midigenesis/arrange/templates.h"
#include "midigenesis/core/project.h"
#include "midigenesis/timeline/hierarchy.h"
#include "midigenesis/workspace/document_bridge.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::arrange;

namespace {

constexpr Tick B = 1920;  // 4/4 at 480 ppq

bool same(const Composition& a, const Composition& b) { return toJson(a).dump() == toJson(b).dump(); }

Section sec(const char* label, const char* type, int start, int bars, double energy) {
    Section s;
    s.label = label;
    s.type = type;
    s.startBar = start;
    s.bars = bars;
    s.energy = energy;
    return s;
}

// intro bars 0-1, verse1 2-5, chorus 6-9, outro 10-11 (4/4). Tracks drums/bass/lead with one note per bar each, a
// tick-0 program change per track, a CC in the verse, one chord per section, a key change to D major at bar 6 and a
// long lead note from bar 7 crossing two bars.
Composition fixture() {
    Composition c;
    c.title = "template fixture";
    c.sections = {sec("intro", "intro", 0, 2, 0.2), sec("verse1", "verse", 2, 4, 0.5), sec("chorus", "chorus", 6, 4, 0.8),
                  sec("outro", "outro", 10, 2, 0.3)};
    const TrackRole roles[] = {TrackRole::Drums, TrackRole::Bass, TrackRole::Lead};
    const char* names[] = {"drums", "bass", "lead"};
    for (int t = 0; t < 3; ++t) {
        Track tr;
        tr.id = c.allocateId();
        tr.name = names[t];
        tr.role = roles[t];
        tr.channel = t == 0 ? kPercussionChannel : t;
        tr.controls.push_back({0, ControlType::ProgramChange, 10 + t, 0});
        for (int bar = 0; bar < 12; ++bar) {
            Note n;
            n.id = c.allocateId();
            n.start = bar * B + 120 * t;
            n.duration = 480;
            n.pitch = 36 + 12 * t + bar;
            tr.notes.push_back(n);
        }
        c.tracks.push_back(tr);
    }
    c.tracks[2].controls.push_back({2 * B + 240, ControlType::ControlChange, 1, 64});  // verse
    Note longNote;
    longNote.id = c.allocateId();
    longNote.start = 7 * B + 960;
    longNote.duration = 2 * B;
    longNote.pitch = 100;
    c.tracks[2].notes.push_back(longNote);
    c.tracks[2].sortEvents();
    const char* sym[] = {"C", "F", "D", "G"};
    for (int i = 0; i < 4; ++i) {
        ChordEvent ch;
        ch.start = c.sections[static_cast<std::size_t>(i)].startBar * B;
        ch.duration = c.sections[static_cast<std::size_t>(i)].bars * B;
        ch.symbol = sym[i];
        c.chords.push_back(ch);
    }
    c.keyChanges.push_back(KeyChange{6, KeySignature{2, "major"}});
    return c;
}

gen::TemplateSection tsec(const char* label, const char* type, int bars, double energy, std::vector<TrackRole> roles = {}) {
    gen::TemplateSection s;
    s.label = label;
    s.type = type;
    s.bars = bars;
    s.energy = energy;
    s.roles = std::move(roles);
    return s;
}

gen::ArrangementTemplate testTemplate() {
    gen::ArrangementTemplate t;
    t.id = "check_form";
    t.name = "Check form";
    t.family = "test";
    t.description = "test-only form";
    t.sources = "test";
    t.historical = true;  // test-only: no declared window
    t.sections = {tsec("intro", "intro", 2, 0.2), tsec("verse", "verse", 4, 0.5), tsec("chorus", "chorus", 2, 0.8),
                  tsec("verse2", "verse", 6, 0.55), tsec("bridge", "bridge", 3, 0.75, {TrackRole::Lead}), tsec("outro", "outro", 2, 0.3)};
    return t;
}

// Oracle: source section (index into fixture sections) of every target section, built by hand from the matching rule.
const int kSourceOf[] = {0, 1, 2, 1, 2, 3};

}  // namespace

MG_TEST_MAIN(arrangement_templates_check) {
    // ---------------- catalog browse (FR-001..003) ----------------
    const auto& cat = gen::arrangementTemplates();
    auto all = templateSummaries();
    CHECK(all.size() == cat.size());
    for (std::size_t i = 0; i < cat.size(); ++i) {
        CHECK(all[i].id == cat[i].id);
        int bars = 0;
        for (const auto& s : cat[i].sections) bars += s.bars;
        CHECK(all[i].bars == bars);
        CHECK(all[i].sectionCount == cat[i].sections.size());
        CHECK(!templateSummaryLine(all[i]).empty());
        const std::string detail = templateDetailText(cat[i]);
        for (const auto& s : cat[i].sections) CHECK(detail.find(s.label + " (") != std::string::npos);
    }
    CHECK(filterTemplates("").size() == cat.size());
    for (const char* q : {"pop", "POP", "trance", "aaba", "zzz_no_match"}) {
        std::string ql = q;
        for (auto& ch : ql) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
        std::size_t want = 0;
        auto has = [&](std::string s) {
            for (auto& ch : s) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
            return s.find(ql) != std::string::npos;
        };
        for (const auto& t : cat) {
            bool hit = has(t.id) || has(t.name) || has(t.family);
            for (const auto& a : t.aliases) hit = hit || has(a);
            want += hit ? 1u : 0u;
        }
        CHECK(filterTemplates(q).size() == want);
    }
    const auto fams = templateFamilies();
    CHECK(!fams.empty());
    std::size_t famTotal = 0;
    for (const auto& f : fams) {
        auto l = filterTemplates("", f);
        for (const auto& s : l) CHECK(s.family == f);
        famTotal += l.size();
    }
    CHECK(famTotal == cat.size());

    // ---------------- adaptation oracle (FR-004..007) ----------------
    const Composition song = fixture();
    const std::string before = toJson(song).dump();
    const auto t = testTemplate();
    auto ar = adaptToTemplate(song, t);
    if (!ar.ok()) { std::fprintf(stderr, "%s\n", ar.error().message.c_str()); return 1; }
    const auto& a = ar.value();
    CHECK(toJson(song).dump() == before);  // the open song is never changed
    CHECK(a.baseFingerprint == tl::songFingerprint(song));
    CHECK(a.totalBars == 19);
    CHECK(a.sections.size() == 6);
    const int starts[] = {0, 2, 6, 8, 14, 17};
    const int reps[] = {1, 1, 1, 2, 1, 1};
    const int cuts[] = {0, 0, 2, 2, 1, 0};
    for (std::size_t i = 0; i < 6; ++i) {
        CHECK(a.sections[i].source == kSourceOf[i]);
        CHECK(a.sections[i].startBar == starts[i]);
        CHECK(a.sections[i].repeats == reps[i]);
        CHECK(a.sections[i].cutBars == cuts[i]);
        CHECK(a.result.sections[i].label == t.sections[i].label && a.result.sections[i].startBar == starts[i] &&
              a.result.sections[i].bars == t.sections[i].bars && a.result.sections[i].energy == t.sections[i].energy);
    }
    CHECK(a.sections[4].match == "energy" && a.sections[3].match == "type");
    CHECK(a.sections[4].silentTracks == (std::vector<std::string>{"drums", "bass"}));
    CHECK(a.lockViolations.empty());
    // Per-bar oracle: every target bar holds exactly the notes of its source bar (onset offset kept), silenced tracks
    // excepted; the long note is clipped at its target section's end.
    for (std::size_t ti = 0; ti < 3; ++ti) {
        std::multiset<std::pair<Tick, int>> want;  // (start, pitch)
        std::map<std::pair<Tick, int>, Tick> wantDur;
        for (std::size_t si = 0; si < 6; ++si) {
            const auto& ts = t.sections[si];
            const auto& src = song.sections[static_cast<std::size_t>(kSourceOf[si])];
            if (si == 4 && ti != 2) continue;  // bridge: lead only
            const Tick tEnd = (starts[si] + ts.bars) * B;
            for (int tb = starts[si]; tb < starts[si] + ts.bars; ++tb) {
                const int sb = src.startBar + (tb - starts[si]) % src.bars;
                for (const auto& n : song.tracks[ti].notes)
                    if (n.start / B == sb) {
                        const Tick at = tb * B + n.start % B;
                        want.insert({at, n.pitch});
                        wantDur[{at, n.pitch}] = std::min(n.duration, tEnd - at);
                    }
            }
        }
        std::multiset<std::pair<Tick, int>> got;
        for (const auto& n : a.result.tracks[ti].notes) {
            got.insert({n.start, n.pitch});
            const std::pair<Tick, int> key{n.start, n.pitch};
            CHECK(wantDur.count(key) && wantDur[key] == n.duration);
        }
        CHECK(got == want);
        // tick-0 program change kept
        CHECK(!a.result.tracks[ti].controls.empty() && a.result.tracks[ti].controls.front().tick == 0 &&
              a.result.tracks[ti].controls.front().type == ControlType::ProgramChange && a.result.tracks[ti].controls.front().a == 10 + static_cast<int>(ti));
        CHECK(a.result.tracks[ti].id == song.tracks[ti].id && a.result.tracks[ti].name == song.tracks[ti].name);
    }
    // long note: chorus target (bars 6-7) clipped to 960 ticks; bridge (bars 14-16) clipped to 2B-960
    {
        int seen = 0;
        for (const auto& n : a.result.tracks[2].notes)
            if (n.pitch == 100) {
                ++seen;
                if (n.start == 7 * B + 960) CHECK(n.duration == 960);
                else if (n.start == 15 * B + 960) CHECK(n.duration == 2 * B - 960);
                else CHECK(false);
            }
        CHECK(seen == 2);
    }
    // CC from the verse placed in both verses (bars 2, 8 and 12)
    {
        std::vector<Tick> cc;
        for (const auto& c : a.result.tracks[2].controls)
            if (c.type == ControlType::ControlChange) cc.push_back(c.tick);
        CHECK(cc == (std::vector<Tick>{2 * B + 240, 8 * B + 240, 12 * B + 240}));
    }
    // chords: one per placement of each source bar span start
    CHECK(a.result.chords.size() == 7);  // intro, verse, chorus, verse x2, chorus (bridge), outro
    CHECK(a.result.chords[2].symbol == "D" && a.result.chords[2].duration == 2 * B);  // chorus cut to 2 bars
    // key continuity: C major, D at 6 (chorus), C at 8 (verse2), D at 14 (bridge), outro keeps D
    CHECK(a.result.key.tonic == 0);
    CHECK(a.result.keyChanges.size() == 3);
    CHECK(a.result.keyChanges[0].bar == 6 && a.result.keyChanges[0].key.tonic == 2);
    CHECK(a.result.keyChanges[1].bar == 8 && a.result.keyChanges[1].key.tonic == 0);
    CHECK(a.result.keyChanges[2].bar == 14 && a.result.keyChanges[2].key.tonic == 2);
    // ids: unique, below nextId; first placements keep their ids
    {
        std::set<StableId> ids, orig;
        for (const auto& tr : song.tracks)
            for (const auto& n : tr.notes) orig.insert(n.id);
        std::size_t kept = 0;
        for (const auto& tr : a.result.tracks)
            for (const auto& n : tr.notes) {
                CHECK(n.id != 0 && n.id < a.result.nextId);
                CHECK(ids.insert(n.id).second);
                kept += orig.count(n.id);
            }
        // chorus bar 10 (all three tracks) and chorus bar 9 drums/bass are never placed (chorus cut to 2 bars, bridge lead only)
        CHECK(kept == orig.size() - 5);
        CHECK(a.result.nextId > song.nextId);
    }
    CHECK(ws::envelopeFromScore(a.result).ok());
    CHECK(a.result.metadata.at("arrangement.template") == "check_form");
    CHECK(a.text().find("verse2") != std::string::npos && a.text().find("closest energy") != std::string::npos);
    // determinism
    CHECK(same(adaptToTemplate(song, t).value().result, a.result));
    // role filtering off: drums play in the bridge
    {
        TemplateAdaptOptions o;
        o.applyRoles = false;
        auto b = adaptToTemplate(song, t, o).value();
        CHECK(b.sections[4].silentTracks.empty());
        bool drumsInBridge = false;
        for (const auto& n : b.result.tracks[0].notes) drumsInBridge = drumsInBridge || (n.start >= 14 * B && n.start < 17 * B);
        CHECK(drumsInBridge);
    }
    // song without sections: whole-song source
    {
        Composition s = song;
        s.sections.clear();
        auto w = adaptToTemplate(s, t).value();
        for (const auto& m : w.sections) CHECK(m.match == "whole" && m.sourceBars == 12);
        CHECK(w.totalBars == 19);
    }
    // empty song
    {
        Composition e;
        auto w = adaptToTemplate(e, t).value();
        CHECK(w.notesPlaced == 0 && w.result.sections.size() == 6 && ws::envelopeFromScore(w.result).ok());
    }

    // ---------------- every catalog template x fixtures (SC-002) ----------------
    for (const auto& ct : cat) {
        for (int f = 0; f < 2; ++f) {
            Composition s = song;
            if (f == 1) s.sections.clear();
            auto r = adaptToTemplate(s, ct);
            if (!r.ok()) { std::fprintf(stderr, "%s: %s\n", ct.id.c_str(), r.error().message.c_str()); return 1; }
            CHECK(r->result.sections.size() == ct.sections.size());
            int bars = 0;
            for (const auto& x : ct.sections) bars += x.bars;
            CHECK(r->totalBars == bars);
            CHECK(ws::envelopeFromScore(r->result).ok());
            std::set<StableId> ids;
            for (const auto& tr : r->result.tracks)
                for (const auto& n : tr.notes) CHECK(ids.insert(n.id).second && n.id < r->result.nextId);
        }
        CHECK(adaptToTemplate(song, ct.id).ok());
    }

    // ---------------- refusals (FR-009) ----------------
    CHECK(adaptToTemplate(song, "no_such_template").error().code == "template.unknown");
    {
        Composition s = song;
        s.timeMap.setMeter(8, 3, 4);
        CHECK(adaptToTemplate(s, t).error().code == "template.meter_varies");
        gen::ArrangementTemplate bad = t;
        bad.id = "Bad Id";
        CHECK(adaptToTemplate(song, bad).error().code == "template.invalid");
    }
    {
        // locks that the alternative keeps in place are fine: intro note and intro chord stay where they are
        Composition s = song;
        s.tracks[0].notes[0].locked = true;
        s.chords[0].locked = true;
        auto r = adaptToTemplate(s, t).value();
        CHECK(r.lockViolations.empty());
        CHECK(checkAdaptationStorable(s, r).ok());
    }
    {
        Composition s = song;
        s.tracks[2].locked = true;                  // lead track changes
        s.tracks[1].notes[11].locked = true;        // outro bass note moves (bar 11 -> bar 18)
        s.chords[1].locked = true;                  // verse chord: index changes
        s.sections[2].locked = true;                // chorus section replaced
        auto r = adaptToTemplate(s, t).value();
        const std::set<std::string> v(r.lockViolations.begin(), r.lockViolations.end());
        CHECK(v.count("track:lead") && v.count("note:" + std::to_string(s.tracks[1].notes[11].id)) && v.count("section:chorus"));
        CHECK(checkAdaptationStorable(s, r).error().code == "template.locked");
        CHECK(r.text().find("Locked material would change") != std::string::npos);
    }
    {
        Composition s = song;
        s.tracks[0].notes[0].velocity = 1;
        CHECK(checkAdaptationStorable(s, a).error().code == "template.stale_preview");
    }

    // ---------------- workspace alternative (FR-008, SC-003) ----------------
    {
        ws::MemoryWorkspaceStore store;
        auto svc = ws::WorkspaceService::create(store, "song").take();
        auto bridge = ws::DocumentBridge::attach(svc).take();
        CHECK(bridge.edit(song, "seed").ok());
        auto head = svc.snapshot("main").take();
        const std::string mainToken = head.token.str();
        const std::size_t branchesBefore = svc.branches().value().size();
        auto ad = adaptToTemplate(head.envelope.score, t).take();
        auto st = saveTemplateAlternative(svc, head, mainToken, ad);
        if (!st.ok()) { std::fprintf(stderr, "%s: %s\n", st.error().code.c_str(), st.error().message.c_str()); return 1; }
        CHECK(st->branch == "template/check_form-" + std::to_string(head.revision.sequence));
        auto mainAfter = svc.snapshot("main").take();
        CHECK(mainAfter.token.str() == mainToken);
        CHECK(same(mainAfter.envelope.score, head.envelope.score));
        auto alt = svc.snapshot(st->branch).take();
        CHECK(alt.branch.kind == ws::BranchKind::Alternative);
        CHECK(alt.revision.author == "user");
        CHECK(alt.token.str() == st->token);
        CHECK(alt.revision.parents.size() == 1 && alt.revision.parents[0] == head.revision.id);
        CHECK(same(alt.envelope.score, ad.result));
        CHECK(svc.branches().value().size() == branchesBefore + 1);
        auto st2 = saveTemplateAlternative(svc, head, mainToken, ad);
        CHECK(st2.ok() && st2->branch == st->branch + "-2");
        CHECK(svc.snapshot("main").value().token.str() == mainToken);
        // stale token, read-only, locks: nothing stored
        const std::size_t n2 = svc.branches().value().size();
        CHECK(saveTemplateAlternative(svc, head, "w1-1-deadbeef", ad).error().code == "template.stale_preview");
        store.setReadOnly(true);
        CHECK(saveTemplateAlternative(svc, head, mainToken, ad).error().code == "ws.service.read_only");
        store.setReadOnly(false);
        Composition locked = head.envelope.score;
        locked.tracks[2].locked = true;
        CHECK(bridge.edit(locked, "lock lead").ok());
        auto head2 = svc.snapshot("main").take();
        auto ad2 = adaptToTemplate(head2.envelope.score, t).take();
        CHECK(saveTemplateAlternative(svc, head2, head2.token.str(), ad2).error().code == "template.locked");
        CHECK(saveTemplateAlternative(svc, head2, head2.token.str(), ad).error().code == "template.stale_preview");
        CHECK(svc.branches().value().size() == n2);
    }

    // ---------------- legacy file (FR-010) ----------------
    {
        namespace fs = std::filesystem;
        const fs::path dir = fs::temp_directory_path() / ("mg442_" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
        const mgtest::TempGuard tempGuard(dir);  // chore C49: removed on every exit, MG_KEEP_TEMP=1 keeps it
        fs::create_directories(dir);
        const std::string open = (dir / "song.mgproj").string();
        CHECK(saveProject(open, song).ok());
        const std::string openBytes = readText(open).value();
        CHECK(writeTemplateAlternativeFile(open, open, song, a).error().code == "template.file_exists");
        CHECK(writeTemplateAlternativeFile((dir / "other.mgproj").string(), (dir / "other.mgproj").string(), song, a).error().code == "template.file_exists");
        CHECK(!fs::exists(dir / "other.mgproj"));
        CHECK(writeTemplateAlternativeFile("", open, song, a).error().code == "template.no_path");
        CHECK(readText(open).value() == openBytes);
        const std::string alt = (dir / "alt.mgproj").string();
        CHECK(writeTemplateAlternativeFile(alt, open, song, a).ok());
        CHECK(same(loadProject(alt).value(), a.result));
        CHECK(writeTemplateAlternativeFile(alt, open, song, a).error().code == "template.file_exists");
        CHECK(readText(open).value() == openBytes);
        std::error_code ec;
        fs::remove_all(dir, ec);
    }

    // ---------------- large fixture (SC-005, measurement only) ----------------
    {
        Composition big;
        const char* types[] = {"intro", "verse", "chorus", "verse", "chorus", "bridge", "chorus", "outro"};
        for (int i = 0; i < 8; ++i) {
            Section s = sec(("s" + std::to_string(i)).c_str(), types[i], i * 20, 20, 0.1 * (i + 1));
            big.sections.push_back(s);
        }
        for (int tr = 0; tr < 20; ++tr) {
            Track track;
            track.id = big.allocateId();
            track.name = "t" + std::to_string(tr);
            track.role = static_cast<TrackRole>(tr % 13);
            track.channel = tr % 16;
            for (int k = 0; k < 5000; ++k) {
                Note n;
                n.id = big.allocateId();
                n.start = static_cast<Tick>(k) * (160 * B / 5000);
                n.duration = 120;
                n.pitch = 40 + (k * 7 + tr) % 48;
                track.notes.push_back(n);
            }
            big.tracks.push_back(track);
        }
        const gen::ArrangementTemplate* longest = &cat.front();
        for (const auto& ct : cat)
            if (gen::templateBeats(ct) > gen::templateBeats(*longest)) longest = &ct;
        const auto t0 = std::chrono::steady_clock::now();
        auto r = adaptToTemplate(big, *longest);
        const auto ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
        CHECK(r.ok());
        std::printf("large fixture: 100000 notes, template %s (%d bars): %d notes placed in %.1f ms (measurement only)\n",
                    longest->id.c_str(), r->totalBars, r->notesPlaced, ms);
    }

    std::printf("arrangement_templates_check: OK\n");
    return 0;
}
