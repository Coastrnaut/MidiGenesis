#pragma once
// MG-2995: asks before a MIDI file is opened: lists its parts with their roles and lets the person name the lead track.
// Contract: specs/2995-mg-2995-cap-export-import-preview-eng/contracts/import-preview.md.
#include <QDialog>
#include <cstddef>
#include <optional>

#include "midigenesis/core/score.h"

class QComboBox;
class QTableWidget;

namespace mg::gui {

class ImportPreviewDialog : public QDialog {
    Q_OBJECT
public:
    ImportPreviewDialog(const QString& fileName, const Composition& song, QWidget* parent = nullptr);
    std::optional<std::size_t> chosenLead() const;  // index of the track; nothing: the roles stay as they were read

private:
    void showRoles();  // of the song that Import would open
    const Composition& song_;
    QTableWidget* table_;
    QComboBox* lead_;
};

}  // namespace mg::gui
