// MG-3916 (part a of MG-2118, CAP-0501 AC-1): a tuned song with more distinct bends at once than free MIDI channels keeps every
// note's tuning. Notes without a channel of their own are tuned by key (MIDI Tuning Standard real-time single-note change)
// and reported as tuning_gap / changed; a note that cannot be kept so is reported as tuning_gap / dropped. Qt-free.
// The file is read back byte by byte: a note sounds at its key (or the key's tuning in force) plus its channel's bend.
// Planted fault `still-dropped`: the report built as if no note were key-tuned shows `dropped` and must be refused.
#include "mg_test_main.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>
#include <string>
#include <vector>

#include "midigenesis/core/project.h"
#include "midigenesis/export/package.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/midi/tuning_table.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
using Bytes = std::vector<std::uint8_t>;

// MG-3916 SC-003: sha256 of the V3 file of the test song with its tuning record removed (recorded from this test's
// first run on integ/rolling 8d6b3e0d23; the bytes before MG-3916 are pinned by tuning_table_check's same_bytes corpus).
constexpr const char* kPlainSongSha256 = "552658fa1fa4cb1a7f4a49ab87f5900809c1f006e944f39e63eb10d3523e78a1";

midi::SongTuning tuning() {
    midi::SongTuning t;
    t.name = "planted";
    for (int pc = 0; pc < 12; ++pc) t.shift[static_cast<std::size_t>(pc)] = 9.0 * pc - 47.0;  // a distinct shift per pitch class
    return t;
}

// 15 melodic parts on their own channels (all but 9). Parts 0..13 play one note each at 0..480; the last part plays `last`.
Composition crowded(const std::vector<Note>& last) {
    Composition c;
    c.title = "Crowded";
    c.timeMap.setTempo(0, 120);
    int channel = 0;
    for (int p = 0; p < 15; ++p, ++channel) {
        if (channel == kPercussionChannel) ++channel;
        Track t;
        t.id = c.allocateId();
        t.role = TrackRole::Pad;
        t.name = "P" + std::to_string(p);
        t.channel = channel;
        if (p < 14) t.notes.push_back({c.allocateId(), 0, 480, 48 + p, 90});
        else
            for (Note n : last) { n.id = c.allocateId(); t.notes.push_back(n); }
        c.tracks.push_back(t);
    }
    c.metadata[midi::kTuningMetadata] = midi::tuningText(tuning());
    return c;
}

struct Heard { int channel = 0, key = 0; double cents = 0; };

// What a player hears: per note, its channel, key and sounding pitch in cents (key tuning in force, plus the channel's bend).
std::vector<Heard> listen(const Bytes& file) {
    std::vector<Heard> heard;
    std::map<int, double> keyTune;  // key -> semitones, tuning program 0
    std::map<int, int> bend, rpnHigh, rpnLow, semitones, program;
    std::size_t at = 14;
    while (at + 8 <= file.size()) {
        const std::size_t length = (std::size_t(file[at + 4]) << 24) | (std::size_t(file[at + 5]) << 16) | (std::size_t(file[at + 6]) << 8) | file[at + 7];
        std::size_t p = at + 8;
        const std::size_t end = p + length;
        const auto number = [&] {
            std::uint32_t v = 0;
            while (file[p] & 0x80) v = (v << 7) | (file[p++] & 0x7Fu);
            return (v << 7) | file[p++];
        };
        int status = 0;
        while (p < end) {
            number();
            if (file[p] & 0x80) status = file[p++];
            if (status == 0xFF) { ++p; p += number(); status = 0; continue; }
            if (status == 0xF0 || status == 0xF7) {
                const auto n = number();
                const std::uint8_t* d = &file[p];
                if (n == 11 && d[0] == 0x7F && d[2] == 0x08 && d[3] == 0x02 && d[4] == 0x00 && d[5] == 0x01)
                    keyTune[d[6]] = d[7] + (d[8] * 128 + d[9]) / 16384.0;
                p += n;
                status = 0;
                continue;
            }
            const int kind = status & 0xF0, ch = status & 0x0F, a = file[p++];
            const int b = kind == 0xC0 || kind == 0xD0 ? 0 : file[p++];
            if (kind == 0xB0) {
                if (a == 101) rpnHigh[ch] = b;
                if (a == 100) rpnLow[ch] = b;
                if (a == 6 && rpnHigh[ch] == 0 && rpnLow[ch] == 0) semitones[ch] = b;
                if (a == 6 && rpnHigh[ch] == 0 && rpnLow[ch] == 3) program[ch] = b;
            }
            if (kind == 0xE0) bend[ch] = a + 128 * b - 8192;
            if (kind == 0x90 && b > 0) {
                const int range = semitones.count(ch) ? semitones[ch] : 2;
                const bool tuned = program.count(ch) && program[ch] == 0 && keyTune.count(a);
                heard.push_back({ch, a, 100.0 * (tuned ? keyTune[a] : a) + bend[ch] / 8192.0 * 100.0 * range});
            }
        }
        at = end;
    }
    return heard;
}

int outOfTune(const Bytes& file) {
    const auto shift = tuning().shift;
    int bad = 0;
    for (const Heard& h : listen(file))
        if (std::abs(h.cents - (100.0 * h.key + shift[static_cast<std::size_t>(h.key % 12)])) > 1.0) ++bad;
    return bad;
}

int count(const exporter::ExportDropReport& r, const std::string& disposition) {
    return static_cast<int>(std::count_if(r.items.begin(), r.items.end(), [&](const exporter::ExportDrop& d) { return d.kind == "tuning_gap" && d.disposition == disposition; }));
}

// True when the file holds a MIDI Tuning Standard real-time single-note change (F0 7F 7F 08 02).
bool hasKeyTuning(const Bytes& b) {
    const Bytes mark{0xF0, 0x0B, 0x7F, 0x7F, 0x08, 0x02};  // status, length 11, then the message
    return std::search(b.begin(), b.end(), mark.begin(), mark.end()) != b.end();
}
}  // namespace

MG_TEST_MAIN(tuning_gap_kept_check) {
    // Kept: the last part's three notes at once need three bends, but only its own channel is left.
    const Composition kept = crowded({{0, 0, 480, 61, 90}, {0, 0, 480, 62, 90}, {0, 0, 480, 63, 90}});
    CHECK(midi::tunedChannelsNeeded(kept) > midi::kMelodicChannels);
    midi::SmfExportReport report;
    const Bytes file = midi::writeSmf(midi::compositionToSmf(kept, midi::SmfExportVersion::V3, &report));
    CHECK(report.tuningGaps.size() == 1 && report.tuningGaps[0].notes == 2 && report.tuningGaps[0].keyTuned == 2 && report.tuningGaps[0].notKept == 0);
    CHECK(listen(file).size() == 17);
    const int bad = outOfTune(file);
    if (bad) std::fprintf(stderr, "%d notes out of tune\n", bad);
    CHECK(bad == 0);
    const auto drops = exporter::makeExportDropReport(nullptr, {{"full_composition.mid", report}}, &kept);
    CHECK(count(drops, "changed") == 1 && count(drops, "dropped") == 0);
    CHECK(report.describe().back().find("2 tuned by key") != std::string::npos);

    // After a key-tuned note its key sounds ordinary again: the part plays 62 and 63 once more, right at the end of the key-tuned
    // ones and later, on the same channel with a bend of its own. Planted fault: the restoring messages keep the tuning.
    {
        const Composition later = crowded({{0, 0, 480, 61, 90}, {0, 0, 480, 62, 90}, {0, 0, 480, 63, 90}, {0, 480, 240, 62, 90}, {0, 960, 480, 63, 90}, {0, 1440, 480, 62, 90}});
        midi::SmfExportReport r;
        Bytes bytes = midi::writeSmf(midi::compositionToSmf(later, midi::SmfExportVersion::V3, &r));
        CHECK(r.tuningGaps.size() == 1 && r.tuningGaps[0].keyTuned == 2 && r.tuningGaps[0].notKept == 0);
        CHECK(listen(bytes).size() == 20);
        const int wrong = outOfTune(bytes);
        if (wrong) std::fprintf(stderr, "later notes on a key-tuned key: %d notes out of tune\n", wrong);
        CHECK(wrong == 0);
        const Bytes head{0xF0, 0x0B, 0x7F, 0x7F, 0x08, 0x02, 0x00, 0x01};
        std::map<int, Bytes> tuned;  // key -> the pitch it was given
        int restored = 0;
        for (auto at = std::search(bytes.begin(), bytes.end(), head.begin(), head.end()); at != bytes.end(); at = std::search(at + 1, bytes.end(), head.begin(), head.end())) {
            const auto key = at + 8, pitch = at + 9;
            if (*pitch == *key && pitch[1] == 0 && pitch[2] == 0) {
                CHECK(tuned.count(*key));
                std::copy(tuned[*key].begin(), tuned[*key].end(), pitch);
                ++restored;
            } else {
                tuned[*key] = Bytes(pitch, pitch + 3);
            }
        }
        CHECK(restored == 2);
        CHECK(outOfTune(bytes) == 3);  // each of the three later notes
    }

    // Planted fault still-dropped: the same gaps as if none were tuned by key.
    midi::SmfExportReport planted = report;
    for (auto& g : planted.tuningGaps) { g.notKept = g.notes; g.keyTuned = 0; }
    const auto plantedDrops = exporter::makeExportDropReport(nullptr, {{"full_composition.mid", planted}}, &kept);
    if (count(plantedDrops, "dropped") == 0) { std::fprintf(stderr, "planted fault still-dropped not caught\n"); return 1; }

    // Not kept: the long note's only channel changes its bend at 480 for the next note.
    const Composition moving = crowded({{0, 0, 480, 61, 90}, {0, 0, 960, 62, 90}, {0, 480, 480, 64, 90}});
    midi::SmfExportReport movingReport;
    midi::compositionToSmf(moving, midi::SmfExportVersion::V3, &movingReport);
    const auto movingDrops = exporter::makeExportDropReport(nullptr, {{"full_composition.mid", movingReport}}, &moving);
    CHECK(movingReport.tuningGaps.size() == 1 && movingReport.tuningGaps[0].notKept == 1);
    CHECK(count(movingDrops, "dropped") == 1);
    CHECK(std::any_of(movingDrops.items.begin(), movingDrops.items.end(), [](const exporter::ExportDrop& d) { return d.detail.rfind("1 notes kept on the channel's bend", 0) == 0; }));

    // Not kept, same key (SC-002): version 1 export keeps same-key overlaps (versions 2 and 3 cut them first, smf.cpp
    // resolveSameKeyOverlaps). The 61 holds the only channel's bend; both 62s are gaps; the first is tuned by key and the
    // second overlaps it on that key, so it keeps the channel's bend and is counted once as dropped.
    const Composition sameKey = crowded({{0, 0, 480, 61, 90}, {0, 0, 480, 62, 90}, {0, 240, 480, 62, 90}});
    midi::SmfExportReport sameKeyReport;
    midi::compositionToSmf(sameKey, midi::SmfExportVersion::V1, &sameKeyReport);
    if (sameKeyReport.tuningGaps.size() != 1)
        std::fprintf(stderr, "same key: %zu gap rows\n", sameKeyReport.tuningGaps.size());
    for (const auto& g : sameKeyReport.tuningGaps)
        std::fprintf(stderr, "same key: notes %d, tuned by key %d, not kept %d\n", g.notes, g.keyTuned, g.notKept);
    CHECK(sameKeyReport.tuningGaps.size() == 1 && sameKeyReport.tuningGaps[0].keyTuned == 1 && sameKeyReport.tuningGaps[0].notKept == 1);
    const auto sameKeyDrops = exporter::makeExportDropReport(nullptr, {{"full_composition.mid", sameKeyReport}}, &sameKey);
    CHECK(count(sameKeyDrops, "dropped") == 1);
    CHECK(std::any_of(sameKeyDrops.items.begin(), sameKeyDrops.items.end(), [](const exporter::ExportDrop& d) {
        return d.kind == "tuning_gap" && d.disposition == "dropped" && d.detail.rfind("1 notes kept on the channel's bend", 0) == 0;
    }));

    // Convergence T010 (research R208): key tuning changes tuning program 0 for every channel. Two parts (P13 on channel 14,
    // P14 on channel 15) each hold a gap note on key 62 at 0..480 with different channel bends: one key tuning cannot serve
    // both, so neither is tuned by key; both are reported dropped and the file carries no key tuning that the other hears.
    // (Notes that start together take the channel bend from the lowest key up, so each part's lower note keeps the bend.)
    Composition twoParts = crowded({{0, 0, 480, 55, 90}, {0, 0, 480, 62, 90}});
    twoParts.tracks[13].notes = {{twoParts.allocateId(), 0, 480, 60, 90}, {twoParts.allocateId(), 0, 480, 62, 90}};
    midi::SmfExportReport twoReport;
    const Bytes twoFile = midi::writeSmf(midi::compositionToSmf(twoParts, midi::SmfExportVersion::V3, &twoReport));
    int twoKeyTuned = 0, twoNotKept = 0;
    for (const auto& g : twoReport.tuningGaps) { twoKeyTuned += g.keyTuned; twoNotKept += g.notKept; }
    std::fprintf(stderr, "two parts: %zu rows, tuned by key %d, not kept %d, out of tune %d\n", twoReport.tuningGaps.size(), twoKeyTuned,
                 twoNotKept, outOfTune(twoFile));
    CHECK(twoReport.tuningGaps.size() == 2 && twoKeyTuned == 0 && twoNotKept == 2);
    CHECK(!hasKeyTuning(twoFile));
    CHECK(outOfTune(twoFile) == twoNotKept);  // every note heard out of tune is one the report names
    // A plain note of another part on the same key (P12 plays 62 with its own bend) also keeps a gap's key tuning away.
    Composition shared = kept;
    shared.tracks[12].notes[0].pitch = 62;
    midi::SmfExportReport sharedReport;
    midi::compositionToSmf(shared, midi::SmfExportVersion::V3, &sharedReport);
    CHECK(sharedReport.tuningGaps.size() == 1 && sharedReport.tuningGaps[0].keyTuned == 1 && sharedReport.tuningGaps[0].notKept == 1);

    // MG-5363: in version 1 the end of a key tuning waits for the part's later note on the key (62 at 0..480 and 240..720, so
    // until 720). Another part's note (P12, on its own channel) or a note of the part with its own bend that starts during the
    // wait would sound with that key tuning. Then no note is tuned by key, and both 62s are named. In `chain` the 61 holds the
    // part's bend until 1080, so all three 62s are without a channel and the wait of the first goes over two overlaps, to 1080.
    struct Wait { const char* name; std::vector<Note> last; Tick other; int keyTuned, notKept; };
    const std::vector<Note> two{{0, 0, 480, 61, 90}, {0, 0, 480, 62, 90}, {0, 240, 480, 62, 90}};
    std::vector<Note> three = two;
    three.push_back({0, 600, 480, 62, 90});  // starts during the wait; the part's own channel is free again, so it has a bend
    const std::vector<Note> chain{{0, 0, 1080, 61, 90}, {0, 0, 480, 62, 90}, {0, 240, 480, 62, 90}, {0, 600, 480, 62, 90}};
    for (const Wait& w : {Wait{"another part during the wait", two, 600, 0, 2}, Wait{"another part at its end", two, 720, 0, 2},
                          Wait{"another part after it", two, 960, 1, 1}, Wait{"another part in a longer chain", chain, 900, 0, 3},
                          Wait{"the longer chain alone", chain, -1, 2, 1}, Wait{"own note with a bend", three, -1, 0, 2}}) {
        Composition song = crowded(w.last);
        if (w.other >= 0) song.tracks[12].notes.push_back({song.allocateId(), w.other, 60, 62, 90});
        midi::SmfExportReport r;
        const Bytes bytes = midi::writeSmf(midi::compositionToSmf(song, midi::SmfExportVersion::V1, &r));
        const int keyTuned = r.tuningGaps.size() == 1 ? r.tuningGaps[0].keyTuned : -1, notKept = r.tuningGaps.size() == 1 ? r.tuningGaps[0].notKept : -1;
        std::fprintf(stderr, "wait, %s: tuned by key %d, not kept %d\n", w.name, keyTuned, notKept);
        CHECK(keyTuned == w.keyTuned && notKept == w.notKept);
        CHECK(hasKeyTuning(bytes) == (w.keyTuned > 0));
    }

    // An unreadable record: one item for the song.
    Composition broken = kept;
    broken.metadata[midi::kTuningMetadata] = "planted 0 1 two";
    midi::SmfExportReport brokenReport;
    midi::compositionToSmf(broken, midi::SmfExportVersion::V3, &brokenReport);
    const auto brokenDrops = exporter::makeExportDropReport(nullptr, {{"full_composition.mid", brokenReport}}, &broken);
    CHECK(std::any_of(brokenDrops.items.begin(), brokenDrops.items.end(), [](const exporter::ExportDrop& d) {
        return d.kind == "tuning_gap" && d.disposition == "dropped" && d.track == -1 && d.detail == "the tuning record cannot be read";
    }));

    // Songs without gaps take no key tuning: no tuning record, or a tuned song whose bends all find a channel. (Their bytes
    // before this change are pinned by tuning_table_check's same_bytes corpus case.)
    Composition plain = kept;
    plain.metadata.erase(midi::kTuningMetadata);
    midi::SmfExportReport plainReport;
    const Bytes plainBytes = midi::writeSmf(midi::compositionToSmf(plain, midi::SmfExportVersion::V3, &plainReport));
    CHECK(!hasKeyTuning(plainBytes) && plainReport.tuningGaps.empty());
    // SC-003: the song without tuning exports byte-identically; its file hash is recorded here.
    const std::string plainHash = sha256Hex(std::string(plainBytes.begin(), plainBytes.end()));
    std::printf("song without tuning: %zu bytes, sha256 %s\n", plainBytes.size(), plainHash.c_str());
    CHECK(plainHash == kPlainSongSha256);
    Composition roomy = kept;
    roomy.tracks.resize(3);
    midi::SmfExportReport roomyReport;
    CHECK(!hasKeyTuning(midi::writeSmf(midi::compositionToSmf(roomy, midi::SmfExportVersion::V3, &roomyReport))) && roomyReport.tuningGaps.empty());
    CHECK(hasKeyTuning(file));
    std::printf("tuning_gap_kept_check: OK\n");
    return 0;
}
