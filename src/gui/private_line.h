#pragma once
// MG-4341: the line that stands beside every AI feature: whether a part of this song is private and what that means for the send.
// It shows the present marks (also those set in another window or on the command line) without a click: on every change, when the
// window comes to the front, and every two seconds while it is visible. It is never part of what is sent. Texts:
// specs/4303-mg-4303-private-marks/contracts/send-gate.md.
#include <QLabel>
#include <functional>

#include "midigenesis/core/private_marks.h"

namespace mg::gui {

class PrivateLine : public QLabel {
    Q_OBJECT
public:
    // `marks`: the present marks of the song; asked again at every refresh.
    PrivateLine(std::function<PrivateMarks()> marks, QWidget* parent);
    void refresh();

protected:
    bool event(QEvent* e) override;

private:
    std::function<PrivateMarks()> marks_;
};

}  // namespace mg::gui
