// MG-294 studio instrument preview panel.
#include "instrument_preview.h"
#include "accessible_alerts.h"
#include "midigenesis/core/preview_sound.h"
#include "midigenesis/qt/usersettings.h"

#include <QComboBox>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPointer>
#include <QPushButton>
#include <QSettings>
#include <QVBoxLayout>

#include <algorithm>

namespace mg::gui {

namespace {
// General MIDI 1 program families (8 programs each).
const char* const kFamilies[16] = {"Piano", "Chromatic percussion", "Organ", "Guitar", "Bass", "Strings", "Ensemble", "Brass",
                                   "Reed", "Pipe", "Synth lead", "Synth pad", "Synth effects", "Ethnic", "Percussive", "Sound effects"};

template <typename W>
W* named(W* w, const char* objectName, const QString& accessible) {
    w->setObjectName(objectName);
    w->setAccessibleName(accessible);
    return w;
}

std::unique_ptr<QSettings> openSettings(const QString& file) {
    return qt::openUserSettings(file);
}
}  // namespace

QString soundDeviceReport(const qt::DeviceSmoke& r) {
    if (!r.deviceFound)
        return InstrumentPreviewPanel::tr("Sound device check: no audio output device was found. Connect or turn on an audio output, then check again.");
    if (r.started)
        return InstrumentPreviewPanel::tr("Sound device check: %1 took the sound. If you heard nothing, check its volume and whether it is the device you listen to.")
            .arg(r.deviceName);
    if (r.error.isEmpty())
        return InstrumentPreviewPanel::tr("Sound device check: %1 was found, but it took no sound. Check that it is on and that no other program holds it.")
            .arg(r.deviceName);
    return InstrumentPreviewPanel::tr("Sound device check: %1 was found, but it took no sound (%2). Check that it is on and that no other program holds it.")
        .arg(r.deviceName, r.error);
}

InstrumentPreviewPanel::InstrumentPreviewPanel(StudioDocument* doc, qt::TransportService* transport, const QString& settingsFile,
                                               const QStringList& manifestFiles, const QString& userManifest, QWidget* parent)
    : QWidget(parent), doc_(doc), transport_(transport), settingsFile_(settingsFile), userManifest_(userManifest),
      manifests_(manifestFiles) {
    if (!manifests_.contains(userManifest_)) manifests_ << userManifest_;
    auto* root = new QVBoxLayout(this);

    auto* form = new QFormLayout();
    track_ = named(new QComboBox(this), "previewTrack", tr("Preview track"));
    program_ = named(new QComboBox(this), "previewProgram", tr("General MIDI program"));
    for (int p = 0; p < 128; ++p) program_->addItem(tr("%1 (%2)").arg(p + 1).arg(tr(kFamilies[p / 8])), p);
    mode_ = named(new QComboBox(this), "previewMode", tr("Preview mode"));
    mode_->addItem(tr("Short phrase"), int(exporter::PreviewMode::Phrase));
    mode_->addItem(tr("Track excerpt (first 4 bars)"), int(exporter::PreviewMode::Excerpt));
    form->addRow(tr("Track"), track_);
    form->addRow(tr("Program"), program_);
    form->addRow(tr("Mode"), mode_);
    root->addLayout(form);

    auto* buttons = new QHBoxLayout();
    play_ = named(new QPushButton(tr("Preview instrument"), this), "previewPlay", tr("Preview instrument"));
    stop_ = named(new QPushButton(tr("Stop"), this), "previewStop", tr("Stop preview"));
    apply_ = named(new QPushButton(tr("Apply program"), this), "previewApplyProgram", tr("Apply program to track"));
    buttons->addWidget(play_);
    buttons->addWidget(stop_);
    buttons->addWidget(apply_);
    root->addLayout(buttons);

    // MG-5336: the check of the sound device, with its own report.
    deviceCheck_ = named(new QPushButton(tr("Check sound device"), this), "soundDeviceCheck", tr("Check sound device"));
    deviceReport_ = named(new QLabel(this), "soundDeviceReport", tr("Sound device report"));
    deviceReport_->setWordWrap(true);
    deviceReport_->setTextInteractionFlags(Qt::TextSelectableByMouse | Qt::TextSelectableByKeyboard);
    deviceReport_->hide();  // until there is a report
    root->addWidget(deviceCheck_);
    root->addWidget(deviceReport_);

    // MG-514: explicit instrument source with a visible fallback and SoundFont rights.
    auto* sourceForm = new QFormLayout();
    source_ = named(new QComboBox(this), "instrumentSource", tr("Instrument source for previews and playback"));
    source_->addItem(tr("Automatic (FluidSynth when usable, else oscillator)"), QStringLiteral("automatic"));
    source_->addItem(tr("Original oscillator (built in, no SoundFont)"), QStringLiteral("oscillator"));
    source_->addItem(tr("FluidSynth with an approved SoundFont"), QStringLiteral("fluidsynth"));
    sourceForm->addRow(tr("Instrument source"), source_);
    root->addLayout(sourceForm);
    fallback_ = named(new QLabel(this), "instrumentFallback", tr("Instrument fallback notice"));
    fallback_->setWordWrap(true);
    fallback_->setTextInteractionFlags(Qt::TextSelectableByMouse | Qt::TextSelectableByKeyboard);
    fallback_->setFrameShape(QFrame::StyledPanel);
    fallback_->hide();
    root->addWidget(fallback_);

    auto* box = new QGroupBox(tr("Audio backend (optional FluidSynth, user-installed)"), this);
    box->setAccessibleName(tr("Audio backend settings"));
    auto* bf = new QFormLayout(box);
    auto pathRow = [&](QLineEdit* edit, QPushButton* browse) {
        auto* row = new QHBoxLayout();
        row->addWidget(edit, 1);
        row->addWidget(browse);
        return row;
    };
    lib_ = named(new QLineEdit(box), "fluidLibraryPath", tr("FluidSynth library path"));
    lib_->setPlaceholderText(tr("Absolute path of libfluidsynth-3.dll (not configured = oscillator)"));
    libBrowse_ = named(new QPushButton(tr("Browse..."), box), "fluidLibraryBrowse", tr("Browse for FluidSynth library"));
    sf_ = named(new QLineEdit(box), "soundFontPath", tr("SoundFont path"));
    sf_->setPlaceholderText(tr("Absolute path of an approved .sf2 SoundFont"));
    sfBrowse_ = named(new QPushButton(tr("Browse..."), box), "soundFontBrowse", tr("Browse for SoundFont"));
    license_ = named(new QLineEdit(box), "soundFontLicense", tr("SoundFont license"));
    license_->setPlaceholderText(tr("License you reviewed, e.g. MIT"));
    approver_ = named(new QLineEdit(box), "soundFontApprover", tr("SoundFont approver"));
    approve_ = named(new QPushButton(tr("Record SoundFont approval"), box), "soundFontApprove", tr("Record SoundFont approval"));
    backendApply_ = named(new QPushButton(tr("Apply"), box), "backendApply", tr("Apply audio backend settings"));
    status_ = named(new QLabel(box), "backendStatus", tr("Audio backend status"));
    status_->setWordWrap(true);
    status_->setTextInteractionFlags(Qt::TextSelectableByMouse | Qt::TextSelectableByKeyboard);
    bf->addRow(tr("FluidSynth library"), pathRow(lib_, libBrowse_));
    bf->addRow(tr("SoundFont"), pathRow(sf_, sfBrowse_));
    bf->addRow(tr("License"), license_);
    bf->addRow(tr("Approved by"), approver_);
    auto* actions = new QHBoxLayout();
    actions->addWidget(approve_);
    actions->addWidget(backendApply_);
    bf->addRow(actions);
    bf->addRow(status_);
    rights_ = named(new QLabel(box), "soundFontRights", tr("SoundFont rights"));
    rights_->setWordWrap(true);
    rights_->setTextInteractionFlags(Qt::TextSelectableByMouse | Qt::TextSelectableByKeyboard);
    bf->addRow(tr("Rights"), rights_);
    approvedList_ = named(new QListWidget(box), "approvedSoundFonts", tr("Approved SoundFonts with license and approver"));
    approvedList_->setMaximumHeight(90);
    bf->addRow(tr("Approved SoundFonts"), approvedList_);
    root->addWidget(box);
    root->addStretch(1);

    {
        auto s = openSettings(settingsFile_);
        auto a = qt::AudioBackendSettings::load(*s);
        lib_->setText(a.library);
        sf_->setText(a.soundFont);
        QSignalBlocker block(source_);
        source_->setCurrentIndex(std::max(0, source_->findData(QString::fromLatin1(exporter::instrumentSourceName(a.source)))));
    }
    resolve();

    connect(doc_, &StudioDocument::changed, this, [this] { refreshTracks(); });
    // MG-512: the preview is told when the song or a candidate audition takes over the shared transport.
    connect(transport_, &qt::TransportService::preempted, this, [this](int previous) {
        if (previous == int(transport::TransportOwner::InstrumentPreview))
            status_->setText(tr("Instrument preview stopped: another source took over the transport."));
    });
    connect(track_, &QComboBox::currentIndexChanged, this, [this] { syncProgram(); });
    connect(play_, &QPushButton::clicked, this, [this] { preview(); });
    connect(stop_, &QPushButton::clicked, this, [this] { stop(); });
    connect(deviceCheck_, &QPushButton::clicked, this, [this] { checkSoundDevice(); });
    connect(apply_, &QPushButton::clicked, this, [this] {
        QString err;
        if (!applyProgram(&err)) status_->setText(err);
    });
    connect(libBrowse_, &QPushButton::clicked, this, [this] {
        QString p = QFileDialog::getOpenFileName(this, tr("FluidSynth library"), QString(), tr("Libraries (*.dll)"));
        if (!p.isEmpty()) lib_->setText(QDir::toNativeSeparators(p));
    });
    connect(sfBrowse_, &QPushButton::clicked, this, [this] {
        QString p = QFileDialog::getOpenFileName(this, tr("SoundFont"), QString(), tr("SoundFonts (*.sf2 *.sf3)"));
        if (!p.isEmpty()) sf_->setText(QDir::toNativeSeparators(p));
    });
    connect(approve_, &QPushButton::clicked, this, [this] {
        QString err;
        if (!recordApproval(&err)) status_->setText(err);
        else applyBackendSettings();
    });
    connect(backendApply_, &QPushButton::clicked, this, [this] { applyBackendSettings(); });
    connect(source_, &QComboBox::currentIndexChanged, this, [this] { applyBackendSettings(); });  // saved, resolved, transport invalidated
    refreshTracks();
}

QString InstrumentPreviewPanel::statusText() const { return status_->text(); }

void InstrumentPreviewPanel::resolve() {
    qt::AudioBackendSettings a;
    a.library = lib_->text().trimmed();
    a.soundFont = sf_->text().trimmed();
    a.source = exporter::instrumentSourceFromName(source_->currentData().toString().toStdString()).value();
    resolveWith(a);
}

QString InstrumentPreviewPanel::fingerprintState(const qt::AudioBackendSettings& a) {
    // Nothing external is used without a library, without a SoundFont or with the oscillator chosen: nothing to check.
    if (a.source == exporter::InstrumentSource::Oscillator || a.library.trimmed().isEmpty() || a.soundFont.trimmed().isEmpty() ||
        QFileInfo(a.soundFont).isRelative())
        return {};
    auto fp = qt::soundFontFingerprint(a.soundFont);
    return fp ? QString::fromStdString(fp.value().sha256) : QStringLiteral("missing:") + QString::fromStdString(fp.error().code);
}

bool InstrumentPreviewPanel::ensureCurrent() {
    if (seen_.isEmpty() || fingerprintState(lastSettings_) == seen_) return false;
    resolveWith(lastSettings_);  // a replaced, deleted or restored file: banner and status before anything is rendered
    return true;
}

void InstrumentPreviewPanel::resolveWith(const qt::AudioBackendSettings& a) {
    lastSettings_ = a;
    seen_ = fingerprintState(a);  // before resolving: a change during the resolution is seen at the next use
    res_ = qt::resolveBackend(a, manifests_);
    status_->setText(tr("Audio backend: %1").arg(res_.reason));
    refreshRights();
    emit backendChanged();
}

void InstrumentPreviewPanel::refreshRights() {
    // Visible fallback: text with a warning sign, never colour alone (MG-514 FR-003).
    fallback_->setText(QString(QChar(0x26A0)) + " " + res_.banner);
    fallback_->setVisible(res_.fellBack);
    source_->setToolTip(res_.banner);
    if (res_.usingFluidSynth)
        rights_->setText(tr("%1 - license %2, approved by %3 (SHA-256 %4...)")
                             .arg(QFileInfo(sf_->text().trimmed()).fileName(), res_.soundFontLicense, res_.soundFontApprover, res_.soundFontSha256.left(12)));
    else if (sf_->text().trimmed().isEmpty())
        rights_->setText(tr("No SoundFont configured. MidiGenesis never downloads or bundles SoundFonts."));
    else if (res_.code == "soundfont.unapproved")
        rights_->setText(tr("This SoundFont is not approved: review its license, then record the license and approver."));
    else
        rights_->setText(tr("SoundFont rights are shown once FluidSynth can use an approved SoundFont (%1).").arg(res_.code));
    approvedList_->clear();
    for (const auto& r : qt::approvedSoundFonts(manifests_)) approvedList_->addItem(QString::fromStdString(exporter::describeRights(r)));
}

bool InstrumentPreviewPanel::applyBackendSettings() {
    {
        auto s = openSettings(settingsFile_);
        auto a = qt::AudioBackendSettings::load(*s);
        a.library = lib_->text().trimmed();
        a.soundFont = sf_->text().trimmed();
        a.source = exporter::instrumentSourceFromName(source_->currentData().toString().toStdString()).value();
        a.save(*s);
    }
    resolve();
    return res_.usingFluidSynth;
}

bool InstrumentPreviewPanel::recordApproval(QString* error) {
    auto fail = [&](const QString& m) { if (error) *error = m; return false; };
    if (license_->text().trimmed().isEmpty() || approver_->text().trimmed().isEmpty())
        return fail(tr("Enter the license you reviewed and the approver before recording an approval."));
    auto info = exporter::inspectSoundFont(QDir::fromNativeSeparators(sf_->text().trimmed()).toStdString());
    if (!info) return fail(QString::fromStdString(info.error().message));
    auto st = qt::recordSoundFontApproval(userManifest_, info.value(), license_->text(), approver_->text());
    if (!st) return fail(QString::fromStdString(st.error().message));
    return true;
}

void InstrumentPreviewPanel::refreshTracks() {
    const StableId keep = track_->currentIndex() >= 0 ? track_->currentData().toULongLong() : 0;
    QSignalBlocker block(track_);
    track_->clear();
    int sel = 0;
    const auto& tracks = doc_->comp().tracks;
    for (std::size_t i = 0; i < tracks.size(); ++i) {
        const auto& t = tracks[i];
        QString label = QString::fromStdString(t.name.empty() ? std::string("Track ") + std::to_string(i + 1) : t.name);
        track_->addItem(tr("%1 (channel %2)").arg(label).arg(t.channel + 1), QVariant::fromValue<qulonglong>(t.id));
        if (t.id == keep) sel = int(i);
    }
    if (track_->count()) track_->setCurrentIndex(sel);
    const bool any = track_->count() > 0;
    play_->setEnabled(any);
    apply_->setEnabled(any);
    syncProgram();
}

const Track* InstrumentPreviewPanel::selectedTrack() const {
    if (track_->currentIndex() < 0) return nullptr;
    const StableId id = track_->currentData().toULongLong();
    for (const auto& t : doc_->comp().tracks)
        if (t.id == id) return &t;
    return nullptr;
}

void InstrumentPreviewPanel::syncProgram() {
    if (const Track* t = selectedTrack()) program_->setCurrentIndex(std::clamp(t->program, 0, 127));
}

bool InstrumentPreviewPanel::preview() {
    ensureCurrent();  // MG-4052: the SoundFont is checked before the preview is rendered
    const Track* t = selectedTrack();
    if (!t) { status_->setText(tr("Select a track to preview.")); return false; }
    exporter::PreviewRequest r;
    r.trackId = t->id;
    r.mode = static_cast<exporter::PreviewMode>(mode_->currentData().toInt());
    r.programOverride = program_->currentIndex() != t->program ? program_->currentIndex() : -1;
    auto pc = exporter::makeInstrumentPreview(doc_->comp(), r);
    if (!pc) { status_->setText(QString::fromStdString(pc.error().message)); return false; }
    lastId_ = exporter::instrumentIdentity(*res_.backend, pc.value().tracks[0]);
    // MG-512: the preview claims the shared transport (whatever played before is stopped and told so).
    const QString key = QString("track:%1/program:%2/mode:%3/backend:%4")
                            .arg(t->id).arg(lastId_.program).arg(int(r.mode)).arg(QString::fromStdString(res_.backend->name()));
    transport_->stop();  // a repeated preview always restarts from the beginning
    auto st = transport_->claimAndLoad(transport::TransportOwner::InstrumentPreview, tr("instrument preview"), key, pc.value(), {}, res_.backend.get());
    emit previewLoaded();
    if (!st) { status_->setText(QString::fromStdString(st.error().message)); return false; }
    auto play = transport_->play();
    status_->setText(play ? tr("Previewing %1 with %2").arg(QString::fromStdString(lastId_.str()), res_.usingFluidSynth ? tr("FluidSynth %1").arg(res_.fluidVersion) : tr("the oscillator"))
                          : tr("Preview rendered; playback unavailable: %1").arg(QString::fromStdString(play.error().message)));
    return true;
}

void InstrumentPreviewPanel::stop() {
    if (transport_->isOwner(transport::TransportOwner::InstrumentPreview)) transport_->stop();
}

void InstrumentPreviewPanel::showDeviceReport(const QString& text) {
    deviceReport_->setText(text);
    deviceReport_->show();
    announce(deviceReport_, AlertLevel::Polite, text);
}

void InstrumentPreviewPanel::checkSoundDevice() {
    if (transport_->isPlaying()) {
        showDeviceReport(tr("Sound device check: not done, because something is playing. Stop it, then check again."));
        return;
    }
    if (!transport_->useDevice()) {
        showDeviceReport(tr("Sound device check: not done, because this window plays without an audio device."));
        return;
    }
    const bool focused = deviceCheck_->hasFocus();
    deviceCheck_->setEnabled(false);
    deviceReport_->setText(tr("Sound device check: a short sound is played now."));
    deviceReport_->show();
    const QPointer<InstrumentPreviewPanel> self(this);  // the check waits in an event loop; the window can close meanwhile
    const qt::DeviceSmoke result = qt::smokeTestDefaultOutput(400, transport_->player()->deviceSource());
    if (!self) return;
    deviceCheck_->setEnabled(true);
    if (focused) deviceCheck_->setFocus();  // a disabled button gave it away
    showDeviceReport(soundDeviceReport(result));
}

bool InstrumentPreviewPanel::applyProgram(QString* error) {
    const Track* t = selectedTrack();
    if (!t) { if (error) *error = tr("No track selected."); return false; }
    if (t->locked) { if (error) *error = tr("Track is locked: unlock it to change its program."); return false; }
    const StableId id = t->id;
    const int program = program_->currentIndex();
    if (program == t->program && !hasOnlyPreviewSound(doc_->comp(), *t)) return true;
    return doc_->apply(tr("Set program %1").arg(program + 1), [id, program](Composition& c) -> Status {
        Track* track = c.findTrack(id);
        if (!track) return Status::fail("track.missing", "track not found");
        if (track->locked) return Status::fail("track.locked", "track is locked");
        chooseSound(c, *track, program);  // MG-3552
        return okStatus();
    }, error);
}

}  // namespace mg::gui
