#pragma once
// MG-524 export assistant (File > Export assistant...). One dialog (S607). The person ticks what to export:
//   - full song MIDI;
//   - one MIDI file per track;
//   - stem metadata with the DAW import checklist;
//   - audio previews;
//   - one folder of clips for each section.
// They choose a folder and a name, see every file that will be written (existing files are marked "will be
// replaced"), and press Export. Replacing files needs an explicit confirmation that names them and defaults to
// Cancel (S606). The MIDI files and metadata come from the unchanged MG-295 production export
// (exporter::runAssistantExport). The song is never changed.
#include <QDialog>
#include <functional>
#include <optional>

#include "document.h"
#include "midigenesis/export/export_assistant.h"

class QCheckBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QPushButton;

namespace mg::exporter {
class SynthBackend;
}

namespace mg::gui {

class ExportAssistantDialog : public QDialog {
    Q_OBJECT
public:
    using BackendFn = std::function<const exporter::SynthBackend*()>;
    using SettingsPathFn = std::function<QString()>;
    ExportAssistantDialog(StudioDocument* doc, BackendFn backend, SettingsPathFn settingsPath, QWidget* parent = nullptr);
    // Takes the song title as the name (when the person has not typed one), restores the last folder and choices,
    // and refreshes the plan.
    void prepare();
    void setFolder(const QString& folder);
    exporter::AssistantChoice choice() const;
    QString planText() const;
    // Test hook. The default is a QMessageBox titled "Replace existing files?" with "Replace files" and Cancel,
    // where Cancel is the default.
    void setConfirmReplace(exporter::ConfirmReplace confirm) { confirm_ = std::move(confirm); }
    // MG-1077: called once at every run (the window counts export attempts) and asked for the next injected failing
    // file (test hook; empty = off).
    void setRunHooks(std::function<void()> counted, std::function<std::string()> failAfterFile) {
        counted_ = std::move(counted);
        failAfterFile_ = std::move(failAfterFile);
    }
    Result<exporter::AssistantResult> run();

private:
    void refreshPlan();
    QString recoveryStatus(const std::string& code, const std::string& message, const QString& folder);
    bool askReplace(const std::vector<std::string>& existing);
    StudioDocument* doc_;
    BackendFn backend_;
    SettingsPathFn settingsPath_;
    exporter::ConfirmReplace confirm_;
    std::function<void()> counted_;
    std::function<std::string()> failAfterFile_;
    QCheckBox *songMidi_, *trackMidi_, *stemMetadata_, *audioPreviews_, *noProgramChanges_, *excludeMuted_, *sectionClips_;
    QLineEdit *folder_, *name_;
    QPushButton *browse_, *run_;
    QListWidget* plan_;
    QListWidget* lossPreview_ = nullptr;  // MG-1530: two lines per track (defaults, controllers missing)
    QLabel* status_;
    bool nameEdited_ = false;
    std::optional<exporter::AssistantPlan> shown_;  // MG-1529: the list on screen
};

}  // namespace mg::gui
