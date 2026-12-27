#include "pianoroll_accessible.h"

#include <QAccessible>
#include <QAccessibleWidget>
#include <QPointer>
#include <algorithm>
#include <map>

#include "pianoroll_raster.h"

namespace mg::gui {

using mg::roll::AccessibleNoteList;
using mg::roll::NoteItem;
using mg::roll::NoteWording;

int RollAccessState::indexOf(StableId noteId) const {
    for (std::size_t i = 0; i < list.notes.size(); ++i)
        if (list.notes[i].noteId == noteId) return int(i);
    return -1;
}

RollAccessState::~RollAccessState() {
    for (const auto& [note, id] : ids)
        if (QAccessible::accessibleInterface(id)) QAccessible::deleteAccessibleInterface(id);
}

namespace {

class RollNoteAccessible : public QAccessibleInterface {
public:
    RollNoteAccessible(LayeredRollWidget* roll, StableId noteId) : roll_(roll), noteId_(noteId) {}
    StableId noteId() const { return noteId_; }

    bool isValid() const override { return roll_ && index() >= 0; }
    QObject* object() const override { return nullptr; }
    QWindow* window() const override { return roll_ ? roll_->window()->windowHandle() : nullptr; }
    QAccessibleInterface* parent() const override { return roll_ ? QAccessible::queryAccessibleInterface(roll_.data()) : nullptr; }
    QAccessibleInterface* child(int) const override { return nullptr; }
    int childCount() const override { return 0; }
    int indexOfChild(const QAccessibleInterface*) const override { return -1; }
    QAccessibleInterface* childAt(int, int) const override { return nullptr; }
    QString text(QAccessible::Text t) const override {
        const int i = index();
        if (i < 0 || t != QAccessible::Name) return {};
        return roll_->accessState().names[std::size_t(i)];
    }
    void setText(QAccessible::Text, const QString&) override {}
    QRect rect() const override {
        const int i = index();
        if (i < 0) return {};
        const auto& r = roll_->accessState().list.notes[std::size_t(i)].rect;
        const QRect local = QRect(QPoint(0, 0), roll_->size())
                                .intersected(QRect(int(std::clamp<std::int64_t>(r.x, -1, roll_->width() + 1)),
                                                   int(std::clamp<std::int64_t>(r.y, -1, roll_->height() + 1)),
                                                   int(std::min<std::int64_t>(r.w, roll_->width() + 2)),
                                                   int(std::min<std::int64_t>(r.h, roll_->height() + 2))));
        if (local.isEmpty()) return {};
        return QRect(roll_->mapToGlobal(local.topLeft()), local.size());
    }
    QAccessible::Role role() const override { return QAccessible::ListItem; }
    QAccessible::State state() const override {
        QAccessible::State s;
        const int i = index();
        if (i < 0) {
            s.invalid = true;
            return s;
        }
        const auto& st = roll_->accessState().list.notes[std::size_t(i)].states;
        s.focusable = true;
        s.focused = st.cursor;
        s.selectable = !st.context && !st.locked;
        s.selected = st.selected;
        s.readOnly = st.context || st.locked;
        s.offscreen = st.outsideView;
        return s;
    }

private:
    QPointer<LayeredRollWidget> roll_;
    StableId noteId_;
    int index() const { return roll_ ? roll_->accessState().indexOf(noteId_) : -1; }
};

class RollAccessible : public QAccessibleWidget {
public:
    explicit RollAccessible(LayeredRollWidget* w) : QAccessibleWidget(w, QAccessible::List) {}
    LayeredRollWidget* roll() const { return static_cast<LayeredRollWidget*>(widget()); }

    int childCount() const override { return QAccessibleWidget::childCount() + int(roll()->accessState().list.notes.size()); }
    QAccessibleInterface* child(int index) const override {
        const int base = QAccessibleWidget::childCount();
        if (index < base) return QAccessibleWidget::child(index);
        RollAccessState& st = roll()->accessState();
        const std::size_t i = std::size_t(index - base);
        if (index < 0 || i >= st.list.notes.size()) return nullptr;
        const StableId note = st.list.notes[i].noteId;
        auto it = st.ids.find(note);
        if (it != st.ids.end())
            if (QAccessibleInterface* existing = QAccessible::accessibleInterface(it->second)) return existing;
        auto* item = new RollNoteAccessible(roll(), note);
        st.ids[note] = QAccessible::registerAccessibleInterface(item);
        return item;
    }
    int indexOfChild(const QAccessibleInterface* c) const override {
        if (const auto* item = dynamic_cast<const RollNoteAccessible*>(c)) {
            const int i = roll()->accessState().indexOf(item->noteId());
            return i < 0 ? -1 : QAccessibleWidget::childCount() + i;
        }
        return QAccessibleWidget::indexOfChild(c);
    }
    QAccessibleInterface* childAt(int x, int y) const override {
        if (QAccessibleInterface* w = QAccessibleWidget::childAt(x, y)) return w;
        const QPoint p = roll()->mapFromGlobal(QPoint(x, y));
        const auto& notes = roll()->accessState().list.notes;
        for (std::size_t i = notes.size(); i-- > 0;) {  // later items are drawn later (on top) within a start
            const auto& r = notes[i].rect;
            if (notes[i].states.outsideView) continue;
            if (p.x() >= r.x && p.x() < r.x + r.w && p.y() >= r.y && p.y() < r.y + r.h)
                return child(QAccessibleWidget::childCount() + int(i));
        }
        return nullptr;
    }
    QString text(QAccessible::Text t) const override {
        if (t == QAccessible::Value) return roll()->accessState().summary;
        return QAccessibleWidget::text(t);
    }
};

QAccessibleInterface* rollFactory(const QString&, QObject* object) {
    if (auto* roll = qobject_cast<LayeredRollWidget*>(object)) return new RollAccessible(roll);
    return nullptr;
}

QString trackWords(const NoteWording& w, StableId trackId) {
    if (w.trackNumber <= 0) return QObject::tr("track ID %1").arg(trackId);
    QString s = QObject::tr("track %1").arg(w.trackNumber);
    if (!w.trackName.empty()) s += QLatin1Char(' ') + QString::fromStdString(w.trackName);
    return s;
}

}  // namespace

void installRollAccessibility() {
    static bool installed = false;
    if (installed) return;
    installed = true;
    QAccessible::installFactory(rollFactory);
}

QString describeRollNote(const LayeredRollWidget& roll, StableId noteId) {
    const auto scene = roll.scene();
    const NoteItem* n = scene ? scene->findNote(noteId) : nullptr;
    if (!n) return {};
    mg::roll::NoteStates s;
    s.locked = n->locked;
    const NoteWording w = mg::roll::noteWording(*scene, roll.song(), n->trackId, roll.timeMap(), roll.pitchView());
    QString t = QString::fromStdString(mg::roll::describeNote(*n, w, s));
    if (const mg::Composition* song = roll.song())
        if (auto locks = mg::regionLocksOf(*song); locks.ok())
            if (const auto rl = mg::roll::regionLockState(locks.value(), *n); rl.protects) t += QStringLiteral(", ") + QString::fromStdString(rl.words);
    if (const mg::Composition* song = roll.song(); song && mg::isPrivatePlace(mg::privateMarksOf(*song), n->trackId, n->start, n->end())) t += QObject::tr(", private");
    return t;
}

void refreshRollAccessibility(LayeredRollWidget& roll, RollAccessState& st, bool notify) {
    const bool active = notify && QAccessible::isActive();
    if (notify && !active) {
        st.dirty = true;
        return;
    }
    // Snapshot of the previous state for the event diff.
    std::map<StableId, QString> before;
    for (std::size_t i = 0; i < st.list.notes.size() && i < st.names.size(); ++i) before[st.list.notes[i].noteId] = st.names[i];
    const bool hadState = !st.dirty || !before.empty();
    const StableId oldCursor = st.cursor;
    const std::vector<StableId> oldSelected = st.selected;
    const QString oldSummary = st.summary;

    const auto scene = roll.scene();
    const auto& gesture = roll.gesture();
    st.cursor = gesture.cursor();
    st.selected = gesture.selectedIds();
    std::sort(st.selected.begin(), st.selected.end());
    st.list = scene ? mg::roll::accessibleNotes(*scene, roll.layerOrder(), roll.viewport(), gesture.scope(), st.selected, st.cursor)
                    : AccessibleNoteList{};
    st.names.clear();
    std::map<StableId, NoteWording> wording;
    const auto wordingFor = [&](StableId track) -> const NoteWording& {
        auto it = wording.find(track);
        if (it == wording.end())
            it = wording.emplace(track, mg::roll::noteWording(*scene, roll.song(), track, roll.timeMap(), roll.pitchView())).first;
        return it->second;
    };
    // MG-1567: who wrote the note, in words, when the song has a version history.
    const auto writtenBy = [&roll](StableId note) {
        const auto& who = roll.noteAuthorship();
        return who.known ? QStringLiteral(", ") + QString::fromUtf8(mg::roll::authorWords(who.of(note)).data(), static_cast<qsizetype>(mg::roll::authorWords(who.of(note)).size())) : QString();
    };
    // MG-2522: region locks (MG-443) in the spoken name; a fully locked note is read-only. Unreadable locks: none here
    // (the edit path fails closed on its own).
    std::vector<mg::RegionLock> regionLocks;
    if (const mg::Composition* song = roll.song())
        if (auto locks = mg::regionLocksOf(*song); locks.ok()) regionLocks = std::move(locks).take();
    const mg::PrivateMarks marks = roll.song() ? mg::privateMarksOf(*roll.song()) : mg::PrivateMarks{};  // MG-4341
    QString cursorWords;
    for (auto& a : st.list.notes) {
        const NoteItem* n = scene->findNote(a.noteId);
        QString name = n ? QString::fromStdString(mg::roll::describeNote(*n, wordingFor(a.trackId), a.states)) : QString();
        if (n && !regionLocks.empty()) {
            const mg::roll::RegionLockState rl = mg::roll::regionLockState(regionLocks, *n);
            if (rl.protects) name += QStringLiteral(", ") + QString::fromStdString(rl.words);
            if (rl.full) a.states.locked = true;
        }
        if (n && mg::isPrivatePlace(marks, n->trackId, n->start, n->end())) name += QObject::tr(", private");
        st.names.push_back(n ? name + writtenBy(a.noteId) : QString());
        if (a.states.cursor) cursorWords = st.names.back();
    }
    if (scene && st.cursor && cursorWords.isEmpty())
        if (const NoteItem* n = scene->findNote(st.cursor)) {  // cursor note on a hidden layer: still described
            mg::roll::NoteStates s;
            s.cursor = true;
            s.outsideView = true;
            cursorWords = QString::fromStdString(mg::roll::describeNote(*n, wordingFor(n->trackId), s)) + writtenBy(n->noteId);
        }
    QString active_;
    const StableId activeTrack = roll.layerOrder().active;
    active_ = (scene && activeTrack) ? trackWords(wordingFor(activeTrack), activeTrack) : QObject::tr("none");
    st.summary = QString::fromStdString(mg::roll::accessibleSummary(st.list, cursorWords.toStdString(),
                                                                     st.selected.size(), active_.toStdString()));
    st.dirty = false;

    // Items whose note left the list are deleted (never re-bound).
    for (auto it = st.ids.begin(); it != st.ids.end();) {
        if (st.indexOf(it->first) < 0) {
            if (QAccessible::accessibleInterface(it->second)) QAccessible::deleteAccessibleInterface(it->second);
            it = st.ids.erase(it);
        } else {
            ++it;
        }
    }
    if (!active || !hadState) return;

    const int base = [&] {
        QAccessibleInterface* iface = QAccessible::queryAccessibleInterface(&roll);
        return iface ? iface->childCount() - int(st.list.notes.size()) : 0;
    }();
    bool membership = before.size() != st.list.notes.size();
    for (std::size_t i = 0; i < st.list.notes.size(); ++i) {
        const auto it = before.find(st.list.notes[i].noteId);
        if (it == before.end()) {
            membership = true;
            continue;
        }
        if (it->second != st.names[i]) {
            QAccessibleEvent ev(&roll, QAccessible::NameChanged);
            ev.setChild(base + int(i));
            QAccessible::updateAccessibility(&ev);
        }
    }
    if (st.cursor != oldCursor && st.cursor != 0) {
        const int i = st.indexOf(st.cursor);
        if (i >= 0) {
            QAccessibleEvent ev(&roll, QAccessible::Focus);
            ev.setChild(base + i);
            QAccessible::updateAccessibility(&ev);
        }
    }
    if (st.selected != oldSelected) {
        QAccessibleEvent ev(&roll, QAccessible::SelectionWithin);
        QAccessible::updateAccessibility(&ev);
    }
    if (membership || st.summary != oldSummary) {
        QAccessibleValueChangeEvent ev(&roll, st.summary);
        QAccessible::updateAccessibility(&ev);
    }
}

}  // namespace mg::gui
