#pragma once
// MG-405 auxiliary windows of the Studio 2.0 shell: a detached layered-roll editor or analysis view in its own
// top-level window (for another monitor). A view only: it reads the song through the shared presentation model, edits
// through the one document (one undo step per gesture), and shares the shell's selection, playhead and transport.
// Closing it detaches the view; nothing else stops (playback, jobs, the song, pending saves).
#include <QPointer>
#include <QWidget>
#include <memory>

#include "midigenesis/shell/aux_windows.h"
#include "midigenesis/shell/presentation.h"

class QLabel;
class QSettings;

namespace mg::gui {

class MainWindow;
class StudioShell;
class LayeredRollWidget;
class LayeredRollEditor;
class PianoKeyboardWidget;

class AuxWindow : public QWidget {
    Q_OBJECT
public:
    // `settingsFile`: the studio's per-user settings (empty = the default location) for the window's placement.
    AuxWindow(MainWindow* main, StudioShell* shell, mg::shell::AuxKind kind, int slot, QString settingsFile);
    ~AuxWindow() override;
    mg::shell::AuxKind kind() const { return kind_; }
    int slot() const { return slot_; }
    LayeredRollWidget* roll() const;          // Editor kind
    LayeredRollEditor* rollEditor() const { return editor_.get(); }
    QLabel* summary() const { return summary_; }  // Analysis kind
    QString revisionSeen() const { return seen_; }  // revision of the last read through the presentation model

signals:
    void closed(int kind, int slot);

protected:
    void closeEvent(QCloseEvent* e) override;

private:
    MainWindow* main_;
    StudioShell* shell_;
    mg::shell::AuxKind kind_;
    int slot_;
    mg::shell::PresentationModel::ViewId view_ = 0;
    bool attached_ = true;
    void detach();
    QPointer<LayeredRollWidget> roll_;
    QPointer<PianoKeyboardWidget> keys_;
    std::unique_ptr<LayeredRollEditor> editor_;
    QLabel* summary_ = nullptr;
    QString seen_;
    QString settingsFile_;
    std::unique_ptr<QSettings> settings() const;
    void refresh();
    void saveGeometryPref();
};

}  // namespace mg::gui
