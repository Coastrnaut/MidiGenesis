// MG-2557 fix (batch P, macOS finding of 2026-12-22): the focus ring's handle must live as long as the focusChanged
// connection. A window whose open child dialog has the keyboard focus is deleted while focus changes are sent (by a
// child that goes during the window's teardown, as a hiding dialog does on macOS). The product's ring must come through
// it with its handle alive.
// What Windows can and cannot show: the old code read a freed QPointer here. That is undefined behaviour; macOS's
// allocator trapped it (13 crashing tests), but on Windows the read of freed memory does not crash, so running the old
// code would pass by luck and prove nothing (checked 2026-12-22: the old focus_ring.cpp passed ringSurvivesWindowTeardown
// on Windows in 3 of 3 runs). The planted variant therefore keeps the old lifetime (a handle deleted on
// the window's destroyed()) with a tracked stand-in that counts each read after the free instead of making it: it shows
// that this scenario reaches the fault on every platform. The stand-in only compares pointers, so no run has undefined
// behaviour.
#include "mg_test_main.h"
#include <QApplication>
#include <QDialog>
#include <QLineEdit>
#include <QPointer>
#include <QVBoxLayout>
#include <QtTest>

#include <memory>
#include <set>

#include "focus_ring.h"

using namespace mg::gui;

namespace {
// Sends focus changes from its destructor: it is a child of the window, so it goes while the window's children are
// deleted, after the window's destroyed() was emitted.
class FocusSender : public QObject {
public:
    FocusSender(QObject* parent, bool* windowGone, int* sentAfterGone) : QObject(parent), gone_(windowGone), sent_(sentAfterGone) {}
    ~FocusSender() override {
        for (int i = 0; i < 3; ++i) emit qApp->focusChanged(nullptr, nullptr);
        if (*gone_) *sent_ += 3;
    }

private:
    bool* gone_;
    int* sent_;
};

// The handle stand-in: it records which handles are alive; a read is counted, never made, once it is gone.
struct TrackedHandle {
    static std::set<const void*>& live() {
        static std::set<const void*> s;
        return s;
    }
    TrackedHandle() { live().insert(this); }
    ~TrackedHandle() { live().erase(this); }
};

// The old lifetime: a raw handle, deleted on root's destroyed().
void installOld(QWidget* root, int* readsAfterFree) {
    auto* h = new TrackedHandle;
    QObject::connect(qApp, &QApplication::focusChanged, root, [h, readsAfterFree](QWidget*, QWidget*) {
        if (!TrackedHandle::live().count(h)) ++*readsAfterFree;  // the old code dereferenced the handle here
    });
    QObject::connect(root, &QObject::destroyed, [h] { delete h; });
}
// The fixed lifetime: the handle is owned by the connection.
void installNew(QWidget* root, int* readsAfterFree) {
    auto h = std::make_shared<TrackedHandle>();
    QObject::connect(qApp, &QApplication::focusChanged, root, [h, readsAfterFree](QWidget*, QWidget*) {
        if (!TrackedHandle::live().count(h.get())) ++*readsAfterFree;
    });
}

struct Teardown {
    int sentAfterGone = 0;
    bool windowGone = false;
    bool ringSeen = false;
};
// A window with an open child dialog whose line edit has the keyboard focus; the window is then deleted.
Teardown tearDown(const std::function<void(QWidget*)>& install) {
    Teardown t;
    auto* root = new QWidget;
    root->resize(300, 200);
    install(root);
    root->show();
    auto* dialog = new QDialog(root);
    auto* edit = new QLineEdit(dialog);
    (new QVBoxLayout(dialog))->addWidget(edit);
    dialog->resize(240, 80);
    dialog->show();
    dialog->activateWindow();
    edit->setFocus(Qt::TabFocusReason);
    QCoreApplication::processEvents();
    // Keyboard navigation seen in the dialog (offscreen does not activate it, so Qt does not set the flag itself).
    dialog->setAttribute(Qt::WA_KeyboardFocusChange);
    emit qApp->focusChanged(nullptr, edit);  // offscreen may not deliver the activation: the ring is asked to follow
    t.ringSeen = edit->findChild<QWidget*>(QStringLiteral("mgFocusRing")) != nullptr;
    new FocusSender(root, &t.windowGone, &t.sentAfterGone);
    QObject::connect(root, &QObject::destroyed, [&t] { t.windowGone = true; });
    delete root;  // the dialog (with the focus) and the sender go while focus changes are sent
    QCoreApplication::processEvents();
    return t;
}
}  // namespace

class TestFocusRingTeardown : public QObject {
    Q_OBJECT
private slots:
    void ringSurvivesWindowTeardown() {
        int productReads = 0;
        const Teardown t = tearDown([&](QWidget* root) {
            FocusRing::install(root);
            installNew(root, &productReads);  // the product's lifetime, observed
        });
        qInfo().noquote() << "focus changes sent after destroyed(): " << t.sentAfterGone << "| ring followed the dialog:" << t.ringSeen
                          << "| reads of a freed handle (connection-owned stand-in):" << productReads;
        QVERIFY2(t.sentAfterGone > 0, "no focus change reached the teardown window (the scenario proves nothing)");
        QVERIFY(t.ringSeen);
        QCOMPARE(productReads, 0);
        emit qApp->focusChanged(nullptr, nullptr);  // the connection is gone with the window: nothing is called
    }

    void ringSurvivesWindowTeardownPlanted() {  // the old handle, deleted on the window's destroyed()
        int reads = 0;
        const Teardown t = tearDown([&](QWidget* root) { installOld(root, &reads); });
        qInfo().noquote() << "planted old handle: focus changes after destroyed():" << t.sentAfterGone << "| reads after free:" << reads;
        QVERIFY(t.sentAfterGone > 0);
        QVERIFY2(reads > 0, "the old handle was never read after it was freed: the scenario does not reach the fault");
    }
};

MG_QTEST_MAIN(test_focus_ring_teardown, TestFocusRingTeardown)
#include "test_focus_ring_teardown.moc"
