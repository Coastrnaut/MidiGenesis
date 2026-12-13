// MG-515 studio instrument browser.
#include "instrument_browser.h"

#include <QComboBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>

#include "midigenesis/core/preview_sound.h"
#include "midigenesis/export/production_midi.h"

#include "mac_enter_activates.h"  // MAC-RUN-011

namespace mg::gui {

namespace {
template <typename W>
W* named(W* w, const char* objectName, const QString& accessible) {
    w->setObjectName(objectName);
    w->setAccessibleName(accessible);
    return w;
}
}  // namespace

InstrumentBrowserPanel::InstrumentBrowserPanel(StudioDocument* doc, qt::TransportService* transport, BackendFn backend, QWidget* parent)
    : QWidget(parent), doc_(doc), transport_(transport), backend_(std::move(backend)) {
    setObjectName("instrumentBrowser");
    setAccessibleName(tr("Instrument browser"));
    auto* root = new QVBoxLayout(this);
    auto* form = new QFormLayout();
    search_ = named(new QLineEdit(this), "instrumentSearch", tr("Search General MIDI instruments"));
    search_->setPlaceholderText(tr("Name, family or number, e.g. strings, sax, 41"));
    search_->setClearButtonEnabled(true);
    family_ = named(new QComboBox(this), "instrumentFamily", tr("Instrument family filter"));
    family_->addItem(tr("All families"), -1);
    for (int f = 0; f < 16; ++f) family_->addItem(tr(exporter::gmFamilyName(f)), f);
    form->addRow(tr("Search"), search_);
    form->addRow(tr("Family"), family_);
    root->addLayout(form);
    results_ = named(new QListWidget(this), "instrumentResults", tr("Matching General MIDI programs"));
    root->addWidget(results_, 1);

    auto* audition = new QHBoxLayout();
    pitch_ = named(new QSpinBox(this), "instrumentPreviewPitch", tr("Audition pitch (MIDI note number)"));
    pitch_->setRange(0, 127);
    pitch_->setValue(60);
    pitchName_ = named(new QLabel(this), "instrumentPreviewPitchName", tr("Audition pitch name"));
    preview_ = named(new QPushButton(tr("Audition pitch"), this), "instrumentPreviewPitchButton", tr("Audition the selected instrument at the pitch"));
    stop_ = named(new QPushButton(tr("Stop"), this), "instrumentStopPreview", tr("Stop the instrument audition"));
    audition->addWidget(new QLabel(tr("Pitch"), this));
    audition->addWidget(pitch_);
    audition->addWidget(pitchName_);
    audition->addWidget(preview_);
    audition->addWidget(stop_);
    root->addLayout(audition);

    auto* assign = new QHBoxLayout();
    track_ = named(new QComboBox(this), "instrumentTrack", tr("Track to receive the instrument"));
    apply_ = named(new QPushButton(tr("Set track instrument"), this), "instrumentSetTrack", tr("Set the selected track's instrument (one undo step)"));
    assign->addWidget(track_, 1);
    assign->addWidget(apply_);
    root->addLayout(assign);
    status_ = named(new QLabel(this), "instrumentBrowserStatus", tr("Instrument browser status"));
    status_->setWordWrap(true);
    status_->setTextInteractionFlags(Qt::TextSelectableByMouse | Qt::TextSelectableByKeyboard);
    root->addWidget(status_);

    auto syncPitchName = [this] { pitchName_->setText(QString::fromStdString(exporter::keyName(pitch_->value(), 4))); };
    syncPitchName();
    connect(pitch_, &QSpinBox::valueChanged, this, syncPitchName);
    connect(search_, &QLineEdit::textChanged, this, [this] { refreshResults(); });
    connect(family_, &QComboBox::currentIndexChanged, this, [this] { refreshResults(); });
#ifdef Q_OS_MACOS
    enterActivates(results_);  // MAC-RUN-011
#endif
    connect(results_, &QListWidget::itemActivated, this, [this] { previewPitch(); });  // Enter or double click
    connect(preview_, &QPushButton::clicked, this, [this] { previewPitch(); });
    connect(stop_, &QPushButton::clicked, this, [this] { stopPreview(); });
    connect(apply_, &QPushButton::clicked, this, [this] {
        QString err;
        if (!applyToTrack(&err)) status_->setText(err);
    });
    connect(doc_, &StudioDocument::changed, this, [this] { refreshTracks(); });
    connect(transport_, &qt::TransportService::preempted, this, [this](int previous) {
        if (previous == int(transport::TransportOwner::InstrumentPreview)) status_->setText(tr("Audition stopped: another source took over the transport."));
    });
    refreshResults();
    refreshTracks();
}

void InstrumentBrowserPanel::setQuery(const QString& text) { search_->setText(text); }
void InstrumentBrowserPanel::setFamily(int family) { family_->setCurrentIndex(std::max(0, family_->findData(family))); }
int InstrumentBrowserPanel::resultCount() const { return results_->count(); }
QString InstrumentBrowserPanel::statusText() const { return status_->text(); }

int InstrumentBrowserPanel::selectedProgram() const {
    auto* it = results_->currentItem();
    return it ? it->data(Qt::UserRole).toInt() : -1;
}

bool InstrumentBrowserPanel::selectProgram(int program) {
    for (int i = 0; i < results_->count(); ++i)
        if (results_->item(i)->data(Qt::UserRole).toInt() == program) {
            results_->setCurrentRow(i);
            return true;
        }
    return false;
}

void InstrumentBrowserPanel::refreshResults() {
    const int keep = selectedProgram();
    results_->clear();
    for (const auto& g : exporter::searchGmPrograms(search_->text().toStdString(), family_->currentData().toInt())) {
        auto* it = new QListWidgetItem(tr("%1  %2  (%3)").arg(g.program + 1).arg(QString::fromStdString(g.name), QString::fromStdString(g.familyName)), results_);
        it->setData(Qt::UserRole, g.program);
    }
    if (!selectProgram(keep) && results_->count()) results_->setCurrentRow(0);
    preview_->setEnabled(results_->count() > 0);
    status_->setText(results_->count() ? tr("%n matching instrument(s).", nullptr, results_->count()) : tr("No General MIDI instrument matches."));
}

void InstrumentBrowserPanel::refreshTracks() {
    const StableId keep = track_->currentIndex() >= 0 ? track_->currentData().toULongLong() : 0;
    QSignalBlocker block(track_);
    track_->clear();
    int sel = 0;
    const auto& tracks = doc_->comp().tracks;
    for (std::size_t i = 0; i < tracks.size(); ++i) {
        const auto& t = tracks[i];
        QString label = QString::fromStdString(t.name.empty() ? std::string("Track ") + std::to_string(i + 1) : t.name);
        track_->addItem(tr("%1 (program %2: %3)").arg(label).arg(t.program + 1).arg(QString::fromStdString(exporter::gmProgramName(t.program))),
                        QVariant::fromValue<qulonglong>(t.id));
        if (t.id == keep) sel = int(i);
    }
    if (track_->count()) track_->setCurrentIndex(sel);
    apply_->setEnabled(track_->count() > 0);
}

const Track* InstrumentBrowserPanel::selectedTrack() const {
    if (track_->currentIndex() < 0) return nullptr;
    const StableId id = track_->currentData().toULongLong();
    for (const auto& t : doc_->comp().tracks)
        if (t.id == id) return &t;
    return nullptr;
}

bool InstrumentBrowserPanel::previewPitch(int pitch) {
    const int program = selectedProgram();
    if (program < 0) { status_->setText(tr("Select an instrument to audition.")); return false; }
    exporter::PitchPreviewRequest r;
    r.program = program;
    r.pitch = pitch < 0 ? pitch_->value() : pitch;
    const Track* t = selectedTrack();
    r.channel = t && t->channel != kPercussionChannel ? t->channel : 0;  // melodic programs never on the drum channel
    auto c = exporter::makePitchPreview(r);
    if (!c) { status_->setText(QString::fromStdString(c.error().message)); return false; }
    const exporter::SynthBackend* backend = backend_ ? backend_() : nullptr;
    const QString key = QString("browser:program:%1/pitch:%2/channel:%3/backend:%4")
                            .arg(r.program).arg(r.pitch).arg(r.channel).arg(backend ? QString::fromStdString(backend->name()) : QString("oscillator"));
    transport_->stop();  // a repeated audition restarts; the previous one is silenced first
    auto st = transport_->claimAndLoad(transport::TransportOwner::InstrumentPreview, tr("instrument browser"), key, c.value(), {}, backend);
    if (!st) { status_->setText(QString::fromStdString(st.error().message)); return false; }
    ++previews_;
    auto play = transport_->play();
    status_->setText(play ? tr("Auditioning %1 at %2.").arg(QString::fromStdString(exporter::gmProgramName(program)), QString::fromStdString(exporter::keyName(r.pitch, 4)))
                          : tr("Audition rendered; playback unavailable: %1").arg(QString::fromStdString(play.error().message)));
    return true;
}

void InstrumentBrowserPanel::stopPreview() {
    if (transport_->isOwner(transport::TransportOwner::InstrumentPreview)) transport_->stop();
}

bool InstrumentBrowserPanel::applyToTrack(QString* error) {
    const Track* t = selectedTrack();
    const int program = selectedProgram();
    auto fail = [&](const QString& m) { if (error) *error = m; return false; };
    if (!t) return fail(tr("No track selected."));
    if (program < 0) return fail(tr("Select an instrument first."));
    if (program == t->program && !hasOnlyPreviewSound(doc_->comp(), *t)) return true;
    const StableId id = t->id;
    // Workspace seam (MG-327): today the edit is one StudioDocument undo step; the workspace bridge will commit it
    // as one revision through the same mutation.
    const bool ok = doc_->apply(tr("Set instrument: %1").arg(QString::fromStdString(exporter::gmProgramName(program))),
                                [id, program](Composition& c) { return exporter::setTrackInstrument(c, id, program); }, error);
    if (ok) status_->setText(tr("Track instrument set to %1 %2 (one undo step).").arg(program + 1).arg(QString::fromStdString(exporter::gmProgramName(program))));
    return ok;
}

}  // namespace mg::gui
