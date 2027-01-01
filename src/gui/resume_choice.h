#pragma once
// MG-3940 resume choice (contract: specs/3940-mg-3940-studio-resume-thumbnail/contracts/resume-choice.md). Before the
// session controls bar resumes a run, the person sees one thumbnail per resumable task, drawn from that task's saved
// state when the choice opens (mark, name, role, runs started; no stock picture), sized by the size class of the screen
// area actually available, and a legend of exactly the marks drawn. Resume runs the existing SessionControls::resume
// only; Not now changes nothing. Studio only: no core change, no provider, no network.
#include <QDialog>
#include <QImage>
#include <QSize>
#include <QString>
#include <QStringList>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/orchestration/session_service.h"
#include "midigenesis/orchestration/task_lifecycle.h"

class QLabel;
class QPushButton;

namespace mg::gui {

struct ResumeItem {
    std::string key;   // the task's plan key, shown as its name
    std::string role;
    mg::orch::TaskState state = mg::orch::TaskState::Queued;
    int runsStarted = 0;  // the times the task's saved history entered running
};

// Tasks of the session, in queue order, whose state is queued, ready, waiting for approval, interrupted or uncertain.
std::vector<ResumeItem> resumableItems(const mg::orch::SessionView& view);
bool isResumableState(mg::orch::TaskState s);

enum class ResumeMark { NotStarted, WaitingApproval, Interrupted, Uncertain };
ResumeMark markFor(mg::orch::TaskState s);
QString markText(ResumeMark m);     // short text drawn on the thumbnail and shown in the legend
QString markMeaning(ResumeMark m);  // the legend's plain meaning
QString resumeStateText(mg::orch::TaskState s);

enum class SizeClass { Compact, Regular, Wide };
SizeClass sizeClassFor(const std::optional<QSize>& available);  // < 1024 compact, < 1920 regular, else wide; none regular
QSize thumbnailSize(SizeClass c);                                // 96x54, 160x90, 240x135
QString sizeClassName(SizeClass c);                              // compact | regular | wide

QImage drawThumbnail(const ResumeItem& item, QSize size);

// MG-4951: how many items are not finished, and how many of them continue. An uncertain item is never sent again without the
// person's decision, so it isn't counted among those. (specs/4951-mg-4951-resume-count-uncertain/contracts/count-line.md)
QString resumeCountText(const std::vector<ResumeItem>& items);

class ResumeChoiceDialog : public QDialog {
    Q_OBJECT
public:
    ResumeChoiceDialog(std::vector<ResumeItem> items, std::optional<QSize> available, QWidget* parent = nullptr);

    int thumbnailCount() const { return static_cast<int>(thumbs_.size()); }
    std::vector<QSize> thumbnailSizes() const;
    QStringList thumbnailNames() const;          // accessible names, "<name>: <state>"
    std::vector<ResumeMark> drawnMarks() const;  // one per thumbnail
    QStringList legendEntries() const;
    QString sizeClassText() const;
    QString countText() const;
    SizeClass sizeClass() const { return class_; }
    QPushButton* resumeButton() const { return resume_; }
    QPushButton* notNowButton() const { return notNow_; }

private:
    std::vector<ResumeItem> items_;
    SizeClass class_ = SizeClass::Regular;
    std::vector<QLabel*> thumbs_;
    std::vector<QLabel*> legend_;
    QLabel* count_ = nullptr;
    QLabel* size_ = nullptr;
    QPushButton* resume_ = nullptr;
    QPushButton* notNow_ = nullptr;
};

}  // namespace mg::gui
