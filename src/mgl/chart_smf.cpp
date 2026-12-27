// MG-3571: the builder's Standard MIDI writer (kit.Song.save) and the conversion of a built MG Chart song to the one
// editable score (mg::Composition). Qt-free, no I/O.
#include <algorithm>
#include <array>
#include <map>
#include <tuple>
#include <utility>

#include "midigenesis/core/lanes.h"
#include "midigenesis/mgl/chart.h"

namespace mg::chart {

namespace {

constexpr int kPpq = 480;
constexpr int kTail = 1920;

void var(std::vector<std::uint8_t>& out, std::uint32_t n) {
    std::uint8_t buf[5];
    int k = 0;
    buf[k++] = static_cast<std::uint8_t>(n & 127);
    while ((n >>= 7) != 0) buf[k++] = static_cast<std::uint8_t>((n & 127) | 128);
    while (k > 0) out.push_back(buf[--k]);
}

std::vector<std::uint8_t> meta(int kind, const std::vector<std::uint8_t>& data) {
    std::vector<std::uint8_t> out = {0xFF, static_cast<std::uint8_t>(kind)};
    var(out, static_cast<std::uint32_t>(data.size()));
    out.insert(out.end(), data.begin(), data.end());
    return out;
}
std::vector<std::uint8_t> bytesOf(const std::string& s) { return std::vector<std::uint8_t>(s.begin(), s.end()); }

struct Ev {
    int tick, prio;
    std::vector<std::uint8_t> bytes;
};

void be32(std::vector<std::uint8_t>& out, std::uint32_t v) {
    for (int s = 24; s >= 0; s -= 8) out.push_back(static_cast<std::uint8_t>(v >> s));
}

void chunk(std::vector<std::uint8_t>& file, std::vector<Ev> events) {
    std::stable_sort(events.begin(), events.end(), [](const Ev& a, const Ev& b) { return std::tie(a.tick, a.prio) < std::tie(b.tick, b.prio); });
    std::vector<std::uint8_t> data;
    int last = 0;
    for (const auto& e : events) {
        var(data, static_cast<std::uint32_t>(e.tick - last));
        data.insert(data.end(), e.bytes.begin(), e.bytes.end());
        last = e.tick;
    }
    file.insert(file.end(), {'M', 'T', 'r', 'k'});
    be32(file, static_cast<std::uint32_t>(data.size()));
    file.insert(file.end(), data.begin(), data.end());
}

struct Sounding {  // one note after the writer's same-pitch trim
    int start, length, pitch, vel;
    std::string eventId, useId;
    NoteTrace trace;  // MG-3595
    const BuiltNote* from = nullptr;  // MG-4221: the lane's note it is
};

// kit.Song.save's note pass: notes sorted, grouped by pitch in first-appearance order, each ending 4 ticks before the
// next of the same pitch, notes under 5 ticks left out.
std::vector<std::vector<Sounding>> soundingGroups(const BuiltLane& lane) {
    std::vector<const BuiltNote*> sorted;
    for (const auto& n : lane.notes) sorted.push_back(&n);
    std::stable_sort(sorted.begin(), sorted.end(), [](const BuiltNote* a, const BuiltNote* b) {
        return std::tie(a->start, a->length, a->pitch, a->vel) < std::tie(b->start, b->length, b->pitch, b->vel);
    });
    std::vector<int> order;
    std::map<int, std::vector<const BuiltNote*>> by;
    for (const auto* n : sorted) {
        if (!by.count(n->pitch)) order.push_back(n->pitch);
        by[n->pitch].push_back(n);
    }
    if (!lane.wireOrder.empty()) {
        std::array<int,128> priority{};
        priority.fill(128);
        int rank=0;
        for (int key:lane.wireOrder) priority.at(static_cast<std::size_t>(key))=rank++;
        std::stable_sort(order.begin(),order.end(),[&](int a,int b) { return priority[a]<priority[b]; });
    }
    std::vector<std::vector<Sounding>> out;
    for (int k : order) {
        const auto& ns = by[k];
        std::vector<Sounding> group;
        for (std::size_t i = 0; i < ns.size(); ++i) {
            int d = ns[i]->length;
            if (!ns[i]->literal) {
                if (i + 1 < ns.size()) d = std::min(d, ns[i + 1]->start - ns[i]->start - 4);
                if (d < 5) continue;
            }
            group.push_back({ns[i]->start, d, k, ns[i]->vel, ns[i]->eventId, ns[i]->useId, ns[i]->trace, ns[i]});
        }
        out.push_back(std::move(group));
    }
    return out;
}

}  // namespace

std::vector<int> wirePitchOrder(const BuiltLane& lane) {
    std::vector<int> order;
    for (const auto& group:soundingGroups(lane))
        if (!group.empty()) order.push_back(group.front().pitch);
    return order;
}

std::vector<const BuiltNote*> soundingNotes(const BuiltLane& lane) {
    std::vector<const BuiltNote*> out;
    for (const auto& group : soundingGroups(lane))
        for (const auto& n : group) out.push_back(n.from);
    return out;
}

std::vector<LouderHitLost> louderHitsLost(const BuiltSong& song, Dialect dialect) {
    std::vector<LouderHitLost> out;
    for (const auto& code : dialectInfo(dialect).drumLanes)
        for (const auto& lane : song.lanes) {
            if (lane.info.code != code) continue;
            std::vector<bool> sounds(lane.notes.size(), false);
            for (const auto& group : soundingGroups(lane))
                for (const auto& n : group) sounds[static_cast<std::size_t>(n.from - lane.notes.data())] = true;
            std::map<std::pair<int, int>, std::vector<std::size_t>> places;  // (tick, pitch) -> its notes in placing order
            for (std::size_t i = 0; i < lane.notes.size(); ++i)
                if (lane.notes[i].hit.tick >= 0) places[{lane.notes[i].hit.tick, lane.notes[i].pitch}].push_back(i);
            const std::size_t first = out.size();
            for (const auto& [at, group] : places) {
                const BuiltNote* stays = nullptr;  // the loudest that sounds
                for (const std::size_t i : group)
                    if (sounds[i] && (!stays || lane.notes[i].hit.loud > stays->hit.loud)) stays = &lane.notes[i];
                if (!stays) continue;
                LouderHitLost lost{code, at.second, {}, stays->hit, stays->literal};
                for (const std::size_t i : group)
                    if (!sounds[i] && lane.notes[i].hit.loud > stays->hit.loud) lost.lost.push_back(lane.notes[i].hit);
                if (!lost.lost.empty()) out.push_back(std::move(lost));
            }
            for (const auto& t : song.takeWins)
                if (t.lane == code) out.push_back(t);
            std::stable_sort(out.begin() + static_cast<std::ptrdiff_t>(first), out.end(), [](const LouderHitLost& a, const LouderHitLost& b) {
                return std::tie(a.stays.tick, a.pitch) < std::tie(b.stays.tick, b.pitch);
            });
        }
    return out;
}

std::vector<std::uint8_t> writeSmf(const BuiltSong& song) {
    if (!song.written) return {};
    const int end = song.now + (song.ppq == kPpq ? kTail : 4 * song.ppq);
    std::vector<std::uint8_t> tracks;
    std::vector<Ev> head = {{0, 0, meta(3, bytesOf(song.title))}, {0, 0, meta(1, bytesOf(song.credit))}};
    for (const auto& m : song.meta) head.push_back({m.tick, 0, meta(m.kind, m.data)});
    head.push_back({end, 9, meta(0x2F, {})});
    chunk(tracks, std::move(head));
    for (const auto& lane : song.lanes) {
        std::vector<Ev> ev = {{0, 0, meta(3, bytesOf(lane.info.trackName))}};
        const auto ch = static_cast<std::uint8_t>(lane.info.channel);
        if (lane.program)  // MG-3714: a LANE line's program, right after the track name
            ev.push_back({0, 0, {static_cast<std::uint8_t>(0xC0 | ch), static_cast<std::uint8_t>(*lane.program)}});
        for (const auto& e : lane.events) ev.push_back({e.tick, 1, e.bytes});
        for (const auto& group : soundingGroups(lane))
            for (const auto& n : group) {
                ev.push_back({n.start, 3, {static_cast<std::uint8_t>(0x90 | ch), static_cast<std::uint8_t>(n.pitch), static_cast<std::uint8_t>(n.vel)}});
                // MG-3714: a zero-length TAKE note ends after its own start (rank 4), never before it.
                ev.push_back({n.start + n.length, n.length == 0 ? 4 : 2, {static_cast<std::uint8_t>(0x80 | ch), static_cast<std::uint8_t>(n.pitch), 0}});
            }
        ev.push_back({end, 9, meta(0x2F, {})});
        chunk(tracks, std::move(ev));
    }
    std::vector<std::uint8_t> file = {'M', 'T', 'h', 'd', 0, 0, 0, 6, 0, 1};
    const auto count = static_cast<std::uint16_t>(song.lanes.size() + 1);
    file.push_back(static_cast<std::uint8_t>(count >> 8));
    file.push_back(static_cast<std::uint8_t>(count));
    file.push_back(static_cast<std::uint8_t>(song.ppq >> 8));
    file.push_back(static_cast<std::uint8_t>(song.ppq & 0xFF));
    file.insert(file.end(), tracks.begin(), tracks.end());
    return file;
}

Composition toComposition(const BuiltSong& song, const ChartDocument& doc, std::map<StableId, NoteTrace>* traces) {
    Composition c;
    if (song.ppq != kPpq) c.timeMap = TimeMap(song.ppq);  // MG-3714: a chart's PPQ line
    c.title = song.title;
    c.keyDeclared = doc.declaredKey.has_value();
    if (doc.declaredKey) c.key = *doc.declaredKey;
    c.seed = static_cast<std::uint64_t>(doc.seed < 0 ? -doc.seed : doc.seed);
    c.metadata["mgchart.dialect"] = dialectName(doc.dialect);
    c.metadata["mgchart.timing"] = kTimingRules;
    c.metadata["mgchart.credit"] = song.credit;
    std::vector<mg::TempoChange> tempos;
    std::vector<MeterChange> meters;
    int bar = 0;
    for (const auto& s : doc.sections) {
        mg::Section sec;
        sec.label = s.name;
        sec.type = "custom";
        sec.startBar = bar;
        sec.bars = s.bars;
        c.sections.push_back(sec);
        for (int i = 0; i < s.bars; ++i) {
            const Metre& m = s.metres[static_cast<std::size_t>(i)];
            if (meters.empty() || meters.back().numerator != m.num || meters.back().denominator != m.den)
                meters.push_back({bar + i, m.num, m.den});
        }
        bar += s.bars;
    }
    for (const auto& m : song.meta)
        if (m.kind == 0x51 && m.data.size() == 3) {
            const std::uint32_t us = (static_cast<std::uint32_t>(m.data[0]) << 16) | (static_cast<std::uint32_t>(m.data[1]) << 8) | m.data[2];
            if (!tempos.empty() && tempos.back().tick == m.tick) tempos.back().microsPerQuarter = us;  // the later one counts
            else tempos.push_back({m.tick, us});
        }
    if (meters.empty()) meters.push_back({0, doc.metre.num, doc.metre.den});
    c.timeMap.setTempos(tempos);
    c.timeMap.setMeters(meters);
    // MG-3599: only version 2 has a declared chord list. Both versions support KEY.
    if (doc.version >= 2) {  // MG-3620: CHART 3 keeps everything version 2 has
        c.metadata["mgchart.version"] = std::to_string(doc.version);
        for (std::size_t si = 0; si < doc.sections.size(); ++si)
            for (const auto& d : doc.sections[si].chords) {
                ChordEvent ch;
                ch.start = c.timeMap.barToTick(c.sections[si].startBar + d.a);
                ch.duration = c.timeMap.barToTick(c.sections[si].startBar + d.b + 1) - ch.start;
                ch.symbol = d.symbol;
                ch.root = d.root;
                ch.pitchClasses = d.pitchClasses;
                ch.bass = d.bass;
                c.chords.push_back(std::move(ch));
            }
        std::stable_sort(c.chords.begin(), c.chords.end(), [](const ChordEvent& x, const ChordEvent& y) { return x.start < y.start; });
    }
    // Lane seam (MG-3580..3584): every chart lane is declared through core/lanes.h, so each gets a stable lane ID and
    // empty lanes are kept. More lanes than one layout allows (never in the two dialects) fall back to plain tracks.
    std::vector<LaneSpec> specs;
    for (const auto& lane : song.lanes)
        specs.push_back({lane.info.trackName, lane.info.channel == 9 ? TrackRole::Drums : TrackRole::Other, 0});
    const bool declared = declareLanes(c, specs).ok();
    for (std::size_t li = 0; li < song.lanes.size(); ++li) {
        const auto& lane = song.lanes[li];
        Track fresh;
        Track& t = declared ? c.tracks[li] : fresh;
        if (!declared) {
            t.id = c.allocateId();
            t.name = lane.info.trackName;
            t.role = lane.info.channel == 9 ? TrackRole::Drums : TrackRole::Other;
        }
        t.channel = lane.info.channel;
        t.sourceChannel = lane.info.channel;
        if (lane.program) t.program = *lane.program;  // MG-3714
        t.engine = "mgchart";
        for (const auto& group : soundingGroups(lane))
            for (const auto& n : group) {
                Note note;
                note.id = c.allocateId();
                note.start = n.start;
                note.duration = n.length;
                note.pitch = n.pitch;
                note.velocity = n.vel;
                note.motifId = n.eventId.empty() ? "chart:derived" : "chart:" + n.eventId + "@" + n.useId;
                if (traces) (*traces)[note.id] = n.trace;
                t.notes.push_back(std::move(note));
            }
        for (const auto& e : lane.events) {
            if (e.bytes.size() != 3) continue;
            if ((e.bytes[0] & 0xF0) == 0xB0) t.controls.push_back({e.tick, ControlType::ControlChange, e.bytes[1], e.bytes[2]});
            else if ((e.bytes[0] & 0xF0) == 0xE0)
                t.controls.push_back({e.tick, ControlType::PitchBend, 0, (e.bytes[1] | (e.bytes[2] << 7)) - 8192});
        }
        t.sortEvents();
        if (!declared) c.tracks.push_back(std::move(t));
    }
    return c;
}

Result<CompileOutput> compileChart(std::string_view text, Dialect dialect, const ExpandOptions& options) {
    CompileOutput out;
    out.doc = readChart(text, dialect, {options.wholeDrumRows, options.hitsLine});
    auto built = expandChart(out.doc, options);
    if (!built) return built.error();
    out.song = std::move(built).take();
    out.smf = writeSmf(out.song);
    return out;
}

}  // namespace mg::chart
