// MG-446 arrangement phase integration at studio level (offscreen): an on-disk song workspace (SQLite) is planned
// (constraints, energy target), rearranged through the studio document and the phase's panels (section move as one
// gesture, template alternative via ArrangementTemplatePanel, intro region lock via RegionLockPanel), closed, and
// reopened by a new studio document on the same directory; tokens, constraints, region lock and branch provenance
// survive; the production MIDI export of the reopened song has a conductor first track without notes, the exact end
// tick and duration, and an existing destination is refused.
#include "mg_test_main.h"
#include <QComboBox>
#include <QFile>
#include <QLineEdit>
#include <QTemporaryDir>
#include <QtTest>
#include <memory>

#include "arrangement_template_panel.h"
#include "document.h"
#include "midigenesis/arrange/section_edit.h"
#include "midigenesis/core/region_locks.h"
#include "midigenesis/export/production_midi.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/service.h"
#include "region_lock_panel.h"

using namespace mg;
using namespace mg::gui;

namespace {
constexpr Tick B = 1920;
Composition fixture() {
    Composition c;
    c.title = "studio integration";
    c.timeMap.setTempo(0, 120);
    const char* types[] = {"intro", "verse", "chorus", "verse", "chorus", "outro"};
    for (int i = 0; i < 6; ++i) {
        Section s;
        s.label = std::string(types[i]) + std::to_string(i);
        s.type = types[i];
        s.startBar = i * 8;
        s.bars = 8;
        s.energy = 0.15 * (i + 1);
        c.sections.push_back(s);
    }
    const TrackRole roles[] = {TrackRole::Lead, TrackRole::Bass, TrackRole::Pad, TrackRole::Drums};
    for (int t = 0; t < 4; ++t) {
        Track tr;
        tr.id = c.allocateId();
        tr.name = roleName(roles[t]);
        tr.role = roles[t];
        tr.channel = roles[t] == TrackRole::Drums ? kPercussionChannel : t;
        for (int bar = 0; bar < 48; ++bar)
            for (int beat = 0; beat < 4; ++beat) tr.notes.push_back({c.allocateId(), bar * B + beat * 480, 240, 40 + 7 * t + beat, 80});
        c.tracks.push_back(tr);
    }
    return c;
}
}  // namespace

class TestArrangementIntegration : public QObject {
    Q_OBJECT
private slots:
    void planRearrangeRestartExport() {
        QTemporaryDir dir;
        const QString wsDir = dir.filePath("song.mgworkspace");
        QString mainToken, altBranch;
        std::vector<orch::IntentConstraint> constraints;
        {
            auto doc = std::make_unique<StudioDocument>();
            QVERIFY(doc->attachWorkspace(wsDir).ok());
            QVERIFY(doc->apply("seed", [](Composition& c) {
                c = fixture();
                return okStatus();
            }));
            // plan: constraints (kind constraints) and an energy target
            constraints.resize(1);
            constraints[0].id = "length";
            constraints[0].kind = orch::ConstraintKind::Duration;
            constraints[0].value = "96 seconds";
            constraints[0].hard = true;
            auto* bridge = doc->bridge();
            auto env = ws::withConstraints(bridge->head().envelope, constraints);
            QVERIFY(env.ok());
            QVERIFY(bridge->commitEnvelope(env.value(), ws::ChangeKind::Constraints, bridge->token(), "plan").ok());
            QVERIFY(doc->apply("chorus target", [](Composition& c) {
                c.sections[2].energy = 0.9;
                return okStatus();
            }));
            // rearrange: move the outro before the second chorus (one gesture)
            QVERIFY(doc->apply("move outro", [](Composition& c) {
                arrange::SectionEditRequest r;
                r.op = arrange::SectionOp::Move;
                r.section = 5;
                r.value = 4;
                auto pv = arrange::previewSectionEdit(c, r);
                if (!pv.ok()) return Status(pv.error());
                return arrange::commitSectionEdit(c, r, pv->baseFingerprint);
            }));
            // template alternative through the panel (attached: an alternative branch)
            {
                ArrangementTemplatePanel panel(doc.get());
                QVERIFY(panel.selectTemplate("pop"));
                QVERIFY2(panel.createAlternative(), qPrintable(panel.statusText()));
                altBranch = panel.lastBranch();
            }
            // intro region lock through the panel
            {
                RegionLockPanel panel(doc.get());
                panel.findChild<QComboBox*>("regionLockScope")->setCurrentIndex(0);
                panel.findChild<QComboBox*>("regionLockSection")->setCurrentIndex(0);
                panel.findChild<QLineEdit*>("regionLockReason")->setText("approved intro");
                QVERIFY2(panel.addLock(), qPrintable(panel.statusText()));
            }
            mainToken = doc->revisionToken();
        }  // the studio document is closed: workspace lock released, nothing kept in memory

        // restart: a new studio document on the same directory
        StudioDocument doc;
        QVERIFY(doc.attachWorkspace(wsDir).ok());
        QVERIFY(!doc.workspaceReadOnly());
        QCOMPARE(doc.revisionToken(), mainToken);
        auto* svc = doc.workspaceService();
        auto head = svc->snapshot("main");
        QVERIFY(head.ok());
        QVERIFY(head->envelope.constraints == constraints);
        auto locks = regionLocksOf(doc.comp());
        QVERIFY(locks.ok() && locks->size() == 1 && locks->front().reason == "approved intro");
        auto alt = svc->snapshot(altBranch.toStdString());
        QVERIFY(alt.ok());
        QCOMPARE(alt->branch.kind, ws::BranchKind::Alternative);
        QCOMPARE(alt->revision.author, std::string("user"));
        QVERIFY(alt->branch.forkedFrom.has_value());
        QVERIFY(alt->envelope.constraints == constraints);
        // the outro moved before the second chorus
        QCOMPARE(QString::fromStdString(doc.comp().sections[4].label), QStringLiteral("outro5"));
        QCOMPARE(doc.comp().sections[4].startBar, 32);

        // export the reopened full song
        const QString out = dir.filePath("exports");
        QVERIFY(QDir().mkpath(out));
        exporter::ProductionOptions opt;
        opt.name = "full_song";
        auto res = exporter::exportProductionMidi(doc.comp(), out.toStdString(), opt);
        QVERIFY2(res.ok(), res.ok() ? "" : res.error().message.c_str());
        auto bytes = midi::readFileBytes(res->directory + "/full_song.mid");
        QVERIFY(bytes.ok());
        auto smf = midi::readSmf(bytes.value());
        QVERIFY(smf.ok());
        Tick conductorEnd = -1;
        int conductorNotes = 0, tempo = 0;
        for (const auto& ev : smf->tracks.front().events) {
            if (ev.isMeta() && ev.metaType == 0x2F) conductorEnd = ev.tick;
            if (ev.isMeta() && ev.metaType == 0x51) ++tempo;
            if (!ev.isMeta() && !ev.isSysEx() && (ev.kind() == 0x90 || ev.kind() == 0x80)) ++conductorNotes;
        }
        QCOMPARE(conductorNotes, 0);
        QVERIFY(tempo >= 1);
        QCOMPARE(int(smf->tracks.size()), int(doc.comp().tracks.size()) + 1);
        QCOMPARE(conductorEnd, Tick(48) * B);                      // 48 bars exactly
        QCOMPARE(doc.comp().timeMap.tickToSeconds(conductorEnd), 96.0);  // 48 bars of 4/4 at 120 BPM
        // an existing destination is never overwritten
        auto again = exporter::exportProductionMidi(doc.comp(), out.toStdString(), opt);
        QVERIFY(!again.ok());
        QCOMPARE(doc.revisionToken(), mainToken);  // exporting is a derivative, not a new version
    }
};

MG_QTEST_MAIN(test_arrangement_integration, TestArrangementIntegration)
#include "test_arrangement_integration.moc"
