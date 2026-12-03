// MG-416 piano keyboard through real widget input (offscreen): PianoKeyboardWidget attached to a LayeredRollWidget
// bound to a StudioDocument. Key rows equal the roll's pitch rows (also after wheel scrolling, which scrolls the
// roll); labels follow the middle-C setting; pointer press/slide/release audition through a recording output; Escape,
// focus loss, hide, leaving the strip and scrolling the key away stop the note; keyboard-only navigation and Space
// audition (auto-repeat ignored); accessible texts; no output -> status text; the song never changes.
#include "mg_test_main.h"
#include <QAction>
#include <QHBoxLayout>
#include <QMenu>
#include <QSignalSpy>
#include <QWheelEvent>
#include <QtTest>

#include "../core_standalone/pianoroll_multitrack_fixture.h"
#include "document.h"
#include "pianoroll_edit.h"
#include "pianoroll_keyboard.h"
#include "pianoroll_raster.h"

using namespace mg;
using namespace mg::roll;
namespace mtf = mg::roll::mtfx;
using K = AuditionEvent::Kind;

namespace {

struct Rig {
    Composition song;
    gui::StudioDocument doc;
    QWidget window;
    gui::PianoKeyboardWidget* kb = nullptr;
    gui::LayeredRollWidget* view = nullptr;
    std::unique_ptr<gui::LayeredRollEditor> editor;
    RecordingAudition out;
    Rig() {
        Track& a = mtf::fxTrack(song, "A");
        a.notes = {mtf::fxNote(song, 0, 480, 60), mtf::fxNote(song, 480, 480, 64)};
        doc.setComposition(song, QStringLiteral("fixture"));
        auto* lay = new QHBoxLayout(&window);
        lay->setContentsMargins(0, 0, 0, 0);
        lay->setSpacing(0);
        kb = new gui::PianoKeyboardWidget(&window);
        kb->setFixedWidth(64);
        view = new gui::LayeredRollWidget(&window);
        lay->addWidget(kb);
        lay->addWidget(view);
        window.resize(384, 120);
        window.show();
        editor = std::make_unique<gui::LayeredRollEditor>(&doc, view);
        kb->attachRoll(view);
        view->setViewport(mtf::multiTrackView());  // rows 8 px, pitch 72 at the top
        kb->setAuditionOutput(&out);
    }
    ~Rig() { kb->setAuditionOutput(nullptr); }
    QPoint key(int pitch) const { return QPoint(50, int(kb->viewport().yOfPitch(pitch) + 3)); }  // white part
    std::string json() const { return toJson(doc.comp()).dump(); }
    std::vector<AuditionEvent> ev() const { return out.events(); }
};

AuditionEvent on(int p) { return {K::On, p, KeyAudition::kVelocity}; }
AuditionEvent off(int p) { return {K::Off, p, 0}; }

void sendKey(QWidget* w, QEvent::Type t, int key, bool autoRepeat) {
    QKeyEvent e(t, key, Qt::NoModifier, key == Qt::Key_Space ? QStringLiteral(" ") : QString(), autoRepeat);
    QApplication::sendEvent(w, &e);
}

}  // namespace

class TestLayeredRollKeyboard : public QObject {
    Q_OBJECT
private slots:
    void rowsAlignWithRollAndWheelScrollsRoll();
    void labelsFollowMiddleCSetting();
    void pointerPressSlideRelease();
    void escapeFocusLossHideStop();
    void leavingStripAndScrollingAwayStop();
    void keyboardOnlyNavigationAndSpace();
    void noOutputSaysSo();
};

void TestLayeredRollKeyboard::rowsAlignWithRollAndWheelScrollsRoll() {
    Rig r;
    const std::string before = r.json();
    QCOMPARE(r.kb->objectName(), QStringLiteral("pianoKeyboard"));
    QCOMPARE(r.kb->accessibleName(), QStringLiteral("Piano keyboard"));
    auto aligned = [&r] {
        const Viewport rv = r.view->viewport();
        const KeyboardLayout l = r.kb->currentLayout();
        if (l.keys.empty()) return false;
        for (const KeyRow& k : l.keys)
            if (k.y != rv.yOfPitch(k.pitch) || k.h != rv.rowHeight) return false;
        // The same widget-relative pixel row shows the same pitch in both widgets.
        for (int y = 0; y < r.kb->height(); ++y)
            if (keyAtY(r.kb->viewport(), y) != (rv.pitchAtY(y) >= 0 && rv.pitchAtY(y) <= 127 ? rv.pitchAtY(y) : -1)) return false;
        return true;
    };
    QCOMPARE(r.kb->height(), r.view->height());
    QVERIFY(aligned());
    const std::int64_t sy = r.view->viewport().scrollY;
    QWheelEvent down(QPointF(10, 10), r.kb->mapToGlobal(QPointF(10, 10)), QPoint(), QPoint(0, -120), Qt::NoButton,
                     Qt::NoModifier, Qt::NoScrollPhase, false);
    QApplication::sendEvent(r.kb, &down);
    QCOMPARE(r.view->viewport().scrollY, sy + 3 * 8);  // one notch = three rows, toward lower pitches
    QVERIFY(aligned());
    QWheelEvent up(QPointF(10, 10), r.kb->mapToGlobal(QPointF(10, 10)), QPoint(), QPoint(0, 240), Qt::NoButton,
                   Qt::NoModifier, Qt::NoScrollPhase, false);
    QApplication::sendEvent(r.kb, &up);
    QCOMPARE(r.view->viewport().scrollY, sy - 3 * 8);
    QVERIFY(aligned());
    Viewport tall = r.view->viewport();
    tall.rowHeight = 14;
    r.view->setViewport(tall);
    QVERIFY(aligned());
    QCOMPARE(r.json(), before);
}

void TestLayeredRollKeyboard::labelsFollowMiddleCSetting() {
    Rig r;
    auto labelOf = [&r](int pitch) {
        for (const KeyRow& k : r.kb->currentLayout().keys)
            if (k.pitch == pitch) return QString::fromStdString(k.label);
        return QStringLiteral("<none>");
    };
    QCOMPARE(labelOf(60), QStringLiteral("C4"));  // 8 px rows: C keys only
    QCOMPARE(labelOf(62), QString());
    QMenu* menu = r.kb->settingsMenu();
    QVERIFY(menu);
    QCOMPARE(menu->actions().size(), 3);
    for (QAction* a : menu->actions())
        if (a->text().contains(QStringLiteral("C3"))) a->trigger();
    QCOMPARE(r.kb->middleC(), MiddleC::C3);
    QCOMPARE(labelOf(60), QStringLiteral("C3"));
    // Changing the convention while a key sounds changes labels only; the note sounds until release.
    QTest::mousePress(r.kb, Qt::LeftButton, {}, r.key(64));
    r.kb->setMiddleC(MiddleC::C5);
    QCOMPARE(labelOf(60), QStringLiteral("C5"));
    QCOMPARE(r.kb->audition().sounding(), 64);
    QCOMPARE(r.ev(), (std::vector<AuditionEvent>{on(64)}));
    QTest::mouseRelease(r.kb, Qt::LeftButton, {}, r.key(64));
    QCOMPARE(r.ev(), (std::vector<AuditionEvent>{on(64), off(64)}));
    r.kb->setMiddleC(MiddleC::C3);
    Viewport tall = r.view->viewport();
    tall.rowHeight = 12;
    r.view->setViewport(tall);
    r.kb->setFocusedPitch(61);
    QCOMPARE(labelOf(61), QStringLiteral("C#3"));  // 12 px rows: every key
    QVERIFY(r.kb->accessibleDescription().contains(QStringLiteral("Piano key C#3 (61), black key")));
}

void TestLayeredRollKeyboard::pointerPressSlideRelease() {
    Rig r;
    const std::string before = r.json();
    QTest::mousePress(r.kb, Qt::LeftButton, {}, r.key(64));
    QCOMPARE(r.kb->audition().sounding(), 64);
    QTest::mouseMove(r.kb, r.key(65));
    QTest::mouseMove(r.kb, r.key(65) + QPoint(0, 2));  // same key: nothing
    QTest::mouseRelease(r.kb, Qt::LeftButton, {}, r.key(65));
    QCOMPARE(r.ev(), (std::vector<AuditionEvent>{on(64), off(64), on(65), off(65)}));
    QCOMPARE(r.kb->audition().sounding(), -1);
    QCOMPARE(r.json(), before);
}

void TestLayeredRollKeyboard::escapeFocusLossHideStop() {
    Rig r;
    QTest::mousePress(r.kb, Qt::LeftButton, {}, r.key(64));
    QTest::keyClick(r.kb, Qt::Key_Escape);
    QCOMPARE(r.kb->audition().sounding(), -1);
    QTest::mouseRelease(r.kb, Qt::LeftButton, {}, r.key(64));  // nothing more
    QCOMPARE(r.ev(), (std::vector<AuditionEvent>{on(64), off(64)}));
    r.out.clear();

    QTest::mousePress(r.kb, Qt::LeftButton, {}, r.key(67));
    QFocusEvent lost(QEvent::FocusOut, Qt::ActiveWindowFocusReason);
    QApplication::sendEvent(r.kb, &lost);
    QCOMPARE(r.kb->audition().sounding(), -1);
    QTest::mouseRelease(r.kb, Qt::LeftButton, {}, r.key(67));
    QCOMPARE(r.ev(), (std::vector<AuditionEvent>{on(67), off(67)}));
    r.out.clear();

    QTest::mousePress(r.kb, Qt::LeftButton, {}, r.key(69));
    r.kb->hide();
    QCOMPARE(r.kb->audition().sounding(), -1);
    QCOMPARE(r.ev(), (std::vector<AuditionEvent>{on(69), off(69)}));
    r.kb->show();
    r.out.clear();

    // Destruction stops a sounding note.
    {
        RecordingAudition local;
        auto* k = new gui::PianoKeyboardWidget(&r.window);
        k->attachRoll(r.view);
        k->resize(64, 120);
        k->setAuditionOutput(&local);
        QTest::mousePress(k, Qt::LeftButton, {}, QPoint(50, int(k->viewport().yOfPitch(60) + 3)));
        delete k;
        QCOMPARE(local.events(), (std::vector<AuditionEvent>{on(60), off(60)}));
    }
}

void TestLayeredRollKeyboard::leavingStripAndScrollingAwayStop() {
    Rig r;
    QTest::mousePress(r.kb, Qt::LeftButton, {}, r.key(64));
    QTest::mouseMove(r.kb, QPoint(r.kb->width() + 5, r.key(64).y()));  // left the strip
    QCOMPARE(r.kb->audition().sounding(), -1);
    QTest::mouseMove(r.kb, r.key(65));  // back: nothing restarts
    QTest::mouseRelease(r.kb, Qt::LeftButton, {}, r.key(65));
    QCOMPARE(r.ev(), (std::vector<AuditionEvent>{on(64), off(64)}));
    r.out.clear();

    QTest::mousePress(r.kb, Qt::LeftButton, {}, r.key(64));
    Viewport vp = r.view->viewport();
    vp.scrollY += 16;  // the key under the pointer is now another pitch
    r.view->setViewport(vp);
    QCOMPARE(r.kb->audition().sounding(), -1);
    QTest::mouseRelease(r.kb, Qt::LeftButton, {}, r.key(64));
    QCOMPARE(r.ev(), (std::vector<AuditionEvent>{on(64), off(64)}));
}

void TestLayeredRollKeyboard::keyboardOnlyNavigationAndSpace() {
    Rig r;
    const std::string before = r.json();
    r.kb->setFocusedPitch(60);
    QTest::keyClick(r.kb, Qt::Key_Up);
    QCOMPARE(r.kb->focusedPitch(), 61);
    QVERIFY(r.kb->accessibleDescription().contains(QStringLiteral("Piano key C#4 (61), black key")));
    QTest::keyClick(r.kb, Qt::Key_Down);
    QTest::keyClick(r.kb, Qt::Key_PageDown);
    QCOMPARE(r.kb->focusedPitch(), 48);
    // Scrolled into view (pitch 48 was below the 120 px window showing 72..58).
    const Viewport vp = r.kb->viewport();
    QVERIFY(vp.yOfPitch(48) >= 0 && vp.yOfPitch(48) + vp.rowHeight <= vp.height);
    QTest::keyClick(r.kb, Qt::Key_End);
    QCOMPARE(r.kb->focusedPitch(), 0);
    QTest::keyClick(r.kb, Qt::Key_Home);
    QCOMPARE(r.kb->focusedPitch(), 127);
    QVERIFY(r.kb->viewport().yOfPitch(127) >= 0);
    QTest::keyClick(r.kb, Qt::Key_PageUp);  // clamps
    QCOMPARE(r.kb->focusedPitch(), 127);
    r.kb->setFocusedPitch(60);

    sendKey(r.kb, QEvent::KeyPress, Qt::Key_Space, false);
    QCOMPARE(r.kb->audition().sounding(), 60);
    for (int i = 0; i < 5; ++i) {  // auto-repeat press/release pairs never retrigger or stop
        sendKey(r.kb, QEvent::KeyRelease, Qt::Key_Space, true);
        sendKey(r.kb, QEvent::KeyPress, Qt::Key_Space, true);
    }
    QCOMPARE(r.kb->audition().sounding(), 60);
    QTest::keyClick(r.kb, Qt::Key_Up);  // moving while held slides the note
    sendKey(r.kb, QEvent::KeyRelease, Qt::Key_Space, false);
    QCOMPARE(r.ev(), (std::vector<AuditionEvent>{on(60), off(60), on(61), off(61)}));
    QCOMPARE(r.kb->audition().sounding(), -1);
    // Space held then Escape: stops; the later release sends nothing.
    r.out.clear();
    sendKey(r.kb, QEvent::KeyPress, Qt::Key_Space, false);
    QTest::keyClick(r.kb, Qt::Key_Escape);
    sendKey(r.kb, QEvent::KeyRelease, Qt::Key_Space, false);
    QCOMPARE(r.ev(), (std::vector<AuditionEvent>{on(61), off(61)}));
    QCOMPARE(r.json(), before);
}

void TestLayeredRollKeyboard::noOutputSaysSo() {
    Rig r;
    r.kb->setAuditionOutput(nullptr);
    QSignalSpy status(r.kb, &gui::PianoKeyboardWidget::statusChanged);
    QTest::mousePress(r.kb, Qt::LeftButton, {}, r.key(64));
    QCOMPARE(r.kb->audition().sounding(), -1);
    QVERIFY(r.kb->statusText().contains(QStringLiteral("Audition unavailable")));
    QCOMPARE(status.count(), 1);
    QTest::mouseRelease(r.kb, Qt::LeftButton, {}, r.key(64));
    QVERIFY(r.out.events().empty());
}

MG_QTEST_MAIN(test_layered_roll_keyboard, TestLayeredRollKeyboard)
#include "test_layered_roll_keyboard.moc"
