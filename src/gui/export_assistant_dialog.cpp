#include "export_assistant_dialog.h"

#include <QDebug>

#include "midigenesis/core/private_marks.h"
#include "midigenesis/shell/recovery.h"

#include <QAccessible>
#include <QCheckBox>
#include <QDialogButtonBox>
#include <QDir>
#include <QFileDialog>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>
#include <QSettings>
#include <QVBoxLayout>
#include <memory>

#include "midigenesis/export/package.h"
#include "midigenesis/export/production_midi.h"

namespace mg::gui {

namespace {
std::unique_ptr<QSettings> openSettings(const QString& path) {
    return std::unique_ptr<QSettings>(path.isEmpty() ? new QSettings() : new QSettings(path, QSettings::IniFormat));
}
}  // namespace

ExportAssistantDialog::ExportAssistantDialog(StudioDocument* doc, BackendFn backend, SettingsPathFn settingsPath, QWidget* parent)
    : QDialog(parent), doc_(doc), backend_(std::move(backend)), settingsPath_(std::move(settingsPath)) {
    setObjectName("exportAssistantDialog");
    setWindowTitle(tr("Guided export"));
    setAccessibleName(tr("Guided export"));
    auto* root = new QVBoxLayout(this);
    auto* intro = new QLabel(tr("Choose what to export and where. Every file is listed before anything is written; existing "
                                "files are only replaced after you confirm."), this);
    intro->setWordWrap(true);
    root->addWidget(intro);
    auto box = [this, root](const QString& text, const char* name, bool on) {
        auto* b = new QCheckBox(text, this);
        b->setObjectName(name);
        b->setChecked(on);
        root->addWidget(b);
        connect(b, &QCheckBox::toggled, this, &ExportAssistantDialog::refreshPlan);
        return b;
    };
    songMidi_ = box(tr("Full song &MIDI"), "exportSongMidi", true);
    trackMidi_ = box(tr("One MIDI file per &track"), "exportTrackMidi", true);
    stemMetadata_ = box(tr("Stem &metadata and DAW import checklist"), "exportStemMetadata", true);
    audioPreviews_ = box(tr("Audio &previews (song and each track, WAV)"), "exportAudioPreviews", false);
    noProgramChanges_ = box(tr("N&o program changes (the sounds are chosen in the DAW)"), "exportNoProgramChanges", false);
    excludeMuted_ = box(tr("&Leave out muted tracks"), "exportExcludeMuted", false);
    sectionClips_ = box(tr("One folder of clips per &section"), "exportSectionClips", false);
    auto* form = new QFormLayout;
    auto* folderRow = new QHBoxLayout;
    folder_ = new QLineEdit(this);
    folder_->setObjectName("exportFolder");
    folder_->setAccessibleName(tr("Destination folder"));
    browse_ = new QPushButton(tr("&Browse..."), this);
    browse_->setObjectName("exportBrowse");
    browse_->setAccessibleName(tr("Choose the destination folder"));
    folderRow->addWidget(folder_, 1);
    folderRow->addWidget(browse_);
    auto* folderLabel = new QLabel(tr("&Folder:"), this);
    folderLabel->setBuddy(folder_);
    form->addRow(folderLabel, folderRow);
    name_ = new QLineEdit(this);
    name_->setObjectName("exportName");
    name_->setAccessibleName(tr("Export name"));
    auto* nameLabel = new QLabel(tr("&Name:"), this);
    nameLabel->setBuddy(name_);
    form->addRow(nameLabel, name_);
    root->addLayout(form);
    plan_ = new QListWidget(this);
    plan_->setObjectName("exportPlan");
    plan_->setAccessibleName(tr("Files to be written"));
    root->addWidget(plan_, 1);
    // MG-1530 (CAP-0175 AC-3): per track, what is filled with defaults and which controllers are left out, as two lines.
    lossPreview_ = new QListWidget(this);
    lossPreview_->setObjectName("exportLossPreview");
    lossPreview_->setAccessibleName(tr("Export loss preview"));
    root->addWidget(lossPreview_);
    status_ = new QLabel(this);
    status_->setObjectName("exportStatus");
    status_->setAccessibleDescription(tr("Export status"));
    status_->setFocusPolicy(Qt::NoFocus);
    status_->setWordWrap(true);
    root->addWidget(status_);
    auto* buttons = new QDialogButtonBox(this);
    run_ = buttons->addButton(tr("&Export"), QDialogButtonBox::AcceptRole);  // specific commit label (S607)
    run_->setObjectName("exportRun");
    buttons->addButton(QDialogButtonBox::Close);
    root->addWidget(buttons);

    connect(folder_, &QLineEdit::textChanged, this, &ExportAssistantDialog::refreshPlan);
    connect(name_, &QLineEdit::textEdited, this, [this] { nameEdited_ = true; });
    connect(name_, &QLineEdit::textChanged, this, &ExportAssistantDialog::refreshPlan);
    connect(browse_, &QPushButton::clicked, this, [this] {
        const QString dir = QFileDialog::getExistingDirectory(this, tr("Export into"), folder_->text());
        if (!dir.isEmpty()) folder_->setText(QDir::toNativeSeparators(dir));
    });
    connect(run_, &QPushButton::clicked, this, [this] { run(); });
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::close);
}

void ExportAssistantDialog::setFolder(const QString& folder) { folder_->setText(QDir::toNativeSeparators(folder)); }

void ExportAssistantDialog::prepare() {
    auto s = openSettings(settingsPath_ ? settingsPath_() : QString());
    if (folder_->text().isEmpty()) folder_->setText(s->value("export/assistant/folder").toString());
    const QSignalBlocker b1(songMidi_), b2(trackMidi_), b3(stemMetadata_), b4(audioPreviews_), b5(noProgramChanges_), b6(excludeMuted_), b7(sectionClips_);
    songMidi_->setChecked(s->value("export/assistant/songMidi", true).toBool());
    trackMidi_->setChecked(s->value("export/assistant/trackMidi", true).toBool());
    stemMetadata_->setChecked(s->value("export/assistant/stemMetadata", true).toBool());
    audioPreviews_->setChecked(s->value("export/assistant/audioPreviews", false).toBool());
    noProgramChanges_->setChecked(s->value("export/assistant/noProgramChanges", false).toBool());
    excludeMuted_->setChecked(s->value("export/assistant/excludeMuted", false).toBool());
    sectionClips_->setChecked(s->value("export/assistant/sectionClips", false).toBool());
    if (!nameEdited_) {
        const std::string title = doc_->comp().title;
        name_->setText(QString::fromStdString(exporter::safeFileName(title.empty() ? std::string("Untitled") : title)));
    }
    refreshPlan();
}

exporter::AssistantChoice ExportAssistantDialog::choice() const {
    exporter::AssistantChoice c;
    c.songMidi = songMidi_->isChecked();
    c.trackMidi = trackMidi_->isChecked();
    c.stemMetadata = stemMetadata_->isChecked();
    c.audioPreviews = audioPreviews_->isChecked();
    c.programChanges = !noProgramChanges_->isChecked();
    c.excludeMuted = excludeMuted_->isChecked();
    c.sectionClips = sectionClips_->isChecked() && sectionClips_->isEnabledTo(this);  // greyed out: the song has no sections
    c.name = name_->text().trimmed().toStdString();
    return c;
}

QString ExportAssistantDialog::planText() const {
    QStringList lines;
    for (int i = 0; i < plan_->count(); ++i) lines << plan_->item(i)->text();
    for (int i = 0; i < lossPreview_->count(); ++i) lines << lossPreview_->item(i)->text();  // MG-1530
    return status_->text() + "\n" + lines.join('\n');
}

void ExportAssistantDialog::refreshPlan() {
    plan_->clear();
    lossPreview_->clear();
    {
        exporter::LossPreviewOptions lo;
        lo.programChanges = !noProgramChanges_->isChecked();
        lo.excludeMuted = excludeMuted_->isChecked();
        for (const auto& line : exporter::trackLossPreviewLines(exporter::trackLossPreview(doc_->comp(), lo)))
            lossPreview_->addItem(QString::fromStdString(line));
    }
    shown_.reset();
    auto setStatus = [this](const QString& text) {
        if (status_->text() == text) return;
        status_->setText(text);
        if (QAccessible::isActive()) {  // announced without moving focus
            QAccessibleEvent ev(status_, QAccessible::NameChanged);
            QAccessible::updateAccessibility(&ev);
        }
    };
    const bool sections = !exporter::sectionClips(doc_->comp()).empty();  // MG-3555
    sectionClips_->setEnabled(sections);
    sectionClips_->setToolTip(sections ? QString() : tr("The song has no sections."));
    const exporter::AssistantChoice c = choice();
    if (!c.songMidi && !c.trackMidi && !c.stemMetadata && !c.audioPreviews && !c.sectionClips) {
        setStatus(tr("Nothing is selected to export."));
        run_->setEnabled(false);
        return;
    }
    if (folder_->text().trimmed().isEmpty()) {
        setStatus(tr("Choose a destination folder."));
        run_->setEnabled(false);
        return;
    }
    // MG-3701: planned with the instrument source of the run, so SoundFont records are listed and the shown plan matches.
    auto plan = exporter::planAssistantExport(doc_->comp(), QDir::fromNativeSeparators(folder_->text().trimmed()).toStdString(), c,
                                              backend_ ? backend_() : nullptr);
    if (!plan) {
        setStatus(recoveryStatus(plan.error().code, plan.error().message, QDir::fromNativeSeparators(folder_->text().trimmed())));
        run_->setEnabled(false);
        return;
    }
    for (const auto& f : plan.value().files) {
        QString line = QString::fromStdString(f.relative);
        if (f.exists) line += tr(" (exists: will be replaced)");
        plan_->addItem(line);
    }
    shown_ = plan.value();
    const auto existing = plan.value().existing();
    setStatus(tr("%1 files will be written to %2%3")
                  .arg(plan.value().files.size())
                  .arg(QDir::toNativeSeparators(QString::fromStdString(plan.value().directory)))
                  .arg(existing.empty() ? QString() : tr("; %1 existing files will be replaced after you confirm").arg(existing.size())));
    run_->setEnabled(true);
}

bool ExportAssistantDialog::askReplace(const std::vector<std::string>& existing) {
    if (confirm_) return confirm_(existing);
    QStringList names;
    for (const auto& e : existing) names << QString::fromStdString(e);
    QMessageBox box(QMessageBox::Warning, tr("Replace existing files?"),
                    tr("Do you want to replace these %1 files in %2?").arg(existing.size()).arg(name_->text()), QMessageBox::NoButton, this);
    box.setInformativeText(tr("Other files in the folder are not changed."));
    box.setDetailedText(names.join('\n'));
    auto* replace = box.addButton(tr("&Replace files"), QMessageBox::DestructiveRole);
    auto* cancel = box.addButton(QMessageBox::Cancel);
    box.setDefaultButton(cancel);  // risky action: the safe choice is the default (S606)
    box.exec();
    return box.clickedButton() == replace;
}

// MG-1077: the recovery catalogue's cause and action (folder or file names only); the code and full message go to
// the status tooltip, its accessible description and the log.
QString ExportAssistantDialog::recoveryStatus(const std::string& code, const std::string& message, const QString& folder) {
    mg::shell::RecoveryFacts facts;
    if (code == "production.no_parent" || code == "bundle.no_parent") facts.name = folder.toStdString();
    const QString text = QString::fromStdString(mg::shell::recoveryText(mg::shell::recoveryMessage(code, facts)));
    const QString detail = QStringLiteral("%1 (%2: %3)").arg(text, QString::fromStdString(code), QString::fromStdString(message));
    status_->setToolTip(detail);
    status_->setAccessibleDescription(detail);
    qInfo().noquote() << "Export assistant:" << detail;
    return text;
}

Result<exporter::AssistantResult> ExportAssistantDialog::run() {
    const QString folder = QDir::fromNativeSeparators(folder_->text().trimmed());
    if (counted_) counted_();  // MG-1077: one attempt per run, never retried
    exporter::AssistantChoice ch = choice();
    if (failAfterFile_) ch.failAfterFile = failAfterFile_();
    auto r = exporter::runAssistantExport(doc_->comp(), folder.toStdString(), ch,
                                          [this](const std::vector<std::string>& existing) { return askReplace(existing); },
                                          backend_ ? backend_() : nullptr, shown_ ? &*shown_ : nullptr);
    if (!r) {
        if (r.error().code == "export.target_changed") refreshPlan();  // MG-1529: the person looks at the new list first
        status_->setText(recoveryStatus(r.error().code, r.error().message, folder));
        return r;
    }
    if (r.value().cancelled) {
        status_->setText(recoveryStatus("bundle.cancelled", "the person kept the existing files", folder));
        return r;
    }
    auto s = openSettings(settingsPath_ ? settingsPath_() : QString());
    s->setValue("export/assistant/folder", folder_->text().trimmed());
    s->setValue("export/assistant/songMidi", songMidi_->isChecked());
    s->setValue("export/assistant/trackMidi", trackMidi_->isChecked());
    s->setValue("export/assistant/stemMetadata", stemMetadata_->isChecked());
    s->setValue("export/assistant/audioPreviews", audioPreviews_->isChecked());
    s->setValue("export/assistant/noProgramChanges", noProgramChanges_->isChecked());
    s->setValue("export/assistant/excludeMuted", excludeMuted_->isChecked());
    s->setValue("export/assistant/sectionClips", sectionClips_->isChecked());
    refreshPlan();
    const QString shared = QString::fromStdString(r.value().sharedChannels);  // MG-3546 amendment 001; the tool tip has room for all of it
    status_->setToolTip(shared);
    status_->setText(tr("Exported %1 files to %2 (%3 replaced)%4")
                         .arg(r.value().written.size())
                         .arg(QDir::toNativeSeparators(QString::fromStdString(r.value().plan.directory)))
                         .arg(r.value().replaced.size())
                         .arg(r.value().audioError.empty() ? QString() : tr("; audio previews failed: %1").arg(QString::fromStdString(r.value().audioError))) +
                     (shared.isEmpty() ? QString() : QStringLiteral(". ") + shared));
    // MG-1533 (CAP-0178 AC-6): the register check's one line beside the success message.
    status_->setText(status_->text() + QLatin1Char('\n') + QString::fromStdString(exporter::registerCheck(doc_->comp()).line));
    // MG-4292: each muted part, in the files unless "Leave out muted tracks" was ticked (no command-line hint here).
    for (const auto& line : exporter::mutedPartLines(doc_->comp(), ch.excludeMuted, false))
        status_->setText(status_->text() + QLatin1Char('\n') + QString::fromStdString(line));
    // MG-1517: the export report of the song file, the lines `midigenesis midi-export` prints for the same song.
    QStringList report;
    for (const auto& line : exporter::midiExportReportText(r.value().songFile, r.value().midiReport)) report << QString::fromStdString(line);
    if (const std::string note = privateFileNote(doc_->presentPrivateMarks()); !note.empty()) report << QString::fromStdString(note);  // MG-4340
    if (!report.isEmpty()) status_->setText(status_->text() + QLatin1Char('\n') + report.join(QLatin1Char('\n')));
    return r;
}

}  // namespace mg::gui
