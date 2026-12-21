#pragma once
// Studio 2.0 context inspector panel (MG-398), docked as `dockInspector` by the StudioShell (`--shell=studio2`).
// A view over the window's single shared selection (tl::SharedSelection; the timeline and layered roll write it) and
// the document's song: it shows mg::shell::inspect() and offers edits that each run through StudioDocument::apply -
// one undo step, and in a song workspace one compare-and-commit version re-checked by the workspace service. It keeps
// no selection and no copy of the song, and contacts nothing.
#include <QWidget>
#include <vector>

#include "midigenesis/shell/inspector.h"

class QLabel;
class QLineEdit;
class QPushButton;
class QSpinBox;
class QTableWidget;

namespace mg::tl {
class SharedSelection;
}

namespace mg::gui {

class StudioDocument;

class ContextInspectorPanel : public QWidget {
    Q_OBJECT
public:
    ContextInspectorPanel(StudioDocument* doc, mg::tl::SharedSelection* selection, QWidget* parent = nullptr);
    ~ContextInspectorPanel() override;

    void refresh();
    void songChanged();  // MG-3038: refresh, and read again which album track the open branch is
    // Stops reading the shared selection (its owner, the shell, is going away first).
    void detachSelection();
    const mg::shell::Inspection& inspection() const { return inspection_; }
    mg::shell::InspectorSelection currentSelection() const;
    // Applies one edit through the document (the same path the buttons use). False with `error` on refusal.
    bool applyEdit(const mg::shell::InspectorEdit& edit, QString* error = nullptr);

    QLabel* titleLabel() const { return title_; }
    QTableWidget* properties() const { return table_; }
    QLabel* lockLabel() const { return locks_; }
    QLabel* statusLabel() const { return status_; }
    QLabel* keyCheckLabel() const { return keyCheck_; }  // MG-3782
    QSpinBox* velocityBox() const { return velocity_; }
    QPushButton* velocityApply() const { return applyVelocity_; }
    QSpinBox* transposeBox() const { return transpose_; }
    QPushButton* transposeApply() const { return applyTranspose_; }
    QPushButton* lockNotesButton() const { return lockNotes_; }
    QPushButton* unlockNotesButton() const { return unlockNotes_; }
    QLineEdit* nameField() const { return name_; }
    QPushButton* renameApply() const { return applyName_; }
    QSpinBox* instrumentBox() const { return program_; }
    QPushButton* instrumentApply() const { return applyProgram_; }
    QPushButton* lockTrackButton() const { return lockTrack_; }
    QPushButton* unlockTrackButton() const { return unlockTrack_; }

protected:
    void showEvent(QShowEvent* event) override;

private:
    void readAlbum();
    std::vector<mg::shell::InspectorRow> albumRows_;  // empty unless the open branch is a track of the workspace's album
    StudioDocument* doc_;
    mg::tl::SharedSelection* selection_;
    std::size_t token_ = 0;
    mg::shell::Inspection inspection_;
    QLabel* title_ = nullptr;
    QTableWidget* table_ = nullptr;
    QLabel* locks_ = nullptr;
    QLabel* status_ = nullptr;
    QLabel* keyCheck_ = nullptr;
    QSpinBox* velocity_ = nullptr;
    QPushButton* applyVelocity_ = nullptr;
    QSpinBox* transpose_ = nullptr;
    QPushButton* applyTranspose_ = nullptr;
    QPushButton* lockNotes_ = nullptr;
    QPushButton* unlockNotes_ = nullptr;
    QLineEdit* name_ = nullptr;
    QPushButton* applyName_ = nullptr;
    QSpinBox* program_ = nullptr;
    QPushButton* applyProgram_ = nullptr;
    QPushButton* lockTrack_ = nullptr;
    QPushButton* unlockTrack_ = nullptr;
    void noteEdit(mg::shell::InspectorEditKind kind, int value);
    void trackEdit(mg::shell::InspectorEditKind kind, int value, const QString& text = {});
};

}  // namespace mg::gui
