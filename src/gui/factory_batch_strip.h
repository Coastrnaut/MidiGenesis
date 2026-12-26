#pragma once
// MG-4850 (ruling 315): a batch of songs whose window is hidden stays in plain sight. While the window is hidden, the status bar holds
// "Show the batch" with how many songs have ended, and "Stop the batch" while songs are being made. Both go when the window is shown.
#include <QObject>
#include <QPointer>

class QStatusBar;
class QToolButton;

namespace mg::gui {

class FactoryAskView;

class FactoryBatchStrip : public QObject {
    Q_OBJECT
public:
    explicit FactoryBatchStrip(QStatusBar* bar);
    void follow(FactoryAskView* view);  // the one batch of the studio; another one takes its place

private:
    void refresh();
    void runEnded();

    QPointer<QStatusBar> bar_;
    QPointer<FactoryAskView> view_;
    QToolButton* show_ = nullptr;
    QToolButton* stop_ = nullptr;
    bool shownBefore_ = true;  // the view was visible at the last look
};

}  // namespace mg::gui
