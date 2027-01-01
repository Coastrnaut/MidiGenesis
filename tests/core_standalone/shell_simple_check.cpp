// Qt-free Simple mode check (MG-394): links only mg_core; runs in every preset.
// Acceptance: first song journey within 3 primary actions after project setup.
// - brief compilation: prompt only, settings only and both; explicit settings override the prompt; every refusal code;
//   the request composes a song offline (gen::composeSong) with the chosen tempo/key;
// - flow: exhaustive state x event table (setBrief, start, finished done/failed/cancelled/other job, listened);
//   exactly one named next action per state, no percentage or time estimate in any status text;
// - journey: from an empty song, Create song -> Listen are the only primary actions needed to hear a created song
//   (2 <= 3), and Open in Edit is the third; a failed or cancelled job leaves exactly one action (Try again).
#include "mg_test_main.h"
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/generators/song.h"
#include "midigenesis/shell/fallback_notice.h"
#include "midigenesis/shell/simple.h"
#include "midigenesis/shell/song_content.h"
#include "midigenesis/shell/generation_failure.h"
#include "midigenesis/shell/adherence_card.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::shell;

static_assert(kMaxPromptChars == 4000);
static_assert(kMinTempo == 40 && kMaxTempo == 200);
static_assert(kMinSeconds == 60 && kMaxSeconds == 1200);

namespace {
bool noInventedProgress(const std::string& s) {
    return s.find('%') == std::string::npos && s.find("remaining") == std::string::npos && s.find("ETA") == std::string::npos &&
           s.find("seconds left") == std::string::npos;
}

int brief() {
    SimpleSettings none;
    auto e = simpleRequest("", none);
    CHECK(!e && e.error().code == "shell.simple.empty_brief");
    CHECK(simpleRequest("   \n\t", none).error().code == "shell.simple.empty_brief");
    CHECK(simpleRequest(std::string(4001, 'a'), none).error().code == "shell.simple.prompt_too_long");
    SimpleSettings s;
    s.genre = "no_such_style";
    CHECK(simpleRequest("calm piano", s).error().code == "shell.simple.genre");
    s = {};
    s.tempo = 39;
    CHECK(simpleRequest("calm piano", s).error().code == "shell.simple.tempo");
    s.tempo = 201;
    CHECK(simpleRequest("calm piano", s).error().code == "shell.simple.tempo");
    s = {};
    s.seconds = 59;
    CHECK(simpleRequest("calm piano", s).error().code == "shell.simple.length");
    s = {};
    s.key = KeySignature{12, "major"};
    CHECK(simpleRequest("calm piano", s).error().code == "shell.simple.key");
    s.key = KeySignature{0, "no_scale"};
    CHECK(simpleRequest("calm piano", s).error().code == "shell.simple.key");

    // prompt only: the compiler's tempo and key are used
    auto p = simpleRequest("calm piano at 90 BPM in D minor, 2 minutes", none);
    CHECK(p.ok());
    CHECK(p->tempo && static_cast<int>(*p->tempo) == 90);
    CHECK(p->key && p->key->tonic == 2 && p->key->scale == "minor");
    CHECK(p->title == "calm piano at 90 BPM in D minor, 2 minutes");
    // explicit settings override the prompt
    SimpleSettings o;
    o.tempo = 140;
    o.key = KeySignature{7, "major"};
    o.seed = 9;
    auto q = simpleRequest("calm piano at 90 BPM in D minor", o);
    CHECK(q.ok() && q->tempo && static_cast<int>(*q->tempo) == 140 && q->key && q->key->tonic == 7 && q->seed == 9);
    // settings only
    SimpleSettings g;
    g.genre = gen::genrePresets().front().id;
    auto r = simpleRequest("", g);
    CHECK(r.ok() && r->title == "Untitled" && r->preset == g.genre);
    // the request composes offline
    auto song = gen::composeSong(q.value());
    CHECK(song.ok());
    int notes = 0;
    for (const auto& t : song->tracks) notes += static_cast<int>(t.notes.size());
    CHECK(notes > 0);
    CHECK(static_cast<int>(song->timeMap.bpmAt(0) + 0.5) == 140);
    return 0;
}

int flowTable() {
    FirstSongFlow f;
    CHECK(f.state() == FlowState::Empty && f.next().id == "describe" && !f.next().primary);
    CHECK(f.start(1).error().code == "shell.flow.empty");
    f.setBrief(true, false);
    CHECK(f.state() == FlowState::Ready && f.next().id == "create" && f.next().label == "Create song");
    f.setBrief(false, false);
    CHECK(f.state() == FlowState::Empty);
    f.setBrief(false, true);
    CHECK(f.state() == FlowState::Ready);
    CHECK(f.start(-1).error().code == "shell.flow.no_job");
    CHECK(f.start(4).ok() && f.state() == FlowState::Creating && f.next().id == "cancel");
    CHECK(f.start(5).error().code == "shell.flow.busy");
    f.setBrief(false, false);  // ignored while creating
    CHECK(f.state() == FlowState::Creating);
    f.finished(99, "done");  // another job
    CHECK(f.state() == FlowState::Creating);
    f.listened();  // nothing to listen to yet
    CHECK(f.state() == FlowState::Creating);
    f.finished(4, "done");
    CHECK(f.state() == FlowState::Created && f.next().id == "listen" && f.next().label == "Listen");
    f.listened();
    CHECK(f.state() == FlowState::Listened && f.next().id == "edit" && f.next().label == "Open in Edit");
    // failures and cancellation keep exactly one action
    FirstSongFlow g;
    g.setBrief(true, false);
    CHECK(g.start(1).ok());
    g.finished(1, "failed", "planner refused the request");
    CHECK(g.state() == FlowState::Failed && g.next().id == "retry");
    CHECK(g.statusText().find("planner refused the request") != std::string::npos);
    CHECK(g.statusText().find("Nothing in the song changed") != std::string::npos);
    CHECK(g.start(2).ok());
    g.finished(2, "timeout");
    CHECK(g.state() == FlowState::Failed && g.statusText().find("timeout") != std::string::npos);
    CHECK(g.start(3).ok());
    g.finished(3, "cancelled");
    CHECK(g.state() == FlowState::Cancelled && g.next().id == "retry");
    // every state: one next action with a label, no invented progress
    const FlowState all[] = {FlowState::Empty, FlowState::Ready, FlowState::Creating, FlowState::Created, FlowState::Listened, FlowState::Failed, FlowState::Cancelled, FlowState::Kept};
    for (auto s : all) CHECK(!flowStateId(s).empty());
    for (FirstSongFlow* x : {&f, &g}) {
        CHECK(!x->next().label.empty());
        CHECK(noInventedProgress(x->statusText()));
    }
    FirstSongFlow h;
    CHECK(noInventedProgress(h.statusText()));
    h.setBrief(true, false);
    CHECK(noInventedProgress(h.statusText()));
    (void)h.start(1);
    CHECK(noInventedProgress(h.statusText()));
    return 0;
}

// MG-3935: a composed song that was not put in place.
int keptSong() {
    FirstSongFlow f;
    f.setBrief(true, false);
    f.kept(1, "not from here");  // nothing was started
    CHECK(f.state() == FlowState::Ready);
    CHECK(f.start(1).ok());
    f.finished(1, "done");
    f.kept(2, "another job");
    CHECK(f.state() == FlowState::Created);
    f.kept(1, "track 'Bass' is locked.");
    CHECK(f.state() == FlowState::Kept && flowStateId(f.state()) == "kept");
    CHECK(f.next().id == "use" && f.next().primary && f.next().label == "Use the composed song" && f.next().altId == "retry");
    CHECK(f.statusText().find("track 'Bass' is locked.") != std::string::npos);
    CHECK(f.statusText().find("created") == std::string::npos && noInventedProgress(f.statusText()));
    CHECK(!f.exportAvailable());
    f.listened();
    f.songEmptied();
    f.setBrief(false, false);  // the song is still there
    CHECK(f.state() == FlowState::Kept);
    f.kept(7, "another reason");  // a later song, or the same one refused again
    CHECK(f.state() == FlowState::Kept && f.jobId() == 7 && f.statusText().find("another reason") != std::string::npos);
    f.keptUsed();
    CHECK(f.state() == FlowState::Created && f.exportAvailable());
    f.keptUsed();
    CHECK(f.state() == FlowState::Created);
    // composing again from Kept
    f.setBrief(true, false);
    f.kept(7, "x");
    CHECK(f.state() == FlowState::Kept && f.start(8).ok() && f.state() == FlowState::Creating);
    return 0;
}

int journey() {
    // After project setup (an open song workspace), from an empty song: count the primary actions to hear a new song.
    FirstSongFlow f;
    int primary = 0;
    f.setBrief(true, false);  // typing the description is text entry, not a primary action
    CHECK(f.next().primary && f.next().id == "create");
    ++primary;
    CHECK(f.start(1).ok());
    CHECK(!f.next().primary);  // waiting: no action required
    f.finished(1, "done");
    CHECK(f.next().primary && f.next().id == "listen");
    ++primary;
    f.listened();
    CHECK(primary == 2 && primary <= 3);
    CHECK(f.next().id == "edit");  // the third primary action continues into editing
    std::printf("journey: %d primary actions to hear the first song (target <= 3)\n", primary);
    return 0;
}
}  // namespace

// MG-1074: export is offered once a song exists (also after listening or failed playback), never before or after a
// failed or cancelled job; the guide names the Export MIDI step after create, with the page key only when bound.
int exportStep() {
    FirstSongFlow f;
    CHECK(!f.exportAvailable());  // Empty
    f.setBrief(true, false);
    CHECK(!f.exportAvailable());  // Ready
    CHECK(f.start(1).ok());
    CHECK(!f.exportAvailable());  // Creating
    f.finished(1, "done");
    CHECK(f.state() == FlowState::Created && f.exportAvailable());
    const auto next = f.next();
    f.playbackUnavailable("no output device");
    CHECK(f.exportAvailable());
    f.listened();
    CHECK(f.state() == FlowState::Listened && f.exportAvailable());
    FirstSongFlow failed;
    failed.setBrief(true, false);
    CHECK(failed.start(2).ok());
    failed.finished(2, "failed", "engine error");
    CHECK(failed.state() == FlowState::Failed && !failed.exportAvailable());
    FirstSongFlow cancelled;
    cancelled.setBrief(true, false);
    CHECK(cancelled.start(3).ok());
    cancelled.finished(3, "cancelled");
    CHECK(cancelled.state() == FlowState::Cancelled && !cancelled.exportAvailable());
    // next() is unchanged by the export step: Created still offers Listen with Open in Edit beside it
    CHECK(next.id == "listen" && next.altId == "edit");
    const auto unbound = keyboardGuide("Ctrl+Enter", "Ctrl+S", "F1");
    CHECK(unbound.size() == 5 && unbound[2].id == "export" && unbound[2].key.empty());
    CHECK(unbound[2].text == "Then Tab to Export MIDI and press Space to write a MIDI file; listening is optional.");
    const auto bound = keyboardGuide("Ctrl+Enter", "Ctrl+S", "F1", "Alt+X");
    CHECK(bound[2].key == "Alt+X" && bound[2].text.find("Press Alt+X (or Tab to Export MIDI and press Space)") == 0);
    CHECK(guideText(bound).find("Alt+X") != std::string::npos);
    return 0;
}

// MG-1684: an emptied song takes back the actions that need notes; other states are unchanged.
int emptied() {
    FirstSongFlow f;
    f.setBrief(true, false);
    CHECK(f.start(1).ok());
    f.finished(1, "done");
    f.playbackUnavailable("no output device");
    f.songEmptied();
    CHECK(f.state() == FlowState::Ready && f.next().id == "create" && !f.exportAvailable() && !f.playbackIsUnavailable());
    FirstSongFlow g;  // listened, then the brief cleared: back to Empty
    g.setBrief(true, false);
    CHECK(g.start(2).ok());
    g.finished(2, "done");
    g.listened();
    g.setBrief(false, false);
    g.songEmptied();
    CHECK(g.state() == FlowState::Empty && g.next().id == "describe");
    FirstSongFlow c;  // creating: the job's result decides
    c.setBrief(true, false);
    CHECK(c.start(3).ok());
    c.songEmptied();
    CHECK(c.state() == FlowState::Creating);
    c.finished(3, "failed", "engine error");
    c.songEmptied();
    CHECK(c.state() == FlowState::Failed && c.next().id == "retry");
    FirstSongFlow e;
    e.songEmptied();
    CHECK(e.state() == FlowState::Empty);
    return 0;
}

// MG-1696 AC-1: one fallback line per report entry, in order; played and silent wording; none for an empty report.
int fallbackLines() {
    gen::ComposeReport r;
    CHECK(fallbackNoticeLines(r).empty());
    gen::ComposeReport::Fallback a{"Lead", "intro", {}};
    a.detail.requested = "af_rondo";
    a.detail.used = "melody_contour";
    gen::ComposeReport::Fallback b{"Bass", "verse", {}};
    b.detail.requested = "bass_octave";
    r.fallbacks = {a, b};
    const auto lines = fallbackNoticeLines(r);
    CHECK(lines.size() == 2);
    CHECK(lines[0] == "Section intro, track Lead: af_rondo was asked for, melody_contour played instead.");
    CHECK(lines[1] == "Section verse, track Bass: bass_octave was asked for; no engine could write it, so it is left silent.");
    return 0;
}

// MG-3782: chords alone are content; declared vs estimated key rows (matching, transposed copy, empty section).
Composition keySong(int shift) {
    Composition c;
    c.key = KeySignature{0, "major"};
    Track t;
    t.name = "Piano";
    t.role = TrackRole::Piano;
    const int line[] = {60, 64, 67, 72, 65, 69, 72, 67, 71, 74, 79, 60, 64, 67, 60, 48};
    const Tick bar = c.timeMap.barToTick(1);
    StableId id = 1;
    for (int b = 0; b < 4; ++b)
        for (int i = 0; i < 4; ++i) {
            Note n;
            n.id = id++;
            n.start = b * bar + i * bar / 4;
            n.duration = bar / 4;
            n.pitch = line[(b * 4 + i) % 16] + shift;
            t.notes.push_back(n);
        }
    c.tracks.push_back(t);
    c.sections = {Section{"a", "verse", 0, 4}, Section{"b", "outro", 4, 2}};
    return c;
}

int contentAndKey() {
    Composition empty;
    CHECK(!songHasContent(empty));
    Composition chords;
    chords.chords.push_back(ChordEvent{});
    CHECK(songHasContent(chords));
    CHECK(songHasContent(keySong(0)));
    // MG-2585: one section of a song: notes in sections 0 and 1, none in 2
    Composition three = keySong(0);
    three.sections = {Section{"a", "verse", 0, 2}, Section{"b", "chorus", 2, 2}, Section{"c", "outro", 4, 2}};
    CHECK(sectionHasContent(three, 0) && sectionHasContent(three, 1) && !sectionHasContent(three, 2));
    CHECK(sectionHasContent(three, -1) && sectionHasContent(three, 3));  // no such section: the whole song
    ChordEvent held;
    held.start = three.timeMap.barToTick(6);  // right behind section 2
    three.chords.push_back(held);
    CHECK(!sectionHasContent(three, 2));
    three.chords.back().start = three.timeMap.barToTick(5);
    CHECK(sectionHasContent(three, 2));
    Composition bare;
    bare.sections = three.sections;
    for (int i = -1; i <= 3; ++i) CHECK(!sectionHasContent(bare, i));
    const auto rows = keyRows(keySong(0));
    CHECK(rows.size() == 3 && rows[0].span == "Song" && rows[1].span == "a" && rows[2].span == "b");
    CHECK(rows[0].estimated && !rows[0].mismatch && rows[1].estimated && !rows[1].mismatch);
    CHECK(!rows[2].estimated && !rows[2].mismatch && rows[2].reason == "empty");
    CHECK(keyRowText(rows[2]) == "Section b (bars 5-6): declared C major, estimated undefined (no pitched note)");
    CHECK(keyRowText(rows[0]) == "Song: declared C major, estimated C major");
    const auto up = keyRows(keySong(2));
    CHECK(up[0].mismatch && up[1].mismatch && !up[2].mismatch && !up[2].estimated);
    CHECK(keyRowText(up[0]).find(" - MISMATCH") != std::string::npos);
    Composition kc = keySong(2);  // a declared key change to D major at bar 1 makes the transposed copy match again
    kc.keyChanges.push_back(KeyChange{0, KeySignature{2, "major"}});
    CHECK(!keyRows(kc)[1].mismatch);
    CHECK(minorScale("dorian") && minorScale("harmonic_minor") && !minorScale("mixolydian"));
    return 0;
}

// MG-3780: closed-list failure classes; the adherence card lists the unmet items of the CLI's adherence JSON.
int failureClassesAndCard() {
    CHECK(generationFailureClasses().size() == 4);
    CHECK(classifyGenerationFailure("ai.verb.context_overflow").id == "too_long");
    CHECK(classifyGenerationFailure("plan.too_long").id == "too_long");
    CHECK(classifyGenerationFailure("provider.timeout").id == "provider");
    CHECK(classifyGenerationFailure("claude.invalid_request_error").id == "provider");
    CHECK(classifyGenerationFailure("plan.no_json").id == "provider");
    CHECK(classifyGenerationFailure("plan.key").id == "brief");
    CHECK(classifyGenerationFailure("harmony.infeasible").id == "brief");
    CHECK(classifyGenerationFailure("gen.bad_spec").id == "brief");
    CHECK(classifyGenerationFailure("zz.never_seen").id == "generation");
    CHECK(classifyGenerationFailure("").id == "generation");
    for (std::size_t a = 0; a < generationFailureClasses().size(); ++a)
        for (std::size_t b = a + 1; b < generationFailureClasses().size(); ++b)
            CHECK(generationFailureText(generationFailureClasses()[a]) != generationFailureText(generationFailureClasses()[b]));
    const auto card = adherenceCard("fast song in F# minor at 170 BPM", keySong(0));
    CHECK(card.ok && card.checked > 0 && !card.unmet.empty());
    const auto lines = adherenceCardLines(card);
    CHECK(lines.size() == card.unmet.size() + 1 && lines[0].rfind("Not met in this song (", 0) == 0);
    return 0;
}

MG_TEST_MAIN(shell_simple_check) {
    if (brief()) return 1;
    if (flowTable() || keptSong()) return 1;
    if (journey()) return 1;
    if (exportStep()) return 1;
    if (emptied()) return 1;
    if (fallbackLines()) return 1;
    if (contentAndKey()) return 1;
    if (failureClassesAndCard()) return 1;
    std::printf("shell_simple_check: OK\n");
    return 0;
}
