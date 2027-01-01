// MG-1055 (the refactor plan F13-b) inspector findings check: a hanging note from a synthetic SMF is a located hard finding with
// an unapplied repair preview (golden findings JSON, song unchanged), an intentionally empty section is not an error,
// crowded registers are advisory measurements, and the selection filter keeps the overlapping findings, hard first.
// Qt-free, offline.
// MG-2177 (case source_track): the import keeps each part's SMF track; note.hanging looks only among the parts of the
// warning's track and names that source track; the map is saved with the song only when set.
// MG-3378 (case durations): the located note.hanging finding gives imported, repaired, pedal-sustained and arrangement
// beats apart; the not-located findings give only the arrangement beats (the note values absent, not zero).
// Usage: inspector_findings_check [hanging|silent|clash|selection|source_track|durations|all] [GOLDEN.json] [--print]
#include "mg_test_main.h"

#include <cctype>
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/analysis/findings.h"
#include "midigenesis/core/project.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/shell/inspector.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
using namespace mg::analysis;

std::string gGolden;
bool gPrint = false;

// Format 0, PPQ 480, one track "Lead": note-on 64 at tick 960, (note-off at 1440 when `closed`), end of track at 3840.
std::vector<std::uint8_t> smfBytes(bool closed) {
    std::vector<std::uint8_t> trk = {0x00, 0xFF, 0x03, 0x04, 'L', 'e', 'a', 'd', 0x87, 0x40, 0x90, 0x40, 0x64};
    if (closed) {
        const std::vector<std::uint8_t> off = {0x83, 0x60, 0x80, 0x40, 0x00, 0x8F, 0x00, 0xFF, 0x2F, 0x00};  // +480, +2400
        trk.insert(trk.end(), off.begin(), off.end());
    } else {
        const std::vector<std::uint8_t> end = {0x96, 0x40, 0xFF, 0x2F, 0x00};  // +2880 -> 3840
        trk.insert(trk.end(), end.begin(), end.end());
    }
    std::vector<std::uint8_t> b = {'M', 'T', 'h', 'd', 0, 0, 0, 6, 0, 0, 0, 1, 0x01, 0xE0, 'M', 'T', 'r', 'k', 0, 0, 0, static_cast<std::uint8_t>(trk.size())};
    b.insert(b.end(), trk.begin(), trk.end());
    return b;
}

std::vector<Finding> withCode(const std::vector<Finding>& fs, const std::string& code) {
    std::vector<Finding> out;
    for (const auto& f : fs)
        if (f.code == code) out.push_back(f);
    return out;
}

int caseHanging() {
    auto smf = midi::readSmf(smfBytes(false));
    CHECK(smf.ok());
    midi::ImportReport rep;
    auto song = midi::smfToComposition(smf.value(), rep);
    CHECK(song.ok() && rep.danglingNoteOns == 1);
    const Composition& c = song.value();
    const std::string before = toJson(c).dump();
    const auto fs = shell::inspectorFindings(c, &rep);
    CHECK(toJson(c).dump() == before);  // read-only
    const auto h = withCode(fs, "note.hanging");
    CHECK(h.size() == 1 && h[0].severity == FindingSeverity::Hard && h[0].status == FindingStatus::Violated);
    CHECK(h[0].location.track == 0 && h[0].location.position == "1.3.0" && h[0].location.startTick == 960 && h[0].location.endTick == 3840);
    CHECK(h[0].location.noteIds.size() == 1 && h[0].location.noteIds[0] == c.tracks[0].notes[0].id && h[0].location.trackName == "Lead");
    const Json& r = h[0].extra["repair"];
    CHECK(r["kind"].asString() == "set_end" && r["end_tick"].asInt() == 1440 && r["from_end"].asInt() == 3840 && r["rule"].asString() == "one_beat");
    CHECK(c.tracks[0].notes[0].end() == 3840);  // the preview is never applied
    const std::string doc = findingsJson(fs).dump(1) + "\n";
    if (gPrint) std::printf("%s", doc.c_str());
    if (!gGolden.empty()) {
        auto g = readText(gGolden, 1u << 20);
        CHECK(g.ok());
        std::string want = g.value();
        std::string lf;
        for (char ch : want)
            if (ch != '\r') lf += ch;
        if (lf != doc) {
            std::fprintf(stderr, "golden mismatch; got:\n%s", doc.c_str());
            return 1;
        }
    }
    // The next onset of the same pitch wins over one beat.
    Composition two = c;
    Note again = c.tracks[0].notes[0];
    again.id = two.allocateId();
    again.start = 2400;
    again.duration = 240;
    two.tracks[0].notes.push_back(again);
    two.tracks[0].notes[0].duration = 3840 - 960;  // still the closed note (ends at the track's last note end)
    const auto f2 = withCode(shell::inspectorFindings(two, &rep), "note.hanging");
    CHECK(f2.size() == 1 && f2[0].extra["repair"]["end_tick"].asInt() == 2400 && f2[0].extra["repair"]["rule"].asString() == "next_onset_same_pitch");
    // No unique match: song-wide at the tick, no note id, still hard.
    Composition none = c;
    none.tracks[0].notes[0].start = 480;
    const auto f3 = withCode(shell::inspectorFindings(none, &rep), "note.hanging");
    CHECK(f3.size() == 1 && f3[0].location.track == -1 && f3[0].location.noteIds.empty() && f3[0].location.startTick == 960 &&
          f3[0].severity == FindingSeverity::Hard && f3[0].extra["smf_track"].asInt() == 0);
    // Clean file: none.
    auto clean = midi::readSmf(smfBytes(true));
    CHECK(clean.ok());
    midi::ImportReport cr;
    auto cs = midi::smfToComposition(clean.value(), cr);
    CHECK(cs.ok() && cr.danglingNoteOns == 0 && withCode(shell::inspectorFindings(cs.value(), &cr), "note.hanging").empty());
    // No report: one not_estimable, song-wide, no ticks.
    const auto f4 = withCode(shell::inspectorFindings(c, nullptr), "note.hanging");
    CHECK(f4.size() == 1 && f4[0].status == FindingStatus::NotEstimable && f4[0].location.track == -1 && f4[0].location.startTick == 0 &&
          f4[0].location.endTick == 0);
    return 0;
}

// MG-3378
int caseDurations() {
    auto smf = midi::readSmf(smfBytes(false));
    CHECK(smf.ok());
    midi::ImportReport rep;
    auto song = midi::smfToComposition(smf.value(), rep);
    CHECK(song.ok());
    const Composition& c = song.value();
    // The note starts at tick 960, the import closed it at 3840 (6 beats), the repair ends it at 1440 (1 beat); the song
    // is 8 beats long; the pedal is up.
    auto h = withCode(shell::inspectorFindings(c, &rep), "note.hanging");
    CHECK(h.size() == 1);
    const Json& d = h[0].extra["durations"];
    CHECK(d.isObject() && d["imported_beats"].asDouble() == 6.0 && d["repaired_beats"].asDouble() == 1.0);
    CHECK(d["pedal_sustained_beats"].asDouble() == 0.0 && d["arrangement_beats"].asDouble() == 8.0);
    CHECK(d["imported_beats"].asDouble() != d["arrangement_beats"].asDouble());  // the imported length is not the song length
    CHECK(d.size() == 5);  // four separate values, no summed one, and the sentence
    CHECK(d["text"].asString() == "the imported length runs to where the import closed the note; it is not the length of the song");
    // The pedal down until tick 2400: it holds from the proposed end (1440) for two beats.
    Composition pedalled = c;
    pedalled.tracks[0].controls = {{0, ControlType::ControlChange, 64, 127}, {2400, ControlType::ControlChange, 64, 0}};
    h = withCode(shell::inspectorFindings(pedalled, &rep), "note.hanging");
    CHECK(h.size() == 1 && h[0].extra["durations"]["pedal_sustained_beats"].asDouble() == 2.0);
    // Never lifted: up to the song end (3840), five beats.
    pedalled.tracks[0].controls.pop_back();
    h = withCode(shell::inspectorFindings(pedalled, &rep), "note.hanging");
    CHECK(h.size() == 1 && h[0].extra["durations"]["pedal_sustained_beats"].asDouble() == 5.0);
    // Not located (no unique note) and no import report: only the arrangement beats.
    Composition none = c;
    none.tracks[0].notes[0].start = 480;
    for (const auto& f : {withCode(shell::inspectorFindings(none, &rep), "note.hanging"), withCode(shell::inspectorFindings(c, nullptr), "note.hanging")}) {
        CHECK(f.size() == 1);
        const Json& nd = f[0].extra["durations"];
        CHECK(nd.isObject() && nd.size() == 1 && nd.contains("arrangement_beats") && !nd.contains("imported_beats") && !nd.contains("text"));
    }
    std::printf("inspector_findings_check durations: located and not-located findings checked\n");
    return 0;
}

Composition drumSong(bool drumsInVerse) {
    Composition c;
    Track d;
    d.id = 1;
    d.name = "Drums";
    d.role = TrackRole::Drums;
    d.channel = kPercussionChannel;
    if (drumsInVerse)
        for (int i = 0; i < 4; ++i) {
            Note n;
            n.id = 10 + static_cast<StableId>(i);
            n.start = i * 1920;
            n.duration = 240;
            n.pitch = 36;
            d.notes.push_back(n);
        }
    Track p;
    p.id = 2;
    p.name = "Keys";
    p.role = TrackRole::Piano;
    for (int i = 0; i < 8; ++i) {
        Note n;
        n.id = 20 + static_cast<StableId>(i);
        n.start = i * 1920;
        n.duration = 1920;
        n.pitch = 60;
        p.notes.push_back(n);
    }
    c.tracks = {d, p};
    return c;
}

int caseSilent() {
    auto b = adherenceBriefFromText(
        R"({"sections":[{"label":"verse","bars":4,"required_roles":["drums"]},{"label":"breakdown","bars":4,"excluded_roles":["drums"]}]})");
    CHECK(b.ok());
    const auto q = findingRequestFromBrief(b.value());
    const auto ok = actualEventFindings(q, drumSong(true));
    CHECK(withCode(ok, "form.required_role_missing").empty() && withCode(ok, "role.missing").empty());
    const auto planted = withCode(actualEventFindings(q, drumSong(false)), "form.required_role_missing");
    CHECK(planted.size() == 1 && planted[0].location.section == "verse" && planted[0].severity == FindingSeverity::Hard);
    CHECK(planted[0].location.startTick == 0 && planted[0].location.endTick == 4 * 1920);
    // A breakdown marked silent with no notes at all gives no finding either.
    auto s = adherenceBriefFromText(R"({"sections":[{"label":"verse","bars":4,"required_roles":["drums"]},{"label":"breakdown","bars":4,"silent":true,"required_roles":["drums"]}]})");
    CHECK(s.ok());
    CHECK(withCode(actualEventFindings(findingRequestFromBrief(s.value()), drumSong(true)), "form.required_role_missing").empty());
    return 0;
}

Track pitched(StableId id, const std::string& name, TrackRole role, int channel, const std::vector<std::vector<int>>& notes) {
    Track t;
    t.id = id;
    t.name = name;
    t.role = role;
    t.channel = channel;
    StableId nid = id * 100;
    for (const auto& n : notes) {
        Note x;
        x.id = nid++;
        x.start = n[0];
        x.duration = n[1];
        x.pitch = n[2];
        t.notes.push_back(x);
    }
    return t;
}

Composition clashSong(const std::vector<std::vector<int>>& lead, bool sections = true, TrackRole leadRole = TrackRole::Lead, int leadChannel = 1) {
    Composition c;
    c.tracks = {pitched(1, "Pad", TrackRole::Pad, 0, {{0, 7680, 60}, {0, 7680, 72}}), pitched(2, "Lead", leadRole, leadChannel, lead)};
    if (sections) c.sections = {Section{"verse", "verse", 0, 4}};
    return c;
}

int caseClash() {
    // Lead 62..70 over bars 1-2 against the pad (60, 72) over bars 1-4: overlap 70 - 62 = 8, share 3840 / 7680 = 0.5.
    const std::vector<std::vector<int>> crowded = {{0, 960, 62}, {960, 960, 66}, {1920, 960, 70}, {2880, 960, 64}};
    const auto fs = withCode(shell::inspectorFindings(clashSong(crowded), nullptr), "register.clash");
    CHECK(fs.size() == 1 && fs[0].severity == FindingSeverity::Advisory && fs[0].status == FindingStatus::Violated);
    CHECK(fs[0].extra["overlap_semitones"].asInt() == 8 && fs[0].extra["low"].asInt() == 62 && fs[0].extra["high"].asInt() == 70);
    CHECK(fs[0].extra["co_sounding_share"].asDouble() == 0.5 && fs[0].extra["tracks"].size() == 2 && fs[0].extra["tracks"].asArray()[1].asInt() == 1);
    CHECK(fs[0].location.track == 0 && fs[0].location.section == "verse" && fs[0].location.startTick == 0 && fs[0].location.endTick == 7680);
    std::string msg = fs[0].message;
    for (auto& ch : msg) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    CHECK(msg.find("dissonan") == std::string::npos && msg.find("wrong") == std::string::npos);
    // Without sections: the whole song [0, last note end).
    const auto ns = withCode(shell::inspectorFindings(clashSong(crowded, false), nullptr), "register.clash");
    CHECK(ns.size() == 1 && ns[0].location.section.empty() && ns[0].location.endTick == 7680 && ns[0].extra["co_sounding_share"].asDouble() == 0.5);
    // Overlap 6 (lead 66..72): none. Separate registers: none.
    CHECK(withCode(shell::inspectorFindings(clashSong({{0, 3840, 66}, {0, 3840, 72}}), nullptr), "register.clash").empty());
    CHECK(withCode(shell::inspectorFindings(clashSong({{0, 3840, 80}, {0, 3840, 86}}), nullptr), "register.clash").empty());
    // Below 25% co-sounding (1680 of 7680 = 21.9%): none; exactly 25%: reported.
    CHECK(withCode(shell::inspectorFindings(clashSong({{0, 1680, 62}, {0, 1680, 70}}), nullptr), "register.clash").empty());
    CHECK(withCode(shell::inspectorFindings(clashSong({{0, 1920, 62}, {0, 1920, 70}}), nullptr), "register.clash").size() == 1);
    // Never together: pad only in bars 1-2, lead in bars 3-4.
    Composition apart = clashSong({{3840, 3840, 62}, {3840, 3840, 70}});
    for (auto& n : apart.tracks[0].notes) n.duration = 3840;
    CHECK(withCode(shell::inspectorFindings(apart, nullptr), "register.clash").empty());
    // Drums and percussion never clash (role, or the percussion channel).
    CHECK(withCode(shell::inspectorFindings(clashSong(crowded, true, TrackRole::Drums, kPercussionChannel), nullptr), "register.clash").empty());
    CHECK(withCode(shell::inspectorFindings(clashSong(crowded, true, TrackRole::Lead, kPercussionChannel), nullptr), "register.clash").empty());
    // One pitched track only: none.
    Composition one = clashSong(crowded);
    one.tracks.pop_back();
    CHECK(withCode(shell::inspectorFindings(one, nullptr), "register.clash").empty());
    return 0;
}

Finding mk(const std::string& code, FindingSeverity sev, int track, std::vector<StableId> ids, Tick s, Tick e) {
    Finding f;
    f.code = code;
    f.severity = sev;
    f.location.track = track;
    f.location.noteIds = std::move(ids);
    f.location.startTick = s;
    f.location.endTick = e;
    return f;
}

std::vector<std::string> codes(const std::vector<Finding>& fs) {
    std::vector<std::string> out;
    for (const auto& f : fs) out.push_back(f.code);
    return out;
}

int caseSelection() {
    Composition c;
    c.tracks = {pitched(101, "A", TrackRole::Lead, 0, {{0, 480, 60}}), pitched(102, "B", TrackRole::Pad, 1, {{960, 480, 60}})};
    const std::vector<Finding> all = {mk("f1", FindingSeverity::Hard, 0, {5}, 0, 480), mk("f2", FindingSeverity::Advisory, 1, {9}, 960, 1440),
                                      mk("f3", FindingSeverity::Hard, -1, {}, 0, 3840), mk("f4", FindingSeverity::Advisory, 0, {}, 1920, 3840)};
    shell::InspectorSelection none;
    CHECK(codes(shell::findingsForSelection(c, all, none)) == (std::vector<std::string>{"f1", "f3", "f2", "f4"}));
    shell::InspectorSelection notes;
    notes.notes = {9};
    CHECK(codes(shell::findingsForSelection(c, all, notes)) == std::vector<std::string>{"f2"});
    shell::InspectorSelection track;
    track.activeTrack = 101;
    track.tracks = {101};
    CHECK(codes(shell::findingsForSelection(c, all, track)) == (std::vector<std::string>{"f1", "f3", "f4"}));
    shell::InspectorSelection range;
    tl::RangeScope r;
    r.begin = 1000;
    r.end = 2000;
    range.range = r;
    const auto rs = shell::findingsForSelection(c, all, range);
    CHECK(codes(rs) == (std::vector<std::string>{"f3", "f2", "f4"}));
    int hard = 0, adv = 0;
    for (const auto& f : rs) (f.severity == FindingSeverity::Hard ? hard : adv)++;
    CHECK(hard == 1 && adv == 2);
    return 0;
}

// MG-2177: a format 1 file (PPQ 480): track 1 conductor, track 2 "bass" (channel 1, note 40 from 0 to 1920, its end),
// track 3 "keys" (channel 2 note-on 60 at 0 without a note-off, end at 1920). With `split`, track 3 also has a channel 3
// note 60 from 0 to 1920, so two parts of track 3 have a candidate note.
std::vector<std::uint8_t> chunk(std::vector<std::uint8_t> body) {
    std::vector<std::uint8_t> b = {'M', 'T', 'r', 'k', 0, 0, static_cast<std::uint8_t>(body.size() >> 8), static_cast<std::uint8_t>(body.size() & 0xFF)};
    b.insert(b.end(), body.begin(), body.end());
    return b;
}
std::vector<std::uint8_t> threeTracks(bool split) {
    std::vector<std::uint8_t> b = {'M', 'T', 'h', 'd', 0, 0, 0, 6, 0, 1, 0, 3, 0x01, 0xE0};
    const auto conductor = chunk({0x00, 0xFF, 0x2F, 0x00});
    const auto bass = chunk({0x00, 0xFF, 0x03, 0x04, 'b', 'a', 's', 's', 0x00, 0x90, 0x28, 0x64, 0x8F, 0x00, 0x80, 0x28, 0x00, 0x00, 0xFF, 0x2F, 0x00});
    std::vector<std::uint8_t> keys = {0x00, 0xFF, 0x03, 0x04, 'k', 'e', 'y', 's', 0x00, 0x91, 0x3C, 0x64};
    if (split) {
        const std::vector<std::uint8_t> more = {0x00, 0x92, 0x3C, 0x64, 0x8F, 0x00, 0x82, 0x3C, 0x00, 0x00, 0xFF, 0x2F, 0x00};
        keys.insert(keys.end(), more.begin(), more.end());
    } else {
        const std::vector<std::uint8_t> end = {0x8F, 0x00, 0xFF, 0x2F, 0x00};
        keys.insert(keys.end(), end.begin(), end.end());
    }
    for (const auto* c : {&conductor, &bass}) b.insert(b.end(), c->begin(), c->end());
    const auto k = chunk(keys);
    b.insert(b.end(), k.begin(), k.end());
    return b;
}

int caseSourceTrack() {
    auto smf = midi::readSmf(threeTracks(false));
    CHECK(smf.ok());
    midi::ImportReport rep;
    auto song = midi::smfToComposition(smf.value(), rep);
    CHECK(song.ok() && rep.danglingNoteOns == 1);
    const Composition& c = song.value();
    // The map: every created part and its SMF track (FR-001, FR-002).
    CHECK(c.tracks.size() == 2 && c.tracks[0].name == "bass" && c.tracks[1].name == "keys");
    CHECK(c.tracks[0].sourceTrack == 1 && c.tracks[1].sourceTrack == 2);
    CHECK(rep.sourceTracks.size() == 2);
    CHECK(rep.sourceTracks[0].part == c.tracks[0].id && rep.sourceTracks[0].smfTrack == 1 && rep.sourceTracks[0].name == "bass");
    CHECK(rep.sourceTracks[1].part == c.tracks[1].id && rep.sourceTracks[1].smfTrack == 2 && rep.sourceTracks[1].name == "keys");
    // The finding names source track 3 "keys" and locates the keys note, although the bass note also starts at the
    // warning's tick and runs to its part's end (the rule across every part found two candidates and placed none).
    auto h = withCode(shell::inspectorFindings(c, &rep), "note.hanging");
    CHECK(h.size() == 1 && h[0].status == FindingStatus::Violated);
    CHECK(h[0].location.track == 1 && h[0].location.trackName == "keys");
    CHECK(h[0].location.noteIds.size() == 1 && h[0].location.noteIds[0] == c.tracks[1].notes[0].id);
    CHECK(h[0].extra["source_track"].asInt() == 2 && h[0].extra["source_track_name"].asString() == "keys" && h[0].extra["smf_track"].asInt() == 2);
    CHECK(h[0].message.find("(source track 3 'keys')") != std::string::npos);
    CHECK(h[0].extra.contains("repair"));
    // The same song without the map (as saved before MG-2177): the old search across every part finds two candidates.
    Composition old = c;
    for (auto& t : old.tracks) t.sourceTrack = -1;
    auto ho = withCode(shell::inspectorFindings(old, &rep), "note.hanging");
    CHECK(ho.size() == 1 && ho[0].location.noteIds.empty() && ho[0].extra["source_track"].asInt() == 2);
    // A split track: two parts of track 3 each have a candidate; the finding names the source track and no part (FR-006).
    auto smf2 = midi::readSmf(threeTracks(true));
    CHECK(smf2.ok());
    midi::ImportReport rep2;
    auto song2 = midi::smfToComposition(smf2.value(), rep2);
    CHECK(song2.ok() && rep2.danglingNoteOns == 1 && song2.value().tracks.size() == 3);
    auto hs = withCode(shell::inspectorFindings(song2.value(), &rep2), "note.hanging");
    CHECK(hs.size() == 1 && hs[0].location.noteIds.empty() && hs[0].location.track < 0);
    CHECK(hs[0].extra["source_track"].asInt() == 2 && hs[0].message.find("(source track 3 'keys')") != std::string::npos);
    // Persist (US2): save and load keep every part's source track.
    const Json saved = toJson(c);
    CHECK(saved.dump().find("\"source_track\"") != std::string::npos);
    auto back = compositionFromJson(saved);
    CHECK(back.ok() && back.value().tracks.size() == 2);
    CHECK(back.value().tracks[0].sourceTrack == 1 && back.value().tracks[1].sourceTrack == 2);
    CHECK(toJson(back.value()).dump() == saved.dump());
    // A song made without import keeps its bytes: no source_track key, and it loads unchanged.
    const Json plain = toJson(old);
    CHECK(plain.dump().find("source_track") == std::string::npos);
    auto plainBack = compositionFromJson(plain);
    CHECK(plainBack.ok() && plainBack.value().tracks[0].sourceTrack == -1 && toJson(plainBack.value()).dump() == plain.dump());
    // A malformed saved value is refused with schema.range.
    for (const Json& bad : {Json(-1), Json(70000), Json(std::string("2"))}) {
        Json j = saved;
        j["tracks"].mutArray()[0]["source_track"] = bad;
        auto r = compositionFromJson(j);
        CHECK(!r.ok() && r.error().code == "schema.range");
    }
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(inspector_findings_check, int argc, char** argv) {
    std::string which = argc > 1 ? argv[1] : "all";
    for (int i = 2; i < argc; ++i) {
        const std::string a = argv[i];
        if (a == "--print") gPrint = true;
        else gGolden = a;
    }
    struct Case { const char* name; int (*fn)(); };
    const Case cases[] = {{"hanging", caseHanging}, {"silent", caseSilent}, {"clash", caseClash}, {"selection", caseSelection}, {"source_track", caseSourceTrack}, {"durations", caseDurations}};
    bool any = false;
    for (const auto& c : cases) {
        if (which != "all" && which != c.name) continue;
        any = true;
        if (int rc = c.fn()) {
            std::fprintf(stderr, "inspector_findings_check: case %s failed\n", c.name);
            return rc;
        }
    }
    if (!any) {
        std::fprintf(stderr, "inspector_findings_check: unknown case '%s'\n", which.c_str());
        return 2;
    }
    if (!gPrint) std::printf("inspector_findings_check: OK\n");
    return 0;
}
