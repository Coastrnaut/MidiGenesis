#pragma once
// MidiGenesis Studio shell (MG-107) with session resilience (MG-122) and accessibility options (MG-119).
#include <QMainWindow>
#include <functional>
#include <memory>

#include "midigenesis/export/package.h"
#include "midigenesis/qt/extensions.h"
#include "midigenesis/qt/playback.h"

#include "document.h"
#include "editors.h"
#include "mgl_editor.h"
#include "evaluation.h"
#include "panels.h"

class QTimer;

namespace mg::gui {

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    struct Options {
        QString settingsFile;   // empty = default QSettings location
        QString journalPath;    // empty = AppLocalData/recovery.mgj
        QString libraryPath;    // empty = AppLocalData/library.sqlite
        QString manifestDir;    // empty = <app>/models/manifests or repo default
        QString extensionDir;   // empty = <app>/extensions
        int autosaveMs = 60000;
        bool audioDevice = true;  // false = transport logic without opening an output device (tests)
    };
    explicit MainWindow(QWidget* parent = nullptr);
    explicit MainWindow(const Options& opt, QWidget* parent = nullptr);
    ~MainWindow() override;

    // Production startup path (used by main.cpp): creates and shows the window and, unless smokeTest, queues the
    // recovery-journal check so the user is offered to restore an interrupted session. --smoke-test never prompts.
    static std::unique_ptr<MainWindow> launch(const Options& opt, bool smokeTest);

    StudioDocument* document() { return doc_; }
    TimelineWidget* timeline() { return timeline_; }
    PianoRollWidget* pianoRoll() { return roll_; }
    ChordEditor* chordEditor() { return chords_; }
    TrackPanel* trackPanel() { return tracks_; }
    QualityDashboard* quality() { return quality_; }
    VariationBrowser* variations() { return variations_; }
    JobManager* jobs() { return jobs_; }
    ModelManager* models() { return models_; }
    LibraryPanel* library() { return libraryPanel_; }
    MglEditorPanel* mglEditor() { return mgl_; }  // MG-162 "MGL plan" dock
    EvaluationPanel* evaluation() { return evaluation_; }  // MG-276
    qt::PreviewPlayer* player() { return player_; }
    void togglePlayback();
    void stopPlayback();

    void saveLayout();
    bool restoreLayout();
    void applyTheme(const QString& name);  // "light", "dark", "high-contrast"
    QString theme() const { return theme_; }
    void setReducedMotion(bool on);
    bool reducedMotion() const { return reducedMotion_; }

    // Session resilience: decider returns true to restore a found journal / to save before closing.
    void setRecoveryDecider(std::function<bool()> f) { recoveryDecider_ = std::move(f); }
    void setCloseDecider(std::function<int()> f) { closeDecider_ = std::move(f); }  // 0 save, 1 discard, 2 cancel
    bool checkRecovery();
    Status openProject(const QString& path);
    QString statusText() const;

    // File actions without dialogs (the menu actions call these after asking for a location).
    Status saveProjectAs(const QString& path);  // saves and adds/updates the library entry
    Status exportBundleTo(const QString& parentDir, const QString& name, const exporter::BundleOptions& bo = {});
    Status openLibraryEntry(const QString& path);  // .mgproj project or an exported bundle's composition.json

    // Generation actions (job-backed)
    int composeAsync(const gen::ComposeRequest& req);
    // Plans with the approved local LLM endpoint (fallback: offline planner) and composes; returns -1 and touches
    // no network when the Model manager has no approved loopback endpoint. The plan provenance is recorded.
    int composeWithLocalLlm(const QString& prompt, std::uint64_t seed, const QString& title = QString());
    void configureWizard(CompositionWizard& w) const;
    Status regenerateSelection(std::uint64_t seed);
    Status makeVariations(std::uint64_t seed);  // fills the variation browser; the document is not changed

    // Extensions (MG-120)
    ExtensionsDialog* extensionsDialog();
    qt::ExtensionHost& extensionHost() { return extHost_; }
    Status generateFromExtension(const QString& id);  // into the selected track and bar range, one undo step

protected:
    void closeEvent(QCloseEvent* e) override;

private:
    Options opt_;
    StudioDocument* doc_;
    TimelineWidget* timeline_;
    PianoRollWidget* roll_;
    ChordEditor* chords_;
    TrackPanel* tracks_;
    QualityDashboard* quality_;
    VariationBrowser* variations_;
    JobManager* jobs_;
    ModelManager* models_;
    EvaluationPanel* evaluation_ = nullptr;
    std::unique_ptr<qt::LibraryDb> library_;
    LibraryPanel* libraryPanel_ = nullptr;
    MglEditorPanel* mgl_ = nullptr;
    QTimer* autosave_;
    qt::PreviewPlayer* player_ = nullptr;
    bool playerStale_ = true;
    QString theme_ = "light";
    bool reducedMotion_ = false;
    std::function<bool()> recoveryDecider_;
    std::function<int()> closeDecider_;
    qt::ExtensionHost extHost_;
    ExtensionsDialog* extDialog_ = nullptr;
    void indexInLibrary(const QString& path, const QString& status);
    int startComposeJob(const QString& name, std::function<Result<Composition>(JobContext)> fn);
    QStringList enabledExtensionIds();
    void build();
    void buildMenus();
    QString settingsPath() const;
};

}  // namespace mg::gui
