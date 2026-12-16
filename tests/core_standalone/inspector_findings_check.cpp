// MG-1055 (the refactor plan F13-b) inspector findings check: a hanging note from a synthetic SMF is a located hard finding with
// an unapplied repair preview (golden findings JSON, song unchanged), an intentionally empty section is not an error,
// crowded registers are advisory measurements, and the selection filter keeps the overlapping findings, hard first.
// Qt-free, offline.
// Usage: inspector_findings_check [hanging|silent|clash|selection|all] [GOLDEN.json] [--print]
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

}  // namespace

MG_TEST_MAIN_ARGS(inspector_findings_check, int argc, char** argv) {
    std::string which = argc > 1 ? argv[1] : "all";
    for (int i = 2; i < argc; ++i) {
        const std::string a = argv[i];
        if (a == "--print") gPrint = true;
        else gGolden = a;
    }
    struct Case { const char* name; int (*fn)(); };
    const Case cases[] = {{"hanging", caseHanging}, {"silent", caseSilent}, {"clash", caseClash}, {"selection", caseSelection}};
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
