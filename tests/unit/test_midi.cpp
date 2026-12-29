// MG-014 reader, MG-015 writer, MG-016 controllers, MG-017 import, MG-018 validation/fuzz.
#include "mg_test_main.h"
#include <QtTest>

#include "midigenesis/core/random.h"
#include "midigenesis/core/validate.h"
#include "midigenesis/midi/smf.h"

using namespace mg;
using namespace mg::midi;
using Bytes = std::vector<std::uint8_t>;

namespace {
Bytes header(int format, int ntrks, int div) {
    return {'M', 'T', 'h', 'd', 0, 0, 0, 6, 0, static_cast<std::uint8_t>(format), 0, static_cast<std::uint8_t>(ntrks),
            static_cast<std::uint8_t>(div >> 8), static_cast<std::uint8_t>(div & 0xFF)};
}
Bytes track(const Bytes& body) {
    Bytes t = {'M', 'T', 'r', 'k', 0, 0, static_cast<std::uint8_t>(body.size() >> 8), static_cast<std::uint8_t>(body.size() & 0xFF)};
    t.insert(t.end(), body.begin(), body.end());
    return t;
}
Bytes cat(Bytes a, const Bytes& b) { a.insert(a.end(), b.begin(), b.end()); return a; }
}  // namespace

class TestMidi : public QObject {
    Q_OBJECT
private slots:
    void vlq() {
        const std::pair<std::uint32_t, Bytes> cases[] = {
            {0, {0x00}}, {0x40, {0x40}}, {0x7F, {0x7F}}, {0x80, {0x81, 0x00}}, {0x2000, {0xC0, 0x00}},
            {0x3FFF, {0xFF, 0x7F}}, {0x4000, {0x81, 0x80, 0x00}}, {0x0FFFFFFF, {0xFF, 0xFF, 0xFF, 0x7F}}};
        for (const auto& [v, enc] : cases) {
            Bytes out;
            writeVlq(out, v);
            QCOMPARE(out, enc);
            std::size_t p = 0;
            QCOMPARE(readVlq(enc, p, enc.size()).value(), v);
        }
        Bytes bad = {0xFF, 0xFF, 0xFF, 0xFF, 0x01};
        std::size_t p = 0;
        QVERIFY(!readVlq(bad, p, bad.size()).ok());
    }
    void format0RunningStatusAndNoteOffVariants() {
        // Hand-assembled format 0: tempo, note-on C4, running-status note-on vel 0 (=off), 0x80 note-off for E4.
        Bytes body = {0x00, 0xFF, 0x51, 0x03, 0x07, 0xA1, 0x20,  // 120 BPM
                      0x00, 0x90, 60, 100,                       // C4 on
                      0x00, 64, 90,                              // running status E4 on
                      0x83, 0x60, 60, 0,                         // +480 C4 vel0 off (running)
                      0x00, 0x80, 64, 0x40,                      // E4 explicit off
                      0x00, 0xFF, 0x2F, 0x00};
        auto bytes = cat(header(0, 1, 480), track(body));
        auto smf = readSmf(bytes);
        QVERIFY2(smf.ok(), smf.ok() ? "" : smf.error().message.c_str());
        ImportReport rep;
        auto c = smfToComposition(smf.value(), rep);
        QVERIFY(c.ok());
        QCOMPARE(c.value().tracks.size(), std::size_t(1));
        const auto& notes = c.value().tracks[0].notes;
        QCOMPARE(notes.size(), std::size_t(2));
        QCOMPARE(notes[0].pitch, 60);
        QCOMPARE(notes[0].duration, Tick(480));
        QCOMPARE(notes[1].pitch, 64);
        QCOMPARE(notes[1].velocity, 90);
        QCOMPARE(c.value().timeMap.microsAt(0), 500000u);
        QVERIFY(rep.warnings.empty());
    }
    void malformedFixtures() {
        Bytes okBody = {0x00, 0x90, 60, 100, 0x10, 0x80, 60, 0, 0x00, 0xFF, 0x2F, 0x00};
        struct Case { const char* name; Bytes bytes; const char* code; };
        Bytes truncatedEvent = cat(header(0, 1, 480), track({0x00, 0x90, 60}));
        Bytes lenTooLong = cat(header(0, 1, 480), Bytes{'M', 'T', 'r', 'k', 0, 0, 0x10, 0x00, 0x00});
        Bytes noEot = cat(header(0, 1, 480), track({0x00, 0x90, 60, 100}));
        Bytes metaOverrun = cat(header(0, 1, 480), track({0x00, 0xFF, 0x01, 0x7F, 'a', 0x00, 0xFF, 0x2F, 0x00}));
        Bytes noRunning = cat(header(0, 1, 480), track({0x00, 60, 100, 0x00, 0xFF, 0x2F, 0x00}));
        Bytes badData = cat(header(0, 1, 480), track({0x00, 0x90, 0xC0, 100, 0x00, 0xFF, 0x2F, 0x00}));
        Bytes smpte = cat(header(0, 1, 0xE728), track(okBody));
        Bytes missingTrack = header(1, 2, 480);
        Bytes realtime = cat(header(0, 1, 480), track({0x00, 0xF8, 0x00, 0xFF, 0x2F, 0x00}));
        Bytes longVlq = cat(header(0, 1, 480), track({0xFF, 0xFF, 0xFF, 0xFF, 0x00}));
        std::vector<Case> cases = {
            {"empty", {}, "midi.truncated"},
            {"bad magic", cat(Bytes{'R', 'I', 'F', 'F'}, Bytes(10, 0)), "midi.bad_header"},
            {"truncated event", truncatedEvent, "midi.truncated"},
            {"chunk length > file", lenTooLong, "midi.truncated"},
            {"missing EOT", noEot, "midi.missing_eot"},
            {"meta overrun", metaOverrun, "midi.truncated"},
            {"no running status", noRunning, "midi.running_status"},
            {"high-bit data", badData, "midi.bad_data"},
            {"SMPTE", smpte, "midi.smpte_division"},
            {"missing track", missingTrack, "midi.truncated"},
            {"realtime byte", realtime, "midi.bad_status"},
            {"5-byte vlq", longVlq, "midi.bad_vlq"},
        };
        for (const auto& c : cases) {
            auto r = readSmf(c.bytes);
            QVERIFY2(!r.ok(), c.name);
            QVERIFY2(r.error().code == c.code, (std::string(c.name) + " got " + r.error().code).c_str());
        }
        ReadLimits lim;
        lim.maxEventsTotal = 1;
        QCOMPARE(QString::fromStdString(readSmf(cat(header(0, 1, 480), track(okBody)), lim).error().code), QString("midi.too_many_events"));
        lim = {};
        lim.maxFileBytes = 10;
        QCOMPARE(QString::fromStdString(readSmf(cat(header(0, 1, 480), track(okBody)), lim).error().code), QString("midi.too_large"));
    }
    // MG-014 FR-003: a meta event and a SysEx end running status; a data byte after them is refused, never read as a note.
    void metaAndSysExCancelRunningStatus() {
        const Bytes noteOn = {0x00, 0x90, 60, 100};
        const Bytes runningOff = {0x10, 60, 0, 0x00, 0xFF, 0x2F, 0x00};
        QVERIFY(readSmf(cat(header(0, 1, 480), track(cat(noteOn, runningOff)))).ok());  // control: running status holds without them
        for (const Bytes& between : {Bytes{0x00, 0xFF, 0x01, 0x01, 'a'}, Bytes{0x00, 0xF0, 0x02, 0x7E, 0xF7}, Bytes{0x00, 0xF7, 0x01, 0x7E}}) {
            auto r = readSmf(cat(header(0, 1, 480), track(cat(cat(noteOn, between), runningOff))));
            QVERIFY(!r.ok());
            QCOMPARE(QString::fromStdString(r.error().code), QString("midi.running_status"));
        }
    }
    void unknownChunkSkipped() {
        Bytes body = {0x00, 0xFF, 0x2F, 0x00};
        Bytes junk = {'X', 'F', 'I', 'H', 0, 0, 0, 2, 0xAA, 0xBB};
        auto r = readSmf(cat(cat(header(0, 1, 96), junk), track(body)));
        QVERIFY(r.ok());
    }
    void writerType1ReadbackWithIndependentParse() {
        Composition c;
        c.title = "W";
        c.timeMap.setTempo(0, 128);
        c.timeMap.setMeter(2, 3, 4);
        c.key = {2, "minor"};
        Track lead; lead.id = c.allocateId(); lead.role = TrackRole::Lead; lead.channel = 0; lead.program = 81;
        lead.notes = {{c.allocateId(), 0, 480, 62, 100}, {c.allocateId(), 480, 240, 65, 80}};
        Track drums; drums.id = c.allocateId(); drums.role = TrackRole::Drums; drums.channel = 9;
        drums.notes = {{c.allocateId(), 0, 120, 36, 120}, {c.allocateId(), 960, 120, 38, 110}};
        c.tracks = {lead, drums};
        Bytes bytes = writeSmf(compositionToSmf(c));
        // Independent byte-level checks (not via readSmf).
        QCOMPARE(bytes[9], std::uint8_t(1));                 // format 1
        QCOMPARE(bytes[11], std::uint8_t(3));                // conductor + 2 tracks
        QCOMPARE((bytes[12] << 8) | bytes[13], 480);
        auto findSeq = [&](const Bytes& seq) { return std::search(bytes.begin(), bytes.end(), seq.begin(), seq.end()) != bytes.end(); };
        std::uint32_t us = TempoChange::microsFromBpm(128);
        QVERIFY(findSeq({0xFF, 0x51, 0x03, static_cast<std::uint8_t>(us >> 16), static_cast<std::uint8_t>(us >> 8), static_cast<std::uint8_t>(us)}));
        QVERIFY(findSeq({0xFF, 0x58, 0x04, 3, 2, 24, 8}));  // 3/4 time signature
        QVERIFY(findSeq({0xFF, 0x59, 0x02, 0xFF, 0x01}));   // D minor: 1 flat, minor
        QVERIFY(findSeq({0x99, 36, 120}));                  // drums on channel 10
        QVERIFY(findSeq({0xC0, 81}));                       // program change
        int eots = 0;
        for (std::size_t i = 0; i + 2 < bytes.size(); ++i) if (bytes[i] == 0xFF && bytes[i + 1] == 0x2F && bytes[i + 2] == 0) ++eots;
        QCOMPARE(eots, 3);
        // Semantic readback
        ImportReport rep;
        auto back = smfToComposition(readSmf(bytes).value(), rep);
        QVERIFY(back.ok());
        QCOMPARE(back.value().tracks.size(), std::size_t(2));
        QCOMPARE(back.value().tracks[1].channel, 9);
        QCOMPARE(back.value().tracks[1].role, TrackRole::Drums);
        QCOMPARE(back.value().tracks[0].notes[1].start, Tick(480));
        QCOMPARE(back.value().timeMap.meterAtBar(2).numerator, 3);
        QCOMPARE(back.value().key.tonic, 2);
        QCOMPARE(back.value().key.scale, std::string("minor"));
    }
    // MG-015 FR-002, FR-003: section markers at their bar and the track names, read as bytes and with their ticks.
    void writerWritesMarkersAndTrackNames() {
        Composition c;
        Track t; t.id = c.allocateId(); t.name = "Glass"; t.role = TrackRole::Lead; t.program = 81;
        t.notes = {{c.allocateId(), 0, 4 * 1920, 62, 100}};
        Track unnamed; unnamed.id = c.allocateId(); unnamed.role = TrackRole::Bass; unnamed.channel = 1; unnamed.program = 33;
        unnamed.notes = {{c.allocateId(), 0, 480, 38, 100}};
        c.tracks = {t, unnamed};
        c.sections = {{"Verse", "verse", 0, 1}, {"Lift", "chorus", 1, 3}};
        const auto smf = compositionToSmf(c);
        const Bytes bytes = writeSmf(smf);
        auto findSeq = [&](const Bytes& seq) { return std::search(bytes.begin(), bytes.end(), seq.begin(), seq.end()) != bytes.end(); };
        QVERIFY(findSeq({0xFF, 0x06, 5, 'V', 'e', 'r', 's', 'e'}));
        QVERIFY(findSeq({0x8F, 0x00, 0xFF, 0x06, 4, 'L', 'i', 'f', 't'}));  // 1920 ticks (one 4/4 bar) after the marker before it
        QVERIFY(findSeq({0x00, 0xFF, 0x03, 5, 'G', 'l', 'a', 's', 's'}));
        const std::string role = roleName(TrackRole::Bass);  // a track without a name carries its role
        Bytes roleMeta = {0x00, 0xFF, 0x03, static_cast<std::uint8_t>(role.size())};
        roleMeta.insert(roleMeta.end(), role.begin(), role.end());
        QVERIFY(findSeq(roleMeta));
    }
    void controllersRoundTripAndOrdering() {
        Composition c;
        Track t; t.id = c.allocateId(); t.role = TrackRole::Piano; t.channel = 2; t.program = 0;
        t.controls = {{0, ControlType::ControlChange, 64, 127}, {0, ControlType::ProgramChange, 5, 0},
                      {100, ControlType::PitchBend, 0, -8192}, {150, ControlType::ProgramChange, 7, 0}, {200, ControlType::PitchBend, 0, 8191},
                      {300, ControlType::ChannelPressure, 0, 77}, {400, ControlType::PolyPressure, 60, 33},
                      {480, ControlType::ControlChange, 64, 0}};
        t.notes = {{c.allocateId(), 0, 480, 60, 90}, {c.allocateId(), 480, 480, 60, 90}};
        c.tracks.push_back(t);
        auto smf = compositionToSmf(c);
        Bytes b1 = writeSmf(smf);
        QCOMPARE(writeSmf(readSmf(b1).value()), b1);  // stable re-serialization
        auto parsed = readSmf(b1).value();
        // same-tick ordering at 480: note-off (prev note) before note-on, CC before notes
        const auto& ev = parsed.tracks[1].events;
        int lastRank = -1; Tick lastTick = -1;
        for (const auto& e : ev) {
            if (e.tick != lastTick) { lastTick = e.tick; lastRank = -1; }
            QVERIFY(eventOrderRank(e) >= lastRank);
            lastRank = eventOrderRank(e);
        }
        ImportReport rep;
        auto back = smfToComposition(parsed, rep).value();
        const auto& ctl = back.tracks[0].controls;
        auto count = [&](ControlType ty) { return std::count_if(ctl.begin(), ctl.end(), [&](const ControlEvent& e) { return e.type == ty; }); };
        QCOMPARE(count(ControlType::PitchBend), 2);
        QCOMPARE(count(ControlType::ChannelPressure), 1);
        QCOMPARE(count(ControlType::PolyPressure), 1);
        // MG-016 SC-001: the program changes and the control changes come back too, each kind with its values.
        QCOMPARE(back.tracks[0].program, 5);  // the change at tick 0 is the part's program
        auto holds = [&](const ControlEvent& want) { return std::find(ctl.begin(), ctl.end(), want) != ctl.end(); };
        QVERIFY(holds({150, ControlType::ProgramChange, 7, 0}));
        QCOMPARE(count(ControlType::ControlChange), 2);
        QVERIFY(holds({0, ControlType::ControlChange, 64, 127}));
        QVERIFY(holds({480, ControlType::ControlChange, 64, 0}));
        QVERIFY(holds({300, ControlType::ChannelPressure, 0, 77}));
        QVERIFY(holds({400, ControlType::PolyPressure, 60, 33}));
        QVERIFY(std::any_of(ctl.begin(), ctl.end(), [](const ControlEvent& e) { return e.type == ControlType::PitchBend && e.b == -8192; }));
        QVERIFY(std::any_of(ctl.begin(), ctl.end(), [](const ControlEvent& e) { return e.type == ControlType::PitchBend && e.b == 8191; }));
        QCOMPARE(back.tracks[0].notes.size(), std::size_t(2));
        // out-of-range controller data rejected by validation
        Composition bad = c;
        bad.tracks[0].controls.push_back({10, ControlType::ControlChange, 7, 200});
        bad.tracks[0].controls.push_back({10, ControlType::PitchBend, 0, 9000});
        auto d = validateComposition(bad);
        QCOMPARE(std::count_if(d.begin(), d.end(), [](const Diagnostic& x) { return x.code == "score.invalid_control"; }), 2);
    }
    void importWarningsNoSilentLoss() {
        Bytes body = {0x00, 0xF0, 0x03, 0x7E, 0x09, 0xF7,       // SysEx
                      0x00, 0xFF, 0x05, 0x02, 'l', 'a',         // lyric meta
                      0x00, 0x80, 61, 0,                        // unmatched note-off
                      0x00, 0x90, 62, 90,                       // dangling note-on
                      0x83, 0x60, 0xFF, 0x2F, 0x00};
        auto smf = readSmf(cat(header(0, 1, 480), track(body)));
        QVERIFY(smf.ok());
        ImportReport rep;
        auto c = smfToComposition(smf.value(), rep);
        QVERIFY(c.ok());
        QVERIFY(rep.hasWarning("import.sysex_dropped"));
        QVERIFY(rep.hasWarning("import.meta_unsupported"));
        QVERIFY(rep.hasWarning("import.unmatched_note_off"));
        QVERIFY(rep.hasWarning("import.dangling_note_on"));
        QCOMPARE(rep.droppedSysEx, 1);
        QCOMPARE(c.value().tracks[0].notes[0].duration, Tick(480));
    }
    // MG-017 FR-001: of two sounding notes of one pitch the first note-off ends the one struck first.
    void overlappingSamePitchPairsFirstInFirstOut() {
        Bytes body = {0x00, 0x90, 60, 100, 0x60, 0x90, 60, 50, 0x60, 0x80, 60, 0, 0x30, 0x80, 60, 0, 0x00, 0xFF, 0x2F, 0x00};
        ImportReport rep;
        auto c = smfToComposition(readSmf(cat(header(0, 1, 96), track(body))).value(), rep).value();
        const auto& notes = c.tracks[0].notes;
        QCOMPARE(notes.size(), std::size_t(2));
        auto struck = [&](int velocity) { return *std::find_if(notes.begin(), notes.end(), [&](const Note& n) { return n.velocity == velocity; }); };
        QCOMPARE(struck(100).start, Tick(0));
        QCOMPARE(struck(100).end() - struck(100).start, 2 * struck(50).start);  // 192 of 96 a quarter
        QCOMPARE(struck(50).duration * 2, struck(50).start * 3);                // 144 of 96 a quarter
        QVERIFY(rep.hasWarning("import.duplicate_note"));
    }
    void format0MultiChannelSplit() {
        Bytes body = {0x00, 0x90, 60, 90, 0x00, 0x99, 36, 100, 0x60, 0x80, 60, 0, 0x00, 0x89, 36, 0, 0x00, 0xFF, 0x2F, 0x00};
        ImportReport rep;
        auto c = smfToComposition(readSmf(cat(header(0, 1, 96), track(body))).value(), rep).value();
        QCOMPARE(c.tracks.size(), std::size_t(2));
        QVERIFY(c.findTrackByRole(TrackRole::Drums) != nullptr);
    }
    void seededFuzzNeverCrashes() {
        // Mutate a valid file with seeded random corruption; parser must return ok or typed error, never crash/hang.
        Composition c;
        Track t; t.id = c.allocateId(); t.channel = 0; t.role = TrackRole::Lead;
        for (int i = 0; i < 32; ++i) t.notes.push_back({c.allocateId(), i * 120, 100, 50 + i, 80});
        t.controls.push_back({0, ControlType::ControlChange, 7, 100});
        c.tracks.push_back(t);
        const Bytes base = writeSmf(compositionToSmf(c));
        RandomStream rng(20261129);
        int ok = 0, errors = 0;
        for (int iter = 0; iter < 3000; ++iter) {
            Bytes b = base;
            int muts = rng.range(1, 8);
            for (int m = 0; m < muts; ++m) {
                int op = rng.range(0, 2);
                std::size_t pos = static_cast<std::size_t>(rng.below(b.size()));
                if (op == 0) b[pos] = static_cast<std::uint8_t>(rng.below(256));
                else if (op == 1) b.resize(pos);
                else b.insert(b.begin() + static_cast<std::ptrdiff_t>(pos), static_cast<std::uint8_t>(rng.below(256)));
                if (b.empty()) break;
            }
            auto r = readSmf(b);
            if (r.ok()) {
                ++ok;
                ImportReport rep;
                auto comp = smfToComposition(r.value(), rep);
                if (comp.ok()) (void)validateComposition(comp.value());
            } else {
                ++errors;
                QVERIFY(!r.error().code.empty());
            }
        }
        QVERIFY(ok + errors == 3000);
        QVERIFY(errors > 0);
    }
    void validatorDiagnostics() {
        Composition c;
        Track t; t.id = 1; t.channel = 16; t.role = TrackRole::Lead;
        t.notes = {{2, 0, Tick(1) << 40, 60, 90}};
        c.tracks.push_back(t);
        auto d = validateComposition(c);
        QVERIFY(hasErrors(d));
        QVERIFY(QString::fromStdString(formatDiagnostics(d)).contains("score.invalid_channel"));
        QVERIFY(QString::fromStdString(formatDiagnostics(d)).contains("score.extreme_duration"));
        ValidationOptions opt; opt.maxEvents = 1;
        auto d2 = validateComposition(c, opt);
        QVERIFY(std::any_of(d2.begin(), d2.end(), [](const Diagnostic& x) { return x.code == "score.too_many_events"; }));
    }
};

MG_QTEST_GUILESS_MAIN(test_midi, TestMidi)
#include "test_midi.moc"
