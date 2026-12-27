#pragma once
// MG-450 prompt history panel: the musician's own past requests (newest first), a search box, Reuse (puts the stored
// brief back into a BriefPanel as an unsaved draft; nothing is started) and Delete (after confirmation: the entry's
// words are erased from the song workspace, a dated marker stays, the song and every version are unchanged; the notice
// says earlier backups, exports and saved drafts may still hold copies). Independent of provider transcripts. Nothing
// here contacts a provider. Shown in the composer tabs (History).
#include <QString>
#include <QWidget>
#include <functional>

#include "document.h"
#include "midigenesis/composer/prompt_history.h"

class QLabel;
class QLineEdit;
class QListWidget;
class QPushButton;

namespace mg::gui {

class BriefPanel;

class PromptHistoryPanel : public QWidget {
    Q_OBJECT
public:
    PromptHistoryPanel(StudioDocument* doc, BriefPanel* target, QWidget* parent = nullptr);

    void refresh();
    void setQuery(const QString& q);
    int listedCount() const;
    bool selectSeq(qint64 seq);
    bool reuseSelected();
    bool eraseSelected();
    QString statusText() const;
    void setConfirmHook(std::function<bool()> confirm) { confirm_ = std::move(confirm); }

signals:
    void reused(qint64 seq);

protected:
    void showEvent(QShowEvent* e) override;  // MG-4806: other tabs add entries

private:
    qint64 selectedSeq() const;

    StudioDocument* doc_;
    BriefPanel* target_;
    QLineEdit* search_ = nullptr;
    QListWidget* list_ = nullptr;
    QPushButton* reuse_ = nullptr;
    QPushButton* erase_ = nullptr;
    QLabel* status_ = nullptr;
    std::function<bool()> confirm_;
};

}  // namespace mg::gui
