#pragma once
// MG-4145: edit a kept candidate as a child (specs/4145-mg-4145-kept-candidate-edited-as-child). A top-level window with a
// roll over a private copy document holding the candidate's notes; "Keep as child" keeps the window's notes as a child of
// the candidate through CandidateFlow::keepEdit, whose store checks scope and locks against the parent. The window never
// writes to the song; a refusal keeps nothing and leaves the window's notes as they are.
#include <QString>
#include <QWidget>
#include <memory>
#include <string>

#include "midigenesis/orchestration/candidate_flow.h"

class QLabel;
class QPushButton;

namespace mg::gui {

class StudioDocument;
class LayeredRollWidget;
class LayeredRollEditor;

class CandidateEditWindow : public QWidget {
    Q_OBJECT
public:
    // `flow` outlives the window (the Kept candidates tab owns it); `number` is the candidate's kept number.
    CandidateEditWindow(orch::CandidateFlow& flow, std::string parentId, int number, QWidget* parent = nullptr);
    ~CandidateEditWindow() override;
    const std::string& parentId() const { return parent_; }
    StudioDocument* document() const { return doc_.get(); }
    LayeredRollWidget* roll() const { return roll_; }
    QPushButton* keepButton() const { return keep_; }
    QPushButton* closeButton() const { return close_; }
    QString statusText() const;
    // Keeps the window's notes as a child; returns the child id, or empty after a refusal (the status names it).
    QString keepAsChild();
signals:
    void childKept(const QString& childId);

private:
    orch::CandidateFlow* flow_;
    std::string parent_;
    std::unique_ptr<StudioDocument> doc_;
    LayeredRollWidget* roll_ = nullptr;
    std::unique_ptr<LayeredRollEditor> editor_;
    QPushButton* keep_ = nullptr;
    QPushButton* close_ = nullptr;
    QLabel* status_ = nullptr;
};

}  // namespace mg::gui
