// MG-492 transcript controls. See transcript_controls.h.
#include "transcript_controls.h"

#include <QCheckBox>
#include <QDialogButtonBox>
#include <QDir>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QSpinBox>
#include <QTableWidget>
#include <QVBoxLayout>

#include "midigenesis/ai/api_verb_route.h"

namespace mg::gui {

namespace {
QString qs(const std::string& s) { return QString::fromStdString(s); }
QString utc(mg::ws::UtcTime t) { return qs(mg::ws::formatUtc(t)); }

void describe(QWidget* w, const QString& accessibleName, const QString& description) {
    w->setAccessibleName(accessibleName);
    w->setAccessibleDescription(description);
}

// Of the Claude API's folder: the title and the stored answers, which "Delete all records" does delete (MG-4776, MG-5231).
bool goesWithTheRecords(const std::filesystem::path& file) {
    const auto name = file.filename().native();
    const auto starts = [&](const std::filesystem::path& s) { return name.compare(0, s.native().size(), s.native()) == 0; };
    return name == std::filesystem::path("song.json").native() ||
           (file.parent_path().filename() == "replies" && (starts("api-call-") || starts(".write-check")));
}

// true: a file is there, or it can't be told.
bool holdsFile(const std::filesystem::path& folder, bool leaveOutDeleted = false) {
    std::error_code ec;
    if (!std::filesystem::exists(folder, ec)) return bool(ec);
    std::filesystem::recursive_directory_iterator it(folder, ec), end;
    for (; !ec && it != end; it.increment(ec)) {
        const bool isFile = it->is_regular_file(ec);
        if (ec || (isFile && !(leaveOutDeleted && goesWithTheRecords(it->path())))) return true;
    }
    return bool(ec);
}

QString shownPath(const std::filesystem::path& p) { return QDir::toNativeSeparators(QString::fromStdWString(p.wstring())); }
}  // namespace

RecordsOutside recordsOutsideSong(const std::filesystem::path& apiFolder, const std::filesystem::path& cliFolder, const std::string& songId) {
    RecordsOutside out;
    if (songId.empty()) return out;
    const auto api = apiFolder / "projects" / mg::ai::apiroute::projectKey(songId), cli = cliFolder / "projects" / songId;
    if (holdsFile(api, true)) out.apiFolder = shownPath(api);
    if (holdsFile(cli)) {
        out.cliFolder = shownPath(cli);
        out.cliAnswers = holdsFile(cli / "provider" / "claude-cli" / "replies");
    }
    return out;
}

TranscriptControlsDialog::TranscriptControlsDialog(mg::ws::TranscriptPort& port, QWidget* parent) : QDialog(parent), port_(port) {
    setObjectName(QStringLiteral("transcriptControlsDialog"));
    setWindowTitle(tr("Transcripts"));
    setAccessibleName(tr("Transcript controls"));
    confirm_ = [this](const QString& q) {
        return QMessageBox::question(this, tr("Delete transcripts"), q, QMessageBox::Yes | QMessageBox::No, QMessageBox::No) ==
               QMessageBox::Yes;
    };

    auto* layout = new QVBoxLayout(this);
    info_ = new QLabel(this);
    info_->setWordWrap(true);
    info_->setTextFormat(Qt::PlainText);
    info_->setText(infoText());
    info_->setObjectName(QStringLiteral("transcriptInfoLabel"));
    describe(info_, tr("About transcripts"), tr("What is kept, how it is encrypted and what deletion keeps"));
    layout->addWidget(info_);

    auto* form = new QFormLayout();
    keep_ = new QCheckBox(tr("&Keep encrypted transcripts"), this);
    keep_->setObjectName(QStringLiteral("transcriptKeepCheck"));
    describe(keep_, tr("Keep encrypted transcripts"),
         tr("Off by default. When on, the redacted text of each AI exchange is encrypted for your Windows account and kept"));
    form->addRow(keep_);
    retention_ = new QSpinBox(this);
    retention_->setRange(1, 365);
    retention_->setValue(30);
    retention_->setSuffix(tr(" days"));
    retention_->setObjectName(QStringLiteral("transcriptRetentionSpin"));
    describe(retention_, tr("Retention in days"), tr("How long new transcripts are kept, 1 to 365 days"));
    auto* retentionLabel = new QLabel(tr("&Retention:"), this);
    retentionLabel->setBuddy(retention_);
    form->addRow(retentionLabel, retention_);
    apply_ = new QPushButton(tr("A&pply"), this);
    apply_->setObjectName(QStringLiteral("transcriptApplyButton"));
    describe(apply_, tr("Apply transcript settings"), tr("Stores the keep setting and the retention in the project"));
    form->addRow(apply_);
    layout->addLayout(form);

    table_ = new QTableWidget(0, 5, this);
    table_->setHorizontalHeaderLabels({tr("Number"), tr("Exchange"), tr("Saved (UTC)"), tr("Expires (UTC)"), tr("Encrypted size")});
    table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table_->setSelectionBehavior(QAbstractItemView::SelectRows);
    table_->setSelectionMode(QAbstractItemView::SingleSelection);
    table_->horizontalHeader()->setStretchLastSection(true);
    table_->verticalHeader()->setVisible(false);
    table_->setTabKeyNavigation(false);
    table_->setObjectName(QStringLiteral("transcriptTable"));
    describe(table_, tr("Stored transcripts"), tr("Metadata only: the text is never shown here"));
    layout->addWidget(table_);
    empty_ = new QLabel(this);  // MG-4207: why the list is empty
    empty_->setObjectName("transcriptEmptyLabel");
    empty_->setAccessibleName(tr("Why the transcript list is empty"));
    empty_->setWordWrap(true);
    layout->addWidget(empty_);

    records_ = new QLabel(this);  // MG-4207: the record without text is told, also when transcripts are off
    records_->setObjectName(QStringLiteral("transcriptRecordsLabel"));
    records_->setAccessibleName(tr("Records of AI exchanges without text"));
    records_->setWordWrap(true);
    layout->addWidget(records_);
    outside_ = new QLabel(this);  // MG-5040: what "Delete all records" leaves
    outside_->setObjectName(QStringLiteral("transcriptOutsideLabel"));
    outside_->setAccessibleName(tr("Records outside the song"));
    outside_->setWordWrap(true);
    outside_->setTextFormat(Qt::PlainText);
    outside_->setTextInteractionFlags(Qt::TextSelectableByMouse | Qt::TextSelectableByKeyboard);
    layout->addWidget(outside_);

    auto* buttons = new QHBoxLayout();
    deleteOne_ = new QPushButton(tr("&Delete selected"), this);
    deleteOne_->setObjectName(QStringLiteral("transcriptDeleteButton"));
    describe(deleteOne_, tr("Delete selected transcript"), tr("Asks first; keeps music, history, candidates and audit"));
    deleteAll_ = new QPushButton(tr("Delete &all"), this);
    deleteAll_->setObjectName(QStringLiteral("transcriptDeleteAllButton"));
    describe(deleteAll_, tr("Delete all transcripts"), tr("Asks first; keeps music, history, candidates and audit"));
    purge_ = new QPushButton(tr("Delete &expired"), this);
    purge_->setObjectName(QStringLiteral("transcriptPurgeButton"));
    describe(purge_, tr("Delete expired transcripts"), tr("Asks first; removes transcripts past their expiry"));
    buttons->addWidget(deleteOne_);
    buttons->addWidget(deleteAll_);
    buttons->addWidget(purge_);
    deleteRecords_ = new QPushButton(tr("Delete all re&cords..."), this);
    deleteRecords_->setObjectName(QStringLiteral("transcriptDeleteRecordsButton"));
    describe(deleteRecords_, tr("Delete all records of AI exchanges"),
             tr("Asks first; removes every record and every transcript in the song; keeps music, history, candidates and what was spent"));
    buttons->addWidget(deleteRecords_);
    buttons->addStretch(1);
    layout->addLayout(buttons);

    status_ = new QLabel(this);
    status_->setWordWrap(true);
    status_->setObjectName(QStringLiteral("transcriptStatusLabel"));
    describe(status_, tr("Transcript status"), tr("Result of the last change"));
    layout->addWidget(status_);

    auto* close = new QDialogButtonBox(QDialogButtonBox::Close, this);
    close->setObjectName(QStringLiteral("transcriptCloseButtons"));
    layout->addWidget(close);

    connect(apply_, &QPushButton::clicked, this, &TranscriptControlsDialog::applySettings);
    connect(deleteOne_, &QPushButton::clicked, this, &TranscriptControlsDialog::deleteSelected);
    connect(deleteAll_, &QPushButton::clicked, this, &TranscriptControlsDialog::deleteAll);
    connect(purge_, &QPushButton::clicked, this, &TranscriptControlsDialog::deleteExpired);
    connect(deleteRecords_, &QPushButton::clicked, this, &TranscriptControlsDialog::deleteRecords);
    connect(close, &QDialogButtonBox::rejected, this, &QDialog::reject);
    connect(table_, &QTableWidget::itemSelectionChanged, this, &TranscriptControlsDialog::updateEnabled);

    setTabOrder(keep_, retention_);
    setTabOrder(retention_, apply_);
    setTabOrder(apply_, table_);
    setTabOrder(table_, deleteOne_);
    setTabOrder(deleteOne_, deleteAll_);
    setTabOrder(deleteAll_, purge_);
    setTabOrder(purge_, deleteRecords_);
    refresh();
}

QString TranscriptControlsDialog::infoText() const {
    return tr("Transcripts are off unless you switch them on. When on, the redacted text of each AI exchange is encrypted for "
              "your Windows account before it is saved. Normally only you, on this computer, "
              "can open them (a roaming Windows profile may open them on other computers of your network); they do not move "
              "with the project to another account or computer. Project exports never include transcripts or their settings, "
              "and a portable archive leaves out the records without text as well, but copies in backups or exports made earlier "
              "can remain. Deleting transcripts never changes the music, its versions and history, candidates, or the short "
              "audit record of each exchange.\n\n"
              "Some AI text is kept as readable text, also when transcripts are off: in your application data folder, the answers of "
              "Claude Code, of Claude in the tab AI verbs and of Claude in Generate > Compose; and in the song, the chart an AI wrote, "
              "song plans, also refused ones, the notes of refused answers, and the findings and summaries of the composer roles. Your "
              "own briefs and requests are kept in the song too. The buttons of this window do not reach these.");
}

QString TranscriptControlsDialog::statusText() const { return status_->text(); }
int TranscriptControlsDialog::rowCount() const { return table_->rowCount(); }

void TranscriptControlsDialog::setStatus(const QString& text) {
    status_->setText(text);
    status_->setAccessibleDescription(text);
}

void TranscriptControlsDialog::setReadOnly(bool readOnly, const QString& reason) {
    readOnly_ = readOnly;
    if (readOnly) setStatus(tr("Read-only: %1").arg(reason));
    updateEnabled();
}

void TranscriptControlsDialog::updateEnabled() {
    const bool rows = table_->rowCount() > 0;
    keep_->setEnabled(!readOnly_);
    retention_->setEnabled(!readOnly_);
    apply_->setEnabled(!readOnly_);
    deleteOne_->setEnabled(!readOnly_ && rows && table_->currentRow() >= 0 && !table_->selectedItems().isEmpty());
    deleteAll_->setEnabled(!readOnly_ && rows);
    purge_->setEnabled(!readOnly_ && rows);
    deleteRecords_->setEnabled(!readOnly_ && recordCount_ > 0);
}

void TranscriptControlsDialog::refresh() {
    auto s = port_.settings();
    if (s.ok()) {
        keep_->setChecked(s->enabled);
        if (s->retentionDays >= 1) retention_->setValue(s->retentionDays);
    } else {
        setStatus(tr("Could not read the transcript settings (%1).").arg(qs(s.error().code)));
    }
    table_->setRowCount(0);
    auto list = port_.list();
    if (!list.ok()) {
        setStatus(tr("Could not list transcripts (%1).").arg(qs(list.error().code)));
    } else {
        for (const auto& i : list.value()) {
            const int row = table_->rowCount();
            table_->insertRow(row);
            const QStringList cells{QString::number(i.seq), QString::number(i.auditSeq), utc(i.createdAt), utc(i.expiresAt),
                                    tr("%1 bytes").arg(i.cipherBytes)};
            for (int c = 0; c < cells.size(); ++c) table_->setItem(row, c, new QTableWidgetItem(cells[c]));
            table_->item(row, 0)->setData(Qt::UserRole, QVariant::fromValue<qlonglong>(i.seq));
        }
        table_->setAccessibleDescription(list.value().empty() ? tr("No transcripts are stored")
                                                              : tr("%1 transcripts stored; metadata only").arg(list.value().size()));
    }
    auto records = port_.exchangeRecords();
    recordCount_ = records.ok() ? records.value() : 0;
    records_->setText(records.ok() ? recordsText() : tr("Could not count the records of AI exchanges (%1).").arg(qs(records.error().code)));
    const RecordsOutside o = outsideOf_ ? outsideOf_() : RecordsOutside{};
    QStringList stay;
    if (o.any()) stay << tr("Records outside the song stay on this computer. \"Delete all records\" does not delete them.");
    if (!o.apiFolder.isEmpty())
        stay << tr("Claude API: ") + o.apiFolder
             << tr("What stays there is your consent and one record per request: time, model, cost, the place in the song and "
                   "fingerprints, none of the words. The cost limit and the check for requests with no known end need it.");
    if (!o.cliFolder.isEmpty())
        stay << tr("Claude Code: ") + o.cliFolder
             << tr("It holds one record per request.") +
                    (o.cliAnswers ? tr(" Claude's answers are in its folder provider/claude-cli/replies as plain text. You can delete "
                                       "that folder yourself; the song does not change.")
                                  : QString());
    outside_->setText(stay.join(QLatin1Char('\n')));
    outside_->setVisible(o.any());
    empty_->setText(emptyReasonText());
    empty_->setVisible(!empty_->text().isEmpty());
    updateEnabled();
}

void TranscriptControlsDialog::setRecordsOutside(std::function<RecordsOutside()> look) {
    outsideOf_ = std::move(look);
    refresh();
}

void TranscriptControlsDialog::setEncryptionAvailable(bool available) {
    canEncrypt_ = available;
    refresh();
}

QString TranscriptControlsDialog::emptyReasonText() const {
    if (table_->rowCount() > 0) return {};
    if (!keep_->isChecked())
        return tr("No transcripts: transcripts are off for this song. Switch on Keep encrypted transcripts to keep new AI exchanges.");
    if (!canEncrypt_) return tr("No transcripts: this computer cannot encrypt transcripts, so none are kept.");
    return tr("No transcripts kept yet: none since they were switched on, or kept ones expired or were deleted.");
}

QString TranscriptControlsDialog::recordsText() const {
    return tr("A short record without text is kept of each AI exchange, also when transcripts are off: time, model, token counts "
              "and fingerprints, none of the words. This song holds %1 of them.")
        .arg(qulonglong(recordCount_));
}

void TranscriptControlsDialog::applySettings() {
    if (readOnly_) return;
    const bool on = keep_->isChecked();
    const int days = retention_->value();
    auto r = port_.configure(on, days);
    if (!r.ok()) {
        setStatus(tr("The settings were not changed (%1).").arg(qs(r.error().code)));
        return;
    }
    setStatus(on ? tr("Transcripts are kept for %1 days from now on.").arg(days)
                 : tr("Transcripts are off. Existing transcripts stay until you delete them or they expire."));
    refresh();
}

void TranscriptControlsDialog::deleteSelected() {
    if (readOnly_) return;
    const int row = table_->currentRow();
    if (row < 0 || !table_->item(row, 0)) return;
    const qlonglong seq = table_->item(row, 0)->data(Qt::UserRole).toLongLong();
    if (!confirm_(tr("Delete transcript %1? The music, its history, candidates and the audit record are kept.").arg(seq))) {
        setStatus(tr("Nothing was deleted."));
        return;
    }
    auto r = port_.remove(seq);
    setStatus(r.ok() ? tr("Transcript %1 was deleted.").arg(seq) : tr("Nothing was deleted (%1).").arg(qs(r.error().code)));
    refresh();
}

void TranscriptControlsDialog::deleteAll() {
    if (readOnly_ || table_->rowCount() == 0) return;
    // gate 12 list, A31 (decision 476): the words approved for the Provider studio's same question
    if (!confirm_(tr("Delete all %1 stored transcripts? MidiGenesis can't bring them back. The music, its history, candidates and the "
                     "audit records are kept.")
                      .arg(table_->rowCount()))) {
        setStatus(tr("Nothing was deleted."));
        return;
    }
    auto r = port_.removeAll();
    setStatus(r.ok() ? tr("%1 transcripts were deleted.").arg(r.value()) : tr("Nothing was deleted (%1).").arg(qs(r.error().code)));
    refresh();
}

void TranscriptControlsDialog::deleteRecords() {
    if (readOnly_ || recordCount_ == 0) return;
    const int transcripts = table_->rowCount();
    const bool stay = outsideOf_ && outsideOf_().any();  // MG-5040
    if (!confirm_(tr("Delete all %1 records of AI exchanges and all %2 transcripts? The music, its history, candidates and what was "
                     "spent are kept. The song then no longer tells which AI exchange an accepted score came from. The stored answers of the "
                     "Claude API for this song are deleted too, also those you didn't use.")
                      .arg(qulonglong(recordCount_))
                      .arg(transcripts) +
                  (stay ? tr(" The records outside the song stay; this window names their folders.") : QString()))) {
        setStatus(tr("Nothing was deleted."));
        return;
    }
    auto r = port_.removeRecords();
    if (r.ok() && recordsDeleted_) recordsDeleted_();
    setStatus(r.ok() ? tr("%1 records and %2 transcripts were deleted.").arg(r.value()).arg(transcripts) +
                                (stay ? tr(" The records outside the song are still there.") : QString())
                     : tr("Nothing was deleted (%1).").arg(qs(r.error().code)));
    refresh();
}

void TranscriptControlsDialog::deleteExpired() {
    if (readOnly_ || table_->rowCount() == 0) return;
    if (!confirm_(tr("Delete every transcript past its expiry date?"))) {
        setStatus(tr("Nothing was deleted."));
        return;
    }
    auto r = port_.purgeExpired(clock_ ? clock_() : mg::ws::utcNow());
    setStatus(r.ok() ? tr("%1 expired transcripts were deleted.").arg(r.value()) : tr("Nothing was deleted (%1).").arg(qs(r.error().code)));
    refresh();
}

}  // namespace mg::gui
