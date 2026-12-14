// MG-1067 (the refactor plan F17-b) song from source in odd meters and long form. Independent tick tables (480 PPQ: 3/4 bar =
// 1440, 7/8 bar = 1680, 4/4 bar = 1920), a one-beat pickup fixture, a 96-bar long form at 112 BPM, and the run limits
// (cancel through the step hook, deadline through a fake clock, note limit). Qt-free, offline.
// Usage: song_from_source_meter_check [meter34|meter78|conversion|pickup|long_form|limits]
#include "mg_test_main.h"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/arrange/song_from_source.h"
#include "midigenesis/core/project.h"
#include "midigenesis/midi/smf.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
using namespace mg::arrange;
using T = TrackRole;

std::string smfSha(const Composition& c) { return sha256Hex(midi::writeSmf(midi::compositionToSmf(c))); }
std::string code(const Result<Composition>& r) { return r ? std::string("ok") : r.error().code; }

// An 8-bar source in num/den with bar length `bar` ticks: a locked Lead (one note per bar start), a Chords track and
// four two-bar chords (Am F C G).
Composition source(int num, int den, Tick bar, double bpm = 100.0) {
    Composition c;
    c.timeMap.setTempo(0, bpm);
    c.timeMap.setMeter(0, num, den);
    Section s;
    s.label = "loop";
    s.bars = 8;
    c.sections = {s};
    const int roots[] = {9, 5, 0, 7};
    const char* names[] = {"Am", "F", "C", "G"};
    const std::vector<int> pcs[] = {{9, 0, 4}, {5, 9, 0}, {0, 4, 7}, {7, 11, 2}};
    for (int i = 0; i < 4; ++i) {
        ChordEvent e;
        e.start = i * 2 * bar;
        e.duration = 2 * bar;
        e.symbol = names[i];
        e.root = roots[i];
        e.pitchClasses = pcs[i];
        c.chords.push_back(e);
    }
    Track lead;
    lead.name = "Hook";
    lead.role = T::Lead;
    lead.channel = 0;
    lead.program = 81;
    lead.locked = true;
    for (int b = 0; b < 8; ++b) {
        Note n{0, b * bar, bar / 2, 69 + (b % 3) * 2, 96};
        n.locked = true;
        lead.notes.push_back(n);
    }
    Track keys;
    keys.name = "Keys";
    keys.role = T::Chords;
    keys.channel = 1;
    keys.program = 4;
    for (int b = 0; b < 8; ++b)
        for (int pc : pcs[b / 2]) keys.notes.push_back(Note{0, b * bar, bar - 60, 60 + pc, 70});
    c.tracks = {lead, keys};
    return c;
}

SongFromSourceRequest brief(Composition src, std::vector<int> bars, bool drums) {
    SongFromSourceRequest r;
    r.source = std::move(src);
    r.preset = "synthwave";
    r.seed = 1;
    int total = 0;
    for (std::size_t i = 0; i < bars.size(); ++i) {
        SourceSection s;
        s.label = "s" + std::to_string(i + 1);
        s.bars = bars[i];
        s.energy = 0.6;
        s.roles = {T::Lead, T::Chords, T::Bass};
        if (drums) s.roles.push_back(T::Drums);
        r.sections.push_back(s);
        total += bars[i];
    }
    r.requestedBars = total;
    return r;
}

int drumsIndex(const Composition& c) {
    for (std::size_t i = 0; i < c.tracks.size(); ++i)
        if (c.tracks[i].role == T::Drums) return static_cast<int>(i);
    return -1;
}

int caseMeter34() {
    const Tick bar = 1440;
    auto req = brief(source(3, 4, bar), {8, 16, 8}, true);
    auto r = songFromSource(req);
    if (!r) std::fprintf(stderr, "%s\n", r.error().message.c_str());
    CHECK(r);
    const auto& song = r.value();
    const Tick starts[] = {0, 11520, 34560};
    for (std::size_t i = 0; i < 3; ++i) CHECK(song.timeMap.barToTick(song.sections[i].startBar) == starts[i]);
    CHECK(song.timeMap.barToTick(song.totalBars()) == 46080);
    for (int b = 0; b < 32; ++b) CHECK(song.timeMap.meterAtBar(b).numerator == 3 && song.timeMap.meterAtBar(b).denominator == 4);
    CHECK(song.chords.size() == 16);
    for (std::size_t i = 0; i < song.chords.size(); ++i) CHECK(song.chords[i].start == static_cast<Tick>(i) * 2 * bar);
    for (const auto& t : song.tracks)
        for (const auto& n : t.notes) CHECK(n.end() <= 46080);
    CHECK(diagnoseArrangement(song, req).empty());
    std::printf("meter34: 32 bars of 3/4, sections at 0/11520/34560, end 46080, 16 chords every 2880 ticks\n");
    return 0;
}

int caseMeter78() {
    const Tick bar = 1680;
    auto req = brief(source(7, 8, bar), {8, 16, 8}, true);
    SongFromSourceReport rep;
    auto r = songFromSource(req, &rep);
    if (!r) std::fprintf(stderr, "%s\n", r.error().message.c_str());
    CHECK(r);
    const auto& song = r.value();
    CHECK(song.timeMap.barToTick(song.totalBars()) == 32 * bar);
    const int di = drumsIndex(song);
    CHECK(di >= 0);
    for (int b = 0; b < 32; ++b) {
        std::set<Tick> kicks, snares;
        for (const auto& n : song.tracks[static_cast<std::size_t>(di)].notes) {
            if (n.start < b * bar || n.start >= (b + 1) * bar) continue;
            if (n.pitch == 36) kicks.insert(n.start - b * bar);
            if (n.pitch == 38) snares.insert(n.start - b * bar);
        }
        CHECK((kicks == std::set<Tick>{0, 480, 960}));
        CHECK((snares == std::set<Tick>{960}));
    }
    CHECK(diagnoseArrangement(song, req).empty());
    // MG-1067 T013: default groupings 5/8 = 2+3 (kicks 0/480, snare 480) and 9/8 = 2+2+2+3 (kicks 0/480/960/1440, snare 1440).
    struct Odd { int num; Tick bar; std::set<Tick> kicks; Tick snare; };
    const Odd odds[] = {{5, 1200, {0, 480}, 480}, {9, 2160, {0, 480, 960, 1440}, 1440}};
    for (const auto& o : odds) {
        auto oreq = brief(source(o.num, 8, o.bar), {8}, true);
        auto os = songFromSource(oreq);
        CHECK(os);
        const int oi = drumsIndex(os.value());
        CHECK(oi >= 0);
        for (int b = 0; b < 8; ++b) {
            std::set<Tick> k, sn;
            for (const auto& n : os.value().tracks[static_cast<std::size_t>(oi)].notes) {
                if (n.start < b * o.bar || n.start >= (b + 1) * o.bar) continue;
                if (n.pitch == 36) k.insert(n.start - b * o.bar);
                if (n.pitch == 38) sn.insert(n.start - b * o.bar);
            }
            CHECK(k == o.kicks);
            CHECK((sn == std::set<Tick>{o.snare}));
        }
    }
    // 11/8 without groups: the role engine and a report note.
    auto odd = brief(source(11, 8, 2640), {8}, true);
    SongFromSourceReport orep;
    auto o = songFromSource(odd, &orep);
    CHECK(o);
    CHECK(std::any_of(orep.notes.begin(), orep.notes.end(), [](const std::string& n) { return n.find("no additive grouping for 11/8") != std::string::npos; }));
    std::printf("meter78: 32 bars of 7/8 (1680 ticks), drums on 2+2+3 in every bar; 11/8 falls back with a note\n");
    return 0;
}

int caseConversion() {
    auto req = brief(source(7, 8, 1680), {16}, true);
    auto base = songFromSource(req);
    CHECK(base);
    auto conv = req;
    conv.targetMeter = std::make_pair(4, 4);
    CHECK(code(songFromSource(conv)) == "song_from_source.meter_conversion_unsupported");
    auto same = req;
    same.targetMeter = std::make_pair(7, 8);
    auto s = songFromSource(same);
    CHECK(s && smfSha(s.value()) == smfSha(base.value()));
    auto mixed = brief(source(4, 4, 1920), {16}, true);
    mixed.source.timeMap.setMeter(4, 3, 4);
    CHECK(code(songFromSource(mixed)) == "song_from_source.bad_source");
    auto groups = req;
    groups.additiveGroups = {2, 2, 2};
    CHECK(code(songFromSource(groups)) == "song_from_source.bad_groups");
    groups.additiveGroups = {3, 2, 2};
    CHECK(songFromSource(groups));
    auto g44 = brief(source(4, 4, 1920), {8}, true);
    g44.additiveGroups = {2, 2};
    CHECK(code(songFromSource(g44)) == "song_from_source.bad_groups");
    std::printf("conversion: 7/8 -> 4/4 refused, equal target byte-identical, mixed source and bad groups refused\n");
    return 0;
}

int casePickup() {
    const Tick bar = 1920;
    Composition src = source(4, 4, bar);
    Note p{0, 7 * bar + 1440, 400, 64, 90};
    p.locked = true;
    src.tracks[0].notes.push_back(p);
    auto req = brief(src, {16, 8, 8}, false);
    req.sections[1].carriesSource = false;
    req.sections[1].roles = {T::Chords, T::Bass};
    req.pickupTicks = 480;
    auto pickTicks = [&](const Composition& c) {
        std::vector<Tick> out;
        for (const auto& n : c.tracks[0].notes)
            if (n.pitch == 64) out.push_back(n.start);
        std::sort(out.begin(), out.end());
        return out;
    };
    auto rep = songFromSource(req);
    CHECK(rep);
    CHECK((pickTicks(rep.value()) == std::vector<Tick>{7 * bar + 1440, 15 * bar + 1440, 31 * bar + 1440}));
    auto plain = req;
    plain.pickupTicks = 0;
    auto pl = songFromSource(plain);
    CHECK(pl && smfSha(pl.value()) == smfSha(rep.value()));  // repeat = the MG-1066 tiling
    req.pickupPolicy = "into_next";
    auto nx = songFromSource(req);
    CHECK(nx);
    CHECK((pickTicks(nx.value()) == std::vector<Tick>{8 * bar - 480, 24 * bar - 480}));
    for (const auto& n : nx.value().tracks[0].notes) CHECK(n.locked);
    auto f = diagnoseArrangement(nx.value(), req);
    for (const auto& x : f) std::fprintf(stderr, "finding %s: %s\n", x.code.c_str(), x.message.c_str());
    CHECK(f.empty());
    // MG-1067 T013: the first section does not carry the source: the only pickup precedes bar 8, none before bar 0.
    auto first = brief(src, {8, 8}, false);
    first.sections[0].carriesSource = false;
    first.pickupTicks = 480;
    first.pickupPolicy = "into_next";
    auto fr = songFromSource(first);
    CHECK(fr);
    CHECK((pickTicks(fr.value()) == std::vector<Tick>{8 * bar - 480}));
    CHECK(diagnoseArrangement(fr.value(), first).empty());
    auto bad = req;
    bad.pickupTicks = bar + 1;
    CHECK(code(songFromSource(bad)) == "song_from_source.bad_pickup");
    bad.pickupTicks = -1;
    CHECK(code(songFromSource(bad)) == "song_from_source.bad_pickup");
    bad.pickupTicks = 480;
    bad.pickupPolicy = "drop";
    CHECK(code(songFromSource(bad)) == "song_from_source.bad_pickup");
    std::printf("pickup: repeat at the 3 cycle ends; into_next before bars 8 and 24 only (none at 16 or the end); bad pickups refused\n");
    return 0;
}

int caseLongForm() {
    auto req = brief(source(4, 4, 1920, 112.0), {8, 16, 16, 8, 16, 16, 16}, true);
    const auto t0 = std::chrono::steady_clock::now();
    auto a = songFromSource(req);
    const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - t0).count();
    auto b = songFromSource(req);
    CHECK(a && b);
    CHECK(a.value().totalBars() == 96 && smfSha(a.value()) == smfSha(b.value()));
    std::size_t notes = 0;
    for (const auto& t : a.value().tracks) {
        notes += t.notes.size();
        for (const auto& n : t.notes) CHECK(n.end() <= 96 * 1920);
    }
    CHECK(notes < req.maxNotes);
    CHECK(diagnoseArrangement(a.value(), req).empty());
    const double seconds = 96 * 4 * 60.0 / 112.0;
    std::printf("long_form: 96 bars at 112 BPM (%.1f s of music), %zu notes, byte-identical repeat; composed in %lld ms (logged only)\n", seconds,
                notes, static_cast<long long>(ms));
    return 0;
}

int caseLimits() {
    auto req = brief(source(4, 4, 1920), {16, 16, 16}, true);
    jobs::CancelToken tok;
    auto c = req;
    c.cancel = tok;
    c.onStep = [tok](int step) { if (step == 2) tok.cancel(); };
    auto rc = songFromSource(c);
    CHECK(!rc && rc.error().code == "song_from_source.cancelled");
    std::int64_t now = 0;
    auto d = req;
    d.deadlineMs = 50;
    d.clockMs = [&now] { return now += 20; };
    auto rd = songFromSource(d);
    CHECK(!rd && rd.error().code == "song_from_source.timeout");
    auto big = req;
    big.maxNotes = 10;
    CHECK(code(songFromSource(big)) == "song_from_source.too_large");
    // A generous deadline with the fake clock leaves the bytes unchanged.
    auto ok = req;
    std::int64_t later = 0;
    ok.deadlineMs = 1000000;
    ok.clockMs = [&later] { return later += 1; };
    auto ro = songFromSource(ok);
    auto base = songFromSource(req);
    CHECK(ro && base && smfSha(ro.value()) == smfSha(base.value()));
    std::printf("limits: cancel at step 2, fake-clock timeout and note limit return no song; a generous deadline changes nothing\n");
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(song_from_source_meter_check, int argc, char** argv) {
    const std::string which = argc > 1 ? argv[1] : "";
    struct Case { const char* name; int (*fn)(); };
    const Case cases[] = {{"meter34", caseMeter34}, {"meter78", caseMeter78}, {"conversion", caseConversion},
                          {"pickup", casePickup},   {"long_form", caseLongForm}, {"limits", caseLimits}};
    bool any = false;
    for (const auto& c : cases) {
        if (!which.empty() && which != c.name) continue;
        any = true;
        if (int rc = c.fn()) {
            std::fprintf(stderr, "song_from_source_meter_check: case %s failed\n", c.name);
            return rc;
        }
    }
    if (!any) {
        std::fprintf(stderr, "song_from_source_meter_check: unknown case '%s'\n", which.c_str());
        return 2;
    }
    std::printf("song_from_source_meter_check: OK\n");
    return 0;
}
