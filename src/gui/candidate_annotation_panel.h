#pragma once
// MG-503 candidate annotation panel: the person's own note, favourite flag and tags for one stored candidate. Save
// stores a new version in the song workspace (never changes the music or the candidate); Clear stores an empty version
// and says that earlier versions stay in the song's history and backups. The list below shows the task's candidates
// with their annotation, filtered by tag or favourites only. Annotations are never sent anywhere.
// Shown in the Compare candidates dock (Notes tab).
#include <QString>
#include <QStringList>
#include <QWidget>

#include "midigenesis/orchestration/candidate_annotations.h"

class QCheckBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QPlainTextEdit;
class QPushButton;

namespace mg::gui {

class CandidateAnnotationPanel : public QWidget {
    Q_OBJECT
public:
    explicit CandidateAnnotationPanel(ws::WorkspaceService& song, QWidget* parent = nullptr);
    bool setCandidate(const QString& recordHash);  // loads its latest annotation and the task's list
    void setNote(const QString& text);
    void setFavorite(bool on);
    void setTags(const QString& commaSeparated);
    bool save();
    bool clear();
    void setTagFilter(const QString& tag);
    void setFavoritesOnly(bool on);
    QString note() const;
    bool favorite() const;
    QString tags() const;
    QStringList listLines() const;
    QString statusText() const;

private:
    void refreshList();

    ws::WorkspaceService* song_;
    QString candidate_;
    ws::TaskId task_;
    bool have_ = false;
    QLabel* candidateLabel_ = nullptr;
    QPlainTextEdit* note_ = nullptr;
    QCheckBox* favorite_ = nullptr;
    QLineEdit* tags_ = nullptr;
    QPushButton* save_ = nullptr;
    QPushButton* clear_ = nullptr;
    QLineEdit* tagFilter_ = nullptr;
    QCheckBox* favoritesOnly_ = nullptr;
    QListWidget* list_ = nullptr;
    QLabel* status_ = nullptr;
};

}  // namespace mg::gui
