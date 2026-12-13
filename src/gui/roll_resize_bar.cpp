// MG-2495 resize buttons of the layered piano roll.
#include "roll_resize_bar.h"

#include <QHBoxLayout>
#include <QMenu>
#include <QToolButton>

#include "pianoroll_raster.h"

namespace mg::gui {

RollResizeBar::RollResizeBar(LayeredRollWidget* roll, QWidget* parent) : QWidget(parent), roll_(roll) {
    setObjectName(QStringLiteral("rollResizeBar"));
    setAccessibleName(tr("Resize selected notes, isolate tracks or bars"));
    auto* row = new QHBoxLayout(this);
    row->setContentsMargins(0, 0, 0, 0);
    row->setSpacing(2);
    struct Spec {
        const char* object;
        QString text, name, tip;
        bool endEdge;
        int steps;
    };
    const Spec specs[] = {
        {"rollStartEarlier", tr("Start"), tr("Start earlier"), tr("Start the selected notes one grid step earlier; their end stays"), false, -1},
        {"rollStartLater", tr("Start"), tr("Start later"), tr("Start the selected notes one grid step later; their end stays"), false, 1},
        {"rollEndEarlier", tr("End"), tr("End earlier"), tr("End the selected notes one grid step earlier; their start stays"), true, -1},
        {"rollEndLater", tr("End"), tr("End later"), tr("End the selected notes one grid step later; their start stays"), true, 1},
    };
    for (std::size_t i = 0; i < buttons_.size(); ++i) {
        const Spec& s = specs[i];
        auto* b = new QToolButton(this);
        b->setObjectName(QLatin1String(s.object));
        b->setText(s.text);
        b->setArrowType(s.steps < 0 ? Qt::LeftArrow : Qt::RightArrow);
        b->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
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
}

void RollResizeBar::refresh() {
    const bool usable = roll_ && roll_->scene() && !roll_->gesture().selectedIds().empty();
    for (auto* b : buttons_) b->setEnabled(usable);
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
