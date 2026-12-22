// MG-3321 backlog.mg3321.ac01_requested_instrument_realised / ac02_fallback_named (DRAFT-03e): an instrument named in a
// prompt is played by its part, or the entry names the program used instead and why. The entries are read from the
// composed song's tracks, never from the plan label.
#include "mg_test_main.h"

#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/ai/ai.h"
#include "midigenesis/ai/instrument_requests.h"
#include "midigenesis/generators/song.h"

using namespace mg;

namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
    if (ok) return;
    std::printf("FAIL %s\n", what.c_str());
    ++failures;
}

struct Made {
    ai::ConstraintSet c;
    Result<Composition> song = Result<Composition>::fail("x", "not made");
    std::vector<ai::InstrumentEntry> entries;
};
Made make(const std::string& prompt) {
    Made m;
    m.c = ai::compilePrompt(prompt);
    m.c.newBrief = true;  // read as a new brief, as generate --prompt does
    const auto plan = ai::planFromConstraints(m.c, 3);
    if (!plan.ok()) return m;
    m.song = gen::composeSong(ai::requestFromPlan(plan.value(), 3));
    if (m.song.ok()) m.entries = ai::instrumentReport(m.c.instrumentRequests, m.song.value());
    return m;
}
const ai::InstrumentEntry* entryFor(const std::vector<ai::InstrumentEntry>& entries, const std::string& word) {
    for (const auto& e : entries)
        if (e.request.word == word) return &e;
    return nullptr;
}
// A check of the draft: every request has an entry, and an entry reads realised only when the part's track plays it.
bool reportHonest(const std::vector<ai::InstrumentRequest>& requests, const std::vector<ai::InstrumentEntry>& entries, const Composition& song) {
    if (entries.size() != requests.size()) return false;
    for (const auto& e : entries) {
        const Track* t = song.findTrackByRole(e.request.role);
        if (e.realised && (!t || t->program != e.programWanted)) return false;
        if (!e.realised && e.reason.empty()) return false;
    }
    return true;
}
}  // namespace

MG_TEST_MAIN(instrument_request_check) {
    // AC-1: "choir chords" and "a cello" are realised in the notes' tracks.
    {
        const Made m = make("slow hymn with choir chords");
        check(m.song.ok() && m.entries.size() == 1, "choir chords: one entry");
        const auto* e = entryFor(m.entries, "choir");
        check(e && e->request.role == TrackRole::Chords && e->realised && e->programUsed == 52, "choir chords realised on program 52");
        if (e) check(ai::instrumentEntryLine(*e) == "prompt instrument: choir for chords: realised (program 53 Choir Aahs)", "line: " + ai::instrumentEntryLine(*e));
        // Planted AC-1 fault: the chords track plays piano for the same request.
        if (m.song.ok()) {
            Composition planted = m.song.value();
            for (auto& t : planted.tracks)
                if (t.role == TrackRole::Chords) t.program = 0;
            const auto entries = ai::instrumentReport(m.c.instrumentRequests, planted);
            check(entries.size() == 1 && !entries[0].realised && entries[0].programUsed == 0 &&
                      entries[0].reason == "the chords track plays program 1 instead",
                  "planted piano chords: not realised, program named");
            // A report that calls it realised anyway is rejected.
            auto lying = entries;
            lying[0].realised = true;
            lying[0].reason.clear();
            check(!reportHonest(m.c.instrumentRequests, lying, planted), "planted: a realised entry with piano playing is rejected");
            check(reportHonest(m.c.instrumentRequests, m.entries, m.song.value()), "the real report is honest");
        }
    }
    {
        const Made m = make("a ballad with a cello");
        const auto* e = entryFor(m.entries, "cello");
        check(e && e->request.role == TrackRole::Strings && e->realised && e->programUsed == 42, "a cello is realised on the strings part");
    }
    {
        const Made m = make("Driving Electric-Bass groove with a French Horn lead");
        for (const auto& e : m.entries) std::printf("entry: %s\n", ai::instrumentEntryLine(e).c_str());
        const auto* bass = entryFor(m.entries, "Electric-Bass");
        const auto* horn = entryFor(m.entries, "French Horn");
        check(bass && bass->request.role == TrackRole::Bass && bass->realised, "Electric-Bass (any case, hyphen) realised on the bass");
        check(horn && horn->request.role == TrackRole::Lead && horn->realised && horn->programUsed == 60, "French Horn lead realised on the lead part");
    }

    // AC-2: an uncatalogued name names its fallback program and the reason.
    {
        const Made m = make("a sitar lead over drums");
        const auto* e = entryFor(m.entries, "sitar");
        check(m.song.ok() && e && e->request.role == TrackRole::Lead && !e->realised && e->programWanted == -1 && e->programUsed >= 0 &&
                  e->reason == "no catalogued program for \"sitar\"",
              "sitar lead: fallback with reason");
        if (e && m.song.ok()) {
            const std::string line = ai::instrumentEntryLine(*e);
            check(line.rfind("prompt instrument: sitar for lead: fallback to program ", 0) == 0 && line.find(": no catalogued program for \"sitar\"") != std::string::npos,
                  "sitar line: " + line);
            // Planted AC-2 fault: a report without the sitar entry (silent substitution) is rejected.
            check(!reportHonest(m.c.instrumentRequests, {}, m.song.value()), "planted: a silent substitution is rejected");
        }
    }
    {
        const Made m = make("ambient piece with a harp");
        const auto* e = entryFor(m.entries, "harp");
        check(e && e->request.role == TrackRole::Guitar && !e->realised, "harp: fallback");
        if (e && e->programUsed < 0)
            check(e->reason == "no guitar track in the song" && ai::instrumentEntryLine(*e) == "prompt instrument: harp for guitar: fallback, no guitar track in the song",
                  "harp with no guitar track: " + ai::instrumentEntryLine(*e));
    }
    {
        const Made m = make("cello bass and electric bass");
        const auto* second = entryFor(m.entries, "electric bass");
        check(m.entries.size() == 2 && second && !second->realised && second->reason == "the bass part already plays cello", "two names for one part: the first wins");
    }

    // Edge cases of the reader.
    check(ai::instrumentRequestsInPrompt("a harpsichord and a saxophonist").empty(), "whole words only");
    check(ai::instrumentRequestsInPrompt("choir, choir and CHOIR").size() == 1, "one request per name");
    check(ai::instrumentRequestsInPrompt("violin cello clarinet sitar banjo harp organ oboe tuba trombone").size() == 8, "at most 8");
    check(ai::instrumentRequestsInPrompt("choir on the chords").front().role == TrackRole::Pad, "choir alone is for the pad part");
    check(ai::compilePrompt("choir chords", ai::PromptKeyGrammar::Round1).instrumentRequests.empty(), "Round1 reads no instrument names");

    // The MG-2207 notice no longer lists the names; it still lists an unknown word.
    const auto ignored = ai::unsupportedPromptWords("slow hymn with choir chords and a sitar, zorblax");
    bool listsChoir = false, listsSitar = false, listsZorblax = false;
    for (const auto& w : ignored) {
        listsChoir = listsChoir || w == "choir";
        listsSitar = listsSitar || w == "sitar";
        listsZorblax = listsZorblax || w == "zorblax";
    }
    check(!listsChoir && !listsSitar && listsZorblax, "the ignored-words notice skips instrument names only");

    // SC-003: prompts without instrument names plan exactly as with the reader off.
    for (const char* text : {"Driving rock verse in E", "lofi hip hop in e-flat", "pop song in D minor at 120 bpm", "a jig in 6/8, dotted quarter = 72",
                             "techno with strings, piano and a flute lead", "dark trance, 138 bpm, three minutes", "a song in a dark mood",
                             "jazz trio with bass, drums and piano", "epic orchestral strings and brass"}) {
        const auto c = ai::compilePrompt(text);
        check(c.instrumentRequests.empty(), std::string("'") + text + "' names no instrument");
        auto off = c;
        off.instrumentRequests.clear();
        const auto a = ai::planFromConstraints(c, 5), b = ai::planFromConstraints(off, 5);
        check(a.ok() && b.ok() && ai::planToJson(a.value()).dump() == ai::planToJson(b.value()).dump(), std::string("'") + text + "' plans as before");
    }

    // A stored brief replayed (newBrief false) plans exactly as before the reader: the names are reported only.
    for (const char* text : {"choir chords over a dark trance pad", "cello bass and a clarinet lead", "a sitar lead with a french horn"}) {
        const auto replayed = ai::compilePrompt(text);
        auto before = replayed;
        before.instrumentRequests.clear();
        check(!replayed.newBrief && !replayed.instrumentRequests.empty(), std::string("'") + text + "' is read, not applied, on replay");
        const auto a = ai::planFromConstraints(replayed, 5), b = ai::planFromConstraints(before, 5);
        check(a.ok() && b.ok() && ai::planToJson(a.value()).dump() == ai::planToJson(b.value()).dump(), std::string("'") + text + "' replays unchanged");
        auto fresh = replayed;
        fresh.newBrief = true;
        const auto n = ai::planFromConstraints(fresh, 5);
        check(n.ok() && ai::planToJson(n.value()).dump() != ai::planToJson(a.value()).dump(), std::string("'") + text + "' as a new brief takes the names");
    }

    if (failures) {
        std::printf("instrument_request_check: %d failures\n", failures);
        return 1;
    }
    std::printf("instrument_request_check: OK\n");
    return 0;
}
