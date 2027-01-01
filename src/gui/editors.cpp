#include "editors.h"

#include <QCheckBox>
#include <QHeaderView>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QSpinBox>
#include <QWheelEvent>
#include <algorithm>
#include <vector>

#include "midigenesis/arrange/track_ops.h"
#include "midigenesis/core/preview_sound.h"
#include "midigenesis/pianoroll/naming.h"
#ifdef Q_OS_MACOS
#include "mac_enter_activates.h"  // MAC-RUN-011
#endif

namespace mg::gui {

// MG-528: visible keyboard focus for the custom canvases: a 2 px outline in the theme highlight colour.
static void paintFocusOutline(QPainter& p, const QWidget* w) {
    if (!w->hasFocus()) return;
    p.setRenderHint(QPainter::Antialiasing, false);
    p.setBrush(Qt::NoBrush);
    QPen pen(w->palette().color(QPalette::Highlight), 2);
    pen.setJoinStyle(Qt::MiterJoin);
    p.setPen(pen);
    p.drawRect(QRectF(w->rect()).adjusted(1, 1, -1, -1));
}

// ---------------- MG-109 timeline ----------------
TimelineWidget::TimelineWidget(StudioDocument* doc, QWidget* parent) : QWidget(parent), doc_(doc) {
    setObjectName("timeline");
    setAccessibleName(tr("Arrangement timeline"));
    setAccessibleDescription(tr("Sections, track clips and energy arc. Drag to select bars; arrow keys move the selection."));
    setFocusPolicy(Qt::StrongFocus);
    setMinimumHeight(120);
    connect(doc_, &StudioDocument::changed, this, qOverload<>(&QWidget::update));
}
void TimelineWidget::setPixelsPerBar(double px) { pxPerBar_ = std::clamp(px, 2.0, 400.0); update(); }
void TimelineWidget::setScrollX(int x) { scroll_ = std::max(0, x); update(); }
double TimelineWidget::tickToX(Tick t) const { return double(t) * pxPerBar_ / double(doc_->comp().timeMap.ticksPerBar(0)) - scroll_; }
Tick TimelineWidget::xToTick(double x) const { return static_cast<Tick>(std::llround((x + scroll_) * double(doc_->comp().timeMap.ticksPerBar(0)) / pxPerBar_)); }
Tick TimelineWidget::beatSnap(Tick t) const { return edit::snapTick(std::max<Tick>(0, t), doc_->comp().timeMap.ticksPerBeat(0)); }
void TimelineWidget::setSelection(Tick a, Tick b) {
    selA_ = std::min(a, b); selB_ = std::max(a, b);
    emit selectionChanged(selA_, selB_);
    update();
}
void TimelineWidget::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.fillRect(rect(), palette().base());
    const auto& c = doc_->comp();
    int rowH = std::max(10, (height() - 30) / std::max<int>(1, static_cast<int>(c.tracks.size())));
    const PrivateMarks marks = doc_->presentPrivateMarks();
    for (const auto& s : c.sections) {
        const std::string word = privatePlaceWord(marks, c, c.timeMap.barToTick(s.startBar), c.timeMap.barToTick(s.startBar + s.bars));  // MG-4341
        double x0 = tickToX(c.timeMap.barToTick(s.startBar)), x1 = tickToX(c.timeMap.barToTick(s.startBar + s.bars));
        p.setPen(palette().text().color());
        p.drawRect(QRectF(x0, 0, x1 - x0, 16));
        p.drawText(QRectF(x0 + 2, 0, x1 - x0, 16), Qt::AlignVCenter, QString::fromStdString(word.empty() ? s.label : s.label + ", " + word));
        p.fillRect(QRectF(x0, 16 - 14 * s.energy, x1 - x0, 2), palette().highlight());  // energy arc
    }
    for (std::size_t i = 0; i < c.tracks.size(); ++i)
        for (const auto& s : c.sections) {
            Tick a = c.timeMap.barToTick(s.startBar), b = c.timeMap.barToTick(s.startBar + s.bars);
            bool has = std::any_of(c.tracks[i].notes.begin(), c.tracks[i].notes.end(), [&](const Note& n) { return n.start >= a && n.start < b; });
            if (has) p.fillRect(QRectF(tickToX(a) + 1, 20 + double(i) * rowH, tickToX(b) - tickToX(a) - 2, rowH - 2), c.tracks[i].muted ? palette().mid() : palette().button());
        }
    if (selB_ > selA_) p.fillRect(QRectF(tickToX(selA_), 0, tickToX(selB_) - tickToX(selA_), height()), QColor(80, 140, 255, 60));
    for (Tick m : markers_) p.drawLine(QPointF(tickToX(m), 0), QPointF(tickToX(m), height()));
    paintFocusOutline(p, this);
}
void TimelineWidget::mousePressEvent(QMouseEvent* e) { anchor_ = beatSnap(xToTick(e->position().x())); setSelection(anchor_, anchor_); }
void TimelineWidget::mouseMoveEvent(QMouseEvent* e) { if (e->buttons() & Qt::LeftButton) setSelection(anchor_, beatSnap(xToTick(e->position().x()))); }
void TimelineWidget::wheelEvent(QWheelEvent* e) {
    if (e->modifiers() & Qt::ControlModifier) setPixelsPerBar(pxPerBar_ * (e->angleDelta().y() > 0 ? 1.25 : 0.8));
    else setScrollX(scroll_ - e->angleDelta().y() / 2);
}
void TimelineWidget::keyPressEvent(QKeyEvent* e) {
    Tick bar = doc_->comp().timeMap.ticksPerBar(0);
    if (e->key() == Qt::Key_Right) setSelection(selA_ + bar, selB_ + bar);
    else if (e->key() == Qt::Key_Left && selA_ >= bar) setSelection(selA_ - bar, selB_ - bar);
    else if (e->key() == Qt::Key_Plus) setPixelsPerBar(pxPerBar_ * 1.25);
    else if (e->key() == Qt::Key_Minus) setPixelsPerBar(pxPerBar_ * 0.8);
    else QWidget::keyPressEvent(e);
}

// ---------------- MG-110 piano roll ----------------
PianoRollWidget::PianoRollWidget(StudioDocument* doc, QWidget* parent) : QWidget(parent), doc_(doc) {
    setObjectName("pianoRoll");
    setAccessibleName(tr("Piano roll"));
    setAccessibleDescription(tr("Ctrl+Right or Ctrl+Left moves the note cursor (Ctrl+Up or Ctrl+Down within a chord), Alt+Down or Alt+Up "
                                "switches the active track, arrows move the cursor note, +/- change its velocity, Delete removes it, "
                                "Esc clears the cursor. With the pointer: double-click to add a note, drag to move, drag the right "
                                "edge to resize."));
    setFocusPolicy(Qt::StrongFocus);
    setMinimumHeight(200);
    connect(doc_, &StudioDocument::changed, this, qOverload<>(&QWidget::update));
    // MG-1575: notes are numbered anew in every song, so the chosen note does not stay when another song is shown.
    connect(doc_, &StudioDocument::projectOpened, this, [this] { select(0); });
    connect(doc_, &StudioDocument::songLoaded, this, [this] { select(0); });
}
void PianoRollWidget::setTrack(StableId id) { track_ = id; selected_ = 0; update(); }
QPointF PianoRollWidget::notePos(Tick t, int pitch) const { return {double(t) * pxPerTick_, double(topPitch_ - pitch) * noteH_}; }
const Note* PianoRollWidget::hit(QPointF p, bool* nearEdge) const {
    for (const auto& t : doc_->comp().tracks) {
        if (t.id != track_) continue;
        for (const auto& n : t.notes) {
            QRectF r(notePos(n.start, n.pitch), QSizeF(double(n.duration) * pxPerTick_, noteH_));
            // MG-2558 tie rule: half-open spans [left, right) and [top, bottom), so a shared boundary belongs to the
            // later note (QRectF::contains counted both edges and gave it to whichever note came first).
            if (p.x() >= r.left() && p.x() < r.right() && p.y() >= r.top() && p.y() < r.bottom()) {
                if (nearEdge) *nearEdge = p.x() > r.right() - 4;
                return &n;
            }
        }
    }
    return nullptr;
}
void PianoRollWidget::applyEdit(const QString& label, const std::function<Status(Composition&)>& op) {
    lastError_.clear();
    doc_->apply(label, op, &lastError_);
}
void PianoRollWidget::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.fillRect(rect(), palette().base());
    const auto& c = doc_->comp();
    Tick beat = c.timeMap.ticksPerBeat(0);
    p.setPen(palette().mid().color());
    for (Tick t = 0; double(t) * pxPerTick_ < width(); t += beat) p.drawLine(QPointF(double(t) * pxPerTick_, 0), QPointF(double(t) * pxPerTick_, height()));
    for (const auto& t : c.tracks) {
        if (t.id != track_) continue;
        for (const auto& n : t.notes) {
            QRectF r(notePos(n.start, n.pitch), QSizeF(double(n.duration) * pxPerTick_, noteH_ - 1));
            QColor col = n.locked || t.locked ? palette().mid().color() : palette().highlight().color();
            col.setAlpha(80 + n.velocity);
            p.fillRect(r, col);
            if (n.id == selected_) { p.setPen(palette().text().color()); p.drawRect(r); }
        }
    }
    paintFocusOutline(p, this);
}
void PianoRollWidget::mousePressEvent(QMouseEvent* e) {
    setFocus();
    bool edge = false;
    const Note* n = hit(e->position(), &edge);
    selected_ = n ? n->id : 0;
    drag_ = n ? (edge ? Drag::Resize : Drag::Move) : Drag::None;
    pressPos_ = e->position();
    update();
}
void PianoRollWidget::mouseMoveEvent(QMouseEvent*) {}
void PianoRollWidget::mouseReleaseEvent(QMouseEvent* e) {
    if (!selected_ || drag_ == Drag::None) return;
    QPointF d = e->position() - pressPos_;
    StableId nid = selected_, tid = track_;
    Tick snap = snap_;
    if (drag_ == Drag::Move) {
        Tick dt = static_cast<Tick>(std::llround(d.x() / pxPerTick_));
        int dp = -static_cast<int>(std::lround(d.y() / noteH_));
        if (dt != 0 || dp != 0) applyEdit(tr("Move note"), [=](Composition& c) { return edit::moveNote(c, tid, nid, dt, dp, snap); });
    } else {
        Tick dt = static_cast<Tick>(std::llround(d.x() / pxPerTick_));
        Tick cur = 0;
        for (auto& t : doc_->comp().tracks) if (t.id == tid) for (auto& n : t.notes) if (n.id == nid) cur = n.duration;
        if (dt != 0) applyEdit(tr("Resize note"), [=](Composition& c) { return edit::resizeNote(c, tid, nid, cur + dt, snap); });
    }
    drag_ = Drag::None;
}
void PianoRollWidget::mouseDoubleClickEvent(QMouseEvent* e) {
    if (!track_) return;
    Tick start = edit::snapTick(xToTick(e->position().x()), snap_);
    int pitch = yToPitch(e->position().y());
    StableId tid = track_;
    Tick len = std::max<Tick>(snap_, 120);
    StableId newId = 0;
    applyEdit(tr("Add note"), [&](Composition& c) {
        auto r = edit::addNote(c, tid, start, len, pitch, 96);
        if (!r) return Status(r.error());
        newId = r.value();
        return okStatus();
    });
    if (newId) selected_ = newId;
}
namespace {
// Notes of a track in note-cursor order: start ascending, then pitch descending, then id (MG-530 order).
std::vector<const Note*> cursorOrder(const Composition& c, StableId track) {
    std::vector<const Note*> v;
    for (const auto& t : c.tracks)
        if (t.id == track)
            for (const auto& n : t.notes) v.push_back(&n);
    std::sort(v.begin(), v.end(), [](const Note* a, const Note* b) {
        if (a->start != b->start) return a->start < b->start;
        if (a->pitch != b->pitch) return a->pitch > b->pitch;
        return a->id < b->id;
    });
    return v;
}
}  // namespace

bool PianoRollWidget::moveCursor(int step) {
    const auto order = cursorOrder(doc_->comp(), track_);
    if (order.empty()) return false;
    int at = -1;
    for (int i = 0; i < int(order.size()); ++i)
        if (order[std::size_t(i)]->id == selected_) at = i;
    const int next = at < 0 ? (step > 0 ? 0 : int(order.size()) - 1) : std::clamp(at + step, 0, int(order.size()) - 1);
    selected_ = order[std::size_t(next)]->id;
    update();
    return true;
}

bool PianoRollWidget::moveCursorInChord(int step) {
    const auto order = cursorOrder(doc_->comp(), track_);
    const Note* cur = nullptr;
    for (const Note* n : order)
        if (n->id == selected_) cur = n;
    if (!cur) return moveCursor(1);  // no cursor yet: start at the first note
    const Note* best = nullptr;  // nearest pitch above (step > 0) or below at the same start
    for (const Note* n : order) {
        if (n->start != cur->start || n == cur) continue;
        if (step > 0 && n->pitch > cur->pitch && (!best || n->pitch < best->pitch)) best = n;
        if (step < 0 && n->pitch < cur->pitch && (!best || n->pitch > best->pitch)) best = n;
    }
    if (!best) return false;
    selected_ = best->id;
    update();
    return true;
}

bool PianoRollWidget::switchActiveTrack(int step) {
    const auto& tracks = doc_->comp().tracks;
    const int n = int(tracks.size());
    int at = -1;
    for (int i = 0; i < n; ++i)
        if (tracks[std::size_t(i)].id == track_) at = i;
    for (int k = 1; k <= n; ++k) {
        const int i = at < 0 ? (step > 0 ? k - 1 : n - k) : ((at + step * k) % n + n) % n;
        const Track& t = tracks[std::size_t(i)];
        if (t.locked || t.id == track_) continue;
        setTrack(t.id);
        emit activeTrackChanged(t.id);
        return true;
    }
    return false;
}

void PianoRollWidget::keyPressEvent(QKeyEvent* e) {
    // MG-568 follow-up (KJ-F1/F2): note cursor and track switch keys first (they never edit the song).
    const auto mods = e->modifiers() & ~Qt::KeypadModifier;
    if (mods == Qt::ControlModifier) {
        switch (e->key()) {
            case Qt::Key_Right: moveCursor(1); return;
            case Qt::Key_Left: moveCursor(-1); return;
            case Qt::Key_Up: moveCursorInChord(1); return;
            case Qt::Key_Down: moveCursorInChord(-1); return;
            default: break;
        }
    }
    if (mods == Qt::AltModifier && (e->key() == Qt::Key_Down || e->key() == Qt::Key_Up)) {
        switchActiveTrack(e->key() == Qt::Key_Down ? 1 : -1);
        return;
    }
    if (mods == Qt::NoModifier && e->key() == Qt::Key_Escape && selected_) {
        selected_ = 0;
        update();
        return;
    }
    if (!selected_ || (mods != Qt::NoModifier && mods != Qt::ShiftModifier)) { QWidget::keyPressEvent(e); return; }
    StableId nid = selected_, tid = track_;
    Tick step = std::max<Tick>(1, snap_);
    switch (e->key()) {
        case Qt::Key_Delete: case Qt::Key_Backspace:
            applyEdit(tr("Delete note"), [=](Composition& c) { return edit::deleteNote(c, tid, nid); });
            if (lastError_.isEmpty()) selected_ = 0;
            break;
        case Qt::Key_Left: applyEdit(tr("Move note"), [=, this](Composition& c) { return edit::moveNote(c, tid, nid, -step, 0, snap_); }); break;
        case Qt::Key_Right: applyEdit(tr("Move note"), [=, this](Composition& c) { return edit::moveNote(c, tid, nid, step, 0, snap_); }); break;
        case Qt::Key_Up: applyEdit(tr("Transpose note"), [=](Composition& c) { return edit::moveNote(c, tid, nid, 0, 1, 0); }); break;
        case Qt::Key_Down: applyEdit(tr("Transpose note"), [=](Composition& c) { return edit::moveNote(c, tid, nid, 0, -1, 0); }); break;
        case Qt::Key_Plus: case Qt::Key_Minus: {
            int v = 0;
            for (auto& t : doc_->comp().tracks) if (t.id == tid) for (auto& n : t.notes) if (n.id == nid) v = n.velocity;
            int nv = std::clamp(v + (e->key() == Qt::Key_Plus ? 8 : -8), 1, 127);
            applyEdit(tr("Velocity"), [=](Composition& c) { return edit::setVelocity(c, tid, nid, nv); });
            break;
        }
        default: QWidget::keyPressEvent(e);
    }
}

// ---------------- MG-111 chord editor ----------------
ChordEditor::ChordEditor(StudioDocument* doc, QWidget* parent) : QTableWidget(parent), doc_(doc) {
    setObjectName("chordEditor"); nameTableCornerButton(this);
    setAccessibleName(tr("Chord editor"));
    setColumnCount(3);
    setHorizontalHeaderLabels({tr("Bar"), tr("Chord"), tr("Function")});
    horizontalHeader()->setStretchLastSection(true);
    connect(doc_, &StudioDocument::changed, this, &ChordEditor::refresh, Qt::QueuedConnection);  // never rebuild inside an item signal
    connect(this, &QTableWidget::itemChanged, this, [this](QTableWidgetItem* it) {
        if (updating_ || it->column() != 1) return;
        std::size_t idx = static_cast<std::size_t>(it->row());
        std::string sym = it->text().toStdString();
        edit::Region reg;
        error_.clear();
        bool ok = doc_->apply(tr("Edit chord"), [&](Composition& c) {
            auto r = edit::setChordSymbol(c, idx, sym);
            if (!r) return Status(r.error());
            reg = r.value();
            return okStatus();
        }, &error_);
        if (ok) { region_ = reg; emit regenerationAuthorized(reg.startBar, reg.endBar); }
        else refresh();  // revert invalid input
    });
    refresh();
}
void ChordEditor::refresh() {
    updating_ = true;
    const auto& c = doc_->comp();
    setRowCount(static_cast<int>(c.chords.size()));
    for (int i = 0; i < rowCount(); ++i) {
        const auto& ch = c.chords[static_cast<std::size_t>(i)];
        auto* bar = new QTableWidgetItem(QString::number(c.timeMap.tickToBar(ch.start).bar + 1));
        bar->setFlags(bar->flags() & ~Qt::ItemIsEditable);
        auto* sym = new QTableWidgetItem(QString::fromStdString(ch.symbol));
        if (ch.locked) sym->setFlags(sym->flags() & ~Qt::ItemIsEditable);
        auto* rom = new QTableWidgetItem(ch.estimated ? tr("estimated") : QString::fromStdString(ch.roman));
        rom->setFlags(rom->flags() & ~Qt::ItemIsEditable);
        setItem(i, 0, bar); setItem(i, 1, sym); setItem(i, 2, rom);
    }
    updating_ = false;
}

// ---------------- MG-112 track controls ----------------
void TrackPanel::setColorTheme(roll::Theme t) {
    colorTheme_ = t;
    refresh();
}
TrackPanel::TrackPanel(StudioDocument* doc, QWidget* parent) : QTableWidget(parent), doc_(doc) {
    setObjectName("trackPanel"); nameTableCornerButton(this);
    setAccessibleName(tr("Track controls"));
    setColumnCount(ColumnCount);
    setHorizontalHeaderLabels({tr("Track"), tr("Role"), tr("Mute"), tr("Solo"), tr("Lock"), tr("Program"), tr("Channel")});
    connect(doc_, &StudioDocument::changed, this, &TrackPanel::refresh, Qt::QueuedConnection);  // never delete a sender mid-signal
    connect(this, &QTableWidget::cellClicked, this, [this](int row, int) {
        if (row >= 0 && row < static_cast<int>(doc_->comp().tracks.size())) emit trackActivated(doc_->comp().tracks[static_cast<std::size_t>(row)].id);
    });
    // MG-527: keyboard track switch: arrow to a row and press Enter (item activation).
#ifdef Q_OS_MACOS
    enterActivates(this);  // MAC-RUN-011
#endif
    connect(this, &QAbstractItemView::activated, this, [this](const QModelIndex& ix) {
        const int row = ix.row();
        if (row >= 0 && row < static_cast<int>(doc_->comp().tracks.size())) emit trackActivated(doc_->comp().tracks[static_cast<std::size_t>(row)].id);
    });
    // MG-2432: Mute, Solo and Lock take only the width they need; the name and the role give way first (the whole name is in the tool tip).
    for (const int col : {Mute, Solo, Lock}) horizontalHeader()->setSectionResizeMode(col, QHeaderView::ResizeToContents);
    horizontalHeader()->setMinimumSectionSize(16);  // the style's own least width is wider than a check box
    connect(horizontalHeader(), &QHeaderView::sectionResized, this, [this](int col, int, int) {
        if (!fitting_ && (col == Name || col == Role)) ownWidths_ = true;  // the person's own width stays
    });
    refresh();
}

void TrackPanel::resizeEvent(QResizeEvent* e) {
    QTableWidget::resizeEvent(e);
    fitTextColumns();
}

void TrackPanel::fitTextColumns() {
    if (ownWidths_) return;
    constexpr int kLeastRole = 20, kLeastName = 36;
    const auto head = [this](bool letters) {
        const QString words[] = {tr("Mute"), tr("Solo"), tr("Lock")};
        int room = viewport()->width();
        for (const int col : {Mute, Solo, Lock}) {
            QTableWidgetItem* item = horizontalHeaderItem(col);
            const QString& word = words[col - Mute];
            item->setText(letters ? word.left(1) : word);
            item->setToolTip(word);
            item->setData(Qt::AccessibleTextRole, word);
            room -= std::max(sizeHintForColumn(col), horizontalHeader()->sectionSizeHint(col));
        }
        return room;
    };
    fitting_ = true;
    int room = head(false);
    if (room < kLeastRole + kLeastName) room = head(true);  // a narrow dock: M, S, L, with the word in the tool tip
    const int usual = horizontalHeader()->defaultSectionSize();
    const int role = std::clamp(room * 2 / 5, kLeastRole, usual);
    setColumnWidth(Role, role);
    setColumnWidth(Name, std::clamp(room - role, kLeastName, usual));
    fitting_ = false;
}

void TrackPanel::refresh() {
    if (updating_) return;
    updating_ = true;
    const auto& c = doc_->comp();
    setRowCount(static_cast<int>(c.tracks.size()));
    for (int i = 0; i < rowCount(); ++i) {
        const Track& t = c.tracks[static_cast<std::size_t>(i)];
        StableId id = t.id;
        {
            // MG-529: colour swatch from the MG-410 palette plus a spoken description (number, name, colour words,
            // pattern, role, states), so the track colour is never the only cue.
            auto* nameItem = new QTableWidgetItem(QString::fromStdString(t.name));
            const roll::TrackStyle st = roll::trackStyle(roll::TrackPalette::builtin(), t.id, colorTheme_);
            nameItem->setData(Qt::DecorationRole, QColor(st.color.r, st.color.g, st.color.b));
            nameItem->setData(Qt::AccessibleTextRole, QString::fromStdString(roll::trackDescription(st, t.name, roleName(t.role), roll::TrackStates{t.muted, t.solo, t.locked})));
            nameItem->setToolTip(QStringLiteral("<qt>%1</qt>").arg(QString::fromStdString(t.name).toHtmlEscaped()));
            setItem(i, Name, nameItem);
        }
        setItem(i, Role, new QTableWidgetItem(QString::fromStdString(roleName(t.role))));
        auto mkCheck = [&](int col, bool val, const QString& name, std::function<void(Track&, bool)> setter) {
            auto* cb = new QCheckBox(this);
            cb->setChecked(val);
            cb->setAccessibleName(name + " " + QString::fromStdString(t.name));
            connect(cb, &QCheckBox::toggled, this, [this, id, setter, name](bool on) {
                doc_->apply(name, [&](Composition& cc) { Track* x = cc.findTrack(id); if (!x) return Status::fail("ui.track", "gone"); setter(*x, on); return okStatus(); });
            });
            setCellWidget(i, col, cb);
        };
        mkCheck(Mute, t.muted, tr("Mute"), [](Track& x, bool on) { x.muted = on; });
        mkCheck(Solo, t.solo, tr("Solo"), [](Track& x, bool on) { x.solo = on; });
        mkCheck(Lock, t.locked, tr("Lock"), [](Track& x, bool on) { x.locked = on; });
        auto* prog = new QSpinBox(this);
        // MG-3552: -1 stands for "MIDI files name no program"; the sound that is heard here is in the tool tip. So every number,
        // the heard one too, is a change that can be chosen.
        const bool onlyHeard = hasOnlyPreviewSound(c, t);
        prog->setRange(-1, 127);
        prog->setSpecialValueText(tr("none"));
        prog->setValue(onlyHeard ? -1 : t.program);
        prog->setToolTip(onlyHeard ? tr("MIDI files name no program for this track. Here it plays with program %1.").arg(t.program)
                                   : tr("Below 0: MIDI files name no program for this track."));
        prog->setAccessibleName(tr("Program") + " " + QString::fromStdString(t.name));
        // MG-520 (MG-515 follow-up): locked tracks keep their instrument; the box is disabled and edits are refused.
        prog->setEnabled(!t.locked);
        if (t.locked) prog->setToolTip(tr("The track is locked: unlock it to change its program."));
        connect(prog, &QSpinBox::valueChanged, this, [this, id](int v) {
            QString err;
            if (!doc_->apply(tr("Program"), [&](Composition& cc) { return v < 0 ? arrange::leaveInstrumentOut(cc, id) : edit::setTrackProgram(cc, id, v); }, &err)) {
                lastError_ = err;
                QMetaObject::invokeMethod(this, [this] { refresh(); }, Qt::QueuedConnection);  // back to the document value
            }
        });
        setCellWidget(i, Program, prog);
        auto* ch = new QSpinBox(this);
        ch->setRange(1, 16);
        ch->setValue(t.channel + 1);
        ch->setAccessibleName(tr("Channel") + " " + QString::fromStdString(t.name));
        // MG-520 follow-up: like the program box, the channel box is disabled on locked tracks and reverts on refusal.
        ch->setEnabled(!t.locked);
        if (t.locked) ch->setToolTip(tr("The track is locked: unlock it to change its channel."));
        connect(ch, &QSpinBox::valueChanged, this, [this, id](int v) {
            QString err;
            if (!doc_->apply(tr("Channel"), [&](Composition& cc) { return edit::setTrackChannel(cc, id, v - 1); }, &err)) {
                lastError_ = err;
                QMetaObject::invokeMethod(this, [this] { refresh(); }, Qt::QueuedConnection);  // back to the document value
            }
        });
        setCellWidget(i, Channel, ch);
    }
    fitTextColumns();
    updating_ = false;
}

}  // namespace mg::gui
