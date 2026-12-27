// MG-2495 resize buttons of the layered piano roll.
#include "roll_resize_bar.h"

#include <QHBoxLayout>
#include <QInputDialog>
#include <QMenu>
#include <QStringList>
#include <QToolButton>

#include "midigenesis/pianoroll/drums.h"
#include "pianoroll_raster.h"

namespace mg::gui {

RollResizeBar::RollResizeBar(LayeredRollWidget* roll, QWidget* parent) : QWidget(parent), roll_(roll) {
    setObjectName(QStringLiteral("rollResizeBar"));
    setAccessibleName(tr("Resize selected notes, isolate tracks or bars"));
    auto* row = new QHBoxLayout(this);
    row->setContentsMargins(0, 0, 0, 0);
    row->setSpacing(2);
    struct Spec {
        QString text, name, tip;
        bool endEdge;
        int steps;
    };
    const Spec specs[] = {
        {tr("Start"), tr("Start earlier"), tr("Start the selected notes one grid step earlier; their end stays"), false, -1},
        {tr("Start"), tr("Start later"), tr("Start the selected notes one grid step later; their end stays"), false, 1},
        {tr("End"), tr("End earlier"), tr("End the selected notes one grid step earlier; their start stays"), true, -1},
        {tr("End"), tr("End later"), tr("End the selected notes one grid step later; their start stays"), true, 1},
    };
    for (std::size_t i = 0; i < buttons_.size(); ++i) {
        const Spec& s = specs[i];
        auto* b = new QToolButton(this);
        b->setText(s.text);
        b->setArrowType(s.steps < 0 ? Qt::LeftArrow : Qt::RightArrow);
        b->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
        // The arrow no taller than the text, so these buttons are as tall as the other tools and the bar fits the tab row
        // (MG-2495 FR-004) without going below their minimum size.
        if (const int h = b->fontMetrics().height(); h < b->iconSize().height()) b->setIconSize(QSize(h, h));
        b->setAutoRaise(true);
        b->setAccessibleName(s.name);
        b->setAccessibleDescription(s.tip);
        b->setToolTip(tr("%1. Without snapping, one click is one beat.").arg(s.tip));
        b->setFocusPolicy(Qt::TabFocus);
        connect(b, &QToolButton::clicked, this, [this, end = s.endEdge, steps = s.steps] {
            if (roll_) roll_->resizeSelection(end, steps);
        });
        row->addWidget(b);
        buttons_[i] = b;
    }
    // Literal names, so the GUI inventory (mg_repo_check ux-gui-inventory) sees every control.
    buttons_[0]->setObjectName(QStringLiteral("rollStartEarlier"));
    buttons_[1]->setObjectName(QStringLiteral("rollStartLater"));
    buttons_[2]->setObjectName(QStringLiteral("rollEndEarlier"));
    buttons_[3]->setObjectName(QStringLiteral("rollEndLater"));
    // MG-1562
    isolate_ = new QToolButton(this);
    isolate_->setObjectName(QStringLiteral("rollIsolate"));
    isolate_->setPopupMode(QToolButton::InstantPopup);
    isolate_->setAutoRaise(true);
    isolate_->setFocusPolicy(Qt::TabFocus);
    auto* menu = new QMenu(isolate_);
    // The part after the tab is shown as the key; the keys belong to the roll, so no window shortcut is made here.
    QAction* tracks = menu->addAction(tr("Only the tracks of the selected notes, on or off") + QStringLiteral("\tI"));
    QAction* bars = menu->addAction(tr("Only the bars of the selected notes, on or off") + QStringLiteral("\tShift+I"));
    showAll_ = menu->addAction(tr("Show everything again") + QStringLiteral("\tEsc"));
    tracks->setObjectName(QStringLiteral("rollIsolateTracks"));
    bars->setObjectName(QStringLiteral("rollIsolateBars"));
    showAll_->setObjectName(QStringLiteral("rollIsolateEnd"));
    isolate_->setMenu(menu);
    row->addWidget(isolate_);
    addTools(row);
    if (roll_) {
        connect(tracks, &QAction::triggered, roll_, &LayeredRollWidget::isolateTracksRequested);
        connect(bars, &QAction::triggered, roll_, &LayeredRollWidget::isolateBarsRequested);
        connect(showAll_, &QAction::triggered, roll_, &LayeredRollWidget::isolationEndRequested);
        connect(roll_, &LayeredRollWidget::isolationChanged, this, &RollResizeBar::refreshIsolation);
        connect(roll_, &LayeredRollWidget::selectionChanged, this, &RollResizeBar::refresh);
        connect(roll_, &LayeredRollWidget::sceneChanged, this, &RollResizeBar::refresh);
    }
    refresh();
    refreshIsolation();
    refreshTools();
}

void RollResizeBar::addTools(QLayout* row) {
    // Names are set with literals at each call, so the GUI inventory (mg_repo_check ux-gui-inventory) sees them.
    const auto button = [&](const QString& text, const QString& tip) {
        auto* b = new QToolButton(this);
        b->setText(text);
        b->setAccessibleName(text);
        b->setAccessibleDescription(tip);
        b->setToolTip(tip);
        b->setAutoRaise(true);
        b->setCheckable(true);
        b->setFocusPolicy(Qt::TabFocus);
        row->addWidget(b);
        return b;
    };
    snap_ = button(tr("Snap"), tr("Drawing, moving and resizing keep to the grid. Hold Alt to do the opposite for one drag."));
    widen_ = button(tr("All tracks"), tr("Edit the notes of all visible tracks: hold it, or click it for one edit. Locked tracks stay out."));
    auto* more = button(tr("More"), tr("More piano roll tools"));
    snap_->setObjectName(QStringLiteral("rollSnap"));
    widen_->setObjectName(QStringLiteral("rollWiden"));
    more->setObjectName(QStringLiteral("rollMore"));
    more->setCheckable(false);
    more->setPopupMode(QToolButton::InstantPopup);
    auto* menu = new QMenu(more);
    // The part after the tab is shown as the key; the keys belong to the roll, so no window shortcut is made here.
    fold_ = menu->addAction(tr("Only used drum rows"));
    fold_->setObjectName(QStringLiteral("rollFoldDrums"));
    fold_->setCheckable(true);
    QAction* addRow = menu->addAction(tr("Add a drum row..."));
    addRow->setObjectName(QStringLiteral("rollAddDrumRow"));
    menu->addSeparator();
    setVelocity_ = menu->addAction(tr("Set velocity..."));
    setVelocity_->setObjectName(QStringLiteral("rollSetVelocity"));
    quantize_ = menu->addMenu(tr("Move notes to the grid"));
    quantize_->setObjectName(QStringLiteral("rollQuantize"));
    for (int swing : {0, 54, 58, 62, 66}) {
        QAction* a = quantize_->addAction(swing ? tr("Swing the off-beats: %1 %").arg(swing) : tr("Straight"));
        a->setData(swing);
        if (roll_) connect(a, &QAction::triggered, roll_, [roll = roll_.data(), swing] { emit roll->quantizeRequested(swing); });
    }
    QAction* longer = menu->addAction(tr("Time range one step longer") + QStringLiteral("\tCtrl+Alt+Shift+Right"));
    longer->setObjectName(QStringLiteral("rollRangeLonger"));
    QAction* shorter = menu->addAction(tr("Time range one step shorter") + QStringLiteral("\tCtrl+Alt+Shift+Left"));
    shorter->setObjectName(QStringLiteral("rollRangeShorter"));
    menu->addSeparator();
    QAction* zoomBack = menu->addAction(tr("Back one zoom step") + QStringLiteral("\tU"));
    zoomBack->setObjectName(QStringLiteral("rollZoomBack"));
    QAction* earlier = menu->addAction(tr("Earlier selection") + QStringLiteral("\tShift+U"));
    earlier->setObjectName(QStringLiteral("rollEarlierSelection"));
    menu->addSeparator();
    QAction* hear = menu->addAction(tr("Hear notes while dragging them"));
    hear->setObjectName(QStringLiteral("rollHearMoves"));
    hear->setCheckable(true);
    QAction* keepAxis = menu->addAction(tr("Keep the first drag direction"));  // MG-1564
    keepAxis->setObjectName(QStringLiteral("rollKeepDragDirection"));
    keepAxis->setCheckable(true);
    QAction* voices = menu->addAction(tr("List voice-leading findings"));
    voices->setObjectName(QStringLiteral("rollVoiceFindings"));
    voices->setCheckable(true);
    more->setMenu(menu);
    if (!roll_) return;
    LayeredRollWidget* roll = roll_;
    connect(snap_, &QToolButton::clicked, roll, [roll](bool on) {
        auto s = roll->snapSettings();
        s.enabled = on;
        roll->setSnapSettings(s);
    });
    connect(widen_, &QToolButton::pressed, roll, [roll] { emit roll->wideScopeRequested(true); });
    connect(widen_, &QToolButton::released, this, [this, roll] {
        emit roll->wideScopeRequested(false);
        refreshTools();  // the button shows whether the wider scope is on, not whether it was clicked
    });
    connect(widen_, &QToolButton::clicked, this, &RollResizeBar::refreshTools);
    connect(fold_, &QAction::triggered, roll, &LayeredRollWidget::setDrumFold);
    connect(addRow, &QAction::triggered, this, &RollResizeBar::askDrumRow);
    connect(setVelocity_, &QAction::triggered, this, &RollResizeBar::askVelocity);
    connect(longer, &QAction::triggered, roll, [roll] { roll->extendTimeRange(1); });
    connect(shorter, &QAction::triggered, roll, [roll] { roll->extendTimeRange(-1); });
    connect(zoomBack, &QAction::triggered, roll, &LayeredRollWidget::backOneZoomStep);
    connect(earlier, &QAction::triggered, roll, &LayeredRollWidget::selectEarlier);
    connect(hear, &QAction::triggered, roll, &LayeredRollWidget::setHearMoves);
    connect(keepAxis, &QAction::triggered, roll, &LayeredRollWidget::setKeepDragDirection);
    connect(voices, &QAction::triggered, roll, &LayeredRollWidget::listVoiceFindings);
    connect(roll, &LayeredRollWidget::voiceFindingsShown, voices, &QAction::setChecked);  // none found: the mark goes again
    connect(roll, &LayeredRollWidget::snapSettingsChanged, this, &RollResizeBar::refreshTools);
    connect(roll, &LayeredRollWidget::wideScopeChanged, this, &RollResizeBar::refreshTools);
    connect(roll, &LayeredRollWidget::drumFoldChanged, this, &RollResizeBar::refreshTools);
}

void RollResizeBar::refreshTools() {
    snap_->setChecked(roll_ && roll_->snapSettings().enabled);
    widen_->setChecked(roll_ && roll_->wideScope());
    fold_->setChecked(roll_ && roll_->drumFold());
}

void RollResizeBar::askDrumRow() {
    QStringList names;
    for (int p = mg::roll::kMaxPitch; p >= mg::roll::kMinPitch; --p)
        names << QStringLiteral("%1 %2").arg(p).arg(QString::fromStdString(mg::roll::laneLabel(p)));
    bool ok = false;
    const QString chosen = QInputDialog::getItem(this, tr("Add a drum row"), tr("Row to show:"), names, 127 - 36, false, &ok);
    if (ok && roll_) roll_->showDrumRow(chosen.section(QLatin1Char(' '), 0, 0).toInt());
}

void RollResizeBar::askVelocity() {
    bool ok = false;
    const int v = QInputDialog::getInt(this, tr("Set velocity"), tr("Velocity of the selected notes (1 to 127):"), 90, 1, 127, 1, &ok);
    if (ok && roll_) roll_->setSelectionVelocity(v);
}

void RollResizeBar::refresh() {
    const bool usable = roll_ && roll_->scene() && !roll_->gesture().selectedIds().empty();
    for (auto* b : buttons_) b->setEnabled(usable);
    setVelocity_->setEnabled(usable);
    quantize_->setEnabled(usable);
}

void RollResizeBar::refreshIsolation() {
    const bool on = roll_ && roll_->isolated();
    const QString tip = on ? roll_->isolationText() : tr("Show only the tracks or only the bars of the selected notes for a while");
    isolate_->setText(on ? tr("Isolated") : tr("Isolate"));
    isolate_->setAccessibleName(isolate_->text());
    isolate_->setAccessibleDescription(tip);
    isolate_->setToolTip(tip);
    showAll_->setEnabled(on);
}

}  // namespace mg::gui
