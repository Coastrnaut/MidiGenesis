// MG-1679 (CAP-0242 AC-2): requesting a higher section energy produces an offline candidate whose measured section
// energy is higher than the current one; only the section's changeable notes change, no bar passes the busiest bar,
// Accept is one undo step (refused when the song changed since), Discard changes nothing, refusals are clear.
#include "mg_test_main.h"
#include <QPushButton>
#include <QTemporaryDir>
#include <QtTest>

#include "document.h"
#include "energy_candidate_box.h"
#include "energy_curve_panel.h"
#include "mainwindow.h"
#include "midigenesis/arrange/energy_candidate.h"
#include "midigenesis/arrange/energy_curve.h"
#include "midigenesis/core/region_locks.h"

using namespace mg;
using namespace mg::gui;

namespace {
constexpr Tick kBar = 1920;  // 4/4 at 480 ppq

// Verse (bars 0-3): one quiet whole note per bar on Lead, and a locked Pad track. Chorus (bars 4-7): four loud notes
// per bar on Lead. Outro (bars 8-9): two notes per bar.
Composition fixture(int verseVelocity = 40) {
    Composition c;
    c.timeMap.setTempo(0, 120);
    c.sections = {Section{"Verse", "verse", 0, 4, 0.9, 0.5, false}, Section{"Chorus", "chorus", 4, 4, 0.9, 0.5, false},
                  Section{"Outro", "outro", 8, 2, 0.3, 0.3, false}};
    Track lead;
    lead.id = c.allocateId();
    lead.name = "Lead";
    for (int b = 0; b < 4; ++b) lead.notes.push_back({c.allocateId(), b * kBar, kBar, 60 + b, verseVelocity});
    for (int b = 4; b < 8; ++b)
        for (int q = 0; q < 4; ++q) lead.notes.push_back({c.allocateId(), b * kBar + q * 480, 480, 64 + q, 110});
    for (int b = 8; b < 10; ++b)
        for (int h = 0; h < 2; ++h) lead.notes.push_back({c.allocateId(), b * kBar + h * 960, 960, 60, 70});
    Track pad;
    pad.id = c.allocateId();
    pad.name = "Pad";
    pad.channel = 1;
    pad.locked = true;
    for (int b = 0; b < 4; ++b) pad.notes.push_back({c.allocateId(), b * kBar, kBar, 48, 50});
    c.tracks = {lead, pad};
    return c;
}

std::optional<double> sectionMeasured(const Composition& c, std::size_t i) {
    auto curve = arrange::buildEnergyCurve(c);
    if (!curve) return std::nullopt;
    return curve->sections.at(i).measuredMean;
}

std::string songText(const Composition& c) { return toJson(c).dump(); }

int undoDepth(StudioDocument* doc) {
    int n = 0;
    while (doc->canUndo()) { doc->undo(); ++n; }
    for (int i = 0; i < n; ++i) doc->redo();
    return n;
}

MainWindow::Options opts(QTemporaryDir& d) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.extensionDir = d.filePath("extensions");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.shell = QStringLiteral("studio2");
    return o;
}
}  // namespace

class TestEnergyCandidate : public QObject {
    Q_OBJECT
private slots:
    void candidateRaisesSection() {
        const Composition song = fixture();
        const double before = *sectionMeasured(song, 0);
        auto c = arrange::makeEnergyCandidate(song, 0, 0.9);
        QVERIFY2(c.ok(), c.ok() ? "" : c.error().message.c_str());
        QVERIFY(c->after > c->before);
        QCOMPARE(c->before, before);
        QCOMPARE(*sectionMeasured(c->song, 0), c->after);  // the panel's own measure, same scale
        QCOMPARE(*sectionMeasured(c->song, 1), *sectionMeasured(song, 1));
        QCOMPARE(*sectionMeasured(c->song, 2), *sectionMeasured(song, 2));
        QCOMPARE(c->song.tracks[1].notes, song.tracks[1].notes);  // locked Pad unchanged
        for (const auto& n : song.tracks[0].notes)
            if (n.start >= 4 * kBar) {  // outside the Verse: identical
                const auto it = std::find_if(c->song.tracks[0].notes.begin(), c->song.tracks[0].notes.end(), [&](const Note& x) { return x.id == n.id; });
                QVERIFY(it != c->song.tracks[0].notes.end());
                QCOMPARE(*it, n);
            }
        QVERIFY(c->velocityFactor > 1.0);
        QCOMPARE(c->song.sections, song.sections);
        // Velocities already at the maximum: only splits can raise the section.
        const Composition loud = fixture(127);
        auto s = arrange::makeEnergyCandidate(loud, 0, 0.9);
        QVERIFY2(s.ok(), s.ok() ? "" : s.error().message.c_str());
        QVERIFY(s->splits > 0);
        QVERIFY(s->after > s->before);
        QCOMPARE(*sectionMeasured(s->song, 1), *sectionMeasured(loud, 1));
    }

    void acceptDiscardStale() {
        QTemporaryDir d;
        MainWindow w(opts(d));
        w.document()->loadSong(fixture(), QStringLiteral("fixture"));
        auto* panel = w.findChild<EnergyCurvePanel*>();
        QVERIFY(panel);
        auto req = arrange::requestEnergyGeneration(w.document()->comp(), 0);
        QVERIFY(req.ok());
        const Composition original = w.document()->comp();
        const int base = undoDepth(w.document());
        emit panel->generationRequested(req.value());  // the panel's "Request generation"
        auto* box = w.findChild<EnergyCandidateBox*>(QStringLiteral("energyCandidateBox"));
        QVERIFY(box);
        QVERIFY(box->candidate().has_value());
        QVERIFY(box->candidate()->after > box->candidate()->before);
        QCOMPARE(songText(w.document()->comp()), songText(original));  // nothing changes before Accept
        // Discard: the song and the undo history are unchanged.
        box->findChild<QPushButton*>(QStringLiteral("energyCandidateDiscard"))->click();
        QVERIFY(!box->candidate());
        QCOMPARE(songText(w.document()->comp()), songText(original));
        QCOMPARE(undoDepth(w.document()), base);
        // Accept: one undo step, the song is the candidate.
        emit panel->generationRequested(req.value());
        const std::string expected = songText(box->candidate()->song);
        box->findChild<QPushButton*>(QStringLiteral("energyCandidateAccept"))->click();
        QCOMPARE(songText(w.document()->comp()), expected);
        QCOMPARE(undoDepth(w.document()), base + 1);
        QVERIFY(*sectionMeasured(w.document()->comp(), 0) > *sectionMeasured(original, 0));
        w.document()->undo();
        QCOMPARE(songText(w.document()->comp()), songText(original));
        // Stale: the song changes after the candidate was made.
        emit panel->generationRequested(req.value());
        QVERIFY(box->candidate().has_value());
        QVERIFY(w.document()->apply(QStringLiteral("edit"), [](Composition& c) {
            c.tracks[0].notes[0].pitch += 1;
            return okStatus();
        }));
        const Composition edited = w.document()->comp();
        QString err;
        QVERIFY(!box->accept(&err));
        QCOMPARE(err, QStringLiteral("The song changed since this candidate was made; request it again."));
        QCOMPARE(songText(w.document()->comp()), songText(edited));
    }

    void refusals() {
        const Composition song = fixture();
        auto notAbove = arrange::makeEnergyCandidate(song, 1, 0.2);
        QVERIFY(!notAbove.ok());
        QCOMPARE(notAbove.error().code, std::string("energy.not_above"));
        QCOMPARE(notAbove.error().message, std::string("The target is not above the measured energy; nothing to raise."));
        Composition onlyLocked = song;
        onlyLocked.tracks[0].locked = true;
        auto noMaterial = arrange::makeEnergyCandidate(onlyLocked, 0, 0.9);
        QVERIFY(!noMaterial.ok());
        QCOMPARE(noMaterial.error().code, std::string("energy.no_material"));
        QCOMPARE(noMaterial.error().message, std::string("No notes in this section can be changed."));
        Composition locked = song;
        locked.sections[0].locked = true;
        auto lockedSection = arrange::makeEnergyCandidate(locked, 0, 0.9);
        QVERIFY(!lockedSection.ok());
        QCOMPARE(lockedSection.error().code, std::string("energy.locked"));
        // Verse lead notes already at velocity 127 and too short to split: nothing can rise.
        Composition stuck = song;
        for (auto& n : stuck.tracks[0].notes)
            if (n.start < 4 * kBar) { n.velocity = 127; n.duration = 200; }
        auto noHeadroom = arrange::makeEnergyCandidate(stuck, 0, 0.9);
        QVERIFY(!noHeadroom.ok());
        QCOMPARE(noHeadroom.error().code, std::string("energy.no_headroom"));
        QCOMPARE(noHeadroom.error().message, std::string("This section cannot get louder or busier without changing the energy scale."));
        auto bad = arrange::makeEnergyCandidate(song, 9, 0.9);
        QVERIFY(!bad.ok());
        QCOMPARE(bad.error().code, std::string("energy.bad_section"));
    }

    // FR-001: notes under a note region lock stay as they are; the other notes of the section still rise.
    void regionLockedNotesStay() {
        Composition song = fixture();
        RegionLock lock;
        lock.id = "rl1";
        lock.start = 0;
        lock.end = 2 * kBar;
        lock.tracks = {song.tracks[0].id};
        lock.kinds = kRegionNotes;
        lock.reason = "keep these bars";
        QVERIFY(setRegionLocks(song, {lock}).ok());
        auto c = arrange::makeEnergyCandidate(song, 0, 0.9);
        QVERIFY2(c.ok(), c.ok() ? "" : c.error().message.c_str());
        QVERIFY(c->after > c->before);
        const auto starting = [](const Composition& x, Tick from, Tick to) {
            std::vector<Note> out;
            for (const auto& n : x.tracks[0].notes)
                if (n.start >= from && n.start < to) out.push_back(n);
            return out;
        };
        QCOMPARE(starting(song, 0, 2 * kBar).size(), std::size_t(2));
        QVERIFY(starting(c->song, 0, 2 * kBar) == starting(song, 0, 2 * kBar));
        QVERIFY(starting(c->song, 2 * kBar, 4 * kBar) != starting(song, 2 * kBar, 4 * kBar));
        // the whole section under the lock: nothing in it can be changed
        lock.end = 4 * kBar;
        QVERIFY(setRegionLocks(song, {lock}).ok());
        const auto none = arrange::makeEnergyCandidate(song, 0, 0.9);
        QVERIFY(!none.ok());
        QCOMPARE(none.error().code, std::string("energy.no_material"));
    }
};

MG_QTEST_MAIN(test_energy_candidate, TestEnergyCandidate)
#include "test_energy_candidate.moc"
