#pragma once
// MG-497 candidate browser panel: every stored candidate of the song (any session, decided or not) in one table, with
// six filters (task, branch, section, provider profile, status, tag: MG-2542) whose values come from the stored candidates. Status
// is a word in its own column and in the row's accessible text (never colour alone). Enter, double-click or "Open
// detail" emits candidateChosen(recordHash) so the host can show the MG-455 proposal detail. Read only: listing and
// filtering never write and never contact a provider. Shown in the Compare candidates dock (Browser tab).
// MG-1456 (CAP-0135): a "Diverse archive" table shows an autonomous run's archive report in its own order; Audition
// (Alt+L) only reads the entry's version and emits auditionRequested(revision). With no stored candidates the panel
// offers "Generate candidates for the selection" (Alt+G), which emits generationRequested for the current selection
// (0, 0 = the whole song); the host starts generation (consent and providers stay with the host).
// MG-3853: "Choose unlike candidates" (Alt+I) runs the MG-2012 diverse archive over the shown rows in the shown order
// with the similarity limit (Alt+Y, 0.80 by default) and lists every row: kept members with place, branch and highest
// similarity to another member, left-out rows with their reason and code (similar, not_draft, content). "Open as draft"
// (Alt+W) re-reads a kept member's draft branch and emits draftOpenRequested(branch); the host switches the studio to it.
// Choosing and opening write nothing.
#include <QString>
#include <QStringList>
#include <vector>
#include <QWidget>

#include "midigenesis/orchestration/autonomy_select.h"
#include "midigenesis/orchestration/candidate_archive.h"
#include "midigenesis/orchestration/candidate_browser.h"

class QComboBox;
class QDoubleSpinBox;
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
    // MG-1456 archive view.
    void setArchive(const orch::ArchiveReport& report);
    int archiveRowCount() const;
    QString archiveRowText(int row) const;
    bool selectArchiveRow(int row);
    bool auditionArchive(int row);  // reads the version only; false (reason in the status) when it cannot be read
    // MG-1456 empty state: the selection a generation request names (no tracks and 0, 0 = the whole song).
    void setSelection(const QStringList& tracks, int fromBar, int toBar);
    bool generateForSelection();  // false when candidates exist (the action is not offered then)
    // MG-3853 unlike-candidates view. chooseUnlike uses the limit box; chooseUnlike(limit) is the same with a given limit
    // (any number; outside 0..1 it is refused with archive.options and the table is kept).
    bool chooseUnlike();
    bool chooseUnlike(double limit);
    int unlikeRowCount() const;
    QString unlikeRowText(int row) const;  // the row's accessible text
    QString unlikeCell(int row, int column) const;
    bool selectUnlikeRow(int row);
    bool openUnlikeAsDraft(int row);  // false (reason and code in the status) for a left-out row or a moved branch

signals:
    void candidateChosen(const QString& recordHash);
    void auditionRequested(const QString& revision);
    void generationRequested(const QStringList& tracks, int fromBar, int toBar);
    void draftOpenRequested(const QString& branch);  // MG-3853

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    void refill();
    void applyFilter();
    void chooseCurrent();
    QString selectionText() const;
    void updateGenerate();
    ws::WorkspaceService* song_;
    orch::SessionService* sessions_;
    orch::CandidateBrowser all_, shown_;
    bool filling_ = false;
    QComboBox* task_ = nullptr;
    QComboBox* branch_ = nullptr;
    QComboBox* section_ = nullptr;
    QComboBox* provider_ = nullptr;
    QComboBox* status_ = nullptr;
    QComboBox* tag_ = nullptr;
    QTableWidget* table_ = nullptr;
    QPushButton* open_ = nullptr;
    QPushButton* refresh_ = nullptr;
    QLabel* statusLabel_ = nullptr;
    QTableWidget* archive_ = nullptr;
    QPushButton* audition_ = nullptr;
    QPushButton* generate_ = nullptr;
    QStringList archiveRevisions_, archiveTexts_;
    std::vector<bool> archiveReadable_;
    QStringList selTracks_;
    void updateOpenDraft();
    QPushButton* chooseUnlike_ = nullptr;     // MG-3853
    QDoubleSpinBox* unlikeLimit_ = nullptr;
    QTableWidget* unlike_ = nullptr;
    QPushButton* openDraft_ = nullptr;
    orch::DiverseArchive unlikeArchive_;
    std::vector<orch::ArchiveViewRow> unlikeRows_;
    int selFrom_ = 0, selTo_ = 0;
};

}  // namespace mg::gui
