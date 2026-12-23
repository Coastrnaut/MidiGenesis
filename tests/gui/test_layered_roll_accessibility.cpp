// MG-530 custom piano accessibility through Qt's accessibility interface (offscreen): the layered roll exposes one
// ListItem per note in view with pitch, position, length, velocity, track and states; the roll's value states the
// cursor note, selection and active track; cursor moves raise a focus event for the cursor item and keyboard focus
// never moves; a keyboard-only script (no pointer events) creates, selects, moves, resizes, changes velocity, deletes
// and switches track through the real edit path (StudioDocument via LayeredRollEditor), and the item names follow the
// song. Expected names are written out literally (independent of the wording code). No screen reader is involved.
#include "mg_test_main.h"
#include <QAccessible>
#include <QSignalSpy>
#include <QtGui/private/qguiapplication_p.h>
#include <QtTest>
#include <qpa/qplatformaccessibility.h>
#include <qpa/qplatformintegration.h>

#include <set>

#include "../core_standalone/pianoroll_multitrack_fixture.h"
#include "document.h"
#include "pianoroll_edit.h"
#include "pianoroll_raster.h"

using namespace mg;
using namespace mg::roll;
namespace mtf = mg::roll::mtfx;

namespace {

struct Recorded {
    QAccessible::Event type;
    int child;
    QString childName;
};
std::vector<Recorded>* g_events = nullptr;
void recordEvent(QAccessibleEvent* e) {
    if (!g_events) return;
    Recorded r{e->type(), e->child(), {}};
    if (QAccessibleInterface* iface = e->accessibleInterface()) r.childName = iface->text(QAccessible::Name);
    g_events->push_back(r);
}

// Records events into `v` while alive. Declared after the vector, it stops recording before the vector is destroyed,
// also when a failed check returns early (the roll destroyed afterwards still raises events through the handler).
class Recording {
public:
    explicit Recording(std::vector<Recorded>& v) { g_events = &v; }
    ~Recording() { stop(); }
    void stop() { g_events = nullptr; }
    Recording(const Recording&) = delete;
    Recording& operator=(const Recording&) = delete;
};

// Turns accessibility on the way an assistive client does: through the platform accessibility object, as Qt's own
// tst_qaccessibility does. QAccessible::setActive is internal; in Qt 6.8 it only notifies activation observers and
// leaves QAccessible::isActive() false on a platform without a client, so the roll would raise no events.
bool activateAccessibility() {
    QPlatformIntegration* integration = QGuiApplicationPrivate::platformIntegration();
    QPlatformAccessibility* platform = integration ? integration->accessibility() : nullptr;
    if (!platform) return false;
    platform->setActive(true);
    return QAccessible::isActive();
}

class PointerCounter : public QObject {
public:
    int count = 0;
    bool eventFilter(QObject*, QEvent* e) override {
        switch (e->type()) {
            case QEvent::MouseButtonPress:
            case QEvent::MouseButtonRelease:
            case QEvent::MouseButtonDblClick:
            case QEvent::Wheel: ++count; break;
            default: break;
        }
        return false;
    }
};

struct Rig {
    Composition song;
    gui::StudioDocument doc;
    gui::LayeredRollWidget* view = nullptr;
    std::unique_ptr<gui::LayeredRollEditor> editor;
    StableId piano = 0, bass = 0, strings = 0;
    StableId c4 = 0, e4 = 0, g4 = 0, c3 = 0, a3 = 0;
    Rig() {
        Track& p = mtf::fxTrack(song, "Piano");
        piano = p.id;
        Note n1 = mtf::fxNote(song, 0, 480, 60);
        n1.velocity = 96;
        Note n2 = mtf::fxNote(song, 960, 480, 64);
        Note n3 = mtf::fxNote(song, 0, 1920, 67);
        n3.locked = true;
        c4 = n1.id;
        e4 = n2.id;
        g4 = n3.id;
        song.tracks.back().notes = {n1, n2, n3};
        Track& b = mtf::fxTrack(song, "Bass");
        bass = b.id;
        Note n4 = mtf::fxNote(song, 480, 480, 48);
        n4.velocity = 80;
        c3 = n4.id;
        song.tracks.back().notes = {n4};
        Track& s = mtf::fxTrack(song, "Strings");
        strings = s.id;
        Note n5 = mtf::fxNote(song, 1440, 480, 57);
        a3 = n5.id;
        song.tracks.back().notes = {n5};
        song.tracks.back().locked = true;
        doc.setComposition(song, QStringLiteral("fixture"));
        view = new gui::LayeredRollWidget();
        view->resize(640, 320);
        view->show();
        editor = std::make_unique<gui::LayeredRollEditor>(&doc, view);
        Viewport vp;
        vp.rowHeight = 8;
        vp.scrollY = (127 - 72) * 8;  // pitches 72 down to 33
        view->setViewport(vp);
    }
    ~Rig() {
        editor.reset();
        delete view;
    }
    QAccessibleInterface* iface() const { return QAccessible::queryAccessibleInterface(view); }
    int base() const {
        QAccessibleInterface* roll = iface();
        return roll ? roll->childCount() - int(view->accessibleNoteList().notes.size()) : -1;
    }
    QAccessibleInterface* item(StableId note) const {
        const int i = view->accessState().indexOf(note);
        QAccessibleInterface* roll = iface();
        return i < 0 || !roll ? nullptr : roll->child(base() + i);
    }
    QString value() const {
        QAccessibleInterface* roll = iface();
        return roll ? roll->text(QAccessible::Value) : QString();
    }
    QString name(StableId note) const {
        QAccessibleInterface* it = item(note);
        return it ? it->text(QAccessible::Name) : QString();
    }
    const Note* songNote(StableId id) const {
        for (const Track& t : doc.comp().tracks)
            for (const Note& n : t.notes)
                if (n.id == id) return &n;
        return nullptr;
    }
    void key(int k, Qt::KeyboardModifiers m = Qt::NoModifier) { QTest::keyClick(view, Qt::Key(k), m); }
};

}  // namespace

class TestLayeredRollAccessibility : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void init();
    void cleanupTestCase();
    void notesInViewAreItems();
    void itemsFollowTheView();
    void staleItemNeverNamesAnotherNote();
    void cursorAndSelectionEvents();
    void keyboardOnlyEditing();
};

void TestLayeredRollAccessibility::initTestCase() {
    QVERIFY2(activateAccessibility(), "the platform accessibility could not be activated");
    QAccessible::installUpdateHandler(recordEvent);
}

void TestLayeredRollAccessibility::init() {
    QVERIFY(QAccessible::isActive());
}

void TestLayeredRollAccessibility::cleanupTestCase() {
    QAccessible::installUpdateHandler(nullptr);
    g_events = nullptr;
}

void TestLayeredRollAccessibility::notesInViewAreItems() {
    Rig r;
    QAccessibleInterface* roll = r.iface();
    QVERIFY(roll);
    QCOMPARE(roll->role(), QAccessible::List);
    QCOMPARE(roll->text(QAccessible::Name), QStringLiteral("Layered piano roll"));
    const auto& list = r.view->accessibleNoteList();
    QCOMPARE(int(list.notes.size()), 5);
    QCOMPARE(roll->childCount(), r.base() + 5);
    // Order: start, pitch descending, track, note ID.
    const std::vector<StableId> order = {r.g4, r.c4, r.c3, r.e4, r.a3};
    for (std::size_t i = 0; i < order.size(); ++i) QCOMPARE(list.notes[i].noteId, order[i]);
    QCOMPARE(r.name(r.g4), QStringLiteral("G4 (67), bar 1 beat 1, length 4 beats (1920 ticks), velocity 90, track 1 Piano, locked"));
    QCOMPARE(r.name(r.c4), QStringLiteral("C4 (60), bar 1 beat 1, length 1 beat (480 ticks), velocity 96, track 1 Piano"));
    QCOMPARE(r.name(r.c3), QStringLiteral("C3 (48), bar 1 beat 2, length 1 beat (480 ticks), velocity 80, track 2 Bass, context, not editable"));
    QCOMPARE(r.name(r.e4), QStringLiteral("E4 (64), bar 1 beat 3, length 1 beat (480 ticks), velocity 90, track 1 Piano"));
    QCOMPARE(r.name(r.a3), QStringLiteral("A3 (57), bar 1 beat 4, length 1 beat (480 ticks), velocity 90, track 3 Strings, locked, context, not editable"));
    // Role, states, rectangles inside the roll, parent/index round trip.
    const QRect global(r.view->mapToGlobal(QPoint(0, 0)), r.view->size());
    for (StableId id : order) {
        QAccessibleInterface* it = r.item(id);
        QVERIFY(it && it->isValid());
        QCOMPARE(it->role(), QAccessible::ListItem);
        QVERIFY(global.contains(it->rect()));
        QCOMPARE(it->parent(), roll);
        QCOMPARE(roll->indexOfChild(it), r.base() + r.view->accessState().indexOf(id));
        QCOMPARE(roll->childAt(it->rect().center().x(), it->rect().center().y()) != nullptr, true);
    }
    QVERIFY(r.item(r.c4)->state().selectable);
    QVERIFY(!r.item(r.c4)->state().readOnly);
    QVERIFY(r.item(r.g4)->state().readOnly && !r.item(r.g4)->state().selectable);
    QVERIFY(r.item(r.c3)->state().readOnly);
    QVERIFY(roll->text(QAccessible::Value).contains(QStringLiteral("No note cursor. 0 notes selected. Active track: track 1 Piano. 5 notes in view.")));
    // Exposing items changes nothing.
    QCOMPARE(toJson(r.doc.comp()).dump(), toJson(r.song).dump());
}

void TestLayeredRollAccessibility::itemsFollowTheView() {
    Rig r;
    QAccessibleInterface* e4 = r.item(r.e4);
    QVERIFY(e4 && e4->isValid());
    const QAccessible::Id e4Id = QAccessible::uniqueId(e4);
    Viewport vp = r.view->viewport();
    vp.scrollX = 400;  // ticks 1600.. : only the tails of G4 and A3 remain
    r.view->setViewport(vp);
    // The item of a note that left the view is deleted from Qt's cache (never re-bound to another note).
    QVERIFY(QAccessible::accessibleInterface(e4Id) == nullptr);
    QCOMPARE(int(r.view->accessibleNoteList().notes.size()), 2);
    QVERIFY(r.item(r.e4) == nullptr);
    vp.scrollX = 0;
    r.view->setViewport(vp);
    QVERIFY(r.item(r.e4) && r.item(r.e4)->isValid());
    // Hidden track: no items.
    TrackLayerModel layers = r.editor->layers();
    QVERIFY(layers.setVisible(r.bass, false).ok());
    r.editor->setLayers(layers);
    QVERIFY(r.item(r.c3) == nullptr);
    QCOMPARE(int(r.view->accessibleNoteList().notes.size()), 4);
}

// MG-2890: a screen reader keeps the identity of an item. After a large zoom or a scroll that identity is gone or still
// stands for the same note; it never names another one. The words are written out here, not taken from the program.
void TestLayeredRollAccessibility::staleItemNeverNamesAnotherNote() {
    struct Known {
        StableId note;
        QString words;  // pitch, position and length; the velocity and the states after them may change
        QString track;
        QAccessible::Id id;
    };
    const auto remember = [](const Rig& r) {
        std::vector<Known> all = {{r.c4, QStringLiteral("C4 (60), bar 1 beat 1, length 1 beat (480 ticks)"), QStringLiteral(", track 1 Piano"), 0},
                                  {r.e4, QStringLiteral("E4 (64), bar 1 beat 3, length 1 beat (480 ticks)"), QStringLiteral(", track 1 Piano"), 0},
                                  {r.g4, QStringLiteral("G4 (67), bar 1 beat 1, length 4 beats (1920 ticks)"), QStringLiteral(", track 1 Piano"), 0},
                                  {r.c3, QStringLiteral("C3 (48), bar 1 beat 2, length 1 beat (480 ticks)"), QStringLiteral(", track 2 Bass"), 0},
                                  {r.a3, QStringLiteral("A3 (57), bar 1 beat 4, length 1 beat (480 ticks)"), QStringLiteral(", track 3 Strings"), 0}};
        for (Known& k : all)
            if (QAccessibleInterface* it = r.item(k.note)) k.id = QAccessible::uniqueId(it);
        return all;
    };
    const auto isNote = [](const Known& k, const QString& name) { return name.startsWith(k.words) && name.contains(k.track); };
    const auto wrong = [&isNote](const Rig& r, const std::vector<Known>& known, const std::set<StableId>& inView) {
        QStringList bad;
        for (const Known& k : known) {
            QAccessibleInterface* old = QAccessible::accessibleInterface(k.id);
            const QString name = old ? old->text(QAccessible::Name) : QString();
            if (old && !name.isEmpty() && !isNote(k, name)) bad << k.words + QStringLiteral(" answers as ") + name;
            if (inView.count(k.note) && (!old || !old->isValid() || name.isEmpty())) bad << k.words + QStringLiteral(" lost its item");
            if (inView.count(k.note) && r.item(k.note) != old) bad << k.words + QStringLiteral(" has a second item");
            if (!inView.count(k.note) && r.view->gesture().cursor() != k.note && old) bad << k.words + QStringLiteral(" is still there");
        }
        return bad;
    };
    const auto every = [](const Rig& r) { return std::set<StableId>{r.c4, r.e4, r.g4, r.c3, r.a3}; };

    struct Change {
        const char* what;
        Zoom zoom;
        int rowHeight;
        std::int64_t scrollX, scrollY;
        std::vector<int> stay;  // pitches of the notes still in view
    };
    const Change changes[] = {
        {"zoom in 8 times", {2, 1}, 32, 0, (127 - 68) * 32, {60, 67}},  // ticks 0..320, pitches 68..59
        {"time scroll", {1, 4}, 8, 400, (127 - 72) * 8, {57, 67}},      // ticks from 1600
        {"pitch scroll", {1, 4}, 8, 0, (127 - 55) * 8, {48}},           // pitches from 55 down
        {"no note in view", {1, 4}, 8, 0, (127 - 40) * 8, {}},
    };
    for (const Change& c : changes) {
        Rig r;
        const Viewport first = r.view->viewport();
        const std::vector<Known> known = remember(r);
        QCOMPARE(wrong(r, known, every(r)).join(QStringLiteral("; ")), QString());
        Viewport vp = first;
        vp.zoom = c.zoom;
        vp.rowHeight = c.rowHeight;
        vp.scrollX = c.scrollX;
        vp.scrollY = c.scrollY;
        r.view->setViewport(vp);
        std::set<StableId> stay;
        for (const int pitch : c.stay)
            for (const Known& k : known)
                if (r.songNote(k.note)->pitch == pitch) stay.insert(k.note);
        QCOMPARE(r.view->accessibleNoteList().notes.size(), stay.size());  // the view is the planned one
        QVERIFY2(wrong(r, known, stay).isEmpty(), qPrintable(QLatin1String(c.what) + QStringLiteral(": ") + wrong(r, known, stay).join(QStringLiteral("; "))));
        // Back again: every note has an item with its own words; an identity that went away names nothing.
        r.view->setViewport(first);
        for (const Known& k : known) {
            QVERIFY2(isNote(k, r.name(k.note)), qPrintable(QLatin1String(c.what) + QStringLiteral(", back: ") + r.name(k.note)));
            QAccessibleInterface* old = QAccessible::accessibleInterface(k.id);
            QVERIFY2(!old || isNote(k, old->text(QAccessible::Name)), c.what);
            QVERIFY2(!stay.count(k.note) || old, c.what);
        }
    }
    // With the note cursor on C4, zoomed in on E4: the cursor note may keep its item, and it is still C4's.
    Rig r;
    r.key(Qt::Key_Right, Qt::ControlModifier);
    QCOMPARE(r.view->gesture().cursor(), r.c4);
    const std::vector<Known> known = remember(r);
    Viewport vp = r.view->viewport();
    vp.zoom = {2, 1};
    vp.rowHeight = 32;
    vp.scrollX = 1920;  // ticks 960..1280
    vp.scrollY = (127 - 66) * 32;
    r.view->setViewport(vp);
    QVERIFY(r.view->accessState().indexOf(r.e4) >= 0);
    QCOMPARE(wrong(r, known, {r.e4}).join(QStringLiteral("; ")), QString());
    if (r.item(r.c4)) QVERIFY(r.name(r.c4).startsWith(QStringLiteral("C4 (60), bar 1 beat 1")));
}

void TestLayeredRollAccessibility::cursorAndSelectionEvents() {
    Rig r;
    std::vector<Recorded> events;
    Recording rec(events);
    int focusChanges = 0;
    QObject guard;  // disconnects the counter when this test ends
    QObject::connect(qApp, &QApplication::focusChanged, &guard, [&](QWidget*, QWidget*) { ++focusChanges; });
    r.key(Qt::Key_Right, Qt::ControlModifier);  // cursor to the first editable note (C4)
    QCOMPARE(r.view->gesture().cursor(), r.c4);
    int focusEvents = 0;
    for (const auto& e : events)
        if (e.type == QAccessible::Focus) {
            ++focusEvents;
            QCOMPARE(e.child, r.base() + r.view->accessState().indexOf(r.c4));
            QVERIFY(e.childName.startsWith(QStringLiteral("C4 (60)")));
        }
    QCOMPARE(focusEvents, 1);
    QVERIFY(std::any_of(events.begin(), events.end(), [](const Recorded& e) { return e.type == QAccessible::SelectionWithin; }));
    QVERIFY(r.item(r.c4));
    QVERIFY(r.item(r.c4)->state().focused && r.item(r.c4)->state().selected);
    QCOMPARE(r.name(r.c4), QStringLiteral("C4 (60), bar 1 beat 1, length 1 beat (480 ticks), velocity 96, track 1 Piano, note cursor, selected"));
    QVERIFY(r.value().startsWith(QStringLiteral("Note cursor: C4 (60), bar 1 beat 1")));
    events.clear();
    r.key(Qt::Key_Right, Qt::ControlModifier);  // the locked note of the chord: read, not selected (MG-1564)
    QCOMPARE(r.view->gesture().cursor(), r.g4);
    QVERIFY(r.view->gesture().selectedIds().empty());
    QVERIFY(r.name(r.g4).contains(QStringLiteral("locked")));
    events.clear();
    r.key(Qt::Key_Right, Qt::ControlModifier);  // next note (E4)
    QCOMPARE(r.view->gesture().cursor(), r.e4);
    QCOMPARE(std::count_if(events.begin(), events.end(), [](const Recorded& e) { return e.type == QAccessible::Focus; }), 1);
    events.clear();
    r.key(Qt::Key_Escape);  // clears the selection
    QVERIFY(std::any_of(events.begin(), events.end(), [](const Recorded& e) { return e.type == QAccessible::SelectionWithin; }));
    for (const auto& a : r.view->accessibleNoteList().notes) QVERIFY(!a.states.selected);
    // Cursor scrolled out of view: still an item, marked outside the view.
    Viewport vp = r.view->viewport();
    vp.scrollX = 2000;
    r.view->setViewport(vp);
    QVERIFY(r.item(r.e4) != nullptr);
    QVERIFY(r.item(r.e4)->state().offscreen);
    QVERIFY(r.name(r.e4).endsWith(QStringLiteral("note cursor, outside the view")));
    QCOMPARE(focusChanges, 0);  // keyboard focus never moved
    rec.stop();
}

void TestLayeredRollAccessibility::keyboardOnlyEditing() {
    Rig r;
    PointerCounter pointer;
    r.view->installEventFilter(&pointer);
    QSignalSpy refused(r.view, &gui::LayeredRollWidget::editRefused);
    r.key(Qt::Key_Right, Qt::ControlModifier);  // select: cursor on C4
    QCOMPARE(r.view->gesture().cursor(), r.c4);
    std::vector<Recorded> events;
    Recording rec(events);
    r.key(Qt::Key_Up);  // move pitch
    rec.stop();
    QVERIFY(r.songNote(r.c4));
    QCOMPARE(r.songNote(r.c4)->pitch, 61);
    QVERIFY(r.name(r.c4).startsWith(QStringLiteral("C#4 (61), bar 1 beat 1,")));
    // FR-005: the edited item reports its new name, and the roll its new value.
    QVERIFY(std::any_of(events.begin(), events.end(), [&](const Recorded& e) {
        return e.type == QAccessible::NameChanged && e.childName.startsWith(QStringLiteral("C#4 (61)"));
    }));
    QVERIFY(std::any_of(events.begin(), events.end(), [](const Recorded& e) {
        return e.type == QAccessible::ValueChanged && e.child == -1;
    }));
    QVERIFY(r.value().startsWith(QStringLiteral("Note cursor: C#4 (61)")));
    r.key(Qt::Key_Right);  // move one beat later
    QCOMPARE(r.songNote(r.c4)->start, Tick(480));
    QVERIFY(r.name(r.c4).startsWith(QStringLiteral("C#4 (61), bar 1 beat 2, length 1 beat (480 ticks)")));
    r.key(Qt::Key_Right, Qt::AltModifier | Qt::ShiftModifier);  // resize the end edge
    QCOMPARE(r.songNote(r.c4)->duration, Tick(960));
    QVERIFY(r.name(r.c4).contains(QStringLiteral("length 2 beats (960 ticks)")));
    r.key(Qt::Key_Left, Qt::AltModifier | Qt::ControlModifier);  // resize the start edge
    QCOMPARE(r.songNote(r.c4)->start, Tick(0));
    QCOMPARE(r.songNote(r.c4)->duration, Tick(1440));
    QVERIFY(r.name(r.c4).contains(QStringLiteral("bar 1 beat 1, length 3 beats (1440 ticks)")));
    r.key(Qt::Key_Plus);  // velocity
    QCOMPARE(r.songNote(r.c4)->velocity, 104);
    QVERIFY(r.name(r.c4).contains(QStringLiteral("velocity 104, track 1 Piano")));
    const std::size_t before = r.doc.comp().tracks[0].notes.size();
    r.key(Qt::Key_Return, Qt::ControlModifier);  // create after the cursor
    QCOMPARE(r.doc.comp().tracks[0].notes.size(), before + 1);
    QAccessibleInterface* item = r.item(r.c4);
    QVERIFY(item);
    const QAccessible::Id itemId = QAccessible::uniqueId(item);
    r.key(Qt::Key_Delete);  // delete the selection (C4)
    QVERIFY(r.songNote(r.c4) == nullptr);
    QVERIFY(QAccessible::accessibleInterface(itemId) == nullptr);
    QVERIFY(r.item(r.c4) == nullptr);
    // Switch track: Alt+Down -> Bass (focus scope follows: its note is no longer context).
    r.key(Qt::Key_Down, Qt::AltModifier);
    QCOMPARE(r.view->layerOrder().active, r.bass);
    QVERIFY(r.view->gesture().scope().contains(r.bass));
    QVERIFY(r.value().contains(QStringLiteral("Active track: track 2 Bass.")));
    QCOMPARE(r.name(r.c3), QStringLiteral("C3 (48), bar 1 beat 2, length 1 beat (480 ticks), velocity 80, track 2 Bass"));
    QVERIFY(r.songNote(r.c3));
    QCOMPARE(r.songNote(r.c3)->pitch, 48);  // Alt+Down never nudged the pitch
    // Alt+Down -> Strings (locked track): editing is refused with a text reason.
    r.key(Qt::Key_Down, Qt::AltModifier);
    QCOMPARE(r.view->layerOrder().active, r.strings);
    QVERIFY(r.view->gesture().scope().empty());
    const int refusedBefore = int(refused.count());
    r.key(Qt::Key_Return, Qt::ControlModifier);
    QCOMPARE(int(refused.count()), refusedBefore + 1);
    QVERIFY(!r.view->statusText().isEmpty());
    // Alt+Up back to Bass, wrapping order.
    r.key(Qt::Key_Up, Qt::AltModifier);
    QCOMPARE(r.view->layerOrder().active, r.bass);
    QCOMPARE(pointer.count, 0);  // keyboard only
}

MG_QTEST_MAIN(test_layered_roll_accessibility, TestLayeredRollAccessibility)
#include "test_layered_roll_accessibility.moc"
