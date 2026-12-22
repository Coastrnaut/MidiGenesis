// MG-3309: the full review's held-key residual near MG-416 (codex-wave-009:300, source S561). While Space holds a key
// audition, moving focus away (or destroying the keyboard) stops the note at once, the later Space release sends nothing
// and the next press auditions again; on the layered roll's piano keyboard (MG-416) and the studio's key strip (MG-520).
// The planted variant reverts MG-416's focus-loss stop in a test-only subclass and must be caught. Offscreen only.
#include "mg_test_main.h"
#include <QHBoxLayout>
#include <QTemporaryDir>
#include <QtTest>

#include "../core_standalone/pianoroll_multitrack_fixture.h"
#include "document.h"
#include "key_audition.h"
#include "mainwindow.h"
#include "pianoroll_edit.h"
#include "pianoroll_keyboard.h"
#include "pianoroll_raster.h"

using namespace mg;
using namespace mg::roll;
namespace mtf = mg::roll::mtfx;
using K = AuditionEvent::Kind;

namespace {

// MG-416's focus-loss stop reverted: focus loss is passed on without stopping (planted, test only).
class NoFocusStopKeyboard : public gui::PianoKeyboardWidget {
public:
    using gui::PianoKeyboardWidget::PianoKeyboardWidget;

protected:
    void focusOutEvent(QFocusEvent* e) override { QWidget::focusOutEvent(e); }
};

template <class Keyboard>
struct Rig {
    Composition song;
    gui::StudioDocument doc;
    QWidget window;
    Keyboard* kb = nullptr;
    gui::LayeredRollWidget* view = nullptr;
    std::unique_ptr<gui::LayeredRollEditor> editor;
    RecordingAudition out;
    Rig() {
        Track& a = mtf::fxTrack(song, "A");
        a.notes = {mtf::fxNote(song, 0, 480, 60)};
        doc.setComposition(song, QStringLiteral("fixture"));
        auto* lay = new QHBoxLayout(&window);
        lay->setContentsMargins(0, 0, 0, 0);
        kb = new Keyboard(&window);
        kb->setFixedWidth(64);
        view = new gui::LayeredRollWidget(&window);
        lay->addWidget(kb);
        lay->addWidget(view);
        window.resize(384, 120);
        window.show();
        editor = std::make_unique<gui::LayeredRollEditor>(&doc, view);
        kb->attachRoll(view);
        view->setViewport(mtf::multiTrackView());
        kb->setAuditionOutput(&out);
    }
    ~Rig() { kb->setAuditionOutput(nullptr); }
};

void sendKey(QWidget* w, QEvent::Type t, int key) {
    QKeyEvent e(t, key, Qt::NoModifier, key == Qt::Key_Space ? QStringLiteral(" ") : QString(), false);
    QApplication::sendEvent(w, &e);
}
void sendFocus(QWidget* w, QEvent::Type t) {
    QFocusEvent e(t, Qt::MouseFocusReason);
    QApplication::sendEvent(w, &e);
}
QString eventsText(const std::vector<AuditionEvent>& ev) {
    QStringList s;
    for (const auto& e : ev) s << QString("%1 %2").arg(e.kind == K::On ? "on" : "off").arg(e.pitch);
    return s.join(", ");
}

// The FR-001..FR-003 oracle on a keyboard: findings, empty when the held Space behaves.
template <class Keyboard>
QString heldSpaceFindings(Rig<Keyboard>& r) {
    QStringList f;
    r.kb->setFocusedPitch(60);
    r.out.clear();
    sendKey(r.kb, QEvent::KeyPress, Qt::Key_Space);
    sendFocus(r.kb, QEvent::FocusOut);
    if (r.kb->audition().sounding() != -1) f << "note still sounding after focus loss";
    const QString afterLoss = eventsText(r.out.events());
    if (afterLoss != "on 60, off 60") f << "after focus loss: " + afterLoss;
    sendKey(r.kb, QEvent::KeyRelease, Qt::Key_Space);  // the late release
    if (eventsText(r.out.events()) != afterLoss) f << "late release sent: " + eventsText(r.out.events());
    sendFocus(r.kb, QEvent::FocusIn);
    r.out.clear();
    sendKey(r.kb, QEvent::KeyPress, Qt::Key_Space);
    if (r.kb->audition().sounding() != 60) f << "next press did not audition";
    sendKey(r.kb, QEvent::KeyRelease, Qt::Key_Space);
    if (eventsText(r.out.events()) != "on 60, off 60") f << "next press: " + eventsText(r.out.events());
    return f.join("; ");
}

gui::MainWindow::Options opts(QTemporaryDir& d) {
    gui::MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.autosaveMs = 0;
    o.audioDevice = false;
    return o;
}

}  // namespace

class TestHeldSpaceStop : public QObject {
    Q_OBJECT
private slots:
    void heldSpaceStops();
    void heldSpaceStopsPlanted();
};

void TestHeldSpaceStop::heldSpaceStops() {
    {  // the layered roll's piano keyboard: focus loss, late release, next press
        Rig<gui::PianoKeyboardWidget> r;
        const auto f = heldSpaceFindings(r);
        QVERIFY2(f.isEmpty(), qPrintable(f));
    }
    {  // destroyed while Space holds a key: exactly one note-off
        Rig<gui::PianoKeyboardWidget> r;
        RecordingAudition local;
        auto* k = new gui::PianoKeyboardWidget(&r.window);
        k->attachRoll(r.view);
        k->resize(64, 120);
        k->setAuditionOutput(&local);
        k->setFocusedPitch(62);
        sendKey(k, QEvent::KeyPress, Qt::Key_Space);
        QCOMPARE(k->audition().sounding(), 62);
        delete k;
        QCOMPARE(eventsText(local.events()), QString("on 62, off 62"));
    }
    {  // the studio's key strip (MG-520)
        QTemporaryDir d;
        gui::MainWindow w(opts(d));
        Composition c;
        c.timeMap.setTempo(0, 120);
        Track a;
        a.id = c.allocateId();
        a.name = "Strings";
        a.channel = 1;
        a.program = 48;
        a.notes.push_back({c.allocateId(), 0, 400, 60, 90});
        c.tracks.push_back(a);
        w.document()->setComposition(c, "test");
        QCoreApplication::processEvents();
        w.pianoRoll()->setTrack(w.document()->comp().tracks[0].id);
        w.show();
        QCoreApplication::processEvents();
        auto* aud = w.keyAuditioner();
        auto* kb = w.pianoKeyboard();
        kb->show();
        kb->setFocusedPitch(62);
        sendKey(kb, QEvent::KeyPress, Qt::Key_Space);
        QVERIFY(aud->active());
        sendFocus(kb, QEvent::FocusOut);
        QVERIFY(!aud->active());
        QCOMPARE(aud->lastStopReason(), QString("focus_lost"));
        sendKey(kb, QEvent::KeyRelease, Qt::Key_Space);  // the late release changes nothing
        QVERIFY(!aud->active());
        QCOMPARE(aud->lastStopReason(), QString("focus_lost"));
        sendFocus(kb, QEvent::FocusIn);
        sendKey(kb, QEvent::KeyPress, Qt::Key_Space);
        QVERIFY2(aud->active(), "the next press did not audition");
        QCOMPARE(aud->pitch(), 62);
        sendKey(kb, QEvent::KeyRelease, Qt::Key_Space);
        QVERIFY(!aud->active());
        // a key strip destroyed while Space holds a key (SC-001): the audition stops at once, with its reason
        auto* strip = new gui::KeyAuditionStrip(aud, kb->parentWidget());
        strip->resize(44, 400);
        strip->show();
        QCoreApplication::processEvents();
        strip->setFocusedPitch(64);
        sendKey(strip, QEvent::KeyPress, Qt::Key_Space);
        QVERIFY(aud->active());
        QCOMPARE(aud->pitch(), 64);
        delete strip;
        QVERIFY2(!aud->active(), "the key strip was destroyed while Space held a key and the note kept sounding");
        QCOMPARE(aud->lastStopReason(), QString("destroyed"));
    }
}

void TestHeldSpaceStop::heldSpaceStopsPlanted() {
    Rig<NoFocusStopKeyboard> r;
    const auto f = heldSpaceFindings(r);
    QVERIFY2(f.contains("note still sounding after focus loss"), qPrintable("planted stuck note not caught: " + f));
    sendKey(r.kb, QEvent::KeyPress, Qt::Key_Escape);  // leave nothing sounding
}

MG_QTEST_MAIN(test_held_space_stop, TestHeldSpaceStop)
#include "test_held_space_stop.moc"
