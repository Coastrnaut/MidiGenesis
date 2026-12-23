#pragma once
// MG-478 task queue controls panel for one durable song session: the queue in order as text rows (position, task,
// role, region, state in words, what it waits for, what it is needed by, available controls), Move earlier (Ctrl+Up),
// Move later (Ctrl+Down), Retry (Alt+R), Skip (Alt+K), Refresh (Alt+U); a check box to acknowledge that retrying an
// uncertain task may send and charge its request again; an optional reason; a preview naming why a control is
// unavailable (for skip: every unfinished task that needs the selected one). Every change is the person's and is
// checked against the queue the panel showed; nothing is sent or started. Shown in the Roles dock (Queue tab).
#include <QString>
#include <QStringList>
#include <QWidget>

#include <memory>

#include "midigenesis/orchestration/queue_controls.h"

class QCheckBox;
class QLabel;
class QLineEdit;
class QPlainTextEdit;
class QPushButton;
class QTreeWidget;

namespace mg::gui {

class QueueControlsPanel : public QWidget {
    Q_OBJECT
public:
    QueueControlsPanel(ws::WorkspaceStore& store, orch::SessionService& sessions, ws::SessionId session, QWidget* parent = nullptr);

    void refresh();
    bool selectTask(const QString& key);
    QString selectedKey() const;
    QStringList rowTexts() const;
    QStringList keysInOrder() const;
    QString previewText() const;
    QString statusText() const;
    bool moveEarlier();
    bool moveLater();
    bool retrySelected();
    bool skipSelected();
    const orch::QueueView& view() const { return view_; }

private:
    const orch::QueueEntry* selected() const;
    void updateControls();
    void report(bool ok, const QString& done, const QString& error);

    orch::SessionService* sessions_;
    ws::SessionId session_;
    std::unique_ptr<orch::QueueControls> controls_;
    orch::QueueView view_;
    QTreeWidget* list_ = nullptr;
    QPushButton* earlier_ = nullptr;
    QPushButton* later_ = nullptr;
    QPushButton* retry_ = nullptr;
    QPushButton* skip_ = nullptr;
    QPushButton* refresh_ = nullptr;
    QCheckBox* acknowledge_ = nullptr;
    QLineEdit* reason_ = nullptr;
    QPlainTextEdit* preview_ = nullptr;
    QLabel* status_ = nullptr;
};

}  // namespace mg::gui
