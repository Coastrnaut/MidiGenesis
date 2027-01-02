// MG-1054 (the refactor plan F13-a) findings check: the finding record and location format, and the actual-event checks (key,
// tempo, metre, register/role, form, pitch) on hand-built songs with hand-written expectations. Key fixtures K0,
// K-flat, K1, K2, K-tie are the P06 section 6 notes (docs/lab/research-review-audit/mg1106-port-rules-goldens.md at
// 3c4062bd6) and REV-12 section 3.1 (modal tonic); the drone is the FB-029 case (2% third). Qt-free, offline.
// Usage: findings_check [record|key|tempo_metre|register_role|form|ambiguous_chromatic|json] (no argument: all).
#include "mg_test_main.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <deque>
#include <string>
#include <vector>

#include "midigenesis/analysis/brief_adherence.h"
#include "midigenesis/analysis/findings.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
using namespace mg::analysis;

Composition song(int ppq = 480) {
    Composition c;
    c.timeMap = TimeMap(ppq);
    c.title = "findings fixture";
    return c;
}

std::size_t addTrack(Composition& c, TrackRole role, int channel, const std::string& name) {
    Track t;
    t.id = c.allocateId();
    t.name = name;
    t.role = role;
    t.channel = channel;
    c.tracks.push_back(t);
    return c.tracks.size() - 1;
}

StableId addNote(Composition& c, std::size_t track, int pitch, Tick start, Tick duration) {
    Note n;
    n.id = c.allocateId();
    n.pitch = pitch;
    n.start = start;
    n.duration = duration;
    c.tracks[track].notes.push_back(n);
    return n.id;
}

AdherenceBrief brief(const std::string& json) {
    auto b = adherenceBriefFromText(json);
    if (!b.ok()) std::fprintf(stderr, "brief refused: %s %s\n", b.error().code.c_str(), b.error().message.c_str());
    return b.value();
}

// Results are kept alive for the whole program, so pointers from withCode(run(...), ...) stay valid.
const std::vector<Finding>& run(const std::string& json, const Composition& c) {
    static std::deque<std::vector<Finding>> keep;
    keep.push_back(actualEventFindings(findingRequestFromBrief(brief(json)), c));
    return keep.back();
}

std::vector<const Finding*> withCode(const std::vector<Finding>& fs, const std::string& code) {
    std::vector<const Finding*> out;
    for (const auto& f : fs)
        if (f.code == code) out.push_back(&f);
    return out;
}

int hardCount(const std::vector<Finding>& fs) {
    int n = 0;
    for (const auto& f : fs) n += f.severity == FindingSeverity::Hard && f.status != FindingStatus::Met ? 1 : 0;
    return n;
}

// SC-005: every hard finding has a valid scope and a span inside the song.
bool hardLocated(const std::vector<Finding>& fs, const Composition& c) {
    Tick end = 0;
    for (const auto& t : c.tracks)
        for (const auto& n : t.notes) end = std::max(end, n.end());
    for (const auto& f : fs) {
        if (f.severity != FindingSeverity::Hard) continue;
        const auto& l = f.location;
        if (l.track < -1 || l.track >= static_cast<int>(c.tracks.size())) return false;
        if (l.startTick < 0 || l.endTick < l.startTick) return false;
        if (l.startTick > end && !(end == 0 && l.startTick == 0)) return false;
        if (l.position.empty()) return false;
    }
    return true;
}

// ---- record (US1, FR-001/FR-002/FR-004 cap) ----
int caseRecord() {
    Composition c = song();
    const auto bass = addTrack(c, TrackRole::Bass, 1, "Bass");
    const StableId id = addNote(c, bass, 40, 2 * 1920 + 480 + 120, 240);  // bar 3 beat 2 tick 120
    const FindingLocation l = locateNotes(c, static_cast<int>(bass), {id}, 4440, 4680);
    CHECK(l.track == 0 && l.trackName == "Bass" && l.role == "bass" && l.position == "3.2.120");
    CHECK(l.startTick == 4440 && l.endTick == 4680 && l.noteIds.size() == 1 && l.noteIds[0] == id);
    CHECK(locationText(l) == "T0:3.2.120 [4440,4680)");
    const FindingLocation s = songLocation(c);
    CHECK(s.track == -1 && s.trackName.empty() && s.role.empty() && s.startTick == 0 && s.endTick == 4680);
    CHECK(locationText(s) == "song:1.1.0 [0,4680)");
    const FindingLocation sorted = locateNotes(c, 0, {9, 2, 5}, 0, 10);
    CHECK(sorted.noteIds == (std::vector<StableId>{2, 5, 9}));
    // A section label is reported when the start lies in a composition section.
    c.sections.push_back(Section{"verse", "verse", 2, 4});
    CHECK(locateNotes(c, 0, {id}, 4440, 4680).section == "verse");
    CHECK(locateNotes(c, 0, {id}, 0, 10).section.empty());

    // US1.1: explicit bass range 28..48, two notes at 52 (bar 3 beat 1, bar 5 beat 3), in-range notes silent.
    Composition u = song();
    const auto b = addTrack(u, TrackRole::Bass, 1, "Bass");
    const StableId a1 = addNote(u, b, 52, 2 * 1920, 480);
    addNote(u, b, 40, 3 * 1920, 480);
    const StableId a2 = addNote(u, b, 52, 4 * 1920 + 2 * 480, 480);
    const std::string rangeBrief = R"({"role_ranges":[{"role":"bass","low":28,"high":48}]})";
    auto fs = run(rangeBrief, u);
    auto out = withCode(fs, "register.out_of_range");
    CHECK(out.size() == 2);
    CHECK(out[0]->severity == FindingSeverity::Hard && out[0]->status == FindingStatus::Violated);
    CHECK(out[0]->location.position == "3.1.0" && out[0]->location.noteIds[0] == a1 && out[0]->location.role == "bass");
    CHECK(out[1]->location.position == "5.3.0" && out[1]->location.noteIds[0] == a2 && out[1]->location.startTick == 4 * 1920 + 960);
    CHECK(out[1]->location.endTick == 4 * 1920 + 960 + 480 && out[0]->requested == "28..48");
    CHECK(withCode(fs, "register.outside_default").empty());
    CHECK(hardLocated(fs, u));
    // Amendment 001 (CX013-0021): one advisory summary for the ranged track: actual low 40, high 52, 1 of 3 notes
    // (480 of 1440 ticks) inside 28..48, located over the track's notes [3840, 9120).
    auto sum = withCode(fs, "register.range_summary");
    CHECK(sum.size() == 1 && sum[0]->severity == FindingSeverity::Advisory && sum[0]->status == FindingStatus::Violated);
    CHECK(sum[0]->requested == "28..48" && sum[0]->actual == "40..52" && sum[0]->extra["low"].asInt() == 40 && sum[0]->extra["high"].asInt() == 52);
    CHECK(sum[0]->extra["notes"].asInt() == 3 && sum[0]->extra["notes_in_range"].asInt() == 1 && sum[0]->extra["ticks"].asInt() == 1440);
    CHECK(sum[0]->extra["ticks_in_range"].asInt() == 480 && std::abs(sum[0]->extra["time_in_range"].asDouble() - 0.333333) < 1e-9);
    CHECK(sum[0]->location.track == 0 && sum[0]->location.startTick == 3840 && sum[0]->location.endTick == 9120 && sum[0]->location.noteIds.empty());
    // All notes inside: met, time in range 1.0; the planted out-of-range note above is what makes it violated.
    Composition in = song();
    const auto ib = addTrack(in, TrackRole::Bass, 1, "Bass");
    addNote(in, ib, 40, 0, 480);
    addNote(in, ib, 45, 480, 960);
    auto si = withCode(run(rangeBrief, in), "register.range_summary");
    CHECK(si.size() == 1 && si[0]->status == FindingStatus::Met && si[0]->actual == "40..45" && si[0]->extra["time_in_range"].asDouble() == 1.0);

    // US1.2: no explicit range: only advisory default-register findings (Bass E1..E3; 60 is outside, 52 inside).
    Composition d = song();
    const auto db = addTrack(d, TrackRole::Bass, 1, "Bass");
    addNote(d, db, 52, 0, 480);
    addNote(d, db, 60, 480, 480);
    auto fd = run(R"({"tempo":120})", d);
    auto adv = withCode(fd, "register.outside_default");
    CHECK(adv.size() == 1 && adv[0]->severity == FindingSeverity::Advisory && adv[0]->actual == "60 (C4)");
    CHECK(withCode(fd, "register.out_of_range").empty() && hardCount(fd) == 0);

    // Cap: 101 out-of-range notes give 100 findings and one findings.truncated naming the code and 1 left out.
    Composition m = song();
    const auto mb = addTrack(m, TrackRole::Bass, 1, "Bass");
    for (int i = 0; i < 101; ++i) addNote(m, mb, 60, i * 240, 240);
    auto fm = run(rangeBrief, m);
    CHECK(withCode(fm, "register.out_of_range").size() == 100);
    auto tr = withCode(fm, "findings.truncated");
    CHECK(tr.size() == 1 && tr[0]->severity == FindingSeverity::Advisory && tr[0]->extra["truncated_code"].asString() == "register.out_of_range");
    CHECK(tr[0]->extra["count"].asInt() == 1);
    // The kept findings are the first 100 by start tick.
    CHECK(withCode(fm, "register.out_of_range").back()->location.startTick == 99 * 240);
    return 0;
}

// ---- key (US2, FR-005/FR-006) ----
KeySignature key(int tonic, const char* scale) { return KeySignature{tonic, scale}; }

Composition notesSong(const std::vector<std::vector<int>>& notes, TrackRole role = TrackRole::Piano, int channel = 0) {
    Composition c = song();
    const auto t = addTrack(c, role, channel, "Keys");
    for (const auto& n : notes) addNote(c, t, n[0], n[1], n[2]);
    return c;
}

int caseKey() {
    // K1: C, E, G whole notes -> C major (r 0.833783), runner-up E minor.
    const Composition k1 = notesSong({{60, 0, 1920}, {64, 1920, 1920}, {67, 3840, 1920}});
    KeyVerdict v = keyVerdictNotesOnly(key(0, "major"), k1);
    CHECK(v.status == "met" && v.realisedText == "C major" && v.rule == "tonic_and_mode" && v.reason.empty());
    CHECK(v.score && std::abs(*v.score - 0.833782800) < 1e-6 && v.margin && std::abs(*v.margin - 0.073534597) < 1e-6);
    // K2: white keys -> C major over A minor; target A minor violated, D dorian violated (tonic), C ionian met.
    const Composition k2 = notesSong({{60, 0, 480}, {62, 480, 480}, {64, 960, 480}, {65, 1440, 480}, {67, 1920, 480}, {69, 2400, 480}, {71, 2880, 480}});
    CHECK(keyVerdictNotesOnly(key(0, "major"), k2).status == "met");
    CHECK(keyVerdictNotesOnly(key(9, "minor"), k2).status == "violated");
    v = keyVerdictNotesOnly(key(2, "dorian"), k2);  // MG-4920: not judged; the rule before it said violated
    CHECK(v.status == "not_estimable" && v.reason == kKeyModeNotJudged && v.rule == "modes_not_judged_v2" && v.realisedText == "C major");
    v = keyVerdictNotesOnly(key(2, "dorian"), k2, KeyVerdictRule::V1);
    CHECK(v.status == "violated" && v.rule == "tonic_and_pitch_class_set" && v.realisedText == "C major");
    CHECK(keyVerdictNotesOnly(key(0, "ionian"), k2).status == "met");
    // K-tie: C, E, G# -> C, E, Ab major tied; ambiguous, the target is one of the tied readings.
    const Composition kt = notesSong({{60, 0, 1920}, {64, 1920, 1920}, {68, 3840, 1920}});
    v = keyVerdictNotesOnly(key(0, "major"), kt);
    CHECK(v.status == "ambiguous" && v.reason == "tie" && v.tiedKeys.size() == 3 && v.targetInTie);
    CHECK(v.tiedKeys[0].tonic == 0 && v.tiedKeys[1].tonic == 4 && v.tiedKeys[2].tonic == 8);
    CHECK(keyVerdictNotesOnly(key(2, "major"), kt).targetInTie == false);
    // K0: drums only -> not_estimable empty (never met on a C major target).
    Composition k0 = song();
    const auto dr = addTrack(k0, TrackRole::Drums, 9, "Drums");
    for (int j = 0; j < 8; ++j) addNote(k0, dr, 36, 480 * j, 240);
    v = keyVerdictNotesOnly(key(0, "major"), k0);
    CHECK(v.status == "not_estimable" && v.reason == "empty" && !v.realised && v.realisedText.empty());
    // K-flat: 12 chromatic notes of equal duration -> not_estimable flat_distribution.
    std::vector<std::vector<int>> flat;
    for (int i = 0; i < 12; ++i) flat.push_back({60 + i, 480 * i, 480});
    v = keyVerdictNotesOnly(key(0, "major"), notesSong(flat));
    CHECK(v.status == "not_estimable" && v.reason == "flat_distribution");
    // FB-029 drone: D (bass) and A with 2% of the duration on F -> ambiguous third_poor, tonic D, mode undecided.
    Composition drone = song();
    const auto bassT = addTrack(drone, TrackRole::Bass, 1, "Drone bass");
    const auto padT = addTrack(drone, TrackRole::Pad, 2, "Drone");
    addNote(drone, bassT, 38, 0, 7680);
    addNote(drone, padT, 69, 0, 7680);
    addNote(drone, padT, 62, 0, 7680);
    addNote(drone, padT, 65, 0, 640);  // F: 640 / (7680*2 + 7680*2 + 640) ~ 2.0%
    v = keyVerdictNotesOnly(key(2, "minor"), drone);
    CHECK(v.status == "ambiguous" && v.reason == "third_poor" && v.realised && v.realised->tonic == 2 && v.realisedText == "D undecided");
    CHECK(v.thirdShare > 0.019 && v.thirdShare < 0.021);

    // Findings: metadata D minor, notes an E major scale, target D minor -> hard violated, actual from the notes,
    // declared reported separately.
    Composition meta = notesSong({{64, 0, 960}, {66, 960, 480}, {68, 1440, 480}, {69, 1920, 480}, {71, 2400, 480}, {73, 2880, 480}, {75, 3360, 480}, {76, 3840, 1920}});
    meta.key = key(2, "minor");
    auto fs = run(R"({"key":"D minor"})", meta);
    auto k = withCode(fs, "key.mismatch");
    CHECK(k.size() == 1 && k[0]->severity == FindingSeverity::Hard && k[0]->status == FindingStatus::Violated);
    CHECK(k[0]->actual == "E major" && k[0]->evidence == "notes" && k[0]->extra["declared"].asString() == "D minor");
    CHECK(k[0]->location.track == -1 && k[0]->confidence.has_value());
    // The same notes declared E major and target E major: met; the declared key never changes the status.
    meta.key = key(4, "major");
    CHECK(withCode(run(R"({"key":"E major"})", meta), "key.mismatch")[0]->status == FindingStatus::Met);
    meta.key = key(2, "minor");
    CHECK(withCode(run(R"({"key":"E major"})", meta), "key.mismatch")[0]->status == FindingStatus::Met);
    // K0 as findings: not_estimable, never met.
    auto f0 = withCode(run(R"({"key":"C major"})", k0), "key.mismatch");
    CHECK(f0.size() == 1 && f0[0]->status == FindingStatus::NotEstimable && f0[0]->extra["reason"].asString() == "empty");
    // K-tie as findings: tied keys listed.
    auto ft = withCode(run(R"({"key":"C major"})", kt), "key.mismatch");
    CHECK(ft[0]->status == FindingStatus::Ambiguous && ft[0]->extra["tied_keys"].size() == 3 && ft[0]->extra["target_in_tie"].asBool());

    // FR-006: the instrument key field on K0 with a C major plan: status not_estimable, reason empty; MG-3519: the
    // verdict did not run, so pass is null (it was false before MG-3519).
    auto plan = instrumentPlanFromMgl("MGL 1\nKEY C_MAJOR\nTEMPO 120\nMETER 4/4\nSECTION A 2 BARS\n");
    CHECK(plan.ok());
    auto doc = adherenceInstrumentJson(nullptr, plan.value(), k0);
    CHECK(doc.ok());
    const Json& kf = doc.value()["score_vs_plan"]["key"];
    CHECK(kf["pass"].isNull() && kf["status"].asString() == "not_estimable" && kf["reason"].asString() == "empty");
    CHECK(kf["tied_keys"].isArray() && kf["tied_keys"].size() == 0 && kf["rule"].asString() == "tonic_and_mode");
    auto docTie = adherenceInstrumentJson(nullptr, plan.value(), kt);
    CHECK(docTie.ok());
    const Json& kt2 = docTie.value()["score_vs_plan"]["key"];
    CHECK(!kt2["pass"].asBool() && kt2["status"].asString() == "ambiguous" && kt2["reason"].asString() == "tie" && kt2["tied_keys"].size() == 3);
    auto docK1 = adherenceInstrumentJson(nullptr, plan.value(), k1);
    CHECK(docK1.ok() && docK1.value()["score_vs_plan"]["key"]["pass"].asBool() && docK1.value()["score_vs_plan"]["key"]["status"].asString() == "met");
    return 0;
}

// ---- tempo and metre (US3, FR-007) ----
int caseTempoMetre() {
    Composition c = song();
    c.timeMap.setTempo(0, 128);
    c.timeMap.setTempo(8 * 1920, 140);  // bar 9
    c.timeMap.setMeter(12, 3, 4);       // bar 13
    const auto t = addTrack(c, TrackRole::Piano, 0, "Keys");
    addNote(c, t, 60, 0, 12 * 1920 + 4 * 1440);  // to the end of bar 16
    auto fs = run(R"({"tempo":128,"meter":"4/4"})", c);
    auto tm = withCode(fs, "tempo.mismatch");
    CHECK(tm.size() == 1 && tm[0]->severity == FindingSeverity::Hard && tm[0]->status == FindingStatus::Violated);
    CHECK(tm[0]->location.startTick == 15360 && tm[0]->location.position == "9.1.0" && tm[0]->actual == "140" && tm[0]->evidence == "event_map");
    auto mm = withCode(fs, "metre.mismatch");
    CHECK(mm.size() == 1 && mm[0]->status == FindingStatus::Violated && mm[0]->location.startTick == 12 * 1920 && mm[0]->location.position == "13.1.0");
    CHECK(mm[0]->actual == "3/4" && mm[0]->extra["bar"].asInt() == 13);
    CHECK(hardLocated(fs, c));
    // Matching map: one met record per field.
    Composition ok = song();
    ok.timeMap.setTempo(0, 128.2);
    const auto ot = addTrack(ok, TrackRole::Piano, 0, "Keys");
    addNote(ok, ot, 60, 0, 1920);
    auto fo = run(R"({"tempo":128,"meter":"4/4"})", ok);
    CHECK(withCode(fo, "tempo.mismatch").size() == 1 && withCode(fo, "tempo.mismatch")[0]->status == FindingStatus::Met);
    CHECK(withCode(fo, "metre.mismatch")[0]->status == FindingStatus::Met && hardCount(fo) == 0);
    // No declared tempo and none stated: not_stated, actual labelled default.
    Composition nd = song();
    nd.tempoDeclared = false;
    const auto nt = addTrack(nd, TrackRole::Piano, 0, "Keys");
    addNote(nd, nt, 60, 0, 1920);
    auto fn = run(R"({"key":"C major"})", nd);
    auto tn = withCode(fn, "tempo.mismatch");
    CHECK(tn.size() == 1 && tn[0]->status == FindingStatus::NotStated && tn[0]->severity == FindingSeverity::Advisory);
    CHECK(tn[0]->actual == "default 120" && tn[0]->evidence == "default" && tn[0]->extra["label"].asString() == "default");
    // A stated tempo against the default: compared, the evidence says default.
    auto fd = withCode(run(R"({"tempo":100})", nd), "tempo.mismatch");
    CHECK(fd.size() == 1 && fd[0]->status == FindingStatus::Violated && fd[0]->evidence == "default" && fd[0]->actual == "default 120");
    // PPQ 96: positions from the song's own map (bar 3 = tick 768).
    Composition p = song(96);
    p.timeMap.setTempo(2 * 384, 90);
    const auto pt = addTrack(p, TrackRole::Piano, 0, "Keys");
    addNote(p, pt, 60, 0, 4 * 384);
    auto fp = withCode(run(R"({"tempo":120})", p), "tempo.mismatch");
    CHECK(fp.size() == 1 && fp[0]->location.startTick == 768 && fp[0]->location.position == "3.1.0" && fp[0]->location.endTick == 4 * 384);
    return 0;
}

// ---- register / role (US1.3, FR-008) ----
int caseRegisterRole() {
    Composition c = song();
    const auto dr = addTrack(c, TrackRole::Drums, 0, "Kit");  // channel 1, not the GM percussion channel
    addNote(c, dr, 36, 0, 240);
    const auto ld = addTrack(c, TrackRole::Lead, 3, "Lead");
    addNote(c, ld, 72, 0, 480);
    auto fs = run(R"({"required_roles":["drums","bass"],"role_ranges":[{"role":"lead","low":60,"high":70}]})", c);
    auto ch = withCode(fs, "role.channel");
    CHECK(ch.size() == 1 && ch[0]->severity == FindingSeverity::Hard && ch[0]->location.track == 0 && ch[0]->actual == "channel 1");
    auto miss = withCode(fs, "role.missing");
    CHECK(miss.size() == 1 && miss[0]->requested == "bass" && miss[0]->location.track == -1 && miss[0]->severity == FindingSeverity::Hard);
    auto rr = withCode(fs, "register.out_of_range");
    CHECK(rr.size() == 1 && rr[0]->location.track == 1 && rr[0]->actual == "72 (C5)");
    // Order inside the check: song-wide (track -1) first, then by track; a track's range summary (amendment 001) first.
    std::vector<std::string> codes;
    for (const auto& f : fs)
        if (f.code.rfind("role.", 0) == 0 || f.code.rfind("register.", 0) == 0) codes.push_back(f.code);
    CHECK(codes == (std::vector<std::string>{"role.missing", "role.channel", "register.range_summary", "register.out_of_range"}));
    // Without a percussion requirement the channel is not checked; on channel 10 never.
    CHECK(withCode(run(R"({"required_roles":["lead"]})", c), "role.channel").empty());
    c.tracks[dr].channel = kPercussionChannel;
    CHECK(withCode(run(R"({"required_roles":["drums"]})", c), "role.channel").empty());
    CHECK(hardLocated(fs, c));
    return 0;
}

// ---- form (US4, FR-009) ----
int caseForm() {
    const std::string b = R"({"sections":[{"label":"intro","bars":4,"silent":true},{"label":"verse","bars":8,"required_roles":["lead"]},{"label":"chorus","bars":8}]})";
    // Notes from bar 5 to the end of bar 16: truncated (16 < 20 - 1); intro silent gives nothing; verse lacks lead.
    Composition c = song();
    const auto p = addTrack(c, TrackRole::Piano, 0, "Keys");
    addNote(c, p, 60, 4 * 1920, 1920);
    const StableId last = addNote(c, p, 62, 15 * 1920, 1920);
    auto fs = run(b, c);
    auto tr = withCode(fs, "form.truncated");
    CHECK(tr.size() == 1 && tr[0]->severity == FindingSeverity::Hard && tr[0]->requested == "20 bars" && tr[0]->actual == "16 bars");
    CHECK(tr[0]->location.noteIds[0] == last && tr[0]->location.position == "16.1.0");
    CHECK(withCode(fs, "form.extra_bars").empty());
    auto rm = withCode(fs, "form.required_role_missing");
    CHECK(rm.size() == 1 && rm[0]->location.section == "verse" && rm[0]->location.startTick == 4 * 1920 && rm[0]->location.endTick == 12 * 1920);
    CHECK(rm[0]->requested == "lead" && rm[0]->location.track == -1);
    // Notes to bar 24 with the lead in the verse: extra_bars at the first note at or after bar 21.
    Composition e = song();
    const auto ep = addTrack(e, TrackRole::Piano, 0, "Keys");
    const auto el = addTrack(e, TrackRole::Lead, 3, "Lead");
    addNote(e, el, 72, 5 * 1920, 480);
    addNote(e, ep, 60, 0, 20 * 1920);
    const StableId firstExtra = addNote(e, ep, 64, 20 * 1920, 1920);
    addNote(e, ep, 65, 23 * 1920, 1920);
    auto fe = run(b, e);
    auto ex = withCode(fe, "form.extra_bars");
    CHECK(ex.size() == 1 && ex[0]->location.noteIds[0] == firstExtra && ex[0]->location.position == "21.1.0" && ex[0]->actual == "24 bars");
    CHECK(withCode(fe, "form.truncated").empty() && withCode(fe, "form.required_role_missing").empty());
    // Exactly the requested 20 bars: no form finding; the empty silent intro still gives none.
    Composition x = song();
    const auto xp = addTrack(x, TrackRole::Lead, 3, "Lead");
    addNote(x, xp, 72, 4 * 1920, 16 * 1920);
    CHECK(withCode(run(b, x), "form.truncated").empty() && withCode(run(b, x), "form.extra_bars").empty() &&
          withCode(run(b, x), "form.required_role_missing").empty());
    // The intro not silent with a required role: reported.
    auto fi = run(R"({"sections":[{"label":"intro","bars":4,"required_roles":["lead"]},{"label":"verse","bars":16}]})", x);
    CHECK(withCode(fi, "form.required_role_missing").size() == 1 && withCode(fi, "form.required_role_missing")[0]->location.section == "intro");
    // Empty song: not_estimable, never a crash.
    auto f0 = run(b, song());
    auto t0 = withCode(f0, "form.truncated");
    CHECK(t0.size() == 1 && t0[0]->status == FindingStatus::NotEstimable && t0[0]->extra["reason"].asString() == "empty");
    CHECK(hardLocated(fs, c) && hardLocated(fe, e));
    return 0;
}

// ---- ambiguity and chromaticism (US5, FR-010/FR-011/FR-013) ----
int caseAmbiguousChromatic() {
    Composition c = song();
    const auto ld = addTrack(c, TrackRole::Lead, 3, "Lead");
    addNote(c, ld, 60, 0, 480);
    addNote(c, ld, 62, 480, 480);
    const StableId passing = addNote(c, ld, 63, 960, 240);  // D# between D and E, a half beat
    addNote(c, ld, 64, 1200, 480);
    addNote(c, ld, 60, 1680, 480);
    const StableId other = addNote(c, ld, 66, 2160, 1920);  // F#, a leap and a whole bar
    addNote(c, ld, 60, 4080, 480);
    addNote(c, ld, 67, 4560, 1920);
    addNote(c, ld, 64, 6480, 1920);

    // Mood prompt only: key, tempo, metre not_stated; no hard finding.
    auto mood = run(R"({"prompt":"dark and moody"})", c);
    for (const char* code : {"key.mismatch", "tempo.mismatch", "metre.mismatch"}) {
        auto f = withCode(mood, code);
        CHECK(f.size() == 1 && f[0]->status == FindingStatus::NotStated && f[0]->severity == FindingSeverity::Advisory);
    }
    CHECK(hardCount(mood) == 0);
    CHECK(withCode(mood, "key.mismatch")[0]->extra["label"].asString() == "estimated");
    // Unknown field: unchanged refusal.
    auto unk = adherenceBriefFromText(R"({"prompt":"x","command":"run"})");
    CHECK(!unk.ok() && unk.error().code == "adherence.brief.field");

    // passing: one met chromatic_passing (count 1), one advisory out_of_key for the F#.
    auto fp = run(R"({"key":"C major","chromaticism":"passing"})", c);
    auto cp = withCode(fp, "pitch.chromatic_passing");
    CHECK(cp.size() == 1 && cp[0]->status == FindingStatus::Met && cp[0]->severity == FindingSeverity::Advisory && cp[0]->extra["count"].asInt() == 1);
    CHECK(cp[0]->location.noteIds == std::vector<StableId>{passing});
    auto ok = withCode(fp, "pitch.out_of_key");
    CHECK(ok.size() == 1 && ok[0]->location.noteIds[0] == other && ok[0]->severity == FindingSeverity::Advisory && !ok[0]->extra["passing"].asBool());
    // Amendment 001 (CX012-0221): the out-of-key note is listed with its location and its duration (the span is the
    // note's [start, start + duration)).
    {
        const Note* on = nullptr;
        for (const auto& t : c.tracks)
            for (const auto& n : t.notes)
                if (n.id == other) on = &n;
        CHECK(on && ok[0]->location.startTick == on->start && ok[0]->location.endTick - ok[0]->location.startTick == on->duration);
        CHECK(!ok[0]->location.position.empty() && locationText(ok[0]->location).find("[" + std::to_string(on->start) + "," + std::to_string(on->end()) + ")") != std::string::npos);
    }
    // none: both out of key, advisory; free: both counted.
    auto fn = run(R"({"key":"C major"})", c);
    CHECK(withCode(fn, "pitch.out_of_key").size() == 2 && withCode(fn, "pitch.chromatic_passing").empty());
    auto ff = run(R"({"key":"C major","chromaticism":"free"})", c);
    CHECK(withCode(ff, "pitch.out_of_key").empty() && withCode(ff, "pitch.chromatic_passing")[0]->extra["count"].asInt() == 2);
    // Hard bounds still hold under free: explicit range and excluded pitch class.
    auto fh = run(R"({"key":"C major","chromaticism":"free","excluded_pitch_classes":[6],"role_ranges":[{"role":"lead","low":60,"high":66}]})", c);
    auto exc = withCode(fh, "pitch.excluded_class");
    CHECK(exc.size() == 1 && exc[0]->severity == FindingSeverity::Hard && exc[0]->location.noteIds[0] == other);
    CHECK(withCode(fh, "register.out_of_range").size() == 1 && withCode(fh, "pitch.chromatic_passing")[0]->extra["count"].asInt() == 1);
    CHECK(hardLocated(fh, c));

    // FR-013 refusals.
    struct Bad { const char* json; const char* code; };
    const Bad bad[] = {
        {R"({"role_ranges":{"role":"bass"}})", "adherence.brief.type"},
        {R"({"role_ranges":[{"role":"kazoo","low":1,"high":2}]})", "adherence.brief.value"},
        {R"({"role_ranges":[{"role":"bass","low":20,"high":128}]})", "adherence.brief.value"},
        {R"({"role_ranges":[{"role":"bass","low":50,"high":40}]})", "adherence.brief.value"},
        {R"({"role_ranges":[{"role":"bass","low":20,"high":40,"colour":1}]})", "adherence.brief.value"},
        {R"({"role_ranges":[{"role":"bass","low":"20","high":40}]})", "adherence.brief.type"},
        {R"({"role_ranges":[5]})", "adherence.brief.type"},
        {R"({"chromaticism":1})", "adherence.brief.type"},
        {R"({"chromaticism":"lots"})", "adherence.brief.value"},
        {R"({"sections":[{"label":"a","bars":4,"silent":"yes"}]})", "adherence.brief.type"},
    };
    for (const auto& x : bad) {
        auto r = adherenceBriefFromText(x.json);
        if (r.ok() || r.error().code != x.code) {
            std::fprintf(stderr, "refusal expected %s for %s, got %s\n", x.code, x.json, r.ok() ? "ok" : r.error().code.c_str());
            return 1;
        }
    }
    auto good = adherenceBriefFromText(R"({"role_ranges":[{"role":"bass","low":28,"high":48}],"chromaticism":"passing","sections":[{"bars":2,"silent":true}]})");
    CHECK(good.ok() && good.value().roleRanges.size() == 1 && good.value().chromaticism == "passing" && good.value().structure->sections[0].silent);
    // Empty composition: note-based checks not_estimable, no crash.
    auto fe = run(R"({"key":"C major","role_ranges":[{"role":"bass","low":28,"high":48}]})", song());
    CHECK(withCode(fe, "key.mismatch")[0]->status == FindingStatus::NotEstimable);
    CHECK(withCode(fe, "pitch.out_of_key")[0]->status == FindingStatus::NotEstimable);
    CHECK(withCode(fe, "role.missing")[0]->status == FindingStatus::NotEstimable);
    return 0;
}

// ---- json (FR-003/FR-004, SC-003) ----
int caseJson() {
    Composition c = song();
    c.timeMap.setTempo(4 * 1920, 90);
    const auto b = addTrack(c, TrackRole::Bass, 1, "Bass");
    const auto l = addTrack(c, TrackRole::Lead, 3, "Lead");
    addNote(c, b, 60, 0, 1920);
    addNote(c, l, 61, 0, 1920);
    addNote(c, l, 64, 1920, 1920 * 6);
    addNote(c, l, 67, 5 * 1920, 1920);  // after the requested 4 bars
    const std::string br = R"({"key":"C major","tempo":120,"meter":"4/4","sections":[{"label":"a","bars":4}],"role_ranges":[{"role":"bass","low":28,"high":48}],"excluded_pitch_classes":[1]})";
    const Json a = findingsJson(run(br, c));
    const Json a2 = findingsJson(run(br, c));
    CHECK(a.dump() == a2.dump());
    CHECK(a["schema"].asString() == "midigenesis.findings/1");
    const auto& arr = a["findings"].asArray();
    std::int64_t hard = 0, adv = 0;
    for (const auto& f : arr) (f["severity"].asString() == "hard" ? hard : adv)++;
    CHECK(a["counts"]["hard"].asInt() == hard && a["counts"]["advisory"].asInt() == adv && hard + adv == static_cast<std::int64_t>(arr.size()));
    std::int64_t st = 0;
    for (const char* k : {"met", "violated", "ambiguous", "not_estimable", "not_stated"}) st += a["counts"][k].asInt();
    CHECK(st == static_cast<std::int64_t>(arr.size()));
    // Check order key, tempo, metre, register/role, form, pitch.
    auto rank = [](const std::string& code) {
        const std::string p = code.substr(0, code.find('.'));
        return p == "key" ? 0 : p == "tempo" ? 1 : p == "metre" ? 2 : (p == "register" || p == "role") ? 3 : p == "form" ? 4 : 5;
    };
    int prev = -1;
    for (const auto& f : arr) {
        const int r = rank(f["code"].asString());
        CHECK(r >= prev);
        prev = r;
        CHECK(f["location"]["text"].isString() && f.contains("message") && f.contains("evidence") && f.contains("requested") && f.contains("actual"));
    }
    std::vector<std::string> codes;
    for (const auto& f : arr) codes.push_back(f["code"].asString());
    const std::vector<std::string> want{"key.mismatch",          "tempo.mismatch",  "metre.mismatch",      "register.range_summary",
                                        "register.out_of_range", "form.extra_bars", "pitch.excluded_class"};
    if (codes != want) {
        for (const auto& s : codes) std::fprintf(stderr, "code %s\n", s.c_str());
        return 1;
    }
    CHECK(arr[1]["location"]["text"].asString() == "song:5.1.0 [7680,13440)");
    CHECK(arr[3]["location"]["text"].asString() == "T0:1.1.0 [0,1920)" && arr[3]["location"]["note_ids"].size() == 0);
    CHECK(arr[3]["low"].asInt() == 60 && arr[3]["high"].asInt() == 60 && arr[3]["time_in_range"].asDouble() == 0.0);
    CHECK(arr[4]["location"]["text"].asString() == "T0:1.1.0 [0,1920)" && arr[4]["location"]["note_ids"].size() == 1);
    CHECK(!a.contains("score"));  // FR-001: no aggregate score
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(findings_check, int argc, char** argv) {
    const std::string which = argc > 1 ? argv[1] : "";
    struct Case { const char* name; int (*fn)(); };
    const Case cases[] = {{"record", caseRecord},         {"key", caseKey},   {"tempo_metre", caseTempoMetre}, {"register_role", caseRegisterRole},
                          {"form", caseForm},             {"ambiguous_chromatic", caseAmbiguousChromatic}, {"json", caseJson}};
    bool any = false;
    for (const auto& c : cases) {
        if (!which.empty() && which != c.name) continue;
        any = true;
        if (int rc = c.fn()) {
            std::fprintf(stderr, "findings_check: case %s failed\n", c.name);
            return rc;
        }
    }
    if (!any) {
        std::fprintf(stderr, "findings_check: unknown case '%s'\n", which.c_str());
        return 2;
    }
    std::printf("findings_check: OK\n");
    return 0;
}
