#pragma once
// Studio 2.0 start screen (MG-586): a window-modal dialog over the studio window with Compose with AI (recommended,
// default focus), Compose offline, Open recent (up to 8 songs), Don't show this again, Close, and the connection state
// in words. It contacts nothing itself: Compose with AI runs the shell's registered AiConnectionFlow (MG-587/589 seam)
// under the MG-585 online-offer policy; Compose offline records the person's choice and shows the announced fallback.
// Reaching the composing state closes the dialog and puts the keyboard in the song description of the Compose
// workspace. Escape or Close records nothing. Colours come from the application token palette (MG-403); no style sheet.
#include <QDialog>
#include <QString>

#include "accessible_alerts.h"

class QCheckBox;
class QLabel;
class QListWidget;
class QPushButton;

namespace mg::gui {

class MainWindow;
class StudioShell;
struct ConnectionOutcome;

class StartScreenDialog : public QDialog {
    Q_OBJECT
public:
    StartScreenDialog(MainWindow* window, StudioShell* shell);

    QPushButton* composeAiButton() const { return ai_; }
    QPushButton* composeOfflineButton() const { return offline_; }
    QListWidget* recentList() const { return recent_; }
    QPushButton* openRecentButton() const { return open_; }
    QCheckBox* dontShowBox() const { return dontShow_; }
    QPushButton* closeButton() const { return close_; }
    QPushButton* tourButton() const { return tour_; }  // MG-603: visible only while the tour is offered
    QLabel* stateLabel() const { return state_; }
    QLabel* announcementLabel() const { return announcement_; }
    bool flowRunning() const { return flowRunning_; }

public slots:
    void composeWithAi();       // runs the connection flow (no-op while one runs)
    void composeOffline();      // records "offline", announces, composing state
    bool openSelectedRecent();  // false (with the reason shown) when nothing usable is selected
    void refresh();             // connection state, recent list, Open availability
    void takeTour();            // MG-603: closes this screen (no choice recorded) and opens the guided tour

signals:
    void composingReached();  // emitted once the composing state is reached (dialog accepted)

protected:
    void done(int result) override;  // stores "don't show again"

private:
    MainWindow* w_;
    StudioShell* shell_;
    QPushButton* ai_ = nullptr;
    QPushButton* offline_ = nullptr;
    QListWidget* recent_ = nullptr;
    QPushButton* open_ = nullptr;
    QCheckBox* dontShow_ = nullptr;
    QPushButton* close_ = nullptr;
    QLabel* state_ = nullptr;
    QLabel* announcement_ = nullptr;
    bool flowRunning_ = false;
    QPushButton* tour_ = nullptr;  // MG-603 offer
    bool tourOffered_ = false;
    bool tookTour_ = false;
    QString lastProvider_;
    bool lastMock_ = false;
    void onOutcome(const ConnectionOutcome& o);
    void showAnnouncement(const QString& text, AlertLevel level = AlertLevel::Polite);  // MG-2587: also raised to assistive technology
    void reachComposing();
};

}  // namespace mg::gui
