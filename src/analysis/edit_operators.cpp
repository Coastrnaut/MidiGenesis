// MG-3706: the damaging-edit operators C0-C10 and the variant list; see include/midigenesis/analysis/edit_operators.h.
#include "midigenesis/analysis/edit_operators.h"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <deque>
#include <limits>
#include <set>
#include <sstream>
#include <thread>
#include <tuple>
#include <utility>

#include "midigenesis/analysis/lead_lane_rule.h"
#include "midigenesis/analysis/profile_calibration.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/project.h"
#include "midigenesis/midi/smf.h"

namespace mg::analysis {

namespace {

constexpr int kDrumChannel = 9;

// One note of the file: the indices of its note-on and note-off events in its chunk (off = npos when unmatched).
struct FileNote {
    std::size_t chunk = 0;
    int channel = 0;
    std::size_t on = 0;
    std::size_t off = std::numeric_limits<std::size_t>::max();
    Tick start = 0;
    Tick end = 0;
    int pitch = 0;
    int velocity = 0;
};

bool isOn(const midi::RawEvent& e) { return e.kind() == 0x90 && e.data.size() >= 2 && e.data[1] > 0; }
bool isOff(const midi::RawEvent& e) {
    return (e.kind() == 0x80 && e.data.size() >= 1) || (e.kind() == 0x90 && e.data.size() >= 2 && e.data[1] == 0);
}

// Notes paired first-in first-out per (channel, pitch) within each chunk, in chunk order and event order.
std::vector<FileNote> fileNotes(const midi::SmfFile& f) {
    std::vector<FileNote> notes;
    for (std::size_t ci = 0; ci < f.tracks.size(); ++ci) {
        std::map<std::pair<int, int>, std::deque<std::size_t>> open;  // -> index into notes
        const auto& ev = f.tracks[ci].events;
        Tick last = 0;
        for (std::size_t i = 0; i < ev.size(); ++i) {
            const auto& e = ev[i];
            last = std::max(last, e.tick);
            if (e.isMeta() || e.isSysEx()) continue;
            if (isOn(e)) {
                FileNote n;
                n.chunk = ci;
                n.channel = e.channel();
                n.on = i;
                n.start = n.end = e.tick;
                n.pitch = e.data[0];
                n.velocity = e.data[1];
                open[{n.channel, n.pitch}].push_back(notes.size());
                notes.push_back(n);
            } else if (isOff(e)) {
                auto it = open.find({e.channel(), e.data[0]});
                if (it == open.end() || it->second.empty()) continue;
                FileNote& n = notes[it->second.front()];
                it->second.pop_front();
                n.off = i;
                n.end = e.tick;
            }
        }
        for (auto& [key, q] : open)
            for (std::size_t k : q) notes[k].end = std::max(notes[k].start, last);  // unmatched: sounds to the chunk's end
    }
    return notes;
}

std::string chunkName(const midi::RawTrack& t) {
    for (const auto& e : t.events)
        if (e.isMeta() && e.metaType == 0x03) return std::string(e.data.begin(), e.data.end());
    return {};
}

struct Parsed {
    midi::SmfFile smf;
    Composition song;  // one track per (chunk, channel) with notes; the file's time map
    std::vector<std::pair<std::size_t, int>> units;  // song.tracks[i] <- units[i]
    std::vector<FileNote> notes;
};

Result<Parsed> parse(const std::vector<std::uint8_t>& bytes) {
    auto smf = midi::readSmf(bytes);
    if (!smf) return smf.error();
    Parsed p;
    p.smf = std::move(smf).take();
    midi::ImportReport report;
    auto imported = midi::smfToComposition(p.smf, report);
    if (!imported) return imported.error();
    p.song.timeMap = imported.value().timeMap;
    p.notes = fileNotes(p.smf);
    std::map<std::pair<std::size_t, int>, std::size_t> index;
    for (const auto& n : p.notes) {
        const auto key = std::make_pair(n.chunk, n.channel);
        if (!index.count(key)) index[key] = 0;
    }
    std::map<std::size_t, std::set<int>> channelsOf;
    for (const auto& [key, unused] : index) channelsOf[key.first].insert(key.second);
    for (auto& [key, slot] : index) {
        slot = p.song.tracks.size();
        p.units.push_back(key);
        Track t;
        t.channel = key.second;
        t.role = key.second == kDrumChannel ? TrackRole::Drums : TrackRole::Other;
        const std::string name = chunkName(p.smf.tracks[key.first]);
        t.name = channelsOf[key.first].size() > 1 ? name + " ch" + std::to_string(key.second + 1) : name;
        p.song.tracks.push_back(std::move(t));
    }
    for (const auto& n : p.notes) {
        Note note;
        note.start = n.start;
        note.duration = std::max<Tick>(0, n.end - n.start);
        note.pitch = n.pitch;
        note.velocity = n.velocity;
        p.song.tracks[index[{n.chunk, n.channel}]].notes.push_back(note);
    }
    return p;
}

std::optional<LeadLaneUnit> leadOf(const Parsed& p, const VariantOptions& options, std::string* why) {
    std::optional<std::size_t> track;
    if (options.leadTrackName) {
        for (std::size_t i = 0; i < p.song.tracks.size(); ++i) {
            if (p.song.tracks[i].name != *options.leadTrackName) continue;
            if (track) { if (why) *why = "the lead map names an ambiguous lane '" + *options.leadTrackName + "'"; return std::nullopt; }
            track = i;
        }
        if (!track) { if (why) *why = "the lead map names no lane of the file: '" + *options.leadTrackName + "'"; return std::nullopt; }
        if (p.song.tracks[*track].role == TrackRole::Drums) { if (why) *why = "the lead map names a drum lane"; return std::nullopt; }
    } else {
        track = leadLaneByRule(p.song).track;  // MG-3704's shared rule, no second implementation (FR-021)
        if (!track) { if (why) *why = "no pitched lane sounds in at least 30% of the bars"; return std::nullopt; }
    }
    LeadLaneUnit u;
    u.chunk = p.units[*track].first;
    u.channel = p.units[*track].second;
    u.medianPitch = trackMedianPitch(p.song.tracks[*track]);
    u.name = p.song.tracks[*track].name;
    return u;
}

std::uint64_t be64(const std::string& hex, std::size_t word) {
    std::uint64_t v = 0;
    for (std::size_t i = 0; i < 16; ++i) {
        const char c = hex[word * 16 + i];
        v = (v << 4) | static_cast<std::uint64_t>(c <= '9' ? c - '0' : c - 'a' + 10);
    }
    return v;
}

double roundHalfAway(double x) { return x < 0 ? -std::floor(-x + 0.5) : std::floor(x + 0.5); }

double type7(std::vector<double> v, double p) {
    std::stable_sort(v.begin(), v.end());
    return quantile(v, p);
}

}  // namespace

std::optional<int> parseEditOperator(std::string_view name) {
    for (int i = 0; i < kEditOperatorCount; ++i)
        if (name == editOperatorName(i)) return i;
    return std::nullopt;
}

std::string editOperatorName(int op) { return "C" + std::to_string(op); }

CounterDraws::CounterDraws(std::string fileSha256, int op, int seed)
    : prefix_("mg3706|" + std::move(fileSha256) + "|" + editOperatorName(op) + "|" + std::to_string(seed) + "|") {}

std::uint64_t CounterDraws::word() {
    if (next_ == words_.size()) {
        const std::string hex = sha256Hex(prefix_ + std::to_string(block_++));
        words_.clear();
        for (std::size_t w = 0; w < 4; ++w) words_.push_back(be64(hex, w));
        next_ = 0;
    }
    return words_[next_++];
}

std::uint64_t CounterDraws::choice(std::uint64_t k) {
    if (k <= 1) return 0;
    const std::uint64_t max = std::numeric_limits<std::uint64_t>::max();
    const std::uint64_t limit = max - (max % k + 1) % k;  // values above limit would bias the draw
    for (;;) {
        const std::uint64_t w = word();
        if (w <= limit) return w % k;
    }
}

std::optional<LeadLaneUnit> leadLaneOfSmf(const std::vector<std::uint8_t>& smf, const VariantOptions& options, std::string* why) {
    auto p = parse(smf);
    if (!p) { if (why) *why = p.error().message; return std::nullopt; }
    return leadOf(p.value(), options, why);
}

VariantResult makeVariant(const std::vector<std::uint8_t>& smf, const std::string& sha256, int op, int seed, const VariantOptions& options) {
    VariantResult r;
    auto fail = [&](std::string status, std::string why) {
        r.status = std::move(status);
        r.message = std::move(why);
        r.bytes.clear();
        return r;
    };
    if (op < 0 || op >= kEditOperatorCount) return fail("failed", "unknown operator");
    if (op == 10 && !options.genreMedian) return fail("failed", "C10 needs --genre-median");
    auto parsed = parse(smf);
    if (!parsed) return fail("failed", parsed.error().code + ": " + parsed.error().message);
    Parsed& p = parsed.value();
    std::string why;
    r.lane = leadOf(p, options, &why);
    if (!r.lane) return fail("no_lead", why);
    const LeadLaneUnit lane = *r.lane;

    // The lane's notes in (onset, pitch, event) order, so draws do not depend on the file's event layout.
    std::vector<FileNote*> laneNotes;
    for (auto& n : p.notes)
        if (n.chunk == lane.chunk && n.channel == lane.channel) laneNotes.push_back(&n);
    std::stable_sort(laneNotes.begin(), laneNotes.end(), [](const FileNote* a, const FileNote* b) {
        return std::tie(a->start, a->pitch, a->on) < std::tie(b->start, b->pitch, b->on);
    });
    auto& events = p.smf.tracks[lane.chunk].events;
    std::set<std::size_t> removed;  // event indices
    CounterDraws draws(sha256, op, seed);
    auto setPitch = [&](FileNote* n, int to) {
        if (to < 0 || to > 127 || to == n->pitch) return false;
        events[n->on].data[0] = static_cast<std::uint8_t>(to);
        if (n->off != std::numeric_limits<std::size_t>::max()) events[n->off].data[0] = static_cast<std::uint8_t>(to);
        return true;
    };
    auto setVelocity = [&](FileNote* n, int to) {
        to = std::clamp(to, 1, 127);
        if (to == n->velocity) return false;
        events[n->on].data[1] = static_cast<std::uint8_t>(to);
        return true;
    };
    auto remove = [&](FileNote* n) {
        removed.insert(n->on);
        if (n->off != std::numeric_limits<std::size_t>::max()) removed.insert(n->off);
        return true;
    };
    int changed = 0;
    switch (op) {
    case 0: break;
    case 1: {
        const int d = draws.choice(2) == 0 ? -12 : 12;
        for (auto* n : laneNotes) changed += setPitch(n, n->pitch + d);
        break;
    }
    case 2: {
        std::set<int> pcs;
        for (auto* n : laneNotes) pcs.insert(n->pitch % 12);
        std::vector<int> from(pcs.begin(), pcs.end()), to = from;
        for (std::size_t i = to.size(); i > 1; --i) std::swap(to[i - 1], to[draws.choice(i)]);
        std::map<int, int> map;
        for (std::size_t i = 0; i < from.size(); ++i) map[from[i]] = to[i];
        for (auto* n : laneNotes) changed += setPitch(n, n->pitch - n->pitch % 12 + map[n->pitch % 12]);
        break;
    }
    case 3:
        for (auto* n : laneNotes) changed += setVelocity(n, 127);
        break;
    case 4: {
        int low = 127;
        for (auto* n : laneNotes) low = std::min(low, n->velocity);
        for (auto* n : laneNotes) changed += setVelocity(n, low);
        break;
    }
    case 5:
        for (auto* n : laneNotes) changed += remove(n);
        break;
    case 6: {
        const Tick d = draws.choice(2) == 0 ? -1 : 1;
        for (auto* n : laneNotes) {
            if (n->start + d < 0) continue;
            events[n->on].tick += d;
            if (n->off != std::numeric_limits<std::size_t>::max()) events[n->off].tick = std::max<Tick>(events[n->on].tick, events[n->off].tick + d);
            ++changed;
        }
        break;
    }
    case 7: {
        if (laneNotes.empty()) break;
        const int b0 = p.song.timeMap.tickToBar(laneNotes.front()->start).bar;
        const Tick from = p.song.timeMap.barToTick(b0), to = p.song.timeMap.barToTick(b0 + 4);
        for (auto* n : laneNotes)
            if (n->start >= from && n->start < to) changed += remove(n);
        break;
    }
    case 8: {
        for (auto* n : laneNotes) {
            std::set<int> sounding;
            for (const auto& o : p.notes) {
                if ((o.chunk == lane.chunk && o.channel == lane.channel) || o.channel == kDrumChannel) continue;
                if (o.start <= n->start && n->start < o.end) sounding.insert(o.pitch % 12);
            }
            std::vector<int> candidates;
            for (int q = n->pitch - 7; q <= n->pitch + 7; ++q)
                if (q != n->pitch && q >= 0 && q <= 127 && sounding.count(q % 12)) candidates.push_back(q);
            if (candidates.empty()) continue;
            changed += setPitch(n, candidates[draws.choice(candidates.size())]);
        }
        break;
    }
    case 9: {
        if (laneNotes.empty()) break;
        std::vector<double> v;
        for (auto* n : laneNotes) v.push_back(n->velocity);
        const double p5 = type7(v, 0.05), p95 = type7(v, 0.95);
        for (auto* n : laneNotes) {
            const bool low = n->velocity <= p5, high = n->velocity >= p95;
            if (low && high) continue;
            if (low) changed += setVelocity(n, n->velocity - 10);
            else if (high) changed += setVelocity(n, n->velocity + 10);
        }
        break;
    }
    case 10: {
        if (laneNotes.empty()) break;
        std::vector<double> pitches;
        for (auto* n : laneNotes) pitches.push_back(n->pitch);
        const int shift = static_cast<int>(roundHalfAway((*options.genreMedian - type7(pitches, 0.5)) / 2.0));
        if (shift != 0)
            for (auto* n : laneNotes) changed += setPitch(n, n->pitch + shift);
        break;
    }
    default: break;
    }
    if (!removed.empty()) {
        std::vector<midi::RawEvent> kept;
        kept.reserve(events.size());
        for (std::size_t i = 0; i < events.size(); ++i)
            if (!removed.count(i)) kept.push_back(std::move(events[i]));
        events = std::move(kept);
    }
    r.changedNotes = changed;
    r.eligible = changed > 0;
    r.bytes = midi::writeSmf(p.smf);
    return r;
}

std::vector<VariantRow> makeVariants(const VariantBatch& batch) {
    struct Source { std::string sha; std::vector<std::uint8_t> bytes; std::string error; };
    std::vector<Source> sources(batch.paths.size());
    std::vector<std::vector<VariantRow>> perSource(batch.paths.size());
    std::atomic<std::size_t> next{0};
    auto work = [&] {
        for (std::size_t i = next++; i < batch.paths.size(); i = next++) {
            auto bytes = midi::readFileBytes(batch.paths[i]);
            Source& s = sources[i];
            if (!bytes) { s.sha = "unreadable:" + std::to_string(i + 1); s.error = bytes.error().message; }
            else { s.bytes = std::move(bytes).take(); s.sha = sha256Hex(s.bytes); }
            VariantOptions o;
            o.genreMedian = batch.genreMedian;
            if (auto it = batch.leadNames.find(batch.paths[i]); it != batch.leadNames.end()) o.leadTrackName = it->second;
            for (int op : batch.ops)
                for (int seed : batch.seeds) {
                    VariantRow row;
                    row.sourceSha256 = s.sha;
                    row.op = op;
                    row.seed = seed;
                    if (!s.error.empty()) { row.result.status = "failed"; row.result.message = s.error; }
                    else row.result = makeVariant(s.bytes, s.sha, op, seed, o);
                    if (row.result.status == "ok") row.variantSha256 = sha256Hex(row.result.bytes);
                    perSource[i].push_back(std::move(row));
                }
        }
    };
    const int jobs = std::clamp(batch.jobs, 1, 16);
    std::vector<std::thread> pool;
    for (int j = 1; j < jobs; ++j) pool.emplace_back(work);
    work();
    for (auto& t : pool) t.join();
    std::vector<VariantRow> rows;
    std::set<std::string> seen;
    for (std::size_t i = 0; i < perSource.size(); ++i) {
        if (!seen.insert(sources[i].sha).second) continue;
        for (auto& r : perSource[i]) rows.push_back(std::move(r));
    }
    std::stable_sort(rows.begin(), rows.end(), [](const VariantRow& a, const VariantRow& b) {
        return std::tie(a.sourceSha256, a.op, a.seed) < std::tie(b.sourceSha256, b.op, b.seed);
    });
    return rows;
}

std::string variantsTable(const std::vector<VariantRow>& rows, const std::optional<double>& genreMedian) {
    std::ostringstream o;
    o << "# " << kRangeVariantsSchema << "\n";
    o << "# draws (R2): block i = sha256(\"mg3706|<file sha256>|<op>|<seed>|\" + i), four big-endian 64-bit words; choice by"
         " rejection sampling; permutation by Fisher-Yates\n";
    o << "# operators (R3): C1 one +-12 draw, out-of-range kept; C2 pitch-class permutation, octave kept; C6 one direction,"
         " tick-0 notes moving earlier kept; C7 4 bars from the first note's bar; C8 +-7 to a pitch class sounding in another"
         " pitched non-drum lane, none kept; C9 type-7 P5/P95 +-10 within 1..127; C10 round-half-away((G - m)/2)\n";
    o << "# lead_rule: " << kLeadLaneRuleName << " (lane = chunk:channel, 0-based)\n";
    if (genreMedian) {
        std::ostringstream g;
        g.precision(17);
        g << *genreMedian;
        o << "# genre_median G: " << g.str() << "\n";
    } else {
        o << "# genre_median G: none\n";
    }
    o << "source_sha256\top\tseed\tlane\tstatus\tchanged_notes\teligible\tvariant_sha256\tmessage\n";
    for (const auto& r : rows) {
        std::string msg = r.result.message;
        for (auto& c : msg)
            if (c == '\t' || c == '\r' || c == '\n') c = ' ';
        o << r.sourceSha256 << '\t' << editOperatorName(r.op) << '\t' << r.seed << '\t';
        if (r.result.lane) o << r.result.lane->chunk << ':' << r.result.lane->channel;
        o << '\t' << r.result.status << '\t' << r.result.changedNotes << '\t' << (r.result.eligible ? 1 : 0) << '\t'
          << r.variantSha256 << '\t' << msg << '\n';
    }
    return o.str();
}

}  // namespace mg::analysis
