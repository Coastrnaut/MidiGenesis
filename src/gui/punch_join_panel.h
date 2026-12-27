#pragma once
// MG-1420 punch join view (read-only): for one track and a punch scope [begin, end), the in join and the out join with
// the neighbour pitches on both sides and the leap, or "undefined" with a reason (an empty scope is never shown as a
// leap of 0). Re-read on every document change, so it shows the joins after a punch edit.
// Shown on the Edit page as the Punch joins dock, beside the Section inspector (MG-3030).
#include <QWidget>

#include "document.h"

class QPlainTextEdit;

namespace mg::gui {

class PunchJoinPanel : public QWidget {
    Q_OBJECT
public:
    explicit PunchJoinPanel(StudioDocument* doc, QWidget* parent = nullptr);
    void setScope(StableId track, Tick begin, Tick end);
    QString joinText() const;

private:
    void rebuild();

    StudioDocument* doc_;
    StableId track_ = 0;
    Tick begin_ = 0, end_ = 0;
    QPlainTextEdit* text_ = nullptr;
};

}  // namespace mg::gui
