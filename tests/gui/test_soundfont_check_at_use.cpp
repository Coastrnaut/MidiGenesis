// MG-4052: a SoundFont replaced on disk after its approval, with the studio still open, is not played or exported
// unnoticed. The person's way, offscreen: the Instrument preview panel's own fields and buttons approve a synthetic
// SoundFont with the substitute FluidSynth library (no real SoundFont, nothing downloaded or sent); the file is then
// replaced and each use (Preview, Play, paused load, meters, key audition, instrument audition, export) must use the
// oscillator with the fallback banner already shown when the transport first changes. Writing the approved file back
// gives FluidSynth again; a deleted file gives soundfont.missing; a settled file is not read again. A planted
// observation made from the result kept before the replacement (the code before the fix) must fail the oracle.
#include "mg_test_main.h"
#include <QAbstractButton>
#include <QComboBox>
#include <QDir>
#include <QFile>
#include <QLabel>
#include <QLineEdit>
#include <QSpinBox>
#include <QStatusBar>
#include <QTemporaryDir>
#include <QtTest>

#include "instrument_browser.h"
#include "instrument_preview.h"
#include "key_audition.h"
#include "mainwindow.h"
#include "midigenesis/export/fluidsynth.h"
#include "midigenesis/generators/song.h"
#include "midigenesis/qt/fluidsynth_loader.h"

using namespace mg;
using namespace mg::gui;

namespace {
MainWindow::Options opts(QTemporaryDir& d) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.autosaveMs = 0;
    o.audioDevice = false;
    return o;
}
Composition piece() {
    gen::ComposeRequest r;
    r.preset = "synthwave";
    r.form = "intro:2,verse:2";
    r.seed = 31;
    return gen::composeSong(r).value();
}
// A synthetic SoundFont: a RIFF sfbk header and a payload. A and B have the same size and differ in content.
bool writeSf(const QString& path, const QByteArray& payload) {
    QByteArray b("RIFF");
    const quint32 n = quint32(4 + payload.size());
    b.append(reinterpret_cast<const char*>(&n), 4);
    b.append("sfbk");
    b.append(payload);
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate)) return false;
    return f.write(b) == b.size();
}
const QByteArray kA("approved-payload-A");
const QByteArray kB("replaced-payload-B");
QByteArray fileBytes(const QString& path) {
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
}

// What a use was made with, read when the transport first changed after the action.
struct Observation {
    QString use;
    bool seen = false;
    bool fluid = false;    // FluidSynth was the sound source
    QString sha;           // the fingerprint the source was approved for (FluidSynth only)
    QString code;          // the resolution code
    bool banner = false;   // the fallback banner was shown at that moment
    QString bannerText;
};
// The oracle: FluidSynth used with a fingerprint that is not the file on disk, or a fallback without its banner.
QStringList usedReplacedFile(const std::vector<Observation>& obs, const QString& shaOnDisk) {
    QStringList f;
    for (const auto& o : obs) {
        if (!o.seen) { f << o.use + ": the transport never changed"; continue; }
        if (o.fluid && o.sha != shaOnDisk) f << o.use + ": FluidSynth with " + o.sha.left(12) + " while the file is " + shaOnDisk.left(12);
        if (!o.fluid && !o.banner) f << o.use + ": the oscillator without the fallback banner shown first";
    }
    return f;
}

struct Rig {
    QTemporaryDir dir;
    QString sf;
    std::unique_ptr<MainWindow> w;
    InstrumentPreviewPanel* p = nullptr;
    QString shaA, shaB;
    Rig() {
        sf = dir.filePath("gm.sf2");
        writeSf(sf, kA);
        w = std::make_unique<MainWindow>(opts(dir));
        w->document()->setComposition(piece(), "test");
        p = w->instrumentPreview();
    }
    // The panel's own fields and buttons: library, SoundFont, licence, approver, Record approval (which applies).
    bool approveA() {
        p->findChild<QLineEdit*>("fluidLibraryPath")->setText(MG_FAKE_FLUIDSYNTH);
        p->findChild<QLineEdit*>("soundFontPath")->setText(sf);
        p->findChild<QLineEdit*>("soundFontLicense")->setText("MIT");
        p->findChild<QLineEdit*>("soundFontApprover")->setText("owner");
        p->findChild<QAbstractButton*>("soundFontApprove")->click();
        if (!p->resolution().usingFluidSynth) return false;
        shaA = p->resolution().soundFontSha256;
        return !shaA.isEmpty();
    }
    QString shaOnDisk() const {
        auto info = exporter::inspectSoundFont(sf.toStdString());
        return info ? QString::fromStdString(info.value().sha256) : QString();
    }
    void replaceWithB() {
        writeSf(sf, kB);
        shaB = shaOnDisk();
    }
    // Runs one action and reads the backend at the first transport change after it.
    Observation observe(const QString& use, const std::function<void()>& action) {
        Observation o;
        o.use = use;
        auto* fallback = p->findChild<QLabel*>("instrumentFallback");
        auto c = QObject::connect(w->transport(), &qt::TransportService::stateChanged, w.get(), [&] {
            if (o.seen) return;
            o.seen = true;
            o.fluid = p->resolution().usingFluidSynth;
            o.sha = p->resolution().soundFontSha256;
            o.code = p->resolution().code;
            o.banner = fallback && !fallback->isHidden() && !fallback->text().isEmpty();
            o.bannerText = fallback ? fallback->text() : QString();
        });
        action();
        QCoreApplication::processEvents();
        QObject::disconnect(c);
        qInfo().noquote() << use << "| transport changed" << o.seen << "| FluidSynth" << o.fluid << "| code" << o.code << "| banner shown" << o.banner
                          << "|" << o.bannerText.left(120);
        return o;
    }
};

void pressPreview(Rig& r) { r.p->findChild<QAbstractButton*>("previewPlay")->click(); }
void pressPlay(Rig& r) { r.w->togglePlayback(); }
void keyAudition(Rig& r) {
    KeyAuditionStrip* k = r.w->pianoKeyboard();
    k->setFocusedPitch(60);
    k->setFocus();
    QTest::keyPress(k, Qt::Key_Space);
    QTest::keyRelease(k, Qt::Key_Space);
}
void instrumentAudition(Rig& r) { r.w->instrumentBrowser()->findChild<QAbstractButton*>("instrumentPreviewPitchButton")->click(); }
}  // namespace

class TestSoundFontCheckAtUse : public QObject {
    Q_OBJECT
private slots:
    void replacedFileNotPlayed() {  // AC-1 (US1): each use, in a window of its own, right after the replacement
        const std::vector<std::pair<QString, std::function<void(Rig&)>>> uses = {
            {"Preview", pressPreview}, {"Play", pressPlay}, {"key audition", keyAudition}, {"instrument audition", instrumentAudition}};
        std::vector<Observation> obs;
        QString onDisk;
        for (const auto& [name, act] : uses) {
            Rig r;
            QVERIFY2(r.approveA(), qPrintable(r.p->statusText()));
            const QByteArray manifest = fileBytes(r.dir.filePath("soundfonts.json"));
            QVERIFY(!manifest.isEmpty());
            r.replaceWithB();
            QVERIFY(r.shaB != r.shaA);
            onDisk = r.shaB;
            Observation o = r.observe(name, [&] { act(r); });
            QVERIFY2(!o.fluid, qPrintable(name + " used FluidSynth with the replaced file"));
            QCOMPARE(o.code, QStringLiteral("soundfont.unapproved"));
            QVERIFY2(o.banner, qPrintable(name + ": the banner was not shown before the transport changed"));
            QVERIFY2(o.bannerText.contains(r.shaB.left(12)), qPrintable(o.bannerText));  // the new file's fingerprint
            QVERIFY(!o.bannerText.contains(r.shaA.left(12)));
            QCOMPARE(fileBytes(r.dir.filePath("soundfonts.json")), manifest);  // FR-007: the check writes nothing
            obs.push_back(o);
            if (name == QLatin1String("Play"))
                QVERIFY2(r.w->statusBar()->currentMessage().contains("oscillator", Qt::CaseInsensitive), qPrintable(r.w->statusBar()->currentMessage()));
        }
        QVERIFY2(usedReplacedFile(obs, onDisk).isEmpty(), qPrintable(usedReplacedFile(obs, onDisk).join('\n')));

        // A bar step loads the song paused (MG-525) and the meters measure; both take the backend the same way. Then the
        // approved file is written back.
        Rig r;
        QVERIFY(r.approveA());
        r.replaceWithB();
        QVERIFY(r.w->goToBar(2).ok());
        QVERIFY(!r.p->resolution().usingFluidSynth);
        QCOMPARE(r.p->resolution().code, QStringLiteral("soundfont.unapproved"));
        Rig m;
        QVERIFY(m.approveA());
        m.replaceWithB();
        (void)m.w->measureMeters();
        QVERIFY(!m.p->resolution().usingFluidSynth);
        writeSf(r.sf, kA);  // FR-003: put back exactly as approved
        Observation back = r.observe("Preview after A is back", [&] { pressPreview(r); });
        QVERIFY2(back.fluid, qPrintable(back.code));
        QCOMPARE(back.sha, r.shaA);
    }

    void exportNamesOnlyRenderedSoundFont() {  // AC-2 (US2)
        Rig r;
        QVERIFY(r.approveA());
        QTemporaryDir out;
        QVERIFY2(r.w->exportBundleTo(out.path(), "before").ok(), qPrintable(r.w->statusBar()->currentMessage()));
        const QByteArray record = fileBytes(out.filePath("before/preview.wav.soundfont.json"));
        QVERIFY2(record.contains(r.shaA.toLatin1()) && record.contains("MIT"), record.constData());
        r.replaceWithB();
        QVERIFY2(r.w->exportBundleTo(out.path(), "after").ok(), qPrintable(r.w->statusBar()->currentMessage()));
        QVERIFY(!QFile::exists(out.filePath("after/preview.wav.soundfont.json")));
        QVERIFY(QFile::exists(out.filePath("after/preview.wav")));
        QStringList named;
        for (const auto& name : QDir(out.filePath("after")).entryList(QDir::Files)) {
            const QByteArray bytes = fileBytes(out.filePath("after/" + name));
            if (bytes.contains(r.shaA.toLatin1()) || bytes.contains(r.shaA.left(12).toLatin1())) named << name;
        }
        qInfo().noquote() << "files of the second bundle that name the old SoundFont:" << (named.isEmpty() ? QStringLiteral("none") : named.join(", "));
        QVERIFY2(named.isEmpty(), qPrintable(named.join(", ")));
        QVERIFY(!r.p->resolution().usingFluidSynth);
    }

    void keptResultPlanted() {  // AC-3 (US3): the result kept before the replacement, as the code was before the fix
        Rig r;
        QVERIFY(r.approveA());
        const qt::BackendResolution kept = r.p->resolution();
        r.replaceWithB();
        Observation planted;
        planted.use = "Preview with the kept result (planted)";
        planted.seen = true;
        planted.fluid = kept.usingFluidSynth;
        planted.sha = kept.soundFontSha256;
        planted.code = kept.code;
        planted.banner = false;
        const QStringList f = usedReplacedFile({planted}, r.shaB);
        qInfo().noquote() << "planted:" << f.join("; ");
        QVERIFY2(!f.isEmpty(), "the oracle accepts FluidSynth with the replaced file");
        Observation silent = planted;  // a fallback without its banner is also reported
        silent.fluid = false;
        QVERIFY(!usedReplacedFile({silent}, r.shaB).isEmpty());
    }

    void deletedFileMissingAndSettledCost() {  // FR-005, FR-006
        Rig r;
        QFile f(r.sf);
        QVERIFY(f.open(QIODevice::ReadWrite));
        QVERIFY(f.setFileTime(QDateTime::currentDateTime().addSecs(-3600), QFileDevice::FileModificationTime));
        f.close();
        QVERIFY(r.approveA());
        QVERIFY(r.p->preview());
        const auto reads = qt::soundFontFingerprintReads();
        QVERIFY(r.p->preview());  // unchanged and settled: no new full read
        QCOMPARE(qt::soundFontFingerprintReads(), reads);
        QVERIFY(r.p->resolution().usingFluidSynth);
        QVERIFY(QFile::remove(r.sf));
        Observation o = r.observe("Preview after the file was deleted", [&] { pressPreview(r); });
        QVERIFY(!o.fluid);
        QCOMPARE(o.code, QStringLiteral("soundfont.missing"));
        QVERIFY(o.banner);
    }
};

MG_QTEST_MAIN(test_soundfont_check_at_use, TestSoundFontCheckAtUse)
#include "test_soundfont_check_at_use.moc"
