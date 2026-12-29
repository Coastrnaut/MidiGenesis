#pragma once
// MG-294 studio "Instrument preview" panel: audition a track's General MIDI instrument with the same backend,
// channel and program as the full render, change the program as one undoable edit, and configure the optional
// run-time loaded FluidSynth backend (library path, SoundFont path, explicit SoundFont approval). Every control has
// an accessible name. Nothing is downloaded and no network is used.
#include <QStringList>
#include <QWidget>
#include <memory>

#include "document.h"
#include "midigenesis/export/fluidsynth.h"
#include "midigenesis/qt/fluidsynth_loader.h"
#include "midigenesis/qt/playback.h"
#include "midigenesis/qt/transport.h"

class QComboBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QPushButton;

namespace mg::gui {

// MG-5336: the report of the sound device check in words. It never says that the sound was heard: only a person knows that.
QString soundDeviceReport(const qt::DeviceSmoke& result);

class InstrumentPreviewPanel : public QWidget {
    Q_OBJECT
public:
    InstrumentPreviewPanel(StudioDocument* doc, qt::TransportService* transport, const QString& settingsFile,
                           const QStringList& manifestFiles, const QString& userManifest,
                           QWidget* parent = nullptr);
    bool preview();                         // claims the shared transport (MG-512) and plays the selected track's instrument
    void stop();                            // stops only while the preview owns the transport
    bool applyProgram(QString* error = nullptr);  // one undo step; refused for locked tracks
    bool applyBackendSettings();            // saves the paths and resolves; true when FluidSynth is in use
    bool recordApproval(QString* error = nullptr);
    const qt::BackendResolution& resolution() const { return res_; }
    // MG-4052: every sound path takes the backend here, so the SoundFont is checked first (ensureCurrent): a file that
    // was replaced, deleted or put back since the last resolution is resolved again before anything is rendered.
    std::shared_ptr<const exporter::SynthBackend> backend() {
        ensureCurrent();
        return res_.backend;
    }
    // MG-4052: the SoundFont of the last applied settings is fingerprinted again (one stat when settled); when it differs
    // from the last resolution's, the panel resolves again with those settings (banner, status, backendChanged). True
    // when it resolved again.
    bool ensureCurrent();
    const exporter::InstrumentIdentity& lastPreviewIdentity() const { return lastId_; }
    QString statusText() const;
    // MG-5336: plays a short sound on the output device and shows the report. Not done while something plays.
    void checkSoundDevice();

signals:
    void previewLoaded();   // the shared transport now holds preview audio
    void backendChanged();  // renders must be redone with the new backend

private:
    void refreshTracks();
    void syncProgram();
    void resolve();
    void resolveWith(const qt::AudioBackendSettings& a);
    static QString fingerprintState(const qt::AudioBackendSettings& a);  // SHA-256, "missing:<code>", or empty
    void refreshRights();  // MG-514 rights label, approved list and fallback banner
    const Track* selectedTrack() const;
    void showDeviceReport(const QString& text);

    StudioDocument* doc_;
    qt::TransportService* transport_;
    QString settingsFile_, userManifest_;
    QStringList manifests_;
    qt::BackendResolution res_;
    qt::AudioBackendSettings lastSettings_;  // MG-4052: the settings of the last resolution (not half-typed fields)
    QString seen_;                           // MG-4052: fingerprintState(lastSettings_) at the last resolution
    exporter::InstrumentIdentity lastId_;
    QComboBox *track_, *program_, *mode_;
    QPushButton *play_, *stop_, *apply_;
    QLineEdit *lib_, *sf_, *license_, *approver_;
    QPushButton *libBrowse_, *sfBrowse_, *approve_, *backendApply_;
    QPushButton* deviceCheck_;  // MG-5336
    QLabel* deviceReport_;
    QLabel* status_;
    QComboBox* source_;          // MG-514 instrument source
    QLabel *fallback_, *rights_;  // visible fallback banner, SoundFont rights
    QListWidget* approvedList_;  // approved SoundFonts (rights as recorded)
};

}  // namespace mg::gui
