#pragma once
// MG-4850 (rulings 315 and 319): a batch of songs that is out of sight stays known. While the batch window is hidden or the Run page is not
// shown, the status bar holds "Show the batch" with how many songs have ended, and "Stop the batch" while songs are being made. One strip
// for each of the two.
#include <QObject>
#include <QPointer>
#include <QString>

#include <functional>

#include "factory_batch_close.h"

class QStatusBar;
class QToolButton;

namespace mg::gui {

class FactoryBatchStrip : public QObject {
    Q_OBJECT
public:
    struct Batch {
        std::function<bool()> visible;    // its own window or page is in sight
        std::function<bool()> unfinished;  // begun; its window has not been closed since it ended
        std::function<bool()> running;
        std::function<bool()> stopAsked;
        std::function<BatchLeft()> left;
        std::function<void()> show;
        std::function<void()> stop;
        std::function<QString()> note;    // why the file of a Stop could not be written, or ""
        std::function<QString()> status;  // the text of its window
        std::function<QString()> state;   // "waits for Release", "paused", ...; "" while it runs
        std::function<bool()> kept = {};  // its window stays when it is closed now; none: it does
    };
    // name: of the two buttons ("show" + name, "stop" + name).
    FactoryBatchStrip(QStatusBar* bar, const QString& name);
    void follow(QObject* owner, Batch batch);  // while the owner lives; another one takes its place

public slots:
    void refresh();
    void runEnded();  // says how, when nobody sees it

private:
    QPointer<QStatusBar> bar_;
    QPointer<QObject> owner_;
    Batch batch_;
    QToolButton* show_ = nullptr;
    QToolButton* stop_ = nullptr;
    void say(const QString& text);
    QString said_;  // the last words about "Show the batch"; they go with the batch
    bool shownBefore_ = true;  // the window was visible at the last look
};

}  // namespace mg::gui
