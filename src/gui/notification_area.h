#pragma once
// Studio 2.0 progress and notifications (MG-400), `--shell=studio2` only. NotificationHub owns the Qt-free
// mg::shell::NotificationCenter and feeds it from the document's save state, the job manager and status-bar messages;
// NotificationBanner (under the project header) shows the most severe unresolved notice with its actions and
// NotificationsPanel (dock `dockNotifications`) shows the history, the selected notice's details and the actual job
// counts. Nothing here is modal, nothing is stored, nothing contacts a provider.
#include <QWidget>
#include <memory>

#include "midigenesis/shell/notifications.h"

class QLabel;
class QListWidget;
class QPlainTextEdit;
class QPushButton;
class QHBoxLayout;

namespace mg::gui {

class MainWindow;

class NotificationHub : public QObject {
    Q_OBJECT
public:
    explicit NotificationHub(MainWindow* window);
    ~NotificationHub() override;
    mg::shell::NotificationCenter& center() { return center_; }
    // Runs a notice action ("retrySave", "openJobs", "dismiss:<id>").
    void runAction(const QString& id, std::uint64_t notice = 0);
    mg::shell::JobCounts jobCounts() const;

signals:
    void changed();
    void detailsRequested(std::uint64_t notice);  // the person asked for the details of a notice

private:
    MainWindow* w_;
    mg::shell::NotificationCenter center_;
    std::size_t token_ = 0;
    bool saveFailed_ = false;
    void onSaveState();
};

class NotificationBanner : public QWidget {
    Q_OBJECT
public:
    NotificationBanner(NotificationHub* hub, QWidget* parent = nullptr);
    void refresh();
    QLabel* titleLabel() const { return title_; }
    QLabel* bodyLabel() const { return body_; }
    QPushButton* dismissButton() const { return dismiss_; }
    QPushButton* detailsButton() const { return details_; }
    QList<QPushButton*> actionButtons() const { return actions_; }
    std::uint64_t shownNotice() const { return shown_; }

private:
    NotificationHub* hub_;
    QLabel* title_ = nullptr;
    QLabel* body_ = nullptr;
    QHBoxLayout* actionRow_ = nullptr;
    QList<QPushButton*> actions_;
    QPushButton* dismiss_ = nullptr;
    QPushButton* details_ = nullptr;
    std::uint64_t shown_ = 0;
};

class NotificationsPanel : public QWidget {
    Q_OBJECT
public:
    NotificationsPanel(NotificationHub* hub, MainWindow* window, QWidget* parent = nullptr);
    void refresh();
    QListWidget* list() const { return list_; }
    QPlainTextEdit* details() const { return details_; }
    QLabel* jobSummary() const { return jobs_; }
    void selectNotice(std::uint64_t id);

private:
    NotificationHub* hub_;
    MainWindow* w_;
    QListWidget* list_ = nullptr;
    QPlainTextEdit* details_ = nullptr;
    QLabel* jobs_ = nullptr;
    void showDetails();
};

// Plain text of a notice for the details view and spoken names (title, what happened, safe, not saved, details).
QString noticeText(const mg::shell::Notice& n);

}  // namespace mg::gui
