// MG-4341: see the header.
#include "private_line.h"

#include <QEvent>
#include <QTimer>

#include "midigenesis/ai/private_gate.h"

namespace mg::gui {

PrivateLine::PrivateLine(std::function<PrivateMarks()> marks, QWidget* parent) : QLabel(parent), marks_(std::move(marks)) {
    setObjectName(QStringLiteral("privateLine"));
    setTextFormat(Qt::PlainText);
    setWordWrap(true);
    auto* timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this, [this] {
        if (isVisible()) refresh();
    });
    timer->start(2000);
    refresh();
}

void PrivateLine::refresh() {
    const QString now = QString::fromStdString(ai::privateSendLine(marks_()));
    if (now == text()) return;
    setText(now);  // also what a screen reader reads: the line has no other name
}

bool PrivateLine::event(QEvent* e) {
    if (e->type() == QEvent::Show || e->type() == QEvent::WindowActivate) refresh();
    return QLabel::event(e);
}

}  // namespace mg::gui
