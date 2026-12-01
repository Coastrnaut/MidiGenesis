#pragma once
// MG-497 candidate browser panel: every stored candidate of the song (any session, decided or not) in one table, with
// five filters (task, branch, section, provider profile, status) whose values come from the stored candidates. Status
// is a word in its own column and in the row's accessible text (never colour alone). Enter, double-click or "Open
// detail" emits candidateChosen(recordHash) so the host can show the MG-455 proposal detail. Read only: listing and
// filtering never write and never contact a provider. Not docked yet.
#include <QString>
#include <QWidget>

#include "midigenesis/orchestration/candidate_browser.h"

class QComboBox;
class QLabel;
class QPushButton;
class QTableWidget;

namespace mg::gui {

class CandidateBrowserPanel : public QWidget {
    Q_OBJECT
public:
    CandidateBrowserPanel(ws::WorkspaceService& song, orch::SessionService& sessions, QWidget* parent = nullptr);
    bool refresh();  // re-reads the durable records; keeps the chosen filter values that still exist
    void setFilter(const orch::CandidateFilter& filter);
    orch::CandidateFilter filter() const;
    int rowCount() const;
    QString rowText(int row) const;
    QString recordHashAt(int row) const;
    QString statusText() const;
    const orch::CandidateBrowser& all() const { return all_; }
    const orch::CandidateBrowser& shown() const { return shown_; }

signals:
    void candidateChosen(const QString& recordHash);

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    void refill();
    void applyFilter();
    void chooseCurrent();
    ws::WorkspaceService* song_;
    orch::SessionService* sessions_;
    orch::CandidateBrowser all_, shown_;
    bool filling_ = false;
    QComboBox* task_ = nullptr;
    QComboBox* branch_ = nullptr;
    QComboBox* section_ = nullptr;
    QComboBox* provider_ = nullptr;
    QComboBox* status_ = nullptr;
    QTableWidget* table_ = nullptr;
    QPushButton* open_ = nullptr;
    QPushButton* refresh_ = nullptr;
    QLabel* statusLabel_ = nullptr;
};

}  // namespace mg::gui
