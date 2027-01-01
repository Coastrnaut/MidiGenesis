// MG-405 auxiliary windows. See aux_window.h.
#include "aux_window.h"

#include <QCloseEvent>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QLabel>
#include <QScreen>
#include <QSettings>
#include <QVBoxLayout>

#include "document.h"
#include "mainwindow.h"
#include "pianoroll_edit.h"
#include "pianoroll_keyboard.h"
#include "pianoroll_raster.h"
#include "shell_presentation.h"
#include "studio_shell.h"
#include "midigenesis/qt/usersettings.h"

namespace mg::gui {

namespace {
QString qs(std::string_view v) { return QString::fromUtf8(v.data(), int(v.size())); }
}  // namespace

AuxWindow::AuxWindow(MainWindow* main, StudioShell* shell, shell::AuxKind kind, int slot, QString settingsFile)
    : QWidget(nullptr, Qt::Window), main_(main), shell_(shell), kind_(kind), slot_(slot), settingsFile_(std::move(settingsFile)) {
    setAttribute(Qt::WA_DeleteOnClose, true);
    // Literal names (`mg_repo_check ux-gui-inventory` reads them); the slot is in the title.
    if (kind == shell::AuxKind::Editor) setObjectName(QStringLiteral("auxEditorWindow"));
    else setObjectName(QStringLiteral("auxAnalysisWindow"));
    const QString title = tr("%1 %2 - MidiGenesis Studio").arg(qs(shell::auxKindLabel(kind))).arg(slot + 1);
    setWindowTitle(title);
    setAccessibleName(title);
    auto* col = new QVBoxLayout(this);
    col->setContentsMargins(0, 0, 0, 0);
    if (kind == shell::AuxKind::Editor) {
        auto* row = new QHBoxLayout;
        row->setSpacing(0);
        roll_ = new LayeredRollWidget(this);
        roll_->setPresentPrivateMarks([w = main] { return w->document() ? w->document()->presentPrivateMarks() : PrivateMarks{}; },
                                      [w = main] { return w->document() ? w->document()->openedSongNumber() : 0; });  // MG-4303
        roll_->setAccessibleName(tr("Layered piano roll (window %1)").arg(slot + 1));
        keys_ = new PianoKeyboardWidget(this);
        keys_->attachRoll(roll_);
        row->addWidget(keys_);
        row->addWidget(roll_, 1);
        col->addLayout(row, 1);
        // The same edit path as the main roll: every gesture is one document step (one undo step), with lock checks.
        editor_ = std::make_unique<LayeredRollEditor>(main->document(), roll_);
        editor_->setSharedSelection(&shell->selection());
        if (shell->rollEditor()) {
            editor_->setLayers(shell->rollEditor()->layers());
            (void)editor_->setActiveTrack(shell->rollEditor()->layers().active());
        }
        roll_->setSystemContrast(shell->systemContrast());  // MG-1558
        roll_->setTrackPalette(roll::TrackPalette::builtin(), shell->theme(), &editor_->layers());
    } else {
        summary_ = new QLabel(this);
        summary_->setObjectName(QStringLiteral("auxAnalysisSummary"));
        summary_->setWordWrap(true);
        summary_->setTextInteractionFlags(Qt::TextSelectableByMouse | Qt::TextSelectableByKeyboard);
        col->addWidget(summary_);
        auto* note = new QLabel(tr("Symbolic metrics are estimates computed from the notes; no listening was done."), this);
        note->setWordWrap(true);
        col->addWidget(note);
        col->addStretch(1);
    }
    // A view of the shared presentation model: reads every published revision of the one song.
    view_ = main->presentation()->model().attachView(kind == shell::AuxKind::Editor ? shell::Workspace::Edit : shell::Workspace::Analyze,
                                                     (objectName() + QString::number(slot + 1)).toStdString());
    connect(main->presentation(), &ShellPresentation::songPublished, this, [this] { refresh(); });
    refresh();
    // Placement: the saved rectangle on a monitor that still exists, else a default beside the main window.
    const QRect saved = settings()->value(QString::fromStdString(shell::auxGeometryKey(kind, slot))).toRect();
    std::vector<shell::AuxRect> screens;
    if (QScreen* primary = QGuiApplication::primaryScreen()) {
        const QRect g = primary->availableGeometry();
        screens.push_back({g.x(), g.y(), g.width(), g.height()});
    }
    for (QScreen* sc : QGuiApplication::screens())
        if (sc != QGuiApplication::primaryScreen()) {
            const QRect g = sc->availableGeometry();
            screens.push_back({g.x(), g.y(), g.width(), g.height()});
        }
    const QRect want = saved.isValid() ? saved : QRect(main->geometry().topLeft() + QPoint(40 + 30 * slot, 40 + 30 * slot), QSize(900, 520));
    if (auto placed = shell::placeOnScreens({want.x(), want.y(), want.width(), want.height()}, screens))
        setGeometry(placed->x, placed->y, placed->w, placed->h);
    else
        setGeometry(want);
}

AuxWindow::~AuxWindow() { detach(); }

void AuxWindow::detach() {
    if (!attached_) return;
    attached_ = false;
    editor_.reset();  // the editor holds the roll and the shared selection: release them first
    if (main_ && main_->presentation()) main_->presentation()->model().detachView(view_);
}

LayeredRollWidget* AuxWindow::roll() const { return roll_.data(); }

void AuxWindow::refresh() {
    auto& model = main_->presentation()->model();
    const auto& v = model.read(view_);
    seen_ = QString::fromStdString(v.revision);
    if (summary_ && v.song) {
        int notes = 0;
        for (const auto& t : v.song->tracks) notes += static_cast<int>(t.notes.size());
        summary_->setText(tr("%1: %2 tracks, %3 notes, %4 bars. Revision %5.")
                              .arg(QString::fromStdString(v.song->title))
                              .arg(v.song->tracks.size())
                              .arg(notes)
                              .arg(v.song->totalBars())
                              .arg(seen_));
    }
}

std::unique_ptr<QSettings> AuxWindow::settings() const {
    return qt::openUserSettings(settingsFile_);
}

void AuxWindow::saveGeometryPref() {
    auto s = settings();
    s->setValue(QString::fromStdString(shell::auxGeometryKey(kind_, slot_)), geometry());
    s->sync();
}

void AuxWindow::closeEvent(QCloseEvent* e) {
    // Closing detaches this view only: the song, its edits (already committed per gesture), playback and AI work go on.
    saveGeometryPref();
    detach();  // the view leaves the presentation model now, not when the deferred deletion runs
    emit closed(static_cast<int>(kind_), slot_);
    QWidget::closeEvent(e);
}

}  // namespace mg::gui
