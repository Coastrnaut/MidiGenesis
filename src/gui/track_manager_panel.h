#pragma once
// MG-438 track manager panel: rename, reorder, add/remove (with confirmation), instrument, group and colour tracks.
// Song operations go through StudioDocument::apply, one undo step each (the MG-327 workspace bridge seam); colours are
// view preferences written to the shared track layer model (MG-409/MG-410), never to the song.
// Shown on the Edit and Arrange pages as the Track manager dock.
#include <QWidget>

#include <functional>

#include "document.h"
#include "midigenesis/arrange/track_ops.h"
#include "midigenesis/pianoroll/layers.h"
#include "midigenesis/pianoroll/palette.h"

class QComboBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QPushButton;
class QSpinBox;

namespace mg::gui {

class TrackManagerPanel : public QWidget {
    Q_OBJECT
public:
    // `layers` may be null (colour controls disabled); it is reconciled with the song after every change.
    TrackManagerPanel(StudioDocument* doc, roll::TrackLayerModel* layers, QWidget* parent = nullptr);
    // Replaces the removal confirmation dialog (tests). Receives the confirmation text; returns true to remove.
    void setConfirmer(std::function<bool(const QString&)> confirmer) { confirmer_ = std::move(confirmer); }
    void setTheme(roll::Theme t) { theme_ = t; }
    roll::Theme theme() const { return theme_; }  // MG-403
    StableId selectedTrack() const;
    QString statusText() const;

    void refresh();  // reads the song and the layers again

signals:
    void layersChanged();  // colour or reconciliation changed the layer model

private:
    bool applySong(const QString& label, const std::function<Status(Composition&)>& op);
    void rename();
    void moveBy(int delta);
    void add();
    void remove();
    void setProgram();
    void setGroup();
    void setColor(bool reset);
    bool confirmRemoval(const QString& text);

    StudioDocument* doc_;
    roll::TrackLayerModel* layers_;
    roll::Theme theme_ = roll::Theme::Light;
    std::function<bool(const QString&)> confirmer_;
    StableId keep_ = 0;  // selection follows identity across refreshes
    QListWidget* list_ = nullptr;
    QLineEdit* name_ = nullptr;
    QPushButton* rename_ = nullptr;
    QPushButton* up_ = nullptr;
    QPushButton* down_ = nullptr;
    QLineEdit* addName_ = nullptr;
    QComboBox* addRole_ = nullptr;
    QPushButton* add_ = nullptr;
    QPushButton* remove_ = nullptr;
    QSpinBox* program_ = nullptr;
    QPushButton* setProgram_ = nullptr;
    QLineEdit* group_ = nullptr;
    QPushButton* setGroup_ = nullptr;
    QLineEdit* color_ = nullptr;
    QPushButton* setColor_ = nullptr;
    QPushButton* resetColor_ = nullptr;
    QLabel* status_ = nullptr;
};

}  // namespace mg::gui
