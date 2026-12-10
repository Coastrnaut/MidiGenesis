// SMF export version 2 (owner decision 2026-12-01 on the REAPER findings: "Fix both, versioned"). Written before the
// implementation:
//  1. same-key, same-channel overlapping notes are resolved in the written file (the earlier note ends one tick before
//     the restart), the note count is preserved and the stored composition is unchanged; version 1 keeps the
//     historical bytes;
//  2. stem and per-track bundle files carry the part name as the first track name a DAW sees, while the full-song
//     file keeps the song title on the tempo track;
//  3. the export version is explicit in stems.json, the bundle manifest and the reproducibility manifest.
#include "mg_test_main.h"
#include <QTemporaryDir>
#include <QtTest>

#include <filesystem>
#include <map>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"
#include "midigenesis/export/package.h"
#include "midigenesis/export/production_midi.h"
#include "midigenesis/generators/song.h"
#include "midigenesis/midi/smf.h"

using namespace mg;
namespace fs = std::filesystem;

namespace {
Note note(StableId id, Tick start, Tick dur, int pitch) {
    Note n;
    n.id = id; n.start = start; n.duration = dur; n.pitch = pitch; n.velocity = 90;
    return n;
}
Composition overlapFixture() {
    Composition c;
    c.title = "Overlap fixture";
    c.timeMap = TimeMap(480);
    c.timeMap.setTempo(0, 120);
    c.timeMap.setMeter(0, 4, 4);
    Track t;
    t.id = 1; t.name = "strings"; t.role = TrackRole::Strings; t.channel = 3; t.program = 48;
    t.notes = {note(1, 0, 480, 60),      // overlapped by note 2 -> ends at 239
               note(2, 240, 480, 60),    // ends 720, not overlapped (note 3 starts at 720)
               note(3, 720, 240, 60),    // adjacent restart: unchanged
               note(4, 1920, 480, 64),   // same start as note 5 (unison double)
               note(5, 1920, 480, 64),
               note(6, 3000, 960, 67),   // long note overlapped by a later, shorter one
               note(7, 3100, 100, 67),
               note(8, 3000, 100, 72)};  // other key: untouched
    c.tracks.push_back(t);
    return c;
}
struct Span { Tick on, off; int key; };
// Pairs note-on/off per (channel, key) the way a DAW does it and counts note-ons that arrive while the key sounds.
std::vector<Span> spans(const midi::RawTrack& tr, int& overlaps) {
    std::map<int, std::vector<Tick>> open;
    std::vector<Span> out;
    overlaps = 0;
    std::vector<midi::RawEvent> ev = tr.events;
    std::stable_sort(ev.begin(), ev.end(), [](const midi::RawEvent& a, const midi::RawEvent& b) {
        return a.tick != b.tick ? a.tick < b.tick : midi::eventOrderRank(a) < midi::eventOrderRank(b);
    });
    for (const auto& e : ev) {
        if (e.isMeta() || e.isSysEx()) continue;
        const int k = ((e.status & 0x0F) << 8) | e.data[0];
        const bool on = e.kind() == 0x90 && e.data[1] > 0;
        const bool off = e.kind() == 0x80 || (e.kind() == 0x90 && e.data[1] == 0);
        if (on) {
            if (!open[k].empty()) ++overlaps;
            open[k].push_back(e.tick);
        } else if (off && !open[k].empty()) {
            out.push_back({open[k].front(), e.tick, e.data[0]});
            open[k].erase(open[k].begin());
        }
    }
    return out;
}
std::string firstTrackName(const std::vector<std::uint8_t>& bytes) {
    auto f = midi::readSmf(bytes);
    if (!f) return "<unreadable>";
    for (const auto& tr : f.value().tracks)
        for (const auto& e : tr.events)
            if (e.isMeta() && e.metaType == 0x03) return std::string(e.data.begin(), e.data.end());
    return "<none>";
}
std::vector<std::uint8_t> readAll(const fs::path& p) { return midi::readFileBytes(pathToUtf8(p)).value(); }
}  // namespace

class TestSmfExportV2 : public QObject {
    Q_OBJECT
private slots:
    // Version note (chore RP-178, 2026-12-04): the current SMF export version is 3 (V2 plus the parent-scale modal key
    // signature, bank select before program, no invented key/tempo); V2 bytes are unchanged and still selectable.
    void versionConstant() { QCOMPARE(midi::kSmfExportVersion, 3); }

    void overlapsResolvedOneTickBeforeRestart() {
        const auto c = overlapFixture();
        const auto before = c.tracks[0].notes;
        auto f = midi::compositionToSmf(c);
        int overlaps = -1;
        auto s = spans(f.tracks[1], overlaps);
        QCOMPARE(overlaps, 0);
        QCOMPARE(s.size(), c.tracks[0].notes.size());  // note count preserved
        std::map<std::pair<Tick, int>, Tick> off;
        for (const auto& x : s) off[{x.on, x.key}] = x.off;
        QCOMPARE(off.at({0, 60}), Tick(239));    // earlier note ends one tick before the restart at 240
        QCOMPARE(off.at({240, 60}), Tick(720));  // restart at its own end: unchanged
        QCOMPARE(off.at({720, 60}), Tick(960));
        QCOMPARE(off.at({3000, 67}), Tick(3099));
        QCOMPARE(off.at({3100, 67}), Tick(3200));
        QCOMPARE(off.at({3000, 72}), Tick(3100));
        // unison double at 1920: the first keeps one tick, the second starts right after it and keeps its end
        QCOMPARE(off.at({1920, 64}), Tick(1921));
        QCOMPARE(off.at({1922, 64}), Tick(2400));
        // the stored composition is not changed
        QCOMPARE(c.tracks[0].notes.size(), before.size());
        for (std::size_t i = 0; i < before.size(); ++i) {
            QCOMPARE(c.tracks[0].notes[i].start, before[i].start);
            QCOMPARE(c.tracks[0].notes[i].duration, before[i].duration);
        }
        // deterministic
        QCOMPARE(midi::writeSmf(midi::compositionToSmf(c)), midi::writeSmf(f));
    }

    // Research mismatch item 10 (C08): the v2 rewrite is reported to the caller, never silent; bytes do not change.
    void overlapRewritesAreReported() {
        const auto c = overlapFixture();
        midi::SmfExportReport rep;
        auto f = midi::compositionToSmf(c, midi::SmfExportVersion::V2, &rep);
        QCOMPARE(midi::writeSmf(f), midi::writeSmf(midi::compositionToSmf(c)));  // same bytes as without a report
        QCOMPARE(rep.rewrites.size(), std::size_t(3));  // 1->2, the unison 4/5 and 6->7; 2->3 is adjacent, 8 is another key
        const auto& a = rep.rewrites[0];
        QCOMPARE(a.track, 0);
        QCOMPARE(a.trackName, std::string("strings"));
        QCOMPARE(a.pitch, 60);
        QCOMPARE(a.earlierId, StableId(1));
        QCOMPARE(a.laterId, StableId(2));
        QCOMPARE(a.earlierEnd, Tick(480));
        QCOMPARE(a.earlierNewEnd, Tick(239));
        QCOMPARE(a.laterStart, Tick(240));
        QCOMPARE(a.laterNewStart, Tick(240));
        const auto& u = rep.rewrites[1];
        QCOMPARE(u.earlierId, StableId(4));
        QCOMPARE(u.laterId, StableId(5));
        QCOMPARE(u.earlierNewEnd, Tick(1921));
        QCOMPARE(u.laterNewStart, Tick(1922));
        QCOMPARE(rep.rewrites[2].earlierNewEnd, Tick(3099));
        const auto lines = rep.describe();
        QCOMPARE(lines.size(), std::size_t(3));
        QCOMPARE(lines[0], std::string("track 1 'strings' key 60: note 1 at tick 0 ends at tick 239 instead of 480 before note 2 at tick 240"));
        QCOMPARE(lines[1], std::string("track 1 'strings' key 64: note 4 at tick 1920 ends at tick 1921 instead of 2400 before note 5, "
                                       "which restarts at tick 1922 instead of 1920"));
        // version 1 writes the stored notes as they are: nothing is rewritten, nothing reported
        midi::SmfExportReport v1;
        (void)midi::compositionToSmf(c, midi::SmfExportVersion::V1, &v1);
        QVERIFY(v1.rewrites.empty());
    }

    void bundleReturnsTheMidiRewriteReport() {
        const auto c = overlapFixture();
        QTemporaryDir dir;
        exporter::BundleOptions opt;
        opt.renderAudio = false; opt.includeVariations = false; opt.includeMusicXml = false;
        auto res = exporter::exportBundle(c, nullptr, pathToUtf8(fs::path(dir.path().toStdString())), "bundle_rewrites", opt);
        QVERIFY2(res.ok(), res.ok() ? "" : res.error().message.c_str());
        QCOMPARE(res.value().midiRewritten.size(), std::size_t(3));
        QCOMPARE(res.value().midiRewritten[0].rfind("track 1 'strings' key 60: note 1", 0), std::size_t(0));
    }

    void versionOneKeepsHistoricalBytes() {
        const auto c = overlapFixture();
        auto v1 = midi::compositionToSmf(c, midi::SmfExportVersion::V1);
        int overlaps = 0;
        auto s = spans(v1.tracks[1], overlaps);
        QVERIFY(overlaps > 0);  // the legacy writer emits the stored notes as they are
        QCOMPARE(s.size(), c.tracks[0].notes.size());
        QVERIFY(midi::writeSmf(v1) != midi::writeSmf(midi::compositionToSmf(c)));
    }

    void generatedSongHasNoOverlapsAndSameNoteCount() {
        gen::ComposeRequest r; r.preset = "progressive_trance"; r.seed = 104;
        auto c = gen::composeSong(r).value();
        auto f = midi::compositionToSmf(c);
        for (std::size_t ti = 0; ti < c.tracks.size(); ++ti) {
            int overlaps = -1;
            auto s = spans(f.tracks[ti + 1], overlaps);
            QCOMPARE(overlaps, 0);
            QCOMPARE(s.size(), c.tracks[ti].notes.size());
        }
        // the v1 writer of the same song did overlap (the REAPER finding): the fix is not vacuous
        auto v1 = midi::compositionToSmf(c, midi::SmfExportVersion::V1);
        int total = 0;
        for (std::size_t ti = 1; ti < v1.tracks.size(); ++ti) { int o = 0; spans(v1.tracks[ti], o); total += o; }
        QVERIFY(total > 0);
    }

    void productionStemsCarryPartNameFirst() {
        gen::ComposeRequest r; r.preset = "synthwave"; r.seed = 295; r.form = "intro:4,verse:8,chorus:8,outro:4";
        auto c = gen::composeSong(r).value();
        QTemporaryDir dir;
        exporter::ProductionOptions o;
        o.name = "stems_v2";
        auto res = exporter::exportProductionMidi(c, pathToUtf8(fs::path(dir.path().toStdString())), o);
        QVERIFY2(res.ok(), res.ok() ? "" : res.error().message.c_str());
        const fs::path root = pathFromUtf8(res.value().directory);
        QCOMPARE(firstTrackName(readAll(root / "stems_v2.mid")), c.title);  // full song keeps the title
        const auto metaBytes = readAll(root / "stems.json");
        auto meta = Json::parse(std::string(metaBytes.begin(), metaBytes.end())).value();
        QCOMPARE(meta["version"].asInt(), std::int64_t(3));  // stems.json 3: MG-1040 clips array
        QCOMPARE(meta["smf_export_version"].asInt(), std::int64_t(3));  // version note: 2 -> 3 (chore RP-178)
        int checked = 0;
        for (const auto& e : fs::directory_iterator(root / "stems")) {
            const auto bytes = readAll(e.path());
            const std::string name = firstTrackName(bytes);
            bool known = false;
            for (const auto& t : c.tracks) known = known || name == t.name;
            QVERIFY2(known, ("stem " + e.path().filename().string() + " starts with track name '" + name + "'").c_str());
            QVERIFY(e.path().filename().string().find(name) != std::string::npos);
            ++checked;
        }
        QCOMPARE(checked, static_cast<int>(c.tracks.size()));
    }

    void bundleTrackFilesCarryPartNameFirst() {
        gen::ComposeRequest r; r.preset = "synthwave"; r.seed = 295; r.form = "intro:4,verse:8,chorus:8,outro:4";
        auto c = gen::composeSong(r).value();
        QTemporaryDir dir;
        exporter::BundleOptions opt;
        opt.renderAudio = false; opt.includeVariations = false; opt.includeMusicXml = false;
        auto res = exporter::exportBundle(c, &r, pathToUtf8(fs::path(dir.path().toStdString())), "bundle_v2", opt);
        QVERIFY2(res.ok(), res.ok() ? "" : res.error().message.c_str());
        const fs::path root = pathFromUtf8(res.value().directory);
        QCOMPARE(firstTrackName(readAll(root / "full_composition.mid")), c.title);
        int checked = 0;
        for (const auto& e : fs::directory_iterator(root / "tracks")) {
            const std::string name = firstTrackName(readAll(e.path()));
            QVERIFY2(e.path().filename().string().find(name) != std::string::npos,
                     ("track file " + e.path().filename().string() + " starts with track name '" + name + "'").c_str());
            ++checked;
        }
        QCOMPARE(checked, static_cast<int>(c.tracks.size()));
        const auto man = readAll(root / "manifest.json");
        auto m = Json::parse(std::string(man.begin(), man.end())).value();
        QCOMPARE(m["midiExportVersion"].asInt(), std::int64_t(3));  // version note: 2 -> 3 (chore RP-178)
    }

    void reproducibilityManifestNamesTheVersion() {
        gen::ComposeRequest r; r.preset = "synthwave"; r.seed = 21;
        auto c = gen::composeSong(r).value();
        auto m = exporter::reproducibilityManifest(c, &r, {{"compiler", "test"}});
        QCOMPARE(m["midiExportVersion"].asInt(), std::int64_t(3));  // version note: 2 -> 3 (chore RP-178)
        const std::string v2 = sha256Hex(midi::writeSmf(midi::compositionToSmf(c)));
        QVERIFY(exporter::reproduce(m, v2).identical);
        // a manifest written before the version field reproduces with the version 1 writer
        Json old = Json::object();
        for (const auto& [k, v] : m.asObject())
            if (k != "midiExportVersion") old[k] = v;
        const std::string v1 = sha256Hex(midi::writeSmf(midi::compositionToSmf(c, midi::SmfExportVersion::V1)));
        auto rr = exporter::reproduce(old, v1);
        QVERIFY2(rr.identical, rr.reason.c_str());
    }
};

MG_QTEST_GUILESS_MAIN(test_smf_export_v2, TestSmfExportV2)
#include "test_smf_export_v2.moc"
