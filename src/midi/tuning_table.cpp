// MG-1424: see midigenesis/midi/tuning_table.h.
#include "midigenesis/midi/tuning_table.h"

#include <algorithm>
#include <charconv>
#include <cmath>
#include <map>
#include <set>
#include <utility>

namespace mg::midi {
namespace {
constexpr double kBendSteps = 8192.0;
constexpr double kStartRange = 200.0;  // cents: the bend range written at the start

RawEvent channelEvent(Tick tick, int kind, int channel, std::vector<std::uint8_t> data) {
    RawEvent e;
    e.tick = tick;
    e.status = static_cast<std::uint8_t>(kind | channel);
    e.data = std::move(data);
    return e;
}
RawEvent controller(Tick tick, int channel, int number, int value) {
    return channelEvent(tick, 0xB0, channel, {static_cast<std::uint8_t>(number), static_cast<std::uint8_t>(value)});
}

bool isChannelEvent(const RawEvent& e) { return !e.isMeta() && !e.isSysEx(); }
bool isNoteOn(const RawEvent& e) { return isChannelEvent(e) && e.kind() == 0x90 && e.data.size() > 1 && e.data[1] > 0; }
bool isNoteOff(const RawEvent& e) { return isChannelEvent(e) && !isNoteOn(e) && (e.kind() == 0x80 || e.kind() == 0x90); }

struct TunedNote {
    std::size_t part = 0;            // index into Composition::tracks
    std::size_t on = 0, off = 0;     // places in the part's events
    Tick start = 0, end = 0;
    double shift = 0;
    int channel = -1;                // -1: no channel was left
};

// The writer puts the end of each note right behind its start.
std::vector<TunedNote> notesOf(const RawTrack& track, std::size_t part, const SongTuning& tuning) {
    std::vector<TunedNote> notes;
    const auto& ev = track.events;
    for (std::size_t i = 0; i + 1 < ev.size(); ++i)
        if (isNoteOn(ev[i]) && isNoteOff(ev[i + 1]))
            notes.push_back({part, i, i + 1, ev[i].tick, ev[i + 1].tick, tuning.shift[ev[i].data[0] % 12u], -1});
    return notes;
}

struct ChannelState {
    std::size_t part = 0;
    int channel = 0;
    double shift = 0;
    bool used = false;  // has had a note
    Tick silentFrom = 0;
};

// Gives every note a channel, in time order. `gap`: a channel changes its bend only when its last note has ended before the new one
// starts, not at the same tick. Returns the number of channels in use; notes that found none keep channel -1.
int assignChannels(std::vector<TunedNote>& notes, const Composition& song, bool gap, int most) {
    std::vector<ChannelState> channels;
    std::set<int> taken;
    std::set<std::size_t> parts;
    for (const TunedNote& n : notes) parts.insert(n.part);
    // Each part first gets its own channel, or a free one when an earlier part has it.
    std::vector<std::size_t> waiting;
    for (const std::size_t p : parts) {
        if (const int own = song.tracks[p].channel & 0x0F; taken.insert(own).second) channels.push_back({p, own, 0, false, 0});
        else waiting.push_back(p);
    }
    const auto open = [&](std::size_t part) {  // channels above 15 only count what the song would need
        int c = 0;
        while (c == kPercussionChannel || taken.count(c)) ++c;
        if (static_cast<int>(channels.size()) >= most) return false;
        taken.insert(c);
        channels.push_back({part, c, 0, false, 0});
        return true;
    };
    for (const std::size_t p : waiting) open(p);

    std::stable_sort(notes.begin(), notes.end(), [](const TunedNote& a, const TunedNote& b) { return a.start < b.start; });
    for (TunedNote& n : notes) {
        const auto find = [&](bool strict) {
            ChannelState* best = nullptr;
            for (ChannelState& c : channels) {
                if (c.part != n.part) continue;
                if (!c.used || c.shift == n.shift) return &c;
                if (strict ? c.silentFrom >= n.start : c.silentFrom > n.start) continue;
                if (!best || c.silentFrom < best->silentFrom) best = &c;
            }
            return best;
        };
        ChannelState* c = find(true);
        if (!c && gap && open(n.part)) c = &channels.back();
        if (!c) c = find(false);
        if (!c && open(n.part)) c = &channels.back();
        if (!c) continue;
        n.channel = c->channel;
        c->silentFrom = c->used ? std::max(c->silentFrom, n.end) : n.end;
        c->shift = n.shift;
        c->used = true;
    }
    return static_cast<int>(channels.size());
}

// The notes of all tuned parts with their channels.
std::vector<TunedNote> plan(const SmfFile& file, const Composition& song, const SongTuning& tuning, int& needed) {
    std::vector<TunedNote> all;
    for (std::size_t i = 0; i < song.tracks.size(); ++i) {
        if ((song.tracks[i].channel & 0x0F) == kPercussionChannel) continue;
        const auto part = notesOf(file.tracks[i + 1], i, tuning);
        all.insert(all.end(), part.begin(), part.end());
    }
    auto notes = all;
    needed = assignChannels(notes, song, true, 1 << 20);
    if (needed > kMelodicChannels) {
        notes = all;
        needed = assignChannels(notes, song, false, 1 << 20);
    }
    if (needed > kMelodicChannels) {
        notes = all;
        assignChannels(notes, song, false, kMelodicChannels);
    }
    return notes;
}

// The part's own bend at a time: its bend value, and the range that value has then.
struct OwnBend {
    Tick tick = 0;
    double range = kStartRange;
    int value = 0;
};
std::vector<OwnBend> ownBends(const std::vector<RawEvent>& controls) {
    std::vector<RawEvent> ordered = controls;
    std::stable_sort(ordered.begin(), ordered.end(), [](const RawEvent& a, const RawEvent& b) {
        return a.tick != b.tick ? a.tick < b.tick : eventOrderRank(a, true) < eventOrderRank(b, true);
    });
    std::vector<OwnBend> out;
    OwnBend now;
    int msb = 127, lsb = 127, semitones = 2, cents = 0;  // the registered parameter in force
    for (const RawEvent& e : ordered) {
        if (e.data.size() < 2) continue;
        const int a = e.data[0], b = e.data[1];
        if (e.kind() == 0xE0) {
            now.value = a + 128 * b - 8192;
        } else if (e.kind() == 0xB0) {
            if (a == 101) msb = b;
            if (a == 100) lsb = b;
            if (a == 98 || a == 99) msb = lsb = 127;
            if ((a != 6 && a != 38) || msb != 0 || lsb != 0) continue;
            (a == 6 ? semitones : cents) = b;
            now.range = 100.0 * semitones + cents;
        } else {
            continue;
        }
        now.tick = e.tick;
        out.push_back(now);
    }
    return out;
}

int bendValue(double shift, const OwnBend& own) {
    if (own.range <= 0) return own.value;  // the part has switched bending off
    return std::clamp(static_cast<int>(std::lround(shift / own.range * kBendSteps)) + own.value, -8192, 8191);
}

RawEvent bendEvent(Tick tick, int channel, int value) {
    const int v = value + 8192;
    return channelEvent(tick, 0xE0, channel, {static_cast<std::uint8_t>(v & 0x7F), static_cast<std::uint8_t>(v >> 7)});
}

// The bends of one channel: before each note that needs another one, and when the part's own bend changes.
void addBends(std::vector<RawEvent>& out, int channel, const std::vector<const TunedNote*>& notes, const std::vector<OwnBend>& own, Tick end) {
    OwnBend now;
    double shift = 0;
    int last = 0;
    const auto write = [&](Tick tick) {
        if (const int v = bendValue(shift, now); v != last) out.push_back(bendEvent(tick, channel, last = v));
    };
    std::size_t o = 0;
    for (const TunedNote* n : notes) {
        for (; o < own.size() && own[o].tick < n->start; ++o) { now = own[o]; write(now.tick); }
        for (; o < own.size() && own[o].tick == n->start; ++o) now = own[o];
        shift = n->shift;
        write(n->start);
    }
    for (; o < own.size(); ++o) { now = own[o]; write(now.tick); }
    if (last != 0) out.push_back(bendEvent(end, channel, 0));
}

RawEvent sysEx(Tick tick, std::vector<std::uint8_t> data) {
    RawEvent e;
    e.tick = tick;
    e.status = 0xF0;
    e.data = std::move(data);
    return e;
}
// MIDI Tuning Standard real-time single-note tuning change, tuning program 0: `key` sounds `semitones` (fractional) above note 0.
RawEvent keyTuning(Tick tick, int key, double semitones) {
    int whole = static_cast<int>(std::floor(semitones));
    int fraction = static_cast<int>(std::lround((semitones - whole) * 16384.0));
    if (fraction >= 16384) { ++whole; fraction = 0; }
    return sysEx(tick, {0x7F, 0x7F, 0x08, 0x02, 0x00, 0x01, static_cast<std::uint8_t>(key), static_cast<std::uint8_t>(whole),
                        static_cast<std::uint8_t>(fraction >> 7), static_cast<std::uint8_t>(fraction & 0x7F), 0xF7});
}

// A note's key and time, for the same-key checks across parts (MG-3916 convergence T010).
struct KeySpan {
    int key = 0;
    Tick start = 0, end = 0;
};

// MG-3916: a note that found no free channel for its bend is tuned by key on the first channel of its part where the bend does
// not change while it sounds; the key tuning allows for that channel's bend at the start. Returns how many were tuned so.
// Convergence T010 (research R208): the key tuning is a change to tuning program 0 for every device and channel. So a note is
// tuned by key only when no note of any other part sounds on its key with it (overlapping or touching, since the end reset of
// one and the start of the other share a tick) and no note of its own part that holds a tuning (its bend or an earlier key
// tuning) overlaps it on any channel; and its end reset waits until every note of its own part on that key that sounds at its
// end has ended, so the reset never retunes a sounding note. MG-5363: both checks look until that reset, not only until the
// note's end, because a note that starts on the key during the wait would sound with this key tuning.
int tuneByKey(const RawTrack& track, std::vector<RawEvent>& out, const std::vector<int>& channels, const std::vector<const TunedNote*>& tuned,
              const std::vector<TunedNote*>& gaps, const std::vector<OwnBend>& own, std::vector<int>& channelOf,
              const std::vector<KeySpan>& otherParts) {
    const auto keyOf = [&track](const TunedNote* n) { return static_cast<int>(track.events[n->on].data[0]); };
    const auto rangeAt = [&own](Tick t) {
        double range = kStartRange;
        for (const OwnBend& o : own)
            if (o.tick <= t) range = o.range;
        return range;
    };
    std::map<int, std::vector<std::pair<Tick, int>>> bends;  // channel -> (tick, value), in time order
    for (const RawEvent& e : out)
        if (isChannelEvent(e) && e.kind() == 0xE0 && e.data.size() > 1) bends[e.channel()].push_back({e.tick, e.data[0] + 128 * e.data[1] - 8192});
    std::vector<const TunedNote*> holding(tuned.begin(), tuned.end());  // notes of this part with a tuning, on any channel
    std::vector<const TunedNote*> everyNote(tuned.begin(), tuned.end());
    everyNote.insert(everyNote.end(), gaps.begin(), gaps.end());
    std::set<int> selected;
    int count = 0;
    for (TunedNote* n : gaps) {
        const int key = keyOf(n);
        Tick resetAt = n->end;  // T010: not while another note of this part on that key still sounds
        for (bool moved = true; moved;) {
            moved = false;
            for (const TunedNote* h : everyNote)
                if (h != n && keyOf(h) == key && h->start < resetAt && resetAt < h->end) { resetAt = h->end; moved = true; }
        }
        const bool ownOverlap = std::any_of(holding.begin(), holding.end(), [&](const TunedNote* h) {
            return keyOf(h) == key && h->start < resetAt && n->start < h->end;
        });
        const bool otherSounds = std::any_of(otherParts.begin(), otherParts.end(), [&](const KeySpan& h) {
            return h.key == key && h.start <= resetAt && n->start <= h.end;
        });
        if (ownOverlap || otherSounds) continue;
        for (const int ch : channels) {
            int bendAtStart = 0;
            bool moves = false;
            for (const auto& [tick, value] : bends[ch]) {
                if (tick <= n->start) bendAtStart = value;
                else if (tick < n->end) moves = true;
            }
            if (moves) continue;
            const double target = key + (n->shift - bendAtStart / kBendSteps * rangeAt(n->start)) / 100.0;
            if (target < 0 || target >= 128) continue;
            if (selected.insert(ch).second)
                for (const auto& [number, value] : {std::pair{101, 0}, {100, 3}, {6, 0}, {101, 127}, {100, 127}}) out.push_back(controller(0, ch, number, value));
            out.push_back(keyTuning(n->start, key, target));
            out.push_back(keyTuning(resetAt, key, key));
            n->channel = ch;
            channelOf[n->on] = channelOf[n->off] = ch;
            holding.push_back(n);
            ++count;
            break;
        }
    }
    return count;
}

int retune(RawTrack& track, int home, const std::vector<const TunedNote*>& notes, const std::vector<TunedNote*>& gaps = {},
           const std::vector<KeySpan>& otherParts = {}) {
    std::vector<int> channels{};
    for (const TunedNote* n : notes) channels.push_back(n->channel);
    std::sort(channels.begin(), channels.end());
    channels.erase(std::unique(channels.begin(), channels.end()), channels.end());
    if (channels.empty()) channels.push_back(home);

    std::vector<RawEvent> out, controls;
    Tick end = 0;
    for (const RawEvent& e : track.events) end = std::max(end, e.tick);
    for (const RawEvent& e : track.events)
        if (e.isMeta() && e.metaType == 0x03) out.push_back(e);
    for (const int ch : channels)
        for (const auto& [number, value] : {std::pair{101, 0}, {100, 0}, {6, 2}, {38, 0}, {101, 127}, {100, 127}}) out.push_back(controller(0, ch, number, value));
    for (const RawEvent& e : track.events) {
        if (isNoteOn(e) || isNoteOff(e) || (e.isMeta() && (e.metaType == 0x03 || e.metaType == 0x2F))) continue;
        if (!isChannelEvent(e)) { out.push_back(e); continue; }
        controls.push_back(e);
        if (e.kind() == 0xE0) continue;  // part of the bends below
        for (const int ch : channels) {
            out.push_back(e);
            out.back().status = static_cast<std::uint8_t>(e.kind() | ch);
        }
    }
    const auto own = ownBends(controls);
    for (const int ch : channels) {
        std::vector<const TunedNote*> here;
        for (const TunedNote* n : notes)
            if (n->channel == ch) here.push_back(n);
        addBends(out, ch, here, own, end);
    }
    std::vector<int> channelOf(track.events.size(), home);
    for (const TunedNote* n : notes) channelOf[n->on] = channelOf[n->off] = n->channel;
    std::vector<TunedNote*> waiting = gaps;  // in time order
    std::stable_sort(waiting.begin(), waiting.end(), [](const TunedNote* x, const TunedNote* y) { return x->start < y->start; });
    const int byKey = waiting.empty() ? 0 : tuneByKey(track, out, channels, notes, waiting, own, channelOf, otherParts);
    for (std::size_t i = 0; i < track.events.size(); ++i) {
        const RawEvent& e = track.events[i];
        if (!isNoteOn(e) && !isNoteOff(e)) continue;
        out.push_back(e);
        out.back().status = static_cast<std::uint8_t>(e.kind() | channelOf[i]);
    }
    for (const RawEvent& e : track.events)
        if (e.isMeta() && e.metaType == 0x2F) out.push_back(e);
    track.events = std::move(out);
    return byKey;
}

std::string decimal(double v) {
    const double rounded = std::round(v * 1e6) / 1e6;
    char buf[64];
    const auto r = std::to_chars(buf, buf + sizeof buf, rounded == 0 ? 0.0 : rounded, std::chars_format::fixed);
    return {buf, r.ptr};
}
}  // namespace

SongTuning tuningFromTable(const std::string& name, const std::vector<double>& cents, const std::vector<int>& steps, int tonic) {
    SongTuning t;
    t.name = name;
    const std::size_t n = std::min(cents.size(), steps.size());
    for (std::size_t i = 0; i < n; ++i) {
        const int from = steps[i], to = i + 1 < n ? steps[i + 1] : 12;
        const double low = cents[i], high = i + 1 < n ? cents[i + 1] : 1200.0;
        for (int s = from; s < to; ++s) {
            const double place = low + (high - low) * (s - from) / (to - from);
            t.shift[static_cast<std::size_t>(((tonic + s) % 12 + 12) % 12)] = place - 100.0 * s;
        }
    }
    return t;
}

std::string tuningText(const SongTuning& tuning) {
    std::string s = tuning.name;
    for (const double v : tuning.shift) s += " " + decimal(v);
    return s;
}

std::optional<SongTuning> tuningFromText(std::string_view text) {
    SongTuning t;
    std::size_t at = text.find(' ');
    if (at == 0 || at == std::string_view::npos) return std::nullopt;
    t.name = std::string(text.substr(0, at));
    for (double& v : t.shift) {
        if (at >= text.size() || text[at] != ' ') return std::nullopt;
        const char* first = text.data() + at + 1;
        const auto r = std::from_chars(first, text.data() + text.size(), v);
        if (r.ec != std::errc() || r.ptr == first || !(std::abs(v) <= kLargestTuningShift)) return std::nullopt;
        at = static_cast<std::size_t>(r.ptr - text.data());
    }
    if (at != text.size()) return std::nullopt;
    return t;
}

std::optional<SongTuning> tuningOfSong(const Composition& song) {
    const auto it = song.metadata.find(kTuningMetadata);
    return it == song.metadata.end() ? std::nullopt : tuningFromText(it->second);
}

bool sameTuning(const Composition& a, const Composition& b) {
    const auto textOf = [](const Composition& c) {
        const auto it = c.metadata.find(kTuningMetadata);
        return it == c.metadata.end() ? std::string() : it->second;
    };
    const std::string first = textOf(a), second = textOf(b);
    if (first == second) return true;
    const auto one = first.empty() ? std::optional<SongTuning>(SongTuning{}) : tuningFromText(first);
    const auto two = second.empty() ? std::optional<SongTuning>(SongTuning{}) : tuningFromText(second);
    return one && two && one->shift == two->shift;
}

std::string tuningName(const Composition& song) {
    if (!song.metadata.count(kTuningMetadata)) return "12 equal semitones";
    const auto tuning = tuningOfSong(song);
    return tuning ? tuning->name : "a tuning that cannot be read";
}

int tunedChannelsNeeded(const Composition& song) {
    const auto tuning = tuningOfSong(song);
    if (!tuning) return 0;
    Composition plain = song;
    plain.metadata.erase(kTuningMetadata);
    int needed = 0;
    plan(compositionToSmf(plain), song, *tuning, needed);
    return needed;
}

void applyTuning(SmfFile& file, const Composition& song, SmfExportReport* report) {
    if (!song.metadata.count(kTuningMetadata)) return;
    const auto tuning = tuningOfSong(song);
    if (!tuning) {
        if (report) report->tuningGaps.push_back({-1, "", 0});
        return;
    }
    int needed = 0;
    auto notes = plan(file, song, *tuning, needed);
    std::map<std::size_t, std::vector<const TunedNote*>> parts;
    std::map<std::size_t, std::vector<TunedNote*>> gaps;
    std::map<std::size_t, int> home, missing, byKey;
    for (const TunedNote& n : notes)
        if (n.channel >= 0) home.try_emplace(n.part, n.channel);
    for (TunedNote& n : notes) {
        if (n.channel >= 0) {
            parts[n.part].push_back(&n);
        } else {  // MG-3916: tuned by key where it can be, else played on the part's channel with the bend that channel has
            ++missing[n.part];
            gaps[n.part].push_back(&n);
            home.try_emplace(n.part, song.tracks[n.part].channel & 0x0F);
            parts.try_emplace(n.part);
        }
    }
    // MG-3916 convergence T010: every note's key and time by part, read before any part is rewritten.
    std::map<std::size_t, std::vector<KeySpan>> spans;
    for (const TunedNote& n : notes)
        spans[n.part].push_back({static_cast<int>(file.tracks[n.part + 1].events[n.on].data[0]), n.start, n.end});
    for (const auto& [part, list] : parts) {
        std::vector<KeySpan> others;
        if (!gaps[part].empty())
            for (const auto& [p, s] : spans)
                if (p != part) others.insert(others.end(), s.begin(), s.end());
        byKey[part] = retune(file.tracks[part + 1], home[part], list, gaps[part], others);
    }
    if (!report) return;
    for (const auto& [part, count] : missing) {
        const Track& t = song.tracks[part];
        report->tuningGaps.push_back({static_cast<int>(part), t.name.empty() ? roleName(t.role) : t.name, count, byKey[part], count - byKey[part]});
    }
}

}  // namespace mg::midi
