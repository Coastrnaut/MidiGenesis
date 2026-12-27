// MG-1420 punch join view.
#include "punch_join_panel.h"

#include "accessible_naming.h"
#include "midigenesis/analysis/boundary_cadence.h"

#include <QPlainTextEdit>
#include <QVBoxLayout>

namespace mg::gui {

PunchJoinPanel::PunchJoinPanel(StudioDocument* doc, QWidget* parent) : QWidget(parent), doc_(doc) {
    setObjectName("punchJoinPanel");
    setAccessibleName(tr("Punch joins"));
    auto* root = new QVBoxLayout(this);
    text_ = new QPlainTextEdit(this);
    text_->setObjectName("punchJoinText");
    text_->setAccessibleName(tr("Pitches and leaps at both joins of the punch scope"));
    text_->setReadOnly(true);
    text_->setTabChangesFocus(true);
    root->addWidget(text_, 1);
    connect(doc_, &StudioDocument::changed, this, &PunchJoinPanel::rebuild);
    rebuild();
    exposeLabelTextTree(this);
}

void PunchJoinPanel::setScope(StableId track, Tick begin, Tick end) {
    track_ = track;
    begin_ = begin;
    end_ = end;
    rebuild();
}

QString PunchJoinPanel::joinText() const { return text_->toPlainText(); }

void PunchJoinPanel::rebuild() {
    const Track* t = nullptr;
    for (const auto& tr : doc_->comp().tracks)
        if (tr.id == track_) t = &tr;
    if (!t) {
        text_->setPlainText(tr("Select a range on one track to see its joins."));  // MG-3030: the reason and the next step
        return;
    }
    text_->setPlainText(QString::fromStdString(analysis::punchJoinText(analysis::punchJoins(*t, begin_, end_))));
}

}  // namespace mg::gui
