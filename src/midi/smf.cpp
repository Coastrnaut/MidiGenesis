#include "midigenesis/midi/smf.h"
#include "midigenesis/midi/tuning_table.h"
#include "midigenesis/midi/lyric_marks.h"
#include "midigenesis/midi/song_marks.h"
#include "midigenesis/midi/plan_marks.h"
#include "midigenesis/midi/song_open.h"
#include "midigenesis/core/call_guard.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/core/preview_sound.h"
#include "midigenesis/core/text.h"
#include "midigenesis/theory/theory.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <deque>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <map>
#include <optional>
#include <set>
#include <tuple>

namespace mg::midi {

void writeVlq(std::vector<std::uint8_t>& out, std::uint32_t value) {
    if (value > 0x0FFFFFFFu) value = 0x0FFFFFFFu;
    std::uint8_t buf[4];
    int n = 0;
    buf[n++] = static_cast<std::uint8_t>(value & 0x7F);
    while ((value >>= 7) != 0) buf[n++] = static_cast<std::uint8_t>((value & 0x7F) | 0x80);
    while (n > 0) out.push_back(buf[--n]);
}

namespace {
// MG-1038 (R8F11-AC05 product side): every reader refusal ends with " at offset N", the 0-based file offset by the
// rule of the independent SMF oracle (MG-1037); error codes are unchanged.
std::string atOffset(const std::string& msg, std::size_t off) { return msg + " at offset " + std::to_string(off); }
// MG-1601: the actual value and the limit. specs/1601-mg-1601-song-import-musician-create-cap-0220-part-2/contracts/limits.md
template <class A, class L>
std::string overLimit(const char* what, A actual, L limit, const char* unit) {
    return std::string(what) + ": " + std::to_string(actual) + " " + unit + ", limit " + std::to_string(limit) + " " + unit;
}
}  // namespace

Result<std::uint32_t> readVlq(const std::vector<std::uint8_t>& b, std::size_t& pos, std::size_t end) {
    std::uint32_t v = 0;
    for (int i = 0; i < 4; ++i) {
        if (pos >= end) return Result<std::uint32_t>::fail("midi.truncated", atOffset("truncated variable-length quantity", end));
        std::uint8_t c = b[pos++];
        v = (v << 7) | (c & 0x7Fu);
        if (!(c & 0x80)) return v;
    }
    return Result<std::uint32_t>::fail("midi.bad_vlq", atOffset("variable-length quantity longer than 4 bytes", pos));
}

bool isOverLimit(const std::string& code) {
    for (const char* limit : {"io.too_large", "midi.too_large", "midi.too_many_tracks", "midi.too_many_events", "midi.tick_overflow",
                              "midi.meta_too_large", "midi.sysex_too_large"})
        if (code == limit) return true;
    return false;
}

bool ImportReport::hasWarning(const std::string& code) const {
    return std::any_of(warnings.begin(), warnings.end(), [&](const ImportWarning& w) { return w.code == code; });
}

namespace {
std::uint32_t be32(const std::vector<std::uint8_t>& b, std::size_t p) {
    return (std::uint32_t(b[p]) << 24) | (std::uint32_t(b[p + 1]) << 16) | (std::uint32_t(b[p + 2]) << 8) | b[p + 3];
}
std::uint16_t be16(const std::vector<std::uint8_t>& b, std::size_t p) { return static_cast<std::uint16_t>((b[p] << 8) | b[p + 1]); }
void put32(std::vector<std::uint8_t>& o, std::uint32_t v) {
    o.push_back(static_cast<std::uint8_t>(v >> 24)); o.push_back(static_cast<std::uint8_t>(v >> 16));
    o.push_back(static_cast<std::uint8_t>(v >> 8)); o.push_back(static_cast<std::uint8_t>(v));
}
void put16(std::vector<std::uint8_t>& o, std::uint16_t v) { o.push_back(static_cast<std::uint8_t>(v >> 8)); o.push_back(static_cast<std::uint8_t>(v)); }
constexpr Tick kLongestDelta = 0x0FFFFFFF;  // what the format can say between two events
int dataBytesFor(std::uint8_t status) {
    int k = status & 0xF0;
    return (k == 0xC0 || k == 0xD0) ? 1 : 2;
}
// One track: what was read, where reading stopped (after the last whole event) and whether the end mark was there.
struct TrackRead {
    RawTrack track;
    std::size_t next = 0;
    bool sawEnd = false;
};
// Reads the events from `pos` up to the end mark or `end`. `totalEvents` counts over all tracks. After a failure `t` holds the events
// before it. Both readers use this function, so their limits are the same. With `rescue` a text or system message that is longer than
// the rest of the track is damage before it is over a limit.
Status readTrack(const std::vector<std::uint8_t>& b, const ReadLimits& lim, std::size_t pos, std::size_t end, std::size_t& totalEvents, TrackRead& t,
                 bool rescue = false) {
    Tick tick = 0;
    std::uint8_t running = 0;
    bool longGapStep = false;  // MG-4869: the last event is a step of a long gap, as writeSmf writes it
    while (pos < end) {
        const std::size_t eventStart = pos;
        t.next = eventStart;
        auto d = readVlq(b, pos, end);
        if (!d) return d.error();
        if (longGapStep && d.value() > 0) t.track.events.pop_back();  // only a help to write the gap, no event of the song
        longGapStep = false;
        tick += d.value();
        if (tick > lim.maxTick) return Status::fail("midi.tick_overflow", atOffset(overLimit("absolute tick exceeds limit", tick, lim.maxTick, "ticks"), eventStart));
        if (pos >= end) return Status::fail("midi.truncated", atOffset("event missing after delta time", end));
        if (++totalEvents > lim.maxEventsTotal) return Status::fail("midi.too_many_events", atOffset("event count exceeds limit: at least " + std::to_string(totalEvents) + " events, limit " + std::to_string(lim.maxEventsTotal) + " events", eventStart));
        RawEvent e;
        e.tick = tick;
        std::uint8_t s = b[pos];
        if (s == 0xFF) {
            ++pos;
            if (pos >= end) return Status::fail("midi.truncated", atOffset("truncated meta event", end));
            e.status = 0xFF;
            e.metaType = b[pos++];
            const std::size_t lenAt = pos;
            auto len = readVlq(b, pos, end);
            if (!len) return len.error();
            const bool fits = len.value() <= end - pos;
            if (len.value() > lim.maxMetaBytes && (fits || !rescue)) return Status::fail("midi.meta_too_large", atOffset(overLimit("meta event exceeds size limit", len.value(), lim.maxMetaBytes, "bytes"), lenAt));
            if (!fits) return Status::fail("midi.truncated", atOffset("meta length exceeds track", end));
            e.data.assign(b.begin() + static_cast<std::ptrdiff_t>(pos), b.begin() + static_cast<std::ptrdiff_t>(pos + len.value()));
            pos += len.value();
            running = 0;  // meta/sysex cancel running status
            t.track.events.push_back(std::move(e));
            if (t.track.events.back().metaType == 0x2F) { t.sawEnd = true; break; }
            longGapStep = d.value() == kLongestDelta && t.track.events.back().metaType == 0x01 && t.track.events.back().data.empty();
            continue;
        }
        if (s == 0xF0 || s == 0xF7) {
            ++pos;
            e.status = s;
            const std::size_t lenAt = pos;
            auto len = readVlq(b, pos, end);
            if (!len) return len.error();
            const bool fits = len.value() <= end - pos;
            if (len.value() > lim.maxMetaBytes && (fits || !rescue)) return Status::fail("midi.sysex_too_large", atOffset(overLimit("SysEx exceeds size limit", len.value(), lim.maxMetaBytes, "bytes"), lenAt));
            if (!fits) return Status::fail("midi.truncated", atOffset("SysEx length exceeds track", end));
            e.data.assign(b.begin() + static_cast<std::ptrdiff_t>(pos), b.begin() + static_cast<std::ptrdiff_t>(pos + len.value()));
            pos += len.value();
            running = 0;
            t.track.events.push_back(std::move(e));
            continue;
        }
        if (s >= 0xF1) return Status::fail("midi.bad_status", atOffset("system common/real-time byte not allowed in SMF track", pos));
        if (s & 0x80) { running = s; ++pos; }
        else if (running == 0) return Status::fail("midi.running_status", atOffset("data byte without running status", pos));
        e.status = running;
        int n = dataBytesFor(running);
        if (pos + static_cast<std::size_t>(n) > end) return Status::fail("midi.truncated", atOffset("truncated channel event", end));
        for (int i = 0; i < n; ++i) {
            const std::size_t dataAt = pos;
            std::uint8_t db = b[pos++];
            if (db & 0x80) return Status::fail("midi.bad_data", atOffset("data byte has high bit set", dataAt));
            e.data.push_back(db);
        }
        t.track.events.push_back(std::move(e));
    }
    t.next = pos;
    return okStatus();
}
std::string bytesText(std::size_t n) { return std::to_string(n) + (n == 1 ? " byte" : " bytes"); }

// MG-4264: the first name in the track from `pos` to `end`, as far as the track can be read; the limits hold for all such tracks together.
constexpr std::size_t kMaxLeftOutNames = 256, kMaxLeftOutNameBytes = 128;
std::string trackName(const std::vector<std::uint8_t>& b, const ReadLimits& lim, std::size_t pos, std::size_t end, std::size_t& totalEvents) {
    TrackRead t;
    (void)readTrack(b, lim, pos, end, totalEvents, t);  // damage ends the reading; the events before it count
    for (const RawEvent& e : t.track.events)
        if (e.isMeta() && e.metaType == 0x03) return text::cutBetweenLetters(text::oneLine(std::string(e.data.begin(), e.data.end())), kMaxLeftOutNameBytes);
    return {};
}
}  // namespace

Result<SmfFile> readSmf(const std::vector<std::uint8_t>& b, const ReadLimits& lim) {
    using R = Result<SmfFile>;
    if (b.size() > lim.maxFileBytes) return R::fail("midi.too_large", atOffset(overLimit("file exceeds size limit", b.size(), lim.maxFileBytes, "bytes"), 0));
    if (b.size() < 14) return R::fail("midi.truncated", atOffset("file shorter than MThd header", 0));
    if (!(b[0] == 'M' && b[1] == 'T' && b[2] == 'h' && b[3] == 'd')) return R::fail("midi.bad_header", atOffset("missing MThd chunk", 0));
    std::uint32_t hlen = be32(b, 4);
    if (hlen < 6 || 8ull + hlen > b.size()) return R::fail("midi.bad_header", atOffset("invalid MThd length", 4));
    SmfFile f;
    f.format = be16(b, 8);
    std::uint16_t ntrks = be16(b, 10);
    std::uint16_t div = be16(b, 12);
    if (f.format > 2) return R::fail("midi.bad_format", atOffset("unsupported SMF format " + std::to_string(f.format), 8));
    if (f.format == 2) return R::fail("midi.unsupported_format", atOffset("SMF format 2 (sequential patterns) is not supported", 8));
    if (div & 0x8000) return R::fail("midi.smpte_division", atOffset("SMPTE time division is not supported", 12));
    if (div == 0) return R::fail("midi.bad_division", atOffset("zero ticks-per-quarter division", 12));
    if (ntrks > lim.maxTracks) return R::fail("midi.too_many_tracks", atOffset(overLimit("track count exceeds limit", ntrks, lim.maxTracks, "tracks"), 10));
    if (f.format == 0 && ntrks != 1) return R::fail("midi.bad_format", atOffset("format 0 must contain exactly one track", 10));
    f.division = div;
    std::size_t pos = 8 + hlen;
    std::size_t totalEvents = 0;
    while (f.tracks.size() < ntrks) {
        if (pos + 8 > b.size()) return R::fail("midi.truncated", atOffset("missing track chunk " + std::to_string(f.tracks.size()), pos));
        std::uint32_t clen = be32(b, pos + 4);
        bool isTrack = b[pos] == 'M' && b[pos + 1] == 'T' && b[pos + 2] == 'r' && b[pos + 3] == 'k';
        pos += 8;
        if (clen > b.size() - pos) return R::fail("midi.truncated", atOffset("chunk length exceeds file size", pos - 8));
        std::size_t end = pos + clen;
        if (!isTrack) { pos = end; continue; }  // unknown chunk: skip per SMF spec
        TrackRead t;
        if (Status st = readTrack(b, lim, pos, end, totalEvents, t); !st) return st.error();
        if (!t.sawEnd && lim.acceptMissingEot && t.next == end) f.tracksWithoutEot.push_back(static_cast<int>(f.tracks.size()));  // MG-2742
        else if (!t.sawEnd) return R::fail("midi.missing_eot", atOffset("track " + std::to_string(f.tracks.size()) + " lacks End Of Track", end));
        if (lim.refuseDataAfterEot && t.next != end)
            return R::fail("midi.data_after_eot", atOffset("data after End Of Track in track " + std::to_string(f.tracks.size()), t.next));
        f.bytesLeftOut += end - t.next;
        pos = end;
        f.tracks.push_back(std::move(t.track));
    }
    std::size_t leftOutEvents = 0;
    while (pos + 8 <= b.size()) {
        const bool isTrack = b[pos] == 'M' && b[pos + 1] == 'T' && b[pos + 2] == 'r' && b[pos + 3] == 'k';
        const std::uint32_t clen = be32(b, pos + 4);
        pos += 8;
        if (isTrack && ++f.tracksLeftOut <= kMaxLeftOutNames) {
            f.leftOut.push_back({static_cast<int>(f.tracks.size() + f.tracksLeftOut), trackName(b, lim, pos, pos + std::min<std::size_t>(clen, b.size() - pos), leftOutEvents)});
        }
        if (clen > b.size() - pos) break;
        pos += clen;
    }
    return f;
}

std::string leftOutTracksText(const SmfFile& file) {
    const std::size_t n = file.tracksLeftOut;
    if (n == 0) return {};
    std::string text = "the file has " + std::to_string(n) + (n == 1 ? " more track" : " more tracks") + " than its header names, not imported";
    const char* before = ": ";
    for (const LeftOutTrack& t : file.leftOut) {
        const std::string number = "track " + std::to_string(t.number);
        text += before + (t.name.empty() ? number : "\"" + t.name + "\" (" + number + ")");
        before = ", ";
    }
    if (n > file.leftOut.size()) text += " and " + std::to_string(n - file.leftOut.size()) + " more";
    return text;
}

// specs/1604-mg-1604-song-import-musician-create-cap-0220-part-5/data-model.md
Result<LenientSmf> readSmfLenient(const std::vector<std::uint8_t>& b, const ReadLimits& lim) {
    auto strict = readSmf(b, lim);
    const bool midiHeader = b.size() >= 14 && b[0] == 'M' && b[1] == 'T' && b[2] == 'h' && b[3] == 'd';
    // A message length over the limit can be damage: the track is read again below, and a message that is really so long is refused there.
    const bool messageLength = !strict && (strict.error().code == "midi.meta_too_large" || strict.error().code == "midi.sysex_too_large");
    if (!strict && ((isOverLimit(strict.error().code) && !messageLength) || !midiHeader)) return strict.error();
    const std::size_t named = be16(b, 10);
    const int division = be16(b, 12);
    if (be16(b, 8) > 1 || division == 0 || (division & 0x8000)) return strict.error();  // also refused by the strict reader

    LenientSmf r;
    r.file.format = be16(b, 8);
    r.file.division = division;
    const auto lost = [&r](const char* code, const std::string& message, int track, std::size_t at, std::size_t count) {
        r.losses.push_back({code, message, track, at, count});
    };
    const auto fits = [&b](std::size_t p) { return p + 8 <= b.size() && be32(b, p + 4) <= b.size() - p - 8; };
    const auto isTrack = [&b](std::size_t p) {
        return p + 8 <= b.size() && b[p] == 'M' && b[p + 1] == 'T' && b[p + 2] == 'r' && b[p + 3] == 'k';
    };
    // Another chunk begins at `p` (a track, or four letters and a length that fits), or the file ends there.
    const auto startsChunk = [&](std::size_t p) {
        if (p == b.size() || isTrack(p)) return true;
        return fits(p) && std::all_of(b.begin() + static_cast<std::ptrdiff_t>(p), b.begin() + static_cast<std::ptrdiff_t>(p + 4),
                                      [](std::uint8_t c) { return c >= 0x20 && c < 0x7F; });
    };
    const auto nextTrack = [&](std::size_t p) {
        while (p + 8 <= b.size() && !isTrack(p)) ++p;
        return p + 8 <= b.size() ? p : b.size();
    };

    std::size_t pos = 14;
    const std::size_t length = be32(b, 4);
    if (length >= 6 && length <= b.size() - 8 && startsChunk(8 + length)) pos = 8 + length;
    else if (length != 6) lost("midi.header_length_wrong", "the length of the file header is wrong", -1, 4, 1);
    std::size_t totalEvents = 0;
    while (pos < b.size()) {
        if (!isTrack(pos)) {
            if (startsChunk(pos) && startsChunk(pos + 8 + be32(b, pos + 4))) {  // a chunk of another kind: skipped, as in readSmf
                pos += 8 + be32(b, pos + 4);
                continue;
            }
            const std::size_t next = nextTrack(pos);
            lost("midi.bytes_skipped", bytesText(next - pos) + " outside of the tracks", -1, pos, next - pos);
            pos = next;
            continue;
        }
        const int track = static_cast<int>(r.file.tracks.size());
        const std::string name = "track " + std::to_string(track + 1) + ": ";
        if (r.file.tracks.size() >= lim.maxTracks)
            return Result<LenientSmf>::fail("midi.too_many_tracks", atOffset(overLimit("track count exceeds limit", track + 1, lim.maxTracks, "tracks"), pos));
        const std::size_t header = pos, start = pos + 8, following = nextTrack(start);
        const std::size_t declared = fits(pos) ? start + be32(b, pos + 4) : b.size() + 1;
        const bool leadsOn = declared <= b.size() && startsChunk(declared);
        std::size_t end = leadsOn ? declared : following;
        const std::size_t eventsBefore = totalEvents;
        TrackRead t;
        Status read = readTrack(b, lim, start, end, totalEvents, t, true);
        const bool lengthRight = (t.sawEnd && t.next == declared) || (leadsOn && following >= declared);
        if (!lengthRight && end != following) {  // the length spans another track: read again, only up to that one
            end = following;
            totalEvents = eventsBefore;
            t = {};
            read = readTrack(b, lim, start, end, totalEvents, t, true);
        }
        if (!read && isOverLimit(read.error().code)) return read.error();
        if (!lengthRight) lost("midi.chunk_length_wrong", name + "its length is wrong", track, header + 4, 1);
        pos = end;
        if (!read) {
            lost("midi.track_cut", name + bytesText(end - t.next) + " could not be read (" + read.error().message + ")", track, t.next, end - t.next);
        } else if (!t.sawEnd) {
            lost("midi.track_end_missing", name + "it has no end mark", track, end, 1);
        } else if (t.next < end) {
            if (!leadsOn || !lengthRight) pos = t.next;  // the true end of the track; what follows is looked at above
            else lost("midi.bytes_skipped", name + bytesText(end - t.next) + " after its end mark", track, t.next, end - t.next);
        }
        r.file.tracks.push_back(std::move(t.track));
    }
    const std::size_t found = r.file.tracks.size();
    if (found != named)
        lost("midi.track_count_wrong", "the header names " + std::to_string(named) + " tracks, the file has " + std::to_string(found), -1, 10,
             found > named ? found - named : named - found);
    if (found > 1 && r.file.format == 0) {
        lost("midi.format_wrong", "the header says format 0 (one track), the file has " + std::to_string(found) + " tracks", -1, 8, 1);
        r.file.format = 1;
    }
    const auto plays = [](const RawTrack& t) { return std::any_of(t.events.begin(), t.events.end(), [](const RawEvent& e) { return e.status < 0xF0; }); };
    if (!strict && std::none_of(r.file.tracks.begin(), r.file.tracks.end(), plays)) return strict.error();
    return r;
}

int eventOrderRank(const RawEvent& e, bool bankSelectFirst) {
    if (e.isMeta()) {
        if (e.metaType == 0x2F) return 9;  // end of track last
        if (e.metaType == 0x03) return 0;  // track name first
        return 1;
    }
    if (e.isSysEx()) return 2;
    // V3 (F3-05): program changes share the CC rank, so same-tick program and controller messages keep the order in
    // which they were added (compositionToSmf puts the track's initial program after its tick-0 bank select).
    if (bankSelectFirst && e.kind() == 0xC0) return 4;
    switch (e.kind()) {
        case 0xC0: return 3;  // program
        case 0xB0: return 4;  // CC
        case 0xE0: return 5;  // pitch bend
        case 0xD0: return 5;
        case 0xA0: return 5;
        case 0x80: return 6;  // note off before note on
        case 0x90: return (e.data.size() > 1 && e.data[1] == 0) ? 6 : 7;
        default: return 8;
    }
}

std::vector<std::uint8_t> writeSmf(const SmfFile& f) {
    std::vector<std::uint8_t> out;
    out.insert(out.end(), {'M', 'T', 'h', 'd'});
    put32(out, 6);
    put16(out, static_cast<std::uint16_t>(f.format));
    put16(out, static_cast<std::uint16_t>(f.tracks.size()));
    put16(out, static_cast<std::uint16_t>(f.division));
    for (const auto& tr : f.tracks) {
        std::vector<std::size_t> idx(tr.events.size());
        for (std::size_t i = 0; i < idx.size(); ++i) idx[i] = i;
        std::stable_sort(idx.begin(), idx.end(), [&](std::size_t a, std::size_t c) {
            const auto& x = tr.events[a];
            const auto& y = tr.events[c];
            if (x.tick != y.tick) return x.tick < y.tick;
            return eventOrderRank(x, f.bankSelectFirst) < eventOrderRank(y, f.bankSelectFirst);
        });
        std::vector<std::uint8_t> body;
        // MG-4869: a longer gap is written in steps, each closed by an empty text event; readTrack takes them out again.
        const auto writeGap = [&body](Tick gap) {
            for (; gap > kLongestDelta; gap -= kLongestDelta) {
                writeVlq(body, static_cast<std::uint32_t>(kLongestDelta));
                body.insert(body.end(), {0xFF, 0x01, 0x00});
            }
            writeVlq(body, static_cast<std::uint32_t>(gap));
        };
        Tick last = 0;
        bool wroteEot = false;
        Tick maxTick = 0;
        for (const auto& e : tr.events) maxTick = std::max(maxTick, e.tick);
        for (std::size_t i : idx) {
            const auto& e = tr.events[i];
            if (e.isMeta() && e.metaType == 0x2F) continue;  // re-emitted at the end
            writeGap(e.tick - last);
            last = e.tick;
            body.push_back(e.status);
            if (e.isMeta()) {
                body.push_back(e.metaType);
                writeVlq(body, static_cast<std::uint32_t>(e.data.size()));
            } else if (e.isSysEx()) {
                writeVlq(body, static_cast<std::uint32_t>(e.data.size()));
            }
            body.insert(body.end(), e.data.begin(), e.data.end());
        }
        if (!wroteEot) {
            writeGap(std::max<Tick>(0, maxTick - last));
            body.insert(body.end(), {0xFF, 0x2F, 0x00});
        }
        out.insert(out.end(), {'M', 'T', 'r', 'k'});
        put32(out, static_cast<std::uint32_t>(body.size()));
        out.insert(out.end(), body.begin(), body.end());
    }
    return out;
}

// ---------------- score conversion ----------------
namespace {
RawEvent meta(Tick t, std::uint8_t type, std::vector<std::uint8_t> data) {
    RawEvent e;
    e.tick = t; e.status = 0xFF; e.metaType = type; e.data = std::move(data);
    return e;
}
RawEvent chan(Tick t, int kind, int ch, std::vector<std::uint8_t> data) {
    RawEvent e;
    e.tick = t; e.status = static_cast<std::uint8_t>(kind | (ch & 0x0F)); e.data = std::move(data);
    return e;
}
std::vector<std::uint8_t> textBytes(const std::string& s) { return {s.begin(), s.end()}; }

// Major-key sharps/flats per tonic pitch class (flats preferred for F, Bb, Eb, Ab, Db).
int majorSf(int pc) {
    static const int sf[12] = {0, -5, 2, -3, 4, -1, 6, 1, -4, 3, -2, 5};
    return sf[((pc % 12) + 12) % 12];
}
bool isMinorScale(const std::string& s) { return s == "minor" || s == "aeolian" || s == "harmonic_minor" || s == "melodic_minor"; }
bool isExactScale(const std::string& s) { return s == "major" || s == "ionian" || s == "minor" || s == "aeolian"; }

struct WrittenKey { int sf = 0; bool minor = false; };
// Versions 1 and 2: the tonic's major signature, or the tonic's minor signature for the minor scales.
WrittenKey legacyKeySignature(const KeySignature& k) {
    const bool minor = isMinorScale(k.scale);
    return {minor ? majorSf(k.tonic + 3) : majorSf(k.tonic), minor};
}
// Version 3 (F3-03): a church mode is written with its parent major scale's signature (semitones from the parent
// major tonic up to the mode tonic: dorian 2, phrygian 4, lydian 5, mixolydian 7, locrian 11), with the minor flag for
// the minor-type modes (the signature then names the relative minor of the parent scale). Other scales as version 2.
WrittenKey v3KeySignature(const KeySignature& k) {
    int offset = -1;
    bool minor = false;
    if (k.scale == "dorian") { offset = 2; minor = true; }
    else if (k.scale == "phrygian") { offset = 4; minor = true; }
    else if (k.scale == "lydian") offset = 5;
    else if (k.scale == "mixolydian") offset = 7;
    else if (k.scale == "locrian") { offset = 11; minor = true; }
    if (offset < 0) {
        // MG-4194: any other scale gets the signature of the major or minor key with its root and its third: a minor third
        // (3 semitones) without a major third (4) gives the root's minor signature (A minor_pentatonic, A blues: no sharps
        // or flats), everything else the root's major signature (no third or both thirds included).
        if (theory::minorThirdOnly(k.scale)) return {majorSf(k.tonic + 3), true};  // the shared rule (theory.h)
        return {majorSf(k.tonic), false};
    }
    return {majorSf(k.tonic - offset), minor};
}
// The version 3 signature written before MG-4194 (every scale that is not a church mode as in version 2). Reader only: a
// file written then keeps three sharps beside "mg:key A minor_pentatonic", and its exact key must still be read back.
WrittenKey v3KeySignatureBefore4194(const KeySignature& k) {
    if (k.scale == "dorian" || k.scale == "phrygian" || k.scale == "lydian" || k.scale == "mixolydian" || k.scale == "locrian")
        return v3KeySignature(k);
    return legacyKeySignature(k);
}
const std::string kKeyTextPrefix = "mg:key ";
std::string keyText(const KeySignature& k) { return kKeyTextPrefix + theory::spellPitchClass(k.tonic, theory::keyPrefersFlats(k.tonic, k.scale)) + " " + k.scale; }
// Parses "mg:key <tonic> <scale>" (V3 text event); nullopt for any other text.
std::optional<KeySignature> parseKeyText(const std::vector<std::uint8_t>& data) {
    const std::string s(data.begin(), data.end());
    if (s.rfind(kKeyTextPrefix, 0) != 0) return std::nullopt;
    const std::string rest = s.substr(kKeyTextPrefix.size());
    const auto sp = rest.find(' ');
    if (sp == std::string::npos) return std::nullopt;
    auto pc = theory::pitchClassFromName(rest.substr(0, sp));
    const std::string scale = rest.substr(sp + 1);
    if (!pc || !theory::findScale(scale)) return std::nullopt;
    return KeySignature{pc.value(), scale};
}
// The key a key signature names: sharps/flats `sf` (-7..7) and the minor flag.
KeySignature signatureKey(int sf, bool minor) {
    const int majorPc = ((sf * 7) % 12 + 12) % 12;
    return {minor ? (majorPc + 9) % 12 : majorPc, minor ? "minor" : "major"};
}
std::string keyLabel(const KeySignature& k) { return theory::spellPitchClass(k.tonic, theory::keyPrefersFlats(k.tonic, k.scale)) + " " + k.scale; }
bool isKeyText(const RawEvent& e) {
    return e.isMeta() && e.metaType == 0x01 && e.data.size() >= kKeyTextPrefix.size() &&
           std::equal(kKeyTextPrefix.begin(), kKeyTextPrefix.end(), e.data.begin());
}
}  // namespace

namespace {
// Version 2 overlap rule (see smf.h); notes must be sorted by (start, pitch, id).
// Every rewrite is appended to `report` when given (research mismatch item 10: the rewrite is never silent).
void resolveSameKeyOverlaps(std::vector<Note>& notes, int track, const std::string& trackName, SmfExportReport* report) {
    std::map<int, std::size_t> last;
    for (std::size_t i = 0; i < notes.size(); ++i) {
        Note& n = notes[i];
        auto it = last.find(n.pitch);
        if (it != last.end()) {
            Note& p = notes[it->second];
            if (n.start < p.end()) {
                SmfOverlapRewrite rw;
                rw.track = track; rw.trackName = trackName; rw.pitch = n.pitch;
                rw.earlierId = p.id; rw.laterId = n.id;
                rw.earlierStart = p.start; rw.earlierEnd = p.end(); rw.laterStart = n.start;
                const Tick pe = std::max<Tick>(p.start + 1, std::min<Tick>(p.end(), n.start - 1));
                p.duration = pe - p.start;
                if (n.start <= pe) {
                    const Tick e = n.end();
                    n.start = pe + 1;
                    n.duration = std::max<Tick>(1, e - n.start);
                }
                rw.earlierNewEnd = p.end(); rw.laterNewStart = n.start;
                if (report) report->rewrites.push_back(std::move(rw));
            }
        }
        last[n.pitch] = i;
    }
}
}  // namespace

std::vector<std::string> SmfExportReport::describe() const {
    std::vector<std::string> out;
    out.reserve(rewrites.size());
    for (const auto& r : rewrites) {
        std::string s = "track " + std::to_string(r.track + 1) + " '" + r.trackName + "' key " + std::to_string(r.pitch) + ": note " +
                        std::to_string(r.earlierId) + " at tick " + std::to_string(r.earlierStart) + " ends at tick " + std::to_string(r.earlierNewEnd) +
                        " instead of " + std::to_string(r.earlierEnd) + " before note " + std::to_string(r.laterId);
        if (r.laterNewStart != r.laterStart)
            s += ", which restarts at tick " + std::to_string(r.laterNewStart) + " instead of " + std::to_string(r.laterStart);
        else
            s += " at tick " + std::to_string(r.laterStart);
        out.push_back(std::move(s));
    }
    for (const auto& g : tuningGaps) {  // MG-1424
        out.push_back(g.track < 0 ? "the song's tuning cannot be read, so the file has the ordinary tuning"
                                  : g.keyTuned == 0
                                      ? "track " + std::to_string(g.track + 1) + " '" + g.trackName + "': " + std::to_string(g.notes) +
                                            " notes could not be tuned, because the file's 15 melodic channels are used"
                                      : "track " + std::to_string(g.track + 1) + " '" + g.trackName + "': " + std::to_string(g.notes) +
                                            " notes found no free channel for their bend, because the file's 15 melodic channels are used; " +
                                            std::to_string(g.keyTuned) + " tuned by key" +
                                            (g.notKept > 0 ? ", " + std::to_string(g.notKept) + " could not be tuned" : std::string()));
    }
    return out;
}

std::vector<std::string> SmfExportReport::limitLines() const {  // MG-4193
    constexpr std::size_t kMaxLines = 100;
    std::vector<std::string> out;
    for (std::size_t i = 0; i < limited.size() && i < kMaxLines; ++i) {
        const auto& l = limited[i];
        std::string s = "track " + std::to_string(l.track + 1) + " '" + l.trackName + "': ";
        if (l.noteId != 0) s += "note " + std::to_string(l.noteId) + " " + (l.number >= 0 ? "key " + std::to_string(l.number) + " " : std::string());
        s += l.kind + " ";
        if (l.noteId == 0 && l.number >= 0) s += std::to_string(l.number) + " ";
        s += std::to_string(l.value) + " at tick " + std::to_string(l.tick) + " (" + l.position + ") written as " + std::to_string(l.written);
        out.push_back(std::move(s));
    }
    if (limited.size() > kMaxLines) out.push_back(std::to_string(limited.size() - kMaxLines) + " more values limited");
    return out;
}

std::vector<std::string> SmfExportReport::lyricLines() const {  // MG-4123
    constexpr std::size_t kMaxNamed = 50;
    std::vector<std::string> out;
    for (std::size_t i = 0; i < lyricsLeftOut.size();) {
        std::size_t end = i;
        while (end < lyricsLeftOut.size() && lyricsLeftOut[end].track == lyricsLeftOut[i].track) ++end;
        const std::size_t count = end - i;
        std::string s = "track " + std::to_string(lyricsLeftOut[i].track + 1) + " '" + lyricsLeftOut[i].trackName + "': " + std::to_string(count) +
                        (count == 1 ? " fitted syllable left out, no note starts at its place any more: "
                                    : " fitted syllables left out, no note starts at their place any more: ");
        for (std::size_t k = i; k < end && k < i + kMaxNamed; ++k)
            s += (k > i ? ", " : "") + lyricsLeftOut[k].text + " (bar " + std::to_string(lyricsLeftOut[k].bar) + ")";
        if (count > kMaxNamed) s += " and " + std::to_string(count - kMaxNamed) + " more";
        out.push_back(std::move(s));
        i = end;
    }
    return out;
}

SmfExportVersion smfExportVersionFromInt(int v) {
    return v == 1 ? SmfExportVersion::V1 : (v == 2 ? SmfExportVersion::V2 : SmfExportVersion::V3);
}

void namePartFile(SmfFile& f) {
    if (f.tracks.size() < 2) return;
    const RawEvent* part = nullptr;
    for (const auto& e : f.tracks[1].events)
        if (e.isMeta() && e.metaType == 0x03) { part = &e; break; }
    if (!part || part->data.empty()) return;
    for (auto& e : f.tracks[0].events)
        if (e.isMeta() && e.metaType == 0x03) { e.data = part->data; return; }
    f.tracks[0].events.insert(f.tracks[0].events.begin(), meta(0, 0x03, part->data));
}

namespace {
struct TrackNote { Tick start = 0, end = 0; int velocity = 0; std::size_t track = 0; };

// The notes of one track by channel and key; the first note that starts is the first that ends.
void collectNotes(const RawTrack& t, std::size_t track, std::map<std::pair<int, int>, std::vector<TrackNote>>& all) {
    std::vector<const RawEvent*> events;
    for (const auto& e : t.events)
        if (!e.isMeta() && !e.isSysEx() && e.data.size() > 1 && (e.kind() == 0x90 || e.kind() == 0x80)) events.push_back(&e);
    std::stable_sort(events.begin(), events.end(), [](const RawEvent* a, const RawEvent* b) {
        return a->tick != b->tick ? a->tick < b->tick : eventOrderRank(*a) < eventOrderRank(*b);
    });
    std::map<std::pair<int, int>, std::vector<TrackNote>> open;
    for (const RawEvent* e : events) {
        const std::pair key{e->channel(), static_cast<int>(e->data[0])};
        if (e->kind() == 0x90 && e->data[1] > 0) {
            open[key].push_back({e->tick, e->tick, e->data[1], track});
        } else if (auto& waiting = open[key]; !waiting.empty()) {
            waiting.front().end = e->tick;
            all[key].push_back(waiting.front());
            waiting.erase(waiting.begin());
        }
    }
}

std::string trackName(const RawTrack& t, std::size_t index) {
    for (const auto& e : t.events)
        if (e.isMeta() && e.metaType == 0x03 && !e.data.empty()) return "'" + std::string(e.data.begin(), e.data.end()) + "'";
    return std::to_string(index);
}
}  // namespace

Result<SmfFile> joinTracks(const SmfFile& f, const TimeMap& map) {
    using R = Result<SmfFile>;
    std::map<std::pair<int, int>, std::vector<TrackNote>> notes;
    for (std::size_t i = 0; i < f.tracks.size(); ++i) collectNotes(f.tracks[i], i, notes);
    for (auto& [key, list] : notes) {
        std::stable_sort(list.begin(), list.end(), [](const TrackNote& a, const TrackNote& b) { return a.start < b.start; });
        for (std::size_t i = 0; i < list.size(); ++i)
            for (std::size_t j = i + 1; j < list.size() && list[j].start < list[i].end; ++j) {
                const TrackNote &a = list[i], &b = list[j];
                const bool swapped = b.start == a.start ? a.end != b.end && a.velocity != b.velocity : b.end < a.end;
                if (a.track == b.track || !swapped) continue;
                return R::fail("midi.format0_overlap", "one track cannot carry the notes of tracks " + trackName(f.tracks[a.track], a.track) + " and " +
                                                           trackName(f.tracks[b.track], b.track) + ": both play key " + std::to_string(key.second) + " on channel " +
                                                           std::to_string(key.first + 1) + " in bar " + std::to_string(map.tickToBar(b.start).bar + 1) +
                                                           "; give one of them another channel");
            }
    }
    SmfFile out = f;
    out.format = 0;
    out.tracks.resize(std::min<std::size_t>(out.tracks.size(), 1));
    if (out.tracks.empty()) out.tracks.emplace_back();
    auto& events = out.tracks.front().events;
    Tick end = 0;
    for (const auto& t : f.tracks)
        for (const auto& e : t.events) end = std::max(end, e.tick);
    std::erase_if(events, [](const RawEvent& e) { return e.isMeta() && e.metaType == 0x2F; });
    for (std::size_t i = 1; i < f.tracks.size(); ++i)
        for (const auto& e : f.tracks[i].events)
            if (!e.isMeta() || (e.metaType != 0x2F && e.metaType != 0x03)) events.push_back(e);
    events.push_back(meta(end, 0x2F, {}));
    return out;
}

void appendKeySignature(RawTrack& track, Tick tick, const KeySignature& key, SmfExportVersion version, SmfExportReport* report, int bar) {
    const bool v3 = static_cast<int>(version) >= static_cast<int>(SmfExportVersion::V3);
    const WrittenKey w = v3 ? v3KeySignature(key) : legacyKeySignature(key);
    const bool exact = isExactScale(key.scale);
    if (report && !exact) report->keyApprox.push_back({tick, bar, key, w.minor, w.sf, v3});
    track.events.push_back(meta(tick, 0x59, {static_cast<std::uint8_t>(static_cast<std::int8_t>(w.sf)), static_cast<std::uint8_t>(w.minor ? 1 : 0)}));
    if (v3 && !exact) track.events.push_back(meta(tick, 0x01, textBytes(keyText(key))));
}

SmfFile compositionToSmf(const Composition& c, SmfExportVersion version, SmfExportReport* report) {
    SmfFile f;
    f.format = 1;
    f.division = c.timeMap.ppq();
    const bool v3 = static_cast<int>(version) >= static_cast<int>(SmfExportVersion::V3);
    f.bankSelectFirst = v3;  // F3-05
    Tick end = c.endTick();
    RawTrack conductor;
    conductor.events.push_back(meta(0, 0x03, textBytes(c.title)));
    for (const auto& m : c.timeMap.meters()) {
        int dd = 0;
        for (int d = m.denominator; d > 1; d >>= 1) ++dd;
        conductor.events.push_back(meta(c.timeMap.barToTick(m.bar), 0x58,
                                        {static_cast<std::uint8_t>(m.numerator), static_cast<std::uint8_t>(dd), 24, 8}));
    }
    for (const auto& t : c.timeMap.tempos()) {
        // OPP-14 (V3): an undeclared default tempo is not written; readers assume 120 qpm without a tempo event.
        if (v3 && !c.tempoDeclared && t.tick == 0 && t.microsPerQuarter == 500000u) continue;
        std::uint32_t us = t.microsPerQuarter;
        conductor.events.push_back(meta(t.tick, 0x51, {static_cast<std::uint8_t>(us >> 16), static_cast<std::uint8_t>(us >> 8), static_cast<std::uint8_t>(us)}));
    }
    // OPP-14 (V3): an undeclared default key (C major) is not written; readers assume C major without a key event.
    if (!(v3 && !c.keyDeclared && c.key == KeySignature{})) appendKeySignature(conductor, 0, c.key, version, report);
    for (const auto& kc : c.keyChanges) appendKeySignature(conductor, c.timeMap.barToTick(kc.bar), kc.key, version, report, kc.bar);
    for (const auto& s : c.sections) conductor.events.push_back(meta(c.timeMap.barToTick(s.startBar), 0x06, textBytes(s.label)));
    conductor.events.push_back(meta(end, 0x2F, {}));
    f.tracks.push_back(std::move(conductor));

    for (std::size_t ti = 0; ti < c.tracks.size(); ++ti) {
        const Track& t = c.tracks[ti];
        RawTrack tr;
        int ch = t.channel & 0x0F;
        // MG-4193: a value outside its range is limited to the range and recorded; never cut to seven bits. The written
        // events are the same with or without a report; a value inside its range is written as it is.
        auto fit = [&](int value, int lo, int hi, const char* kind, int number, StableId noteId, Tick tick) {
            const int written = std::clamp(value, lo, hi);
            if (written != value && report) {
                SmfValueLimit l;
                l.track = static_cast<int>(ti);
                l.trackName = t.name.empty() ? roleName(t.role) : t.name;
                l.kind = kind;
                l.number = number;
                l.noteId = noteId;
                l.tick = tick;
                l.position = tick >= 0 ? formatPosition(c.timeMap.positionAt(tick)) : "before the start";
                l.value = value;
                l.written = written;
                report->limited.push_back(std::move(l));
            }
            return written;
        };
        auto byte = [&](int value, const char* kind, int number, Tick tick) {
            return static_cast<std::uint8_t>(fit(value, 0, 127, kind, number, 0, tick));
        };
        tr.events.push_back(meta(0, 0x03, textBytes(t.name.empty() ? roleName(t.role) : t.name)));
        // MG-4123: the part's fitted words, one lyric event per set syllable at its first note; none without an entry.
        // A syllable whose note has moved is left out and named in the report.
        if (auto lyric = lyricEntryOf(c, t.id)) {
            std::vector<std::pair<Tick, std::string>> leftOut;
            appendLyricEvents(t, *lyric, tr, &leftOut);
            if (report)
                for (auto& [tick, text] : leftOut) {
                    std::replace_if(text.begin(), text.end(), [](char x) { return static_cast<unsigned char>(x) < 0x20; }, ' ');
                    report->lyricsLeftOut.push_back(
                        {static_cast<int>(ti), t.name.empty() ? roleName(t.role) : t.name, tick, c.timeMap.tickToBar(tick).bar + 1, std::move(text)});
                }
        }
        bool initialProgram = (ch != kPercussionChannel || t.program != 0) && !hasOnlyPreviewSound(c, t);  // MG-3552
        std::vector<ControlEvent> controls = t.controls;
        std::size_t programAfter = 0;  // number of leading controls written before the initial program
        if (v3) {
            // V3 (F3-05): at tick 0 the bank select controls (CC0, then CC32) come first, then the program, then the other
            // controls (each group in score order). A tick-0 program change stored in the controls (projects imported
            // before this fix) is the track's program, so the track program is not written in front of it.
            auto zeroEnd = std::find_if(controls.begin(), controls.end(), [](const ControlEvent& ce) { return ce.tick != 0; });
            auto bankEnd = std::stable_partition(controls.begin(), zeroEnd, [](const ControlEvent& ce) {
                return ce.type == ControlType::ControlChange && (ce.a == 0 || ce.a == 32);
            });
            // MG-3921: inside the bank group the MSB (CC0) comes before the LSB (CC32), as General MIDI 2 asks; a stored
            // LSB-first pair was written LSB first and some synthesizers then ignored the LSB.
            std::stable_partition(controls.begin(), bankEnd, [](const ControlEvent& ce) { return ce.a == 0; });
            auto pcEnd = std::stable_partition(bankEnd, zeroEnd, [](const ControlEvent& ce) { return ce.type == ControlType::ProgramChange; });
            if (pcEnd != bankEnd) initialProgram = false;
            programAfter = static_cast<std::size_t>(bankEnd - controls.begin());
        }
        auto addInitialProgram = [&] { tr.events.push_back(chan(0, 0xC0, ch, {byte(t.program, "program", -1, 0)})); };  // MG-4193
        if (initialProgram && programAfter == 0) addInitialProgram();
        for (std::size_t ci = 0; ci < controls.size(); ++ci) {
            const auto& ce = controls[ci];
            switch (ce.type) {
                case ControlType::ProgramChange: tr.events.push_back(chan(ce.tick, 0xC0, ch, {byte(ce.a, "program", -1, ce.tick)})); break;
                case ControlType::ControlChange: {
                    const std::uint8_t number = byte(ce.a, "controller number", -1, ce.tick);
                    tr.events.push_back(chan(ce.tick, 0xB0, ch, {number, byte(ce.b, "controller", number, ce.tick)}));
                    break;
                }
                case ControlType::PitchBend: {
                    const int v = fit(ce.b, -8192, 8191, "pitch bend", -1, 0, ce.tick) + 8192;
                    tr.events.push_back(chan(ce.tick, 0xE0, ch, {static_cast<std::uint8_t>(v & 0x7F), static_cast<std::uint8_t>((v >> 7) & 0x7F)}));
                    break;
                }
                case ControlType::ChannelPressure: tr.events.push_back(chan(ce.tick, 0xD0, ch, {byte(ce.b, "channel pressure", -1, ce.tick)})); break;
                case ControlType::PolyPressure: {
                    const std::uint8_t key = byte(ce.a, "poly pressure key", -1, ce.tick);
                    tr.events.push_back(chan(ce.tick, 0xA0, ch, {key, byte(ce.b, "poly pressure", key, ce.tick)}));
                    break;
                }
            }
            if (initialProgram && programAfter == ci + 1) addInitialProgram();
        }
        std::vector<Note> notes = t.notes;
        // MG-4193: the last guard for a key outside 0..127 in a song built in memory (the known ways in check the range):
        // limited before the same-key check and named, never another note by a seven-bit cut.
        for (auto& n : notes) n.pitch = fit(n.pitch, 0, 127, "key", -1, n.id, n.start);
        std::stable_sort(notes.begin(), notes.end(), [](const Note& a, const Note& b) {
            return a.start != b.start ? a.start < b.start : (a.pitch != b.pitch ? a.pitch < b.pitch : a.id < b.id);
        });
        if (version != SmfExportVersion::V1)
            resolveSameKeyOverlaps(notes, static_cast<int>(ti), t.name.empty() ? roleName(t.role) : t.name, report);
        Tick trackEnd = 0;
        for (const auto& n : notes) {
            const int velocity = fit(n.velocity, 1, 127, "velocity", n.pitch, n.id, n.start);  // MG-4193
            tr.events.push_back(chan(n.start, 0x90, ch, {static_cast<std::uint8_t>(n.pitch), static_cast<std::uint8_t>(velocity)}));
            // MG-3556: 0 = not set, written as 64. MG-4193: above 127 limited to 127, below 0 written as 64 (not set), both named.
            const int release = n.releaseVelocity == 0 ? 64
                                : n.releaseVelocity < 0 ? fit(n.releaseVelocity, 64, 64, "release velocity", n.pitch, n.id, n.end())
                                                        : fit(n.releaseVelocity, 1, 127, "release velocity", n.pitch, n.id, n.end());
            tr.events.push_back(chan(n.end(), 0x80, ch, {static_cast<std::uint8_t>(n.pitch), static_cast<std::uint8_t>(release)}));
            trackEnd = std::max(trackEnd, n.end());
        }
        tr.events.push_back(meta(std::max(trackEnd, end), 0x2F, {}));
        f.tracks.push_back(std::move(tr));
    }
    applyTuning(f, c, report);  // MG-1424: nothing without a tuning
    return f;
}

namespace {
// MG-1532: the text of an AI mark (exporter::AiProvenanceMark::text()), or nothing.
std::optional<std::string> aiMarkText(const RawEvent& e) {
    if (!e.isMeta() || e.metaType != 0x01) return std::nullopt;
    std::string text(e.data.begin(), e.data.end());
    if (text.rfind("MidiGenesis AI provenance:", 0) != 0) return std::nullopt;
    return text;
}

TrackRole inferRole(int channel, int program) {
    if (channel == kPercussionChannel) return TrackRole::Drums;
    if (program < 8) return TrackRole::Piano;
    if (program < 24) return TrackRole::Chords;
    if (program < 32) return TrackRole::Guitar;
    if (program < 40) return TrackRole::Bass;
    if (program < 52) return TrackRole::Strings;
    if (program < 56) return TrackRole::Pad;
    if (program < 64) return TrackRole::Brass;
    if (program < 80) return TrackRole::Winds;
    if (program < 88) return TrackRole::Lead;
    if (program < 96) return TrackRole::Pad;
    return TrackRole::Other;
}

// MG-4724 (program_v2 only): every program change of the file per (port, channel byte), channel 10 left out, in merged
// order (tick, then file track, then event). The port of a file track is its first port meta event with one data byte,
// else 0 (MG-3591); a set-up track without one sets nothing for tracks on port 1.
struct SharedProgram {
    Tick tick;
    std::size_t track;
    std::size_t event;
    int program;
};
using SharedPrograms = std::map<std::pair<int, int>, std::vector<SharedProgram>>;
int filePort(const RawTrack& t) {
    for (const auto& e : t.events)
        if (e.isMeta() && e.metaType == 0x21 && e.data.size() == 1) return e.data[0];
    return 0;
}
SharedPrograms sharedPrograms(const SmfFile& smf) {
    SharedPrograms out;
    for (std::size_t ti = 0; ti < smf.tracks.size(); ++ti) {
        const int port = filePort(smf.tracks[ti]);
        const auto& events = smf.tracks[ti].events;
        for (std::size_t ei = 0; ei < events.size(); ++ei) {
            const auto& e = events[ei];
            if (e.isMeta() || e.isSysEx() || e.kind() != 0xC0 || e.data.empty() || e.channel() == kPercussionChannel) continue;
            out[{port, e.channel()}].push_back({e.tick, ti, ei, e.data[0]});
        }
    }
    for (auto& [key, list] : out)
        std::sort(list.begin(), list.end(), [](const SharedProgram& a, const SharedProgram& b) {
            return std::tie(a.tick, a.track, a.event) < std::tie(b.tick, b.track, b.event);
        });
    return out;
}
// The last program change on (port, channel) at or before `tick` in merged order, so the later one wins at equal ticks.
std::optional<int> sharedProgramAt(const SharedPrograms& all, int port, int channel, Tick tick) {
    const auto it = all.find({port, channel});
    if (it == all.end()) return std::nullopt;
    const auto& list = it->second;
    const auto after = std::upper_bound(list.begin(), list.end(), tick, [](Tick t, const SharedProgram& p) { return t < p.tick; });
    if (after == list.begin()) return std::nullopt;
    return std::prev(after)->program;
}
}  // namespace

std::string roleReadingName(RoleReading r) {
    if (r == RoleReading::ProgramV2) return "program_v2";
    return r == RoleReading::NamesV2 ? "names_v2" : "program_v1";
}

std::optional<RoleReading> parseRoleReading(const std::string& name) {
    if (name == "program_v1") return RoleReading::ProgramV1;
    if (name == "program_v2") return RoleReading::ProgramV2;
    return std::nullopt;
}

std::optional<TrackRole> roleNamedByTrackName(const std::string& name) {
    std::size_t b = 0, e = name.size();
    while (b < e && (name[b] == ' ' || name[b] == '\t')) ++b;
    while (e > b && (name[e - 1] == ' ' || name[e - 1] == '\t')) --e;
    std::string s = name.substr(b, e - b);
    for (char& ch : s)
        if (ch >= 'A' && ch <= 'Z') ch = static_cast<char>(ch - 'A' + 'a');
    if (auto r = roleFromName(s); r.ok()) return r.value();
    std::size_t digits = 0;  // a role name, one separator, 1 to 3 digits
    while (digits < s.size() && digits < 4 && s[s.size() - 1 - digits] >= '0' && s[s.size() - 1 - digits] <= '9') ++digits;
    if (digits == 0 || digits > 3 || s.size() < digits + 2) return std::nullopt;
    const char sep = s[s.size() - 1 - digits];
    if (sep != ' ' && sep != '_' && sep != '-') return std::nullopt;
    if (auto r = roleFromName(s.substr(0, s.size() - 1 - digits)); r.ok()) return r.value();
    return std::nullopt;
}

Result<Composition> smfToComposition(const SmfFile& smf, ImportReport& rep) { return smfToComposition(smf, rep, ImportOptions{}); }

Result<Composition> smfToComposition(const SmfFile& smf, ImportReport& rep, const ImportOptions& options) {
    Composition c;
    try {
        c.timeMap = TimeMap(smf.division);
    } catch (const std::exception& e) {
        return Result<Composition>::fail("midi.bad_division", e.what());
    }
    // Pass 1: global meta from all tracks (format 0 puts everything in one track).
    struct PendingMeter { Tick tick; int num; int den; };
    std::vector<PendingMeter> meters;
    std::vector<TempoChange> tempos;
    // OPP-14: the key and tempo count as declared only when the file has the event at tick 0.
    c.keyDeclared = false;
    c.tempoDeclared = false;
    // MG-830 (R6-254, RP-178 F3-02): key signatures and V3 "mg:key" texts of every track; F3-01: markers of every track.
    struct PendingKey { Tick tick; int track; KeySignature key; };
    struct PendingKeyText { Tick tick; int track; std::optional<KeySignature> key; bool used = false; };
    struct PendingMarker { Tick tick; int track; std::string text; };
    std::vector<PendingKey> keys;
    std::vector<PendingKeyText> keyTexts;
    std::vector<PendingMarker> markers;
    Tick fileEnd = 0;
    for (std::size_t ti = 0; ti < smf.tracks.size(); ++ti) {
        const int track = static_cast<int>(ti);
        for (const auto& e : smf.tracks[ti].events) {
            fileEnd = std::max(fileEnd, e.tick);
            if (!e.isMeta()) continue;
            if (e.metaType == 0x51 && e.data.size() == 3) {
                std::uint32_t us = (std::uint32_t(e.data[0]) << 16) | (std::uint32_t(e.data[1]) << 8) | e.data[2];
                if (us == 0) { rep.warnings.push_back({"import.bad_tempo", "zero tempo ignored", track, e.tick}); continue; }
                if (us < 60000000u / kPlausibleMaxBpm || us > 60000000u / kPlausibleMinBpm) {  // MG-879
                    char bpm[32];
                    std::snprintf(bpm, sizeof bpm, "%.6g", 60000000.0 / us);
                    rep.warnings.push_back({"import.tempo_out_of_range",
                                            "tempo outside " + std::to_string(kPlausibleMinBpm) + ".." + std::to_string(kPlausibleMaxBpm) +
                                                " BPM kept as written",
                                            track, e.tick, std::to_string(us) + " us/quarter (" + bpm + " BPM)"});
                }
                tempos.push_back({e.tick, us});
                if (e.tick == 0) c.tempoDeclared = true;
            } else if (e.metaType == 0x58 && e.data.size() >= 2) {
                // MG-879: the values the reader replaces are reported with what was used instead.
                if (e.data[0] == 0)
                    rep.warnings.push_back({"import.meter_zero_numerator", "time signature numerator 0 imported as 1", track, e.tick,
                                            "0/2^" + std::to_string(e.data[1])});
                if (e.data[1] > kPlausibleMaxDenominatorExponent)
                    rep.warnings.push_back({"import.meter_denominator_out_of_range",
                                            "time signature denominator exponent above 6 imported as 64", track, e.tick,
                                            "2^" + std::to_string(e.data[1])});
                int den = 1 << std::min<int>(e.data[1], 6);
                meters.push_back({e.tick, std::max<int>(1, e.data[0]), den});
            } else if (e.metaType == 0x59) {
                const int sf = e.data.size() == 2 ? static_cast<std::int8_t>(e.data[0]) : 99;
                if (e.data.size() != 2 || sf < -7 || sf > 7 || e.data[1] > 1) {
                    ++rep.droppedMeta;
                    rep.warnings.push_back({"import.key_unsupported", "key signature with invalid data ignored", track, e.tick});
                    continue;
                }
                keys.push_back({e.tick, track, signatureKey(sf, e.data[1] == 1)});
            } else if (isKeyText(e)) {
                keyTexts.push_back({e.tick, track, parseKeyText(e.data)});
            } else if (e.metaType == 0x06) {
                markers.push_back({e.tick, track, std::string(e.data.begin(), e.data.end())});
            } else if (e.metaType == 0x03 && ti == 0 && smf.format == 1) {
                c.title = std::string(e.data.begin(), e.data.end());
            }
        }
    }
    c.timeMap.setTempos(tempos);
    std::stable_sort(meters.begin(), meters.end(), [](const PendingMeter& a, const PendingMeter& b) { return a.tick < b.tick; });
    for (const auto& m : meters) {
        auto pos = c.timeMap.tickToBar(m.tick);
        if (pos.tickInBar != 0) {
            rep.warnings.push_back({"import.meter_misaligned", "time signature not on bar boundary; moved to next bar", -1, m.tick});
            pos.bar = std::min(pos.bar + 1, kLastBar);
        }
        try {
            c.timeMap.setMeter(pos.bar, m.num, m.den);
        } catch (const std::exception& ex) {
            rep.warnings.push_back({"import.bad_meter", ex.what(), -1, m.tick});
        }
    }
    // MG-4163: a tempo change off a bar line is kept at its tick; a note says where (nothing was lost).
    for (const auto& t : tempos) {
        if (t.tick <= 0 || c.timeMap.tickToBar(t.tick).tickInBar == 0) continue;
        const MusicalPosition at = c.timeMap.positionAt(t.tick);
        char bpm[32];
        std::snprintf(bpm, sizeof bpm, "%.6g", 60000000.0 / t.microsPerQuarter);
        rep.warnings.push_back({kTempoInsideBar, std::string("tempo change to ") + bpm + " BPM at bar " + std::to_string(at.bar + 1) + " beat " +
                                                     std::to_string(at.beat + 1) + " (tick " + std::to_string(t.tick) + ") is inside a bar; it is kept at its tick",
                                -1, t.tick});
    }
    // The bar that starts at or after `tick` (a tick inside a bar moves to the next bar line).
    auto barAtOrAfter = [&](Tick tick, bool& misaligned) {
        const auto pos = c.timeMap.tickToBar(tick);
        misaligned = pos.tickInBar != 0;
        return std::min(pos.bar + (misaligned ? 1 : 0), kLastBar);
    };
    // F3-03 / MG-830: the exact key of a V3 "mg:key" text replaces the signature it agrees with on its track and tick.
    // MG-3550: the texts wait in one queue per tick, track and written signature. A signature takes texts until one names another
    // scale than the signature itself; no further text can agree with it then.
    using Place = std::tuple<Tick, int, int, std::string>;  // tick, track, tonic and scale of the written signature
    std::map<Place, std::deque<PendingKeyText*>> textsAt;
    // MG-4194: a text also waits under the signature written before MG-4194 when that differs, so older files read back;
    // a text taken from one queue is skipped in the other.
    for (auto& kt : keyTexts)
        if (kt.key) {
            const WrittenKey now = v3KeySignature(*kt.key), before = v3KeySignatureBefore4194(*kt.key);
            std::vector<WrittenKey> signatures{now};
            if (before.sf != now.sf || before.minor != now.minor) signatures.push_back(before);
            for (const WrittenKey& w : signatures) {
                const KeySignature written = signatureKey(w.sf, w.minor);
                textsAt[{kt.tick, kt.track, written.tonic, written.scale}].push_back(&kt);
            }
        }
    for (auto& k : keys) {
        const KeySignature written = k.key;
        const auto waiting = textsAt.find({k.tick, k.track, written.tonic, written.scale});
        if (waiting == textsAt.end()) continue;
        auto& queue = waiting->second;
        while (true) {
            while (!queue.empty() && queue.front()->used) queue.pop_front();
            if (queue.empty() || !(k.key == written)) break;
            k.key = *queue.front()->key;
            queue.front()->used = true;
            queue.pop_front();
        }
    }
    for (const auto& kt : keyTexts)
        if (!kt.used)
            rep.warnings.push_back({"import.key_text_ignored",
                                    "mg:key text event has no key signature that agrees with it on its track and tick; the signature is kept", kt.track, kt.tick});
    // MG-830: tick 0 -> the song key; later -> key changes at the next bar line; one key per tick (lowest track) and per bar
    // (latest tick); every key that is not kept is reported.
    std::stable_sort(keys.begin(), keys.end(), [](const PendingKey& a, const PendingKey& b) { return a.tick != b.tick ? a.tick < b.tick : a.track < b.track; });
    std::map<int, PendingKey> changes;  // bar -> kept key
    std::size_t first = 0;              // the first key at the tick of keys[i]
    for (std::size_t i = 0; i < keys.size(); ++i) {
        const PendingKey& k = keys[i];
        if (i > 0 && keys[i - 1].tick == k.tick) {
            // the first key of this tick (lowest track) is kept
            if (!(keys[first].key == k.key))
                rep.warnings.push_back({"import.key_conflict", "key " + keyLabel(k.key) + " on track " + std::to_string(k.track + 1) + " ignored; " +
                                                                    keyLabel(keys[first].key) + " on track " + std::to_string(keys[first].track + 1) +
                                                                    " at the same tick is kept", k.track, k.tick});
            continue;
        }
        first = i;
        if (k.tick == 0) {
            c.key = k.key;
            c.keyDeclared = true;
            continue;
        }
        bool misaligned = false;
        const int bar = barAtOrAfter(k.tick, misaligned);
        if (misaligned)
            rep.warnings.push_back({"import.key_misaligned", "key signature " + keyLabel(k.key) + " not on a bar line; the key change starts at bar " +
                                                                 std::to_string(bar + 1), k.track, k.tick});
        auto it = changes.find(bar);
        if (it != changes.end()) {
            rep.warnings.push_back({"import.key_conflict", "key " + keyLabel(it->second.key) + " ignored; " + keyLabel(k.key) +
                                                               " later in the same bar is the key from bar " + std::to_string(bar + 1), it->second.track, it->second.tick});
            it->second = k;
        } else {
            changes.emplace(bar, k);
        }
    }
    for (const auto& [bar, k] : changes) c.keyChanges.push_back({bar, k.key});
    // MG-830 (RP-178 F3-01): markers become sections (label = text, start at the next bar line, length to the next kept
    // marker or to the song end); a marker that cannot become a section is reported, never dropped silently.
    if (!markers.empty()) {
        std::stable_sort(markers.begin(), markers.end(), [](const PendingMarker& a, const PendingMarker& b) { return a.tick != b.tick ? a.tick < b.tick : a.track < b.track; });
        const auto endPos = c.timeMap.tickToBar(fileEnd);
        const int endBar = endPos.bar + (endPos.tickInBar > 0 ? 1 : 0);
        auto unused = [&](const PendingMarker& m, const std::string& why) {
            ++rep.droppedMeta;
            rep.warnings.push_back({"import.marker_unused", "marker '" + m.text + "' not imported: " + why, m.track, m.tick});
        };
        std::vector<std::pair<int, std::string>> starts;  // (bar, label), ascending
        for (const auto& m : markers) {
            if (m.text.empty()) { unused(m, "the marker has no text"); continue; }
            bool misaligned = false;
            const int bar = barAtOrAfter(m.tick, misaligned);
            if (bar >= endBar) { unused(m, "it starts at or after the end of the song"); continue; }
            if (!starts.empty() && starts.back().first == bar) {
                if (starts.back().second != m.text) unused(m, "marker '" + starts.back().second + "' already starts a section at bar " + std::to_string(bar + 1));
                continue;
            }
            if (misaligned)
                rep.warnings.push_back({"import.marker_misaligned", "marker '" + m.text + "' not on a bar line; its section starts at bar " + std::to_string(bar + 1),
                                        m.track, m.tick});
            starts.emplace_back(bar, m.text);
        }
        for (std::size_t i = 0; i < starts.size(); ++i) {
            Section s;
            s.label = starts[i].second;
            std::string type = s.label;
            while (!type.empty() && std::isdigit(static_cast<unsigned char>(type.back()))) type.pop_back();
            s.type = type.empty() ? s.label : type;
            s.startBar = starts[i].first;
            s.bars = std::max(1, (i + 1 < starts.size() ? starts[i + 1].first : endBar) - s.startBar);
            c.sections.push_back(std::move(s));
        }
    }
    // MG-4724: the whole file's program changes, gathered only under program_v2 (names_v2 keeps its program_v1 fallback and
    // reads no programs from other tracks; spec Clarifications).
    const bool programV2 = options.roleReading == RoleReading::ProgramV2;
    const SharedPrograms shared = programV2 ? sharedPrograms(smf) : SharedPrograms{};
    // MG-4868: the last program at tick 0 for each port and channel, over all file tracks; the songs of a format 2 file share none.
    std::map<std::pair<int, int>, int> openingPrograms;
    std::set<std::pair<int, int>> laterPrograms;  // with a program after tick 0, in any file track
    std::set<std::pair<int, int>> playedChannels;
    if (options.keepFileSounds) {
        rep.sounds.emplace();
        for (const auto& track : smf.tracks) {
            const auto portMeta = std::find_if(track.events.begin(), track.events.end(),
                                               [](const RawEvent& e) { return e.isMeta() && e.metaType == 0x21 && e.data.size() == 1; });
            const int filePort = portMeta == track.events.end() ? 0 : portMeta->data[0];
            for (const auto& e : track.events) {
                if (e.isMeta() || e.isSysEx() || e.kind() != 0xC0) continue;
                rep.sounds->named = true;
                if (e.tick == 0 && smf.format != 2) openingPrograms[{filePort, e.channel()}] = e.data[0];
                else if (smf.format != 2) laterPrograms.insert({filePort, e.channel()});
            }
        }
    }
    // Pass 2: channel events per (source track, channel) -> canonical tracks.
    for (std::size_t ti = 0; ti < smf.tracks.size(); ++ti) {
        std::map<int, std::vector<std::pair<Tick, int>>> ownPrograms;  // MG-4724 (program_v2): channel -> (tick, program) in event order
        const std::size_t tracksBefore = c.tracks.size();  // MG-3581: whether this file track gave a score track
        std::string name;
        std::map<int, Track> byChannel;
        std::set<int> hasProgram;  // channels that have had a program change
        std::set<int> opensWithProgram;  // MG-4868: channels whose first program change stands at tick 0
        std::map<std::pair<int, int>, std::deque<std::pair<Tick, int>>> open;  // (ch,pitch) -> (start,vel)
        Tick lastTick = 0;
        int port = -1;  // MG-3591: the first MIDI port meta (FF 21) of this file track; none means port 0
        for (const auto& e : smf.tracks[ti].events) {
            lastTick = std::max(lastTick, e.tick);
            if (e.isMeta()) {
                if (e.metaType == 0x03) name = std::string(e.data.begin(), e.data.end());
                else if (e.metaType == 0x21 && e.data.size() == 1) { if (port < 0) port = e.data[0]; }
                else if (isKeyText(e)) continue;  // F3-03: key information (pass 1), not an unsupported meta event
                else if (isSongMark(e)) continue;  // MG-1527, MG-1532: chords (readChordMarks) and roles (markedRole)
                else if (isPlanMark(e)) continue;  // MG-2723: sections, motifs and motif notes (readPlanMarks)
                else if (const auto mark = aiMarkText(e)) c.metadata["ai_provenance"] = *mark;
                else if (e.metaType == 0x02 && !c.metadata.count("licence")) c.metadata["licence"] = std::string(e.data.begin(), e.data.end());  // MG-2120
                else if (e.metaType != 0x51 && e.metaType != 0x58 && e.metaType != 0x59 && e.metaType != 0x2F && e.metaType != 0x06) {
                    ++rep.droppedMeta;
                    rep.warnings.push_back({"import.meta_unsupported", "unsupported meta type " + std::to_string(e.metaType) + " not preserved", static_cast<int>(ti), e.tick});
                }
                continue;
            }
            if (e.isSysEx()) {
                ++rep.droppedSysEx;
                rep.warnings.push_back({"import.sysex_dropped", "SysEx message not preserved", static_cast<int>(ti), e.tick});
                continue;
            }
            int ch = e.channel();
            Track& tr = byChannel[ch];
            tr.channel = ch;
            int kind = e.kind();
            if (kind == 0x90 && e.data[1] > 0) {
                auto& sounding = open[{ch, e.data[0]}];
                if (!sounding.empty())  // MG-2722: struck again while it still sounds (or an identical second note)
                    rep.warnings.push_back({"import.duplicate_note", "pitch " + std::to_string(e.data[0]) + " struck again on channel " +
                                                                         std::to_string(ch + 1) + " while it still sounds",
                                            static_cast<int>(ti), e.tick, std::to_string(e.data[0])});
                sounding.push_back({e.tick, e.data[1]});
            } else if (kind == 0x80 || (kind == 0x90 && e.data[1] == 0)) {
                auto& q = open[{ch, e.data[0]}];
                if (q.empty()) {
                    ++rep.unmatchedNoteOffs;
                    rep.warnings.push_back({"import.unmatched_note_off", "note-off without matching note-on", static_cast<int>(ti), e.tick});
                    continue;
                }
                auto [st, vel] = q.front();  // FIFO pairing
                q.pop_front();
                if (e.tick <= st) {
                    rep.warnings.push_back({"import.zero_length", "zero-length note given minimum duration of 1 tick", static_cast<int>(ti), e.tick});
                }
                Note n;
                n.start = st;
                n.duration = std::max<Tick>(1, e.tick - st);
                n.pitch = e.data[0];
                n.velocity = vel;
                tr.notes.push_back(n);
                if (kind == 0x80 && e.data[1] != 0 && e.data[1] != 64) {
                    if (options.keepReleaseVelocity) tr.notes.back().releaseVelocity = e.data[1];  // MG-3556
                    else ++rep.releaseVelocities;
                }
            } else if (kind == 0xC0) {
                // F3-05: the first tick-0 program is the track program even after tick-0 controls (bank select).
                const bool firstProgram = hasProgram.insert(ch).second;
                if (programV2) ownPrograms[ch].emplace_back(e.tick, e.data[0]);
                // MG-4868: with the file's sounds kept, the last tick-0 program of the channel counts, as for a set-up track.
                if (e.tick == 0 && (firstProgram || (options.keepFileSounds && opensWithProgram.count(ch) > 0))) {
                    tr.program = e.data[0];
                    opensWithProgram.insert(ch);
                } else tr.controls.push_back({e.tick, ControlType::ProgramChange, e.data[0], 0});
            } else if (kind == 0xB0) {
                tr.controls.push_back({e.tick, ControlType::ControlChange, e.data[0], e.data[1]});
            } else if (kind == 0xE0) {
                tr.controls.push_back({e.tick, ControlType::PitchBend, 0, ((e.data[1] << 7) | e.data[0]) - 8192});
            } else if (kind == 0xD0) {
                tr.controls.push_back({e.tick, ControlType::ChannelPressure, 0, e.data[0]});
            } else if (kind == 0xA0) {
                tr.controls.push_back({e.tick, ControlType::PolyPressure, e.data[0], e.data[1]});
            }
        }
        for (auto& [key, q] : open) {
            while (!q.empty()) {
                auto [st, vel] = q.front();
                q.pop_front();
                ++rep.danglingNoteOns;
                rep.warnings.push_back({"import.dangling_note_on", "note-on without note-off closed at end of track", static_cast<int>(ti), st});
                Note n;
                n.start = st;
                n.duration = std::max<Tick>(1, lastTick - st);
                n.pitch = key.second;
                n.velocity = vel;
                byChannel[key.first].notes.push_back(n);
            }
        }
        for (auto& [ch, tr] : byChannel) {
            if (tr.notes.empty() && tr.controls.empty()) continue;
            tr.id = c.allocateId();
            for (auto& n : tr.notes) n.id = c.allocateId();
            const bool changesProgram = std::any_of(tr.controls.begin(), tr.controls.end(), [](const ControlEvent& ce) { return ce.type == ControlType::ProgramChange; });
            // MG-4724 (program_v2): a part with notes, not on channel 10, takes the program in force at its first note: the
            // last change on its channel in its own file track at or before that tick, else the last one on its (port,
            // channel) in any file track in merged order. The change events stay controls at their ticks.
            bool tookProgram = false;
            if (programV2 && !tr.notes.empty() && ch != kPercussionChannel) {
                Tick firstNote = tr.notes.front().start;
                for (const Note& n : tr.notes) firstNote = std::min(firstNote, n.start);
                std::optional<int> took;
                for (const auto& [tick, program] : ownPrograms[ch])
                    if (tick <= firstNote) took = program;
                if (!took) took = sharedProgramAt(shared, filePort(smf.tracks[ti]), ch, firstNote);
                if (took) {
                    tr.program = *took;
                    tookProgram = true;
                }
            }
            if (!tookProgram && !changesProgram && hasProgram.count(ch) == 0) rep.tracksWithoutProgram.push_back(tr.id);
            if (rep.sounds) {
                playedChannels.insert({std::max(port, 0), ch});
                if (!tookProgram && opensWithProgram.count(ch) == 0) {  // what program_v2 found stays (MG-4724)
                    const auto opening = openingPrograms.find({std::max(port, 0), ch});
                    if (opening != openingPrograms.end() && (changesProgram || !tr.notes.empty())) rep.sounds->parts.push_back({tr.id, opening->second});
                    else if (changesProgram || (!tr.notes.empty() && laterPrograms.count({std::max(port, 0), ch}) > 0)) rep.sounds->parts.push_back({tr.id, -1});
                }
            }
            if (const auto marked = markedRole(smf.tracks[ti], ch)) {
                tr.role = *marked;  // MG-4177: a mark wins over the name, without a remark
            } else {
                // MG-4177: the role the file track name says. Drums and percussion belong to channel 10 and only to it: on
                // another channel the song would not validate and no workspace would store it, so the part keeps today's
                // role and is reported.
                const auto named = options.roleReading == RoleReading::NamesV2 ? roleNamedByTrackName(name) : std::nullopt;
                const bool saysDrums = named == TrackRole::Drums || named == TrackRole::Percussion;
                if (named && saysDrums == (ch == kPercussionChannel)) {
                    tr.role = *named;
                    rep.namedRoles.push_back(tr.id);
                } else {
                    tr.role = inferRole(ch, tr.program);
                    // MG-4724 (program_v2): a part without notes (a set-up part) is no bass by its program; a mark still wins
                    if (programV2 && tr.notes.empty() && tr.role == TrackRole::Bass) tr.role = TrackRole::Other;
                    if (saysDrums) rep.drumNamesOffChannel10.push_back(tr.id);
                }
            }
            tr.name = name.empty() ? roleName(tr.role) : (byChannel.size() > 1 ? name + " ch" + std::to_string(ch + 1) : name);
            tr.engine = "import";
            tr.sourcePort = std::max(port, 0);  // MG-3591: the route the track came from, replayed at export (MG-3582)
            tr.sourceChannel = ch;
            tr.sourceTrack = static_cast<int>(ti);  // MG-2177
            rep.sourceTracks.push_back({tr.id, static_cast<int>(ti), name});
            // MG-1606: a later instrument on this channel cannot become its own part here; each change after the first note is told.
            if (!tr.notes.empty()) {
                Tick firstNote = tr.notes.front().start;
                for (const Note& n : tr.notes) firstNote = std::min(firstNote, n.start);
                std::vector<const ControlEvent*> programs;
                for (const ControlEvent& ce : tr.controls)
                    if (ce.type == ControlType::ProgramChange) programs.push_back(&ce);
                std::stable_sort(programs.begin(), programs.end(), [](const ControlEvent* a, const ControlEvent* b) { return a->tick < b->tick; });
                int current = tr.program;
                for (const ControlEvent* ce : programs) {
                    if (ce->tick > firstNote && ce->a != current)
                        rep.warnings.push_back({kChannelInstrumentChange, "channel " + std::to_string(ch + 1) + " changes instrument; its notes stay in one part",
                                                static_cast<int>(ti), ce->tick, "instrument " + std::to_string(current + 1) + " -> " + std::to_string(ce->a + 1)});
                    current = ce->a;
                }
            }
            tr.sortEvents();
            c.tracks.push_back(std::move(tr));
        }
        // MG-4163: one file track of a format 1 or 2 file that became more than one part (one per channel) is named in a note.
        if (smf.format != 0 && c.tracks.size() > tracksBefore + 1) {
            std::string channels, parts;
            for (std::size_t k = tracksBefore; k < c.tracks.size(); ++k) {
                channels += (k == tracksBefore ? "" : ", ") + std::to_string(c.tracks[k].channel + 1);
                parts += (k == tracksBefore ? "'" : ", '") + c.tracks[k].name + "'";
            }
            rep.warnings.push_back({kTrackSplitByChannel, "file track " + std::to_string(ti + 1) + (name.empty() ? std::string() : " '" + name + "'") +
                                                              " plays on channels " + channels + "; it became the parts " + parts,
                                    static_cast<int>(ti), 0});
        }
        // MG-3581: a named empty part track stays a lane when the caller asks for it (FR-003).
        if (options.keepEmptyLanes && smf.format == 1 && ti > 0 && !name.empty() && c.tracks.size() == tracksBefore) {
            Track lane;
            std::optional<TrackRole> marked;
            if (!byChannel.empty()) {  // a program change without notes or controllers
                lane.channel = byChannel.begin()->first;
                lane.program = byChannel.begin()->second.program;
                marked = markedRole(smf.tracks[ti], lane.channel);
            } else {
                for (int ch = 0; ch < 16 && !marked; ++ch)
                    if ((marked = markedRole(smf.tracks[ti], ch))) lane.channel = ch;
            }
            if (marked) lane.role = *marked;
            else if (const auto named = roleFromName(name); named.ok()) lane.role = named.value();
            else lane.role = lane.channel == kPercussionChannel ? TrackRole::Drums : TrackRole::Other;
            if ((lane.role == TrackRole::Drums || lane.role == TrackRole::Percussion) && byChannel.empty() && !marked) lane.channel = kPercussionChannel;
            if (!byChannel.empty()) {  // MG-3591: its program change is its only channel event
                lane.sourcePort = std::max(port, 0);
                lane.sourceChannel = lane.channel;
            }
            lane.id = c.allocateId();
            lane.name = name;
            lane.engine = "import";
            lane.sourceTrack = static_cast<int>(ti);  // MG-2177
            rep.sourceTracks.push_back({lane.id, static_cast<int>(ti), name});
            if (byChannel.empty()) rep.tracksWithoutProgram.push_back(lane.id);  // MG-3552: the file names no program for it
            c.tracks.push_back(std::move(lane));
        }
    }
    std::string unplayed;  // MG-4868: channels that get a program at tick 0 and have no part
    for (const auto& [place, program] : openingPrograms)
        if (playedChannels.count(place) == 0)
            unplayed += (unplayed.empty() ? "" : ", ") + (place.first > 0 ? "port " + std::to_string(place.first + 1) + ": " : std::string()) +
                        std::to_string(place.second + 1);
    if (!unplayed.empty())
        rep.warnings.push_back({kProgramUnused, "the file sets instruments on channels that no part plays: " + unplayed + "; they are not kept", -1, 0, {}});
    readChordMarks(smf, c, rep);
    readDeclarationMarks(smf, c, rep);  // MG-2421
    readPlanMarks(smf, c, rep);  // MG-2723
    // MG-2722: a C major signature at tick 0 that the notes do not bear out is often a DAW's default; say so, keep the key.
    if (c.keyDeclared && c.key == KeySignature{} && keyTexts.empty()) {
        long long onsets = 0, inScale = 0;
        for (const auto& t : c.tracks) {
            if (t.channel == 9) continue;  // drums have no key
            for (const auto& n : t.notes) {
                ++onsets;
                const int pc = ((n.pitch % 12) + 12) % 12;
                if (pc == 0 || pc == 2 || pc == 4 || pc == 5 || pc == 7 || pc == 9 || pc == 11) ++inScale;
            }
        }
        if (onsets >= 16 && inScale * 10 < onsets * 7) {
            const long long share = inScale * 100 / onsets;
            rep.warnings.push_back({"import.key_untrusted", "the C major key signature at tick 0 fits only " + std::to_string(share) +
                                                                "% of the note onsets; a DAW may have written it by default",
                                    -1, 0, std::to_string(share)});
        }
    }
    c.metadata["source"] = "smf-import";
    for (const int t : smf.tracksWithoutEot) {  // MG-2742: tracks kept without End Of Track
        if (t < 0 || t >= static_cast<int>(smf.tracks.size())) continue;
        const auto& ev = smf.tracks[static_cast<std::size_t>(t)].events;
        const Tick last = ev.empty() ? 0 : ev.back().tick;
        rep.warnings.push_back({"import.missing_eot", "track " + std::to_string(t + 1) + " has no End Of Track; its chunk was read to its end at tick " +
                                                          std::to_string(last), t, last, {}});
    }
    // MG-879: bars from the start to the last event tick (a tick on a bar line ends the bar before it).
    if (fileEnd > 0) {
        const auto pos = c.timeMap.tickToBar(fileEnd);
        const long long bars = static_cast<long long>(pos.bar) + (pos.tickInBar != 0 ? 1 : 0);
        if (bars > kPlausibleMaxBars)
            rep.warnings.push_back({"import.too_long", "song longer than " + std::to_string(kPlausibleMaxBars) + " bars", -1, fileEnd,
                                    std::to_string(bars) + " bars"});
    }
    return c;
}

bool isPlausibilityWarning(const std::string& code) {
    return code == "import.tempo_out_of_range" || code == "import.meter_zero_numerator" ||
           code == "import.meter_denominator_out_of_range" || code == "import.too_long";
}

bool isPlacedImportWarning(const std::string& code) { return isPlausibilityWarning(code) || code == kChannelInstrumentChange; }

std::string describeImportWarning(const ImportWarning& w) {
    std::string s = w.code;
    s += w.track >= 0 ? " at track " + std::to_string(w.track + 1) + " tick " + std::to_string(w.tick) : " at end tick " + std::to_string(w.tick);
    s += ": value " + w.value + "; " + w.message;
    return s;
}

// MG-1025: both forward to the shared platform routines and keep their own codes and messages (research R4).
Result<std::vector<std::uint8_t>> readFileBytes(const std::string& path, std::size_t maxBytes) {
    using R = Result<std::vector<std::uint8_t>>;
    const std::filesystem::path p = mg::pathFromUtf8(path);
    auto r = platform::readLimited(p, maxBytes);
    if (!r.ok()) {
        const Error& e = r.error();
        if (e.code == "io.not_found") {
            // A folder: the old code's result (T025): MSVC reports a size (0), then the open failed.
            std::error_code ec;
            if (std::filesystem::is_directory(p, ec)) {
                [[maybe_unused]] const auto size = std::filesystem::file_size(p, ec);
                if (!ec) return R::fail("io.open", "cannot open '" + path + "'");
                return R::fail("io.not_found", "cannot stat '" + path + "': " + ec.message());
            }
            const std::string prefix = "cannot read '" + mg::pathToUtf8(p) + "'";
            const std::string rest = e.message.rfind(prefix, 0) == 0 ? e.message.substr(prefix.size()) : ": " + e.message;
            return R::fail("io.not_found", "cannot stat '" + path + "'" + rest);
        }
        if (e.code == "io.too_large") return R::fail("io.too_large", "file exceeds size limit");
        if (e.code == "io.open") return R::fail("io.open", "cannot open '" + path + "'");
        return R::fail("io.read", "short read on '" + path + "'");
    }
    const std::string& s = r.value();
    return std::vector<std::uint8_t>(s.begin(), s.end());
}

Status writeFileAtomic(const std::string& path, const std::vector<std::uint8_t>& bytes) {
    // MG-1146: no file write inside a GEN tool call (SMF saves and every export writer pass here).
    if (core::guardWrite("file.save")) return Status::fail("gen.not_read_only", "a GEN tool call may not write files");
    auto st = platform::saveAtomic(mg::pathFromUtf8(path),
                                   std::string_view(reinterpret_cast<const char*>(bytes.data()), bytes.size()));
    if (st.ok()) return st;
    const std::string& code = st.error().code;
    if (code == "io.open") return Status::fail("io.open", "cannot write temporary file for '" + path + "'");
    if (code == "io.write") return Status::fail("io.write", "write failed for '" + path + "'");
    if (code == "io.folder_flush") return st;  // MG-1282: the new file is in place, so this is no failed replace
    const bool held = st.error().message.ends_with(platform::kHeldText);  // MG-4859
    return Status::fail("io.rename", "atomic rename failed for '" + path + "'" + (held ? ": " + std::string(platform::kHeldText) : std::string()));
}

}  // namespace mg::midi
