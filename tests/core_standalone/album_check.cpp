// MG-629 Qt-free album layer check: links only mg_core and runs in every preset including the core-only one.
// Schema and canonical round-trip, keys and key flow, readings (bar-weighted plan ENERGY, notes per second, mean
// velocity, combined energy), the classic-v1 arc template with its margin, deterministic sequencing (24 input orders,
// hand-computed oracle, local search above 8 tracks), album persistence through the workspace service (stale,
// permission, read-only, failed commit, branch reference, atomic add-track, corruption) and the export bundle.
// Usage: album_check <tests/fixtures/album> ; prints "album_check: OK" on success.
#include "mg_test_main.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <exception>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/composer/album.h"
#include "midigenesis/core/project.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/workspace/album_store.h"
#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/service.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CHECK_MSG(x, msg) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s [%s] (%s:%d)\n", #x, std::string(msg).c_str(), __FILE__, __LINE__); return 1; } } while (0)
// Evaluates `r` exactly once.
#define CODE(r, c) ([&](const auto& res_) { return !res_.ok() && res_.error().code == (c); }(r))

namespace fs = std::filesystem;
using namespace mg;
using namespace mg::album;

namespace {

fs::path gFixtures;

std::string readFile(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

bool near(double a, double b, double eps = 1e-9) { return std::fabs(a - b) <= eps; }

Result<Album> fixtureAlbum() {
    auto j = Json::parse(readFile(gFixtures / "album.json"));
    if (!j.ok()) return j.error();
    return albumFromJson(j.value());
}

std::string errCode(const Status& s) { return s.ok() ? std::string("ok") : s.error().code; }

// ---------------- schema ----------------

int checkSchema() {
    auto a = fixtureAlbum();
    CHECK_MSG(a.ok(), a.ok() ? "" : a.error().message);
    CHECK(a->tracks.size() == 4 && a->bible.motifs.size() == 2 && a->bible.keys.size() == 4);
    CHECK(validateAlbum(a.value()).ok());
    const std::string bytes = canonicalAlbum(a.value());
    auto again = Json::parse(bytes);
    CHECK(again.ok());
    auto b = albumFromJson(again.value());
    CHECK(b.ok() && b.value() == a.value() && canonicalAlbum(b.value()) == bytes);
    CHECK(albumHash(a.value()) == sha256Hex(bytes) && albumHash(a.value()).size() == 64);
    CHECK(bytes.find('\n') == std::string::npos);

    auto mutate = [&](auto&& f) {
        Json j = albumToJson(a.value());
        f(j);
        return albumFromJson(j);
    };
    CHECK(CODE(mutate([](Json& j) { j["extra"] = 1; }), "ws.album.field"));
    CHECK(CODE(mutate([](Json& j) { j["schema"] = "mg.album/2"; }), "ws.album.schema"));
    CHECK(CODE(mutate([](Json& j) { j["bible"]["extra"] = 1; }), "ws.album.field"));
    CHECK(CODE(mutate([](Json& j) { j["tracks"].mutArray()[0]["color"] = "red"; }), "ws.album.field"));
    CHECK(CODE(mutate([](Json& j) { Json first = j["tracks"].asArray()[0]["id"]; j["tracks"].mutArray()[1]["id"] = first; }), "ws.album.track"));
    CHECK(CODE(mutate([](Json& j) { j["tracks"].mutArray()[0]["id"] = "Upper"; }), "ws.album.track"));
    CHECK(CODE(mutate([](Json& j) { j["tracks"].mutArray()[0]["slot"] = "middle"; }), "ws.album.track"));
    CHECK(CODE(mutate([](Json& j) { j["tracks"].mutArray()[0]["tempo"] = 301; }), "ws.album.track"));
    CHECK(CODE(mutate([](Json& j) { j["tracks"].mutArray()[0]["energy"] = 1.5; }), "ws.album.track"));
    CHECK(CODE(mutate([](Json& j) { j["tracks"].mutArray()[0]["branch"] = "main"; }), "ws.album.track"));
    CHECK(CODE(mutate([](Json& j) { j["tracks"].mutArray()[0]["key"] = "H major"; }), "ws.album.key"));
    CHECK(CODE(mutate([](Json& j) { j["bible"]["tempo_band"]["min"] = 130; }), "ws.album.bible"));
    CHECK(CODE(mutate([](Json& j) { j["bible"]["tempo_band"]["max"] = 400; }), "ws.album.bible"));
    CHECK(CODE(mutate([](Json& j) { j["bible"]["keys"] = Json::array(); }), "ws.album.bible"));
    CHECK(CODE(mutate([](Json& j) { j["bible"]["keys"].push(Json("D major")); }), "ws.album.bible"));
    CHECK(CODE(mutate([](Json& j) { j["bible"]["keys"].mutArray()[0] = "D majr"; }), "ws.album.key"));
    CHECK(CODE(mutate([](Json& j) { j["bible"]["motifs"].mutArray()[0]["name"] = "beacon"; }), "ws.album.bible"));
    CHECK(CODE(mutate([](Json& j) { j["bible"]["motifs"].mutArray()[0]["mgl"] = "MOTIF Q9 Z; RHYTHM 1/4"; }), "ws.album.bible"));
    CHECK(CODE(mutate([](Json& j) { j["bible"]["motifs"].mutArray()[1]["name"] = "BEACON"; }), "ws.album.bible"));
    CHECK(CODE(mutate([](Json& j) { j["bible"]["harmonic_signature"] = "bVI-xyz-I"; }), "ws.album.bible"));
    CHECK(CODE(mutate([](Json& j) { j["bible"]["palette"].mutArray()[0]["program"] = 128; }), "ws.album.bible"));
    CHECK(CODE(mutate([](Json& j) { j["bible"]["palette"].mutArray()[1]["part"] = "bass"; }), "ws.album.bible"));
    CHECK(CODE(mutate([](Json& j) { j["margin"] = 0.3; }), "ws.album.field"));
    CHECK(CODE(mutate([](Json& j) { j["arc_template"] = "other"; }), "ws.album.field"));
    CHECK(CODE(mutate([](Json& j) { j["title"] = ""; }), "ws.album.text"));
    CHECK(CODE(mutate([](Json& j) { j["title"] = "a\x01" "b"; }), "ws.album.text"));
    CHECK(CODE(mutate([](Json& j) { j["concept"] = std::string(2001, 'x'); }), "ws.album.text"));
    CHECK(CODE(mutate([](Json& j) { j["concept"] = std::string("\xff\xfe"); }), "ws.album.text"));
    CHECK(CODE(mutate([](Json& j) { j.mutObject().erase("tracks"); }), "ws.album.field"));
    // An empty album is valid (tracks are added one by one).
    CHECK(mutate([](Json& j) { j["tracks"] = Json::array(); }).ok());
    // 17 tracks; and canonical bytes above 12 KiB (escaped quotes double the bytes).
    Album many = a.value();
    many.tracks.clear();
    for (int i = 0; i < 17; ++i) {
        album::Track t = a->tracks[0];
        t.id = "t" + std::to_string(i);
        many.tracks.push_back(t);
    }
    CHECK(errCode(validateAlbum(many)) == "ws.album.size");
    many.tracks.resize(16);
    for (auto& t : many.tracks) t.title = std::string(128, '"');
    many.albumConcept = std::string(2000, '"');
    std::string body = "MOTIF";
    for (int i = 0; i < 55; ++i) body += " C4";
    body += "; RHYTHM";
    for (int i = 0; i < 55; ++i) body += " 1/4";
    CHECK(body.size() <= kMaxMotifBytes);
    many.bible.motifs.clear();
    for (int i = 0; i < 8; ++i) many.bible.motifs.push_back({"M" + std::to_string(i), body});
    {
        Album motifsOnly = a.value();
        motifsOnly.bible.motifs = many.bible.motifs;
        CHECK(validateAlbum(motifsOnly).ok());
    }
    CHECK(canonicalAlbum(many).size() > kMaxAlbumBytes);
    CHECK(errCode(validateAlbum(many)) == "ws.album.size");
    return 0;
}

// ---------------- keys ----------------

int checkKeys() {
    auto k = [](const char* s) { return parseAlbumKey(s); };
    CHECK(k("D major").ok() && k("D major")->fifths == 2 && k("D major")->tonic == 2);
    CHECK(k("B minor")->fifths == 2 && k("E minor")->fifths == 1 && k("G major")->fifths == 1);
    CHECK(k("F# minor")->fifths == 3 && k("Bb major")->fifths == -2 && k("C dorian")->fifths == -2);
    CHECK(k("C major")->fifths == 0 && k("F# major")->fifths == 6 && k("Gb major")->fifths == 6);
    CHECK(keyFlowDistance(k("D major").value(), k("Ab major").value()) == 6);
    CHECK(keyFlowDistance(k("D major").value(), k("B minor").value()) == 0);
    CHECK(keyFlowDistance(k("E minor").value(), k("D major").value()) == 1);
    CHECK(keyFlowDistance(k("C major").value(), k("Db major").value()) == 5);
    CHECK(CODE(k("D"), "ws.album.key") && CODE(k("H major"), "ws.album.key") && CODE(k("D majr"), "ws.album.key"));
    CHECK(CODE(k("d major"), "ws.album.key") && CODE(k("D  major"), "ws.album.key"));
    mgl::KeySpec spec{"F#", "minor", {}};
    CHECK(albumKeyName(spec) == "F# minor");
    return 0;
}

// ---------------- readings ----------------

int checkReadings() {
    auto parsed = mgl::parseText("MGL 1\nCOMPOSITION \"R\"\nKEY A_MINOR\nTEMPO 120\n"
                                 "SECTION A 4 BARS { TYPE INTRO; ENERGY 0.5 }\n"
                                 "SECTION B 12 BARS { TYPE CHORUS; ENERGY 0.9 }\n"
                                 "SECTION C 4 BARS { TYPE OUTRO }\n");
    CHECK(parsed.ok());
    const mgl::Document& plan = *parsed.document;
    // (4*0.5 + 12*0.9 + 4*0.5 default) / 20 = 14.8 / 20 = 0.74
    CHECK(planEnergyOf(plan).has_value() && near(*planEnergyOf(plan), 0.74));
    mgl::Document empty;
    CHECK(!planEnergyOf(empty).has_value());

    Composition c;  // 480 ppq, 120 BPM: 8 quarter notes = 4 s
    mg::Track tr;
    tr.id = c.allocateId();
    tr.name = "Lead";
    tr.role = TrackRole::Lead;
    for (int i = 0; i < 8; ++i) {
        Note n;
        n.id = c.allocateId();
        n.start = i * 480;
        n.duration = 480;
        n.pitch = 60 + i;
        n.velocity = i % 2 ? 100 : 60;
        tr.notes.push_back(n);
    }
    c.tracks.push_back(tr);
    album::Track t;
    t.id = "r";
    t.title = "R";
    t.key = "C major";
    t.tempo = 90;
    t.energy = 0.2;
    TrackReadings m = measuredReadings(t, c, &plan);
    CHECK(m.measured && m.trackId == "r" && m.notes == 8);
    CHECK(near(m.seconds, 4.0, 1e-6) && m.notesPerSecond && near(*m.notesPerSecond, 2.0, 1e-6));
    CHECK(m.meanVelocity && near(*m.meanVelocity, 80.0));
    CHECK(m.planEnergy && near(*m.planEnergy, 0.74));
    CHECK(near(m.energy, (0.74 + 2.0 / 32.0 + 80.0 / 127.0) / 3.0, 1e-6));
    CHECK(m.tempo == 120 && m.key == "A minor" && m.form == "intro-chorus-outro");
    // Without a plan: score values and the planned tempo/key fallback; the plan reading is absent.
    TrackReadings np = measuredReadings(t, c, nullptr);
    CHECK(np.measured && !np.planEnergy && near(np.energy, (2.0 / 32.0 + 80.0 / 127.0) / 2.0, 1e-6));
    // Density is capped at 1.
    TrackReadings capped = m;
    capped.notesPerSecond = 64.0;
    CHECK(near(combinedEnergy(capped), (0.74 + 1.0 + 80.0 / 127.0) / 3.0, 1e-6));
    TrackReadings p = plannedReadings(t);
    CHECK(!p.measured && near(p.energy, 0.2) && p.tempo == 90 && p.key == "C major" && !p.notesPerSecond);
    Json j = readingsToJson(m);
    CHECK(j["source"].asString() == "measured" && j["track"].asString() == "r");
    return 0;
}

// ---------------- arc template and sequencing ----------------

std::vector<TrackReadings> plannedAll(const Album& a) {
    std::vector<TrackReadings> r;
    for (const auto& t : a.tracks) r.push_back(plannedReadings(t));
    return r;
}

const RuleResult* rule(const ArcReport& r, const std::string& id) {
    for (const auto& x : r.rules)
        if (x.id == id) return &x;
    return nullptr;
}

std::vector<std::string> ids(const Album& a) {
    std::vector<std::string> v;
    for (const auto& t : a.tracks) v.push_back(t.id);
    return v;
}

// MG-4798: the two `album check` commands (checkArcForPerson) fail an album by its order only under a profile that the
// person chose and that isn't classic-v1; checkArc (export bundles) is unchanged; the proposed order uses that profile.
int checkOrderOnlyWhenChosen() {
    auto a = fixtureAlbum();
    CHECK(a.ok());
    const Album& al = a.value();
    CHECK(!al.orderProfile && al.arcTemplate == kArcTemplateClassic && orderProfileInForce(al) == kArcTemplateClassic);
    const auto rd = plannedAll(al);

    // AS1: the order breaks the classic rules and nobody chose one: shown, not counted
    const ArcReport stored = checkArc(al, rd);
    CHECK(!stored.pass && stored.violations > 0 && rule(stored, "opener_strongest")->outcome == Outcome::Fail && stored.orderNote.empty());
    const ArcReport free = checkArcForPerson(al, rd);
    CHECK(free.violations == 0 && free.findings == stored.findings && free.pass == (stored.findings == 0));
    std::size_t notCounted = 0;
    for (const auto& x : free.rules) {
        if (x.orderDependent) CHECK(x.outcome == Outcome::NotCounted || x.outcome == Outcome::NotApplicable);
        else CHECK(x.outcome != Outcome::NotCounted);
        if (x.outcome == Outcome::NotCounted) ++notCounted;
    }
    CHECK(notCounted == 6 && outcomeName(Outcome::NotCounted) == "not_counted" && !free.orderNote.empty());
    CHECK(rule(free, "opener_strongest")->failures > 0 && !rule(free, "opener_strongest")->detail.empty());
    CHECK(arcReportToJson(free).dump().find("\"not_counted\"") != std::string::npos);
    CHECK(arcReportToJson(stored).dump().find("order_note") == std::string::npos);  // export bundles keep their bytes

    // classic-v1 never fails an album, also when it is named (MG-2270)
    Album classic = al;
    classic.orderProfile = kArcTemplateClassic;
    CHECK(checkArcForPerson(classic, rd).violations == 0);

    // AS2: a chosen order_profile is the one that counts and the one the proposed order follows, not classic-v1
    std::vector<TrackReadings> falling = rd;
    CHECK(falling.size() == 4);
    for (std::size_t i = 0; i < falling.size(); ++i) falling[i].energy = 0.9 - 0.2 * static_cast<double>(i);
    Album rise = al;
    rise.orderProfile = kOrderProfileRise;
    CHECK(orderProfileInForce(rise) == kOrderProfileRise);
    const ArcReport counted = checkArcForPerson(rise, falling);
    CHECK(!counted.pass && counted.violations == 3 && counted.arcTemplate == kOrderProfileRise);
    CHECK(rule(counted, "rise-v1_order")->outcome == Outcome::Fail && rule(counted, "opener_strongest") == nullptr);
    CHECK(counted.orderNote.empty());  // another order passes
    const SequenceResult proposed = sequenceAlbum(rise, falling);
    CHECK(proposed.order == (std::vector<std::size_t>{3, 2, 1, 0}) && proposed.report.violations == 0);
    CHECK(proposed.report.arcTemplate == kOrderProfileRise && applySequence(rise, proposed).arcTemplate == kArcTemplateClassic);

    // AS3: an arc_template other than classic-v1 counts as today
    Album byTemplate = al;
    byTemplate.arcTemplate = kOrderProfileRise;
    CHECK(checkArcForPerson(byTemplate, falling).violations == checkArc(byTemplate, falling).violations);

    // AS6: four songs of one energy have no inner peak in any order: said by the check and beside the proposed order
    std::vector<TrackReadings> flat = rd;
    for (auto& r : flat) r.energy = 0.5;
    Album arch = al;
    arch.orderProfile = kOrderProfileArch;
    const ArcReport none = checkArcForPerson(arch, flat);
    CHECK(none.violations == 1 && none.orderNote == "no order of these tracks passes arch-v1");
    CHECK(sequenceAlbum(arch, flat).report.orderNote == none.orderNote);

    // AS4: a track outside the tempo band still fails
    auto slow = rd;
    slow[0].tempo = al.bible.tempoBand.minBpm - 1;
    const ArcReport band = checkArcForPerson(al, slow);
    CHECK(!band.pass && band.violations == 0 && band.findings >= 1 && rule(band, "tempo_in_band")->outcome == Outcome::Fail);

    // one track: a rule that cannot run stays not_applicable
    Album one = al;
    one.tracks.resize(1);
    CHECK(rule(checkArcForPerson(one, {rd[0]}), "energy_alternates")->outcome == Outcome::NotApplicable);
    return 0;
}

int checkArcAndSequence() {
    auto a = fixtureAlbum();
    CHECK(a.ok());
    CHECK((templateSlots(4) == std::vector<std::string>{"opener", "down", "up", "closer"}));
    CHECK((templateSlots(1) == std::vector<std::string>{"opener"}));
    CHECK((templateSlots(2) == std::vector<std::string>{"opener", "closer"}));
    CHECK(templateSlots(0).empty());

    // The shuffled fixture order (first-light, squall-line, ignition, long-watch) breaks the template.
    ArcReport shuffled = checkArc(a.value(), plannedAll(a.value()));
    CHECK(!shuffled.pass && shuffled.violations > 0 && rule(shuffled, "opener_strongest")->outcome == Outcome::Fail);

    // Hand-computed oracle (planned energy .82/.47/.78/.52, tempo 116/92/124/84, keys D/Bm/Em/G): exactly two orders
    // satisfy every rule, ignition-long-watch-squall-line-first-light (key flow 0+1+0 = 1) and
    // ignition-first-light-squall-line-long-watch (key flow 1+0+1 = 2); key flow picks the first.
    const std::vector<std::string> oracle = {"ignition", "long-watch", "squall-line", "first-light"};
    std::vector<std::size_t> perm = {0, 1, 2, 3};
    int orders = 0;
    do {
        Album in = a.value();
        in.tracks.clear();
        for (auto i : perm) in.tracks.push_back(a->tracks[i]);
        SequenceResult s = sequenceAlbum(in, plannedAll(in));
        CHECK(s.method == "exhaustive" && s.evaluated == 24);
        Album out = applySequence(in, s);
        CHECK_MSG(ids(out) == oracle, ids(out)[0] + "," + ids(out)[1] + "," + ids(out)[2] + "," + ids(out)[3]);
        CHECK(s.report.pass && s.report.violations == 0 && s.report.keyFlow == 1);
        ++orders;
    } while (std::next_permutation(perm.begin(), perm.end()));
    CHECK(orders == 24);

    SequenceResult s = sequenceAlbum(a.value(), plannedAll(a.value()));
    Album seq = applySequence(a.value(), s);
    CHECK(seq.tracks[0].slot == "opener" && seq.tracks[1].slot == "down" && seq.tracks[2].slot == "up" && seq.tracks[3].slot == "closer");
    CHECK(seq.title == a->title && seq.bible == a->bible);
    ArcReport ok = checkArc(seq, plannedAll(seq));
    CHECK(ok.pass && ok.arcTemplate == "classic-v1" && near(ok.margin, 0.05) && ok.rules.size() == 8);
    for (const auto& r : ok.rules) CHECK_MSG(r.outcome == Outcome::Pass, r.id + ": " + r.detail);
    CHECK(rule(ok, "tempo_peak_interior")->detail.find("124") != std::string::npos);
    Json rj = arcReportToJson(ok);
    CHECK(rj["pass"].asBool() && rj["rules"].size() == 8 && rj["tracks"].size() == 4 && rj["template"].asString() == "classic-v1");
    Json sj = sequenceToJson(a.value(), s);
    CHECK(sj["method"].asString() == "exhaustive" && sj["order"].size() == 4 && sj["order"].asArray()[0].asString() == "ignition");

    // The margin (P0 conflict): the tempo-peak track slightly stronger than the opener still passes the opener rule.
    auto rd = plannedAll(seq);
    rd[2].energy = 0.85;  // opener 0.82 >= 0.85 - 0.05
    ArcReport within = checkArc(seq, rd);
    CHECK(rule(within, "opener_strongest")->outcome == Outcome::Pass);
    rd[2].energy = 0.88;  // beyond the margin
    ArcReport beyond = checkArc(seq, rd);
    CHECK(rule(beyond, "opener_strongest")->outcome == Outcome::Fail && !beyond.pass);
    CHECK(rule(beyond, "opener_strongest")->detail.find("0.88") != std::string::npos);
    // Closer not the weakest: within the margin of the weakest interior track passes, below it fails.
    rd = plannedAll(seq);
    rd[3].energy = 0.43;  // weakest interior 0.47 - 0.05 = 0.42
    CHECK(rule(checkArc(seq, rd), "closer_not_weakest")->outcome == Outcome::Pass);
    rd[3].energy = 0.40;
    CHECK(rule(checkArc(seq, rd), "closer_not_weakest")->outcome == Outcome::Fail);
    // Alternation counts each failing step; equal neighbours fail.
    rd = plannedAll(seq);
    rd[2].energy = 0.40;  // .82 .47 .40 .52: the first interior step keeps falling
    const ArcReport altReport = checkArc(seq, rd);
    const RuleResult* alt = rule(altReport, "energy_alternates");
    CHECK(alt->outcome == Outcome::Fail && alt->failures == 1 && altReport.violations >= 1);
    rd[2].energy = 0.47;  // equal neighbours: both interior steps fail
    const ArcReport flatReport = checkArc(seq, rd);
    CHECK(rule(flatReport, "energy_alternates")->failures == 2);
    // Tempo peak must be strictly inside.
    Album tie = seq;
    tie.tracks[0].tempo = 124;
    CHECK(rule(checkArc(tie, plannedAll(tie)), "tempo_peak_interior")->outcome == Outcome::Fail);
    // Neighbours sharing key, tempo and form.
    Album same = seq;
    same.tracks[1].key = same.tracks[0].key;
    same.tracks[1].tempo = same.tracks[0].tempo;
    CHECK(rule(checkArc(same, plannedAll(same)), "neighbours_distinct")->outcome == Outcome::Fail);
    // Album findings: tempo outside the band and key outside the set (not order violations).
    Album band = seq;
    band.tracks[1].tempo = 70;
    band.tracks[2].key = "F major";
    ArcReport bf = checkArc(band, plannedAll(band));
    CHECK(rule(bf, "tempo_in_band")->outcome == Outcome::Fail && !rule(bf, "tempo_in_band")->orderDependent);
    CHECK(rule(bf, "key_in_set")->outcome == Outcome::Fail && bf.findings == 2 && !bf.pass);

    // 1 and 2 tracks: rules that need 3 tracks are not applicable.
    Album one = seq;
    one.tracks.resize(1);
    ArcReport r1 = checkArc(one, plannedAll(one));
    CHECK(rule(r1, "energy_alternates")->outcome == Outcome::NotApplicable && rule(r1, "closer_calmer")->outcome == Outcome::NotApplicable);
    CHECK(r1.pass);
    Album two = seq;
    two.tracks.resize(2);
    ArcReport r2 = checkArc(two, plannedAll(two));
    CHECK(rule(r2, "tempo_peak_interior")->outcome == Outcome::NotApplicable && rule(r2, "closer_calmer")->outcome == Outcome::Pass);
    Album none = seq;
    none.tracks.clear();
    CHECK(sequenceAlbum(none, {}).order.empty() && checkArc(none, {}).pass);

    // 10 tracks: deterministic local search reaching a template match.
    Album big = seq;
    big.tracks.clear();
    const double en[10] = {0.30, 0.90, 0.35, 0.80, 0.40, 0.75, 0.45, 0.70, 0.50, 0.65};
    const int tempo[10] = {90, 100, 95, 105, 98, 120, 92, 110, 96, 102};
    const char* keys[10] = {"D major", "B minor", "E minor", "G major", "A major", "F# minor", "C major", "A minor", "F major", "D minor"};
    for (int i = 0; i < 10; ++i) {
        album::Track t;
        t.id = "t" + std::to_string(i);
        t.title = "T" + std::to_string(i);
        t.key = keys[i];
        t.tempo = tempo[i];
        t.energy = en[i];
        big.tracks.push_back(t);
    }
    big.bible.tempoBand = {80, 130};
    big.bible.keys = {"D major", "B minor", "E minor", "G major", "A major", "F# minor"};
    SequenceResult l1 = sequenceAlbum(big, plannedAll(big));
    SequenceResult l2 = sequenceAlbum(big, plannedAll(big));
    CHECK(l1.method == "local_search" && l1.order == l2.order && l1.order.size() == 10);
    CHECK_MSG(l1.report.violations == 0, Json(arcReportToJson(l1.report)).dump());

    // 8 tracks exhaustive within the time target (NFR-003; generous bound for unoptimized builds).
    Album eight = big;
    eight.tracks.resize(8);
    const auto t0 = std::chrono::steady_clock::now();
    SequenceResult e8 = sequenceAlbum(eight, plannedAll(eight));
    const double secs = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    CHECK(e8.method == "exhaustive" && e8.evaluated == 40320);
#ifdef NDEBUG
    CHECK_MSG(secs < 1.0, std::to_string(secs));
#else
    CHECK_MSG(secs < 20.0, std::to_string(secs));
#endif
    std::fprintf(stderr, "8-track exhaustive sequencing: %.3f s\n", secs);
    return 0;
}

// ---------------- persistence and export ----------------

Result<ws::RevisionEnvelope> compiledEnvelope(const std::string& file) {
    auto parsed = mgl::parseText(readFile(gFixtures / file));
    if (!parsed.ok()) return Error{"test.parse", file};
    mgl::CompileOptions o;
    o.seed = 1;
    auto compiled = mgl::compile(*parsed.document, o);
    if (!compiled.ok()) return Error{"test.compile", file};
    return ws::envelopeFromProject(mgl::Project{*parsed.document, *compiled.composition});
}

album::Track fromFixture(const Album& a, const std::string& id) {
    for (const auto& t : a.tracks)
        if (t.id == id) return t;
    return {};
}

int checkServiceAndExport() {
    auto a = fixtureAlbum();
    CHECK(a.ok());
    ws::MemoryWorkspaceStore store;
    auto svc = ws::WorkspaceService::create(store, "Lantern Hours");
    CHECK(svc.ok());
    ws::AlbumService alb(svc.value());
    const ws::Actor user = ws::Actor::user();
    auto none = alb.head();
    CHECK(none.ok() && !none->has_value());

    // First revision: base must be empty; round trip byte for byte.
    CHECK(CODE(alb.commit(a.value(), "a1-" + std::string(64, '0'), "create", user), "ws.album.stale"));
    auto r1 = alb.commit(a.value(), "", "create album", user);
    CHECK_MSG(r1.ok(), r1.ok() ? "" : r1.error().code + ": " + r1.error().message);
    CHECK(r1->number == 1 && !r1->base && r1->author == "user" && r1->hash == albumHash(a.value()));
    CHECK(r1->token() == "a1-" + r1->hash);
    CHECK(CODE(alb.commit(a.value(), "", "again", user), "ws.album.stale"));
    {
        auto reopened = ws::WorkspaceService::open(store);
        CHECK(reopened.ok());
        ws::AlbumService again(reopened.value());
        auto h = again.head();
        CHECK(h.ok() && h->has_value() && canonicalAlbum(h.value()->album) == canonicalAlbum(a.value()) && h.value()->token() == r1->token());
    }
    // Stale, no-op, malformed token, assistant, unknown branch, read-only, failed store commit: nothing stored.
    Album next = a.value();
    next.albumConcept = "revised";
    CHECK(CODE(alb.commit(a.value(), r1->token(), "same", user), "ws.album.noop"));
    CHECK(CODE(alb.commit(next, "bogus", "x", user), "ws.album.token"));
    CHECK(CODE(alb.commit(next, r1->token(), "x", ws::Actor::agent("producer")), "ws.album.not_permitted"));
    Album badBranch = next;
    badBranch.tracks[0].branch = ws::processIdGenerator().next<ws::IdKind::Branch>().value().str();
    CHECK(CODE(alb.commit(badBranch, r1->token(), "x", user), "ws.album.branch"));
    CHECK(CODE(alb.commit(next, r1->token(), std::string(2001, 'r'), user), "ws.service.text"));
    Album invalid = next;
    invalid.title.clear();
    CHECK(CODE(alb.commit(invalid, r1->token(), "x", user), "ws.album.text"));
    store.setReadOnly(true);
    CHECK(CODE(alb.commit(next, r1->token(), "x", user), "ws.service.read_only"));
    store.setReadOnly(false);
    store.failNextCommitForTest();
    CHECK(!alb.commit(next, r1->token(), "x", user).ok());
    CHECK(alb.history()->size() == 1);
    auto r2 = alb.commit(next, r1->token(), "revise concept", ws::Actor::system());
    CHECK(r2.ok() && r2->number == 2 && r2->base == r1->token() && r2->author == "system");
    CHECK(CODE(alb.commit(a.value(), r1->token(), "late", user), "ws.album.stale"));
    auto hist = alb.history();
    CHECK(hist.ok() && hist->size() == 2 && hist.value()[0].number == 1 && hist.value()[1].reason == "revise concept");

    // Add the four tracks; each stores its song version and the album revision together.
    std::string token = r2->token();
    const std::vector<std::pair<std::string, std::string>> files = {
        {"ignition", "01_ignition.mgl"}, {"long-watch", "02_long_watch.mgl"}, {"squall-line", "03_squall_line.mgl"}, {"first-light", "04_first_light.mgl"}};
    const auto mainHead = svc->snapshot("main")->revision.id;
    // A stale album token rolls back the song version as well (atomic); only the branch record remains.
    {
        auto env = compiledEnvelope(files[0].second);
        CHECK(env.ok());
        CHECK(CODE(alb.addTrack(r1->token(), fromFixture(a.value(), "ignition"), env.value(), "add", user), "ws.album.stale"));
        auto b = svc->snapshot("album-ignition");
        CHECK(b.ok() && b->revision.id == mainHead);
        CHECK(alb.history()->size() == 2);
        CHECK(CODE(alb.addTrack(token, fromFixture(a.value(), "ignition"), env.value(), "add", ws::Actor::agent("producer")),
                   "ws.album.not_permitted"));
    }
    for (const auto& [id, file] : files) {
        auto env = compiledEnvelope(file);
        CHECK_MSG(env.ok(), file);
        auto added = alb.addTrack(token, fromFixture(a.value(), id), env.value(), "add " + id, user);
        CHECK_MSG(added.ok(), added.ok() ? "" : added.error().code + ": " + added.error().message);
        CHECK(added->branch.name == "album-" + id && added->album.number > 2);
        auto snap = svc->snapshot(added->branch.id.str());
        CHECK(snap.ok() && snap->revision.id == added->song.revision);
        token = added->album.token();
    }
    auto head = alb.head();
    CHECK(head.ok() && head->has_value());
    Album stored = head.value()->album;
    CHECK(stored.tracks.size() == 4);
    for (const auto& t : stored.tracks) CHECK(t.branch.has_value());
    CHECK(fromFixture(stored, "ignition").tempo == 116 && fromFixture(stored, "long-watch").key == "B minor");
    CHECK(near(fromFixture(stored, "ignition").energy, 0.82, 0.005) && near(fromFixture(stored, "long-watch").energy, 0.47, 0.005));
    CHECK(alb.history()->size() == 6);
    // Adding a track id that already has a branch is refused.
    {
        auto env = compiledEnvelope(files[0].second);
        CHECK(CODE(alb.addTrack(token, fromFixture(a.value(), "ignition"), env.value(), "dup", user), "ws.album.track"));
    }

    // Measured readings, sequencing and the arc check of the produced EP.
    auto readings = alb.readings(stored);
    CHECK(readings.ok() && readings->size() == 4);
    for (const auto& r : readings.value()) {
        CHECK(r.measured && r.planEnergy && r.notesPerSecond && r.meanVelocity && r.notes > 0);
        std::fprintf(stderr, "reading %s: plan %.3f nps %.2f vel %.1f energy %.3f tempo %d key %s\n", r.trackId.c_str(), *r.planEnergy,
                     *r.notesPerSecond, *r.meanVelocity, r.energy, r.tempo, r.key.c_str());
    }
    SequenceResult s = sequenceAlbum(stored, readings.value());
    Album ordered = applySequence(stored, s);
    CHECK_MSG(ids(ordered) == (std::vector<std::string>{"ignition", "long-watch", "squall-line", "first-light"}), arcReportToJson(s.report).dump());
    CHECK(s.report.pass);
    auto applied = alb.commit(ordered, token, "sequence by classic-v1", user);
    CHECK(applied.ok());
    auto measured = alb.readings(applied->album);
    ArcReport report = checkArc(applied->album, measured.value());
    CHECK(report.pass && report.violations == 0);

    // Export bundle.
    auto inputs = alb.exportInputs(applied->album);
    CHECK(inputs.ok() && inputs->size() == 4);
    auto bundle = exportBundle(applied->album, applied->token(), inputs.value(), report);
    CHECK_MSG(bundle.ok(), bundle.ok() ? "" : bundle.error().code + ": " + bundle.error().message);
    CHECK(bundle->size() == 9);
    const std::vector<std::string> names = {"01-ignition.mid", "01-ignition.mgl", "02-long-watch.mid", "02-long-watch.mgl",
                                            "03-squall-line.mid", "03-squall-line.mgl", "04-first-light.mid", "04-first-light.mgl",
                                            "manifest.json"};
    for (std::size_t i = 0; i < names.size(); ++i) {
        CHECK_MSG(bundle.value()[i].name == names[i], bundle.value()[i].name);
        CHECK(bundle.value()[i].sha256 == sha256Hex(bundle.value()[i].bytes));
    }
    for (std::size_t i = 0; i < 4; ++i) {
        const auto& mid = bundle.value()[2 * i].bytes;
        auto smf = mg::midi::readSmf(std::vector<std::uint8_t>(mid.begin(), mid.end()));
        CHECK(smf.ok());
        mg::midi::ImportReport rep;
        auto back = mg::midi::smfToComposition(smf.value(), rep);
        CHECK(back.ok());
        std::size_t n0 = 0, n1 = 0;
        for (const auto& t : inputs.value()[i].score->tracks) n0 += t.notes.size();
        for (const auto& t : back->tracks) n1 += t.notes.size();
        CHECK_MSG(n0 == n1 && n0 > 0, std::to_string(n0) + " vs " + std::to_string(n1));
        auto mglDoc = mgl::parseText(bundle.value()[2 * i + 1].bytes);
        CHECK(mglDoc.ok() && mglDoc.document->sections.size() == inputs.value()[i].plan->sections.size());
    }
    auto manifest = Json::parse(bundle->back().bytes);
    CHECK(manifest.ok());
    const Json& m = manifest.value();
    CHECK(m["schema"].asString() == kExportSchema && m["revision"].asString() == applied->token());
    CHECK(m["album"]["title"].asString() == "Lantern Hours" && m["tracks"].size() == 4 && m["arc"]["pass"].asBool());
    CHECK(m["tracks"].asArray()[0]["mid"].asString() == "01-ignition.mid" && m["tracks"].asArray()[0]["mid_sha256"].asString() == bundle.value()[0].sha256);
    CHECK(m["tracks"].asArray()[2]["slot"].asString() == "up" && m["tracks"].asArray()[1]["readings"]["source"].asString() == "measured");
    // A planned track without a song refuses the whole export.
    Album withPlanned = applied->album;
    album::Track extra = fromFixture(a.value(), "ignition");
    extra.id = "bonus";
    extra.branch.reset();
    withPlanned.tracks.push_back(extra);
    auto inputs2 = alb.exportInputs(withPlanned);
    CHECK(inputs2.ok());
    CHECK(CODE(exportBundle(withPlanned, "a9-x", inputs2.value(), report), "ws.album.export_track"));
    std::vector<ExportTrackInput> noPlan = inputs.value();
    noPlan[1].plan.reset();
    CHECK(CODE(exportBundle(applied->album, applied->token(), noPlan, report), "ws.album.export_plan"));
    CHECK(trackFileStem(12, extra) == "12-ignition");
    album::Track odd = extra;
    odd.title = "\xc3\xa9t\xc3\xa9 !!";
    odd.id = "summer";
    CHECK(trackFileStem(3, odd) == "03-t");
    odd.title = "\xc3\xa9\xc3\xa9";
    CHECK(trackFileStem(3, odd) == "03-summer");

    // Tampered storage is detected (wrong hash in an appended revision event).
    {
        auto tx = store.write();
        CHECK(tx.ok());
        ws::EventRecord e;
        e.id = ws::processIdGenerator().next<ws::IdKind::Event>().value();
        e.kind = ws::kAlbumCommittedEvent;
        e.subject = svc->info().id.str();
        Json p = Json::object();
        p["schema"] = ws::kAlbumRevisionSchema;
        p["number"] = static_cast<std::int64_t>(applied->number + 1);
        p["base"] = applied->token();
        p["hash"] = std::string(64, 'a');
        p["author"] = "user";
        p["reason"] = "tampered";
        p["album"] = albumToJson(applied->album);
        e.payload = p.dump();
        e.createdAt = ws::utcNow();
        CHECK(tx.value()->appendEvent(e).ok() && tx.value()->commit().ok());
    }
    CHECK(CODE(alb.head(), "ws.album.corrupt"));
    return 0;
}

int runAll() {
    std::fprintf(stderr, "running checkSchema\n");
    if (checkSchema()) return 1;
    std::fprintf(stderr, "running checkKeys\n");
    if (checkKeys()) return 1;
    std::fprintf(stderr, "running checkReadings\n");
    if (checkReadings()) return 1;
    std::fprintf(stderr, "running checkArcAndSequence\n");
    if (checkArcAndSequence()) return 1;
    std::fprintf(stderr, "running checkOrderOnlyWhenChosen\n");
    if (checkOrderOnlyWhenChosen()) return 1;
    std::fprintf(stderr, "running checkServiceAndExport\n");
    if (checkServiceAndExport()) return 1;
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(album_check, int argc, char** argv) {
    if (argc < 2) {
        std::fprintf(stderr, "usage: album_check <tests/fixtures/album>\n");
        return 2;
    }
    gFixtures = fs::path(argv[1]);
    try {
        if (runAll()) return 1;
    } catch (const std::exception& e) {
        std::fprintf(stderr, "unexpected exception: %s\n", e.what());
        return 1;
    }
    std::printf("album_check: OK\n");
    return 0;
}
