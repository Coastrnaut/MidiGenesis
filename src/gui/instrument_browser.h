#pragma once
// MG-515 studio "Instrument browser" panel: search the 128 General MIDI programs by name, family or number, audition
// one pitch with the selected program through the shared transport (MG-512; the audition is an offline one-note
// render, so nothing can keep sounding), and set the selected track's instrument as one undoable document step.
// Document mutations go through StudioDocument::apply today; the workspace bridge (MG-327) replaces that seam.
#include <QWidget>
#include <functional>

#include "document.h"
#include "midigenesis/export/instrument_browser.h"
#include "midigenesis/qt/transport.h"

class QComboBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QPushButton;
class QSpinBox;

namespace mg::gui {

class InstrumentBrowserPanel : public QWidget {
    Q_OBJECT
public:
    using BackendFn = std::function<const exporter::SynthBackend*()>;  // the current instrument source (MG-514)
    InstrumentBrowserPanel(StudioDocument* doc, qt::TransportService* transport, BackendFn backend, QWidget* parent = nullptr);

    void setQuery(const QString& text);
    void setFamily(int family);           // -1 = all families
    int resultCount() const;
    int selectedProgram() const;          // -1 when nothing is selected
    bool selectProgram(int program);      // false when the program is not in the current results
    bool previewPitch(int pitch = -1);    // -1 = the pitch box; claims the transport as the instrument preview
    void stopPreview();                   // stops only while the browser's audition owns the transport
    bool applyToTrack(QString* error = nullptr);  // the selected track gets the selected program: one undo step
    QString statusText() const;
    int previewCount() const { return previews_; }

private:
    void refreshResults();
    void refreshTracks();
    const Track* selectedTrack() const;

    StudioDocument* doc_;
    qt::TransportService* transport_;
    BackendFn backend_;
    QLineEdit* search_;
    QComboBox *family_, *track_;
    QListWidget* results_;
    QSpinBox* pitch_;
    QLabel *pitchName_, *status_;
    QPushButton *preview_, *stop_, *apply_;
    int previews_ = 0;
};

}  // namespace mg::gui
