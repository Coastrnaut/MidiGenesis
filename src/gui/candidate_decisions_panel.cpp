// Candidate decisions panel (MG-507..MG-510).
#include "candidate_decisions_panel.h"

#include <set>
#include <utility>

#include <QCheckBox>
#include <QFormLayout>
#include <QGroupBox>
#include <QListWidget>
#include <QPointer>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QShortcut>
#include <QTreeWidget>
#include <QVBoxLayout>

#include "accessible_naming.h"
#include "changed_branch.h"
#include "compare_dock.h"
#include "promotion_notice.h"
#include "midigenesis/workspace/private_present.h"
#include "midigenesis/orchestration/candidate_branch.h"
#include "midigenesis/orchestration/candidate_export.h"
#include "midigenesis/orchestration/candidate_rejection.h"

namespace mg::gui {

namespace {
QString q(const std::string& s) { return QString::fromStdString(s); }
QString shortHash(const std::string& h) { return q(h.substr(0, 12)); }
QString providerText(const std::optional<ws::ProviderRef>& p) {
    if (!p) return QObject::tr("provider not recorded");
    return q(p->profile) + (p->model.empty() ? QString() : ", " + q(p->model));
}
}  // namespace

std::optional<orch::StoredCandidate> earlierSameNotes(ws::WorkspaceService& song, const orch::CandidateRecord& record, const std::string& recordHash) {
    auto listed = orch::listCandidates(song, record.task);
    if (!listed.ok()) return std::nullopt;
    auto keyOf = [&song](const ws::RevisionId& revision) -> std::optional<std::string> {
        auto snap = song.snapshotAt(revision.str());
        if (!snap.ok()) return std::nullopt;
        return orch::distinctKey(snap.value().envelope.score);
    };
    std::optional<std::string> own;
    for (const auto& other : listed.value()) {
        if (other.recordHash == recordHash) break;  // only candidates stored before this one
        if (other.record.baseRevision != record.baseRevision) continue;
        if (!own) {
            own = keyOf(record.candidateRevision);
            if (!own) return std::nullopt;
        }
        if (keyOf(other.record.candidateRevision) == own) return other;
    }
    return std::nullopt;
}

CandidateDecisionsPanel::CandidateDecisionsPanel(ws::WorkspaceService& song, QWidget* parent) : QWidget(parent), song_(&song) {
    setObjectName("candidateDecisionsPanel");
    setAccessibleName(tr("Candidate decisions"));
    auto* root = new QVBoxLayout(this);
    list_ = new QTreeWidget(this);
    list_->setObjectName("candidateDecisionsList");
    list_->setAccessibleName(tr("Saved assistant candidates, newest first"));
    list_->setHeaderLabels({tr("Candidate"), tr("Role"), tr("Source"), tr("Status"), tr("Content")});
    list_->setRootIsDecorated(false);
    list_->setAllColumnsShowFocus(true);
    root->addWidget(list_, 1);
    auto* form = new QFormLayout();
    name_ = new QLineEdit(this);
    name_->setObjectName("candidateDecisionsName");
    name_->setAccessibleName(tr("Name of the new alternative"));
    form->addRow(tr("Alternative &name"), name_);
    reason_ = new QLineEdit(this);
    reason_->setObjectName("candidateDecisionsReason");
    reason_->setAccessibleName(tr("Reason for rejecting or restoring (optional)"));
    form->addRow(tr("Rea&son"), reason_);
    root->addLayout(form);
    // MG-508: part of the candidate (tracks and bars).
    auto* part = new QGroupBox(tr("Accept part of the candidate"), this);
    auto* partForm = new QFormLayout(part);
    tracks_ = new QListWidget(part);
    tracks_->setObjectName("candidateDecisionsTracks");
    tracks_->setAccessibleName(tr("Tracks to take from the candidate (none checked means every track)"));
    tracks_->setMaximumHeight(110);
    partForm->addRow(tr("&Tracks"), tracks_);
    fromBar_ = new QSpinBox(part);
    fromBar_->setObjectName("candidateDecisionsFromBar");
    fromBar_->setAccessibleName(tr("First bar to take (0 means the whole song)"));
    fromBar_->setRange(0, 9999);
    partForm->addRow(tr("&From bar"), fromBar_);
    toBar_ = new QSpinBox(part);
    toBar_->setObjectName("candidateDecisionsToBar");
    toBar_->setAccessibleName(tr("Last bar to take (0 means the whole song)"));
    toBar_->setRange(0, 9999);
    partForm->addRow(tr("T&o bar"), toBar_);
    chords_ = new QCheckBox(tr("Also take &chord changes in these bars"), part);
    chords_->setObjectName("candidateDecisionsChords");
    chords_->setAccessibleName(tr("Also take chord changes in these bars"));
    partForm->addRow(chords_);
    sections_ = new QCheckBox(tr("Also take s&ection changes in these bars"), part);
    sections_->setObjectName("candidateDecisionsSections");
    sections_->setAccessibleName(tr("Also take section changes in these bars"));
    partForm->addRow(sections_);
    root->addWidget(part);
    // MG-510: export the selected candidate (new files only).
    auto* exp = new QGroupBox(tr("Export the selected candidate"), this);
    auto* expForm = new QFormLayout(exp);
    auto* formats = new QHBoxLayout();
    exportMidi_ = new QCheckBox(tr("&MIDI"), exp);
    exportMidi_->setObjectName("candidateDecisionsExportMidi");
    exportMidi_->setAccessibleName(tr("Export a Standard MIDI File"));
    exportMidi_->setChecked(true);
    exportWav_ = new QCheckBox(tr("&WAV preview"), exp);
    exportWav_->setObjectName("candidateDecisionsExportWav");
    exportWav_->setAccessibleName(tr("Export a WAV preview rendered by the built-in synthesizer"));
    exportBundle_ = new QCheckBox(tr("&Bundle"), exp);
    exportBundle_->setObjectName("candidateDecisionsExportBundle");
    exportBundle_->setAccessibleName(tr("Export one bundle with MIDI, WAV and a manifest"));
    for (auto* c : {exportMidi_, exportWav_, exportBundle_}) formats->addWidget(c);
    formats->addStretch(1);
    expForm->addRow(tr("Formats"), formats);
    exportFolder_ = new QLineEdit(exp);
    exportFolder_->setObjectName("candidateDecisionsExportFolder");
    exportFolder_->setAccessibleName(tr("Folder to export into (existing files are never overwritten)"));
    expForm->addRow(tr("Export &directory"), exportFolder_);
    exportName_ = new QLineEdit(exp);
    exportName_->setObjectName("candidateDecisionsExportName");
    exportName_->setAccessibleName(tr("Base name of the exported files (a free name is suggested)"));
    expForm->addRow(tr("Export f&ile name"), exportName_);
    root->addWidget(exp);
    auto* buttons = new QHBoxLayout();
    keep_ = new QPushButton(tr("Keep as alternative (Alt+K)"), this);
    keep_->setObjectName("candidateDecisionsKeep");
    keep_->setAccessibleName(tr("Keep the selected candidate as a named alternative; the song is not changed"));
    previewButton_ = new QPushButton(tr("Preview part (Alt+P)"), this);
    previewButton_->setObjectName("candidateDecisionsPreview");
    previewButton_->setAccessibleName(tr("Preview the exact result of taking the chosen tracks and bars; nothing is saved"));
    accept_ = new QPushButton(tr("Accept part (Alt+A)"), this);
    accept_->setObjectName("candidateDecisionsAccept");
    accept_->setAccessibleName(tr("Accept exactly the previewed part into the active branch"));
    reject_ = new QPushButton(tr("Reject (Alt+R)"), this);
    reject_->setObjectName("candidateDecisionsReject");
    reject_->setAccessibleName(tr("Reject the selected candidate; its music is kept and the rejection can be withdrawn"));
    restore_ = new QPushButton(tr("Restore (Alt+Z)"), this);
    restore_->setObjectName("candidateDecisionsRestore");
    restore_->setAccessibleName(tr("Withdraw the rejection of the selected candidate"));
    export_ = new QPushButton(tr("Export (Alt+X)"), this);
    export_->setObjectName("candidateDecisionsExport");
    export_->setAccessibleName(tr("Export the selected candidate into the folder; the song is not changed"));
    refresh_ = new QPushButton(tr("Refresh (Alt+U)"), this);
    refresh_->setObjectName("candidateDecisionsRefresh");
    refresh_->setAccessibleName(tr("Read the saved candidates again"));
    for (auto* b : {keep_, previewButton_, accept_, reject_, restore_, export_, refresh_}) buttons->addWidget(b);
    buttons->addStretch(1);
    root->addLayout(buttons);
    // MG-3359: parts of several candidates (the verse of one, the chorus of another) previewed and accepted together.
    auto* combine = new QHBoxLayout();
    addPart_ = new QPushButton(tr("Add part to combination"), this);
    addPart_->setObjectName("candidateDecisionsAddPart");
    addPart_->setAccessibleName(tr("Add the chosen tracks and bars of this candidate to the combination; nothing is saved"));
    previewCombined_ = new QPushButton(tr("Preview combined"), this);
    previewCombined_->setObjectName("candidateDecisionsPreviewCombined");
    previewCombined_->setAccessibleName(tr("Preview the result of all parts together; nothing is saved"));
    acceptCombined_ = new QPushButton(tr("Accept combined"), this);
    acceptCombined_->setObjectName("candidateDecisionsAcceptCombined");
    acceptCombined_->setAccessibleName(tr("Accept exactly the combined preview into the active branch"));
    clearParts_ = new QPushButton(tr("Clear combination"), this);
    clearParts_->setObjectName("candidateDecisionsClearParts");
    clearParts_->setAccessibleName(tr("Empty the combination; nothing is saved"));
    for (auto* b : {addPart_, previewCombined_, acceptCombined_, clearParts_}) combine->addWidget(b);
    combine->addStretch(1);
    root->addLayout(combine);
    detail_ = new QPlainTextEdit(this);
    detail_->setObjectName("candidateDecisionsDetail");
    detail_->setAccessibleName(tr("Details of the last decision"));
    detail_->setReadOnly(true);
    detail_->setTabChangesFocus(true);
    root->addWidget(detail_, 1);
    status_ = new QLabel(this);
    status_->setObjectName("candidateDecisionsStatus");
    status_->setAccessibleDescription(tr("Candidate decisions status"));
    status_->setWordWrap(true);
    root->addWidget(status_);

    // Explicit panel shortcuts (as in the approval inbox): they never clash with the main menu access keys.
    const std::pair<QPushButton*, QKeySequence> keys[] = {{keep_, QKeySequence(Qt::ALT | Qt::Key_K)},
                                                          {previewButton_, QKeySequence(Qt::ALT | Qt::Key_P)},
                                                          {accept_, QKeySequence(Qt::ALT | Qt::Key_A)},
                                                          {reject_, QKeySequence(Qt::ALT | Qt::Key_R)},
                                                          {restore_, QKeySequence(Qt::ALT | Qt::Key_Z)},
                                                          {export_, QKeySequence(Qt::ALT | Qt::Key_X)},
                                                          {refresh_, QKeySequence(Qt::ALT | Qt::Key_U)}};
    for (const auto& [b, k] : keys) {
        auto* sc = new QShortcut(k, this);
        sc->setContext(Qt::WidgetWithChildrenShortcut);
        sc->setAutoRepeat(false);  // MG-4864: a held key decides about one item, not about one after another
        connect(sc, &QShortcut::activated, b, [b] { if (b->isEnabled()) b->click(); });
        b->setAccessibleDescription(tr("Shortcut %1").arg(k.toString(QKeySequence::NativeText)));
    }
    connect(keep_, &QPushButton::clicked, this, [this] { keepSelected(); });
    connect(previewButton_, &QPushButton::clicked, this, [this] { previewSelected(); });
    connect(accept_, &QPushButton::clicked, this, [this] { acceptPreviewed(); });
    connect(reject_, &QPushButton::clicked, this, [this] { rejectSelected(); });
    connect(restore_, &QPushButton::clicked, this, [this] { restoreSelected(); });
    connect(export_, &QPushButton::clicked, this, [this] { exportSelected(); });
    connect(exportFolder_, &QLineEdit::editingFinished, this, [this] { suggestExportName(); });
    connect(refresh_, &QPushButton::clicked, this, [this] { refresh(); });
    connect(addPart_, &QPushButton::clicked, this, [this] { addPart(); });
    connect(previewCombined_, &QPushButton::clicked, this, [this] { previewCombination(); });
    connect(acceptCombined_, &QPushButton::clicked, this, [this] { acceptCombination(); });
    connect(clearParts_, &QPushButton::clicked, this, [this] { clearCombination(); });
    // Any change of the selection invalidates the preview (accept only what was previewed).
    auto invalidate = [this] {
        preview_.reset();
        updateButtons();
    };
    connect(tracks_, &QListWidget::itemChanged, this, invalidate);
    connect(fromBar_, &QSpinBox::valueChanged, this, invalidate);
    connect(toBar_, &QSpinBox::valueChanged, this, invalidate);
    connect(chords_, &QCheckBox::toggled, this, invalidate);
    connect(sections_, &QCheckBox::toggled, this, invalidate);
    connect(list_, &QTreeWidget::currentItemChanged, this, [this] { onSelectionChanged(); });
    exposeLabelTextTree(this);
    refresh();
}

void CandidateDecisionsPanel::refresh() {
    list_->clear();
    candidates_.clear();
    auto listed = ws::listCandidateVersions(*song_);
    if (!listed.ok()) {
        status_->setText(tr("The candidates could not be read: %1").arg(q(listed.error().message)));
        updateButtons();
        return;
    }
    candidates_ = std::move(listed).take();
    std::set<std::string> rejected;  // MG-2900: read once for all rows
    if (auto all = orch::rejectedCandidates(*song_); all.ok())
        for (const auto& d : all.value()) rejected.insert(d.candidate.str());
    for (const auto& c : candidates_) {
        auto kept = orch::alternativesOfCandidate(*song_, c.revision);
        QString status = kept.ok() && !kept->empty() ? tr("kept as %1 alternative(s)").arg(kept->size()) : tr("open");
        if (rejected.count(c.revision.str())) status = tr("rejected; music kept");  // MG-509
        // MG-1073: a duplicate of an earlier candidate of the same task and base version is named in words.
        if (auto sel = orch::resolveSelection(*song_, {c.revision.str(), c.hash}); sel.ok() && sel->record) {
            if (auto same = earlierSameNotes(*song_, *sel->record, sel->recordHash))
                status += tr("; same notes as candidate %1").arg(shortHash(same->record.candidateHash));
        }
        auto* row = new QTreeWidgetItem(list_, {q(c.branch), q(c.role), providerText(c.provider), status, shortHash(c.hash)});
        const QString spoken = tr("Candidate %1 by %2, %3, %4, content %5").arg(q(c.branch), q(c.role), providerText(c.provider), status, shortHash(c.hash));
        for (int col = 0; col < 5; ++col) row->setData(col, Qt::AccessibleTextRole, spoken);
    }
    for (int col = 0; col < 5; ++col) list_->resizeColumnToContents(col);
    if (!candidates_.empty()) list_->setCurrentItem(list_->topLevelItem(0));
    status_->setText(candidates_.empty() ? tr("No assistant candidates are saved in this song.") : tr("%1 saved candidate(s).").arg(candidates_.size()));
    onSelectionChanged();
}

int CandidateDecisionsPanel::candidateCount() const { return static_cast<int>(candidates_.size()); }

QStringList CandidateDecisionsPanel::rowTexts() const {
    QStringList out;
    for (int i = 0; i < list_->topLevelItemCount(); ++i) out << list_->topLevelItem(i)->data(0, Qt::AccessibleTextRole).toString();
    return out;
}

bool CandidateDecisionsPanel::selectRow(int row) {
    if (row < 0 || row >= list_->topLevelItemCount()) return false;
    list_->setCurrentItem(list_->topLevelItem(row));
    return true;
}

QString CandidateDecisionsPanel::alternativeName() const { return name_->text(); }

const ws::CandidateVersion* CandidateDecisionsPanel::selected() const {
    const int i = list_->indexOfTopLevelItem(list_->currentItem());
    if (i < 0 || i >= static_cast<int>(candidates_.size())) return nullptr;
    return &candidates_[static_cast<std::size_t>(i)];
}

void CandidateDecisionsPanel::onSelectionChanged() {
    if (const auto* c = selected()) {
        auto sel = orch::resolveSelection(*song_, {c->revision.str(), c->hash});
        if (sel.ok()) {
            auto name = orch::suggestAlternativeName(*song_, sel.value());
            if (name.ok()) name_->setText(q(name.value()));
        }
    } else {
        name_->clear();
    }
    preview_.reset();
    fillTracks();
    suggestExportName();
    updateButtons();
}

namespace {
std::vector<orch::ExportFormat> chosenFormats(const QCheckBox* midi, const QCheckBox* wav, const QCheckBox* bundle) {
    std::vector<orch::ExportFormat> f;
    if (midi->isChecked()) f.push_back(orch::ExportFormat::Midi);
    if (wav->isChecked()) f.push_back(orch::ExportFormat::Wav);
    if (bundle->isChecked()) f.push_back(orch::ExportFormat::Bundle);
    return f;
}
}  // namespace

void CandidateDecisionsPanel::suggestExportName() {
    const auto* c = selected();
    if (!c) return;
    const std::string stem = c->role + " " + c->hash.substr(0, 8);
    auto formats = chosenFormats(exportMidi_, exportWav_, exportBundle_);
    if (formats.empty()) formats.push_back(orch::ExportFormat::Midi);
    const QString folder = exportFolder_->text().trimmed();
    exportName_->setText(folder.isEmpty() ? q(stem) : q(orch::suggestFreeExportName(folder.toStdString(), stem, formats)));
}

void CandidateDecisionsPanel::setExportFolder(const QString& folder) {
    exportFolder_->setText(folder);
    suggestExportName();
}

void CandidateDecisionsPanel::setExportFormats(bool midi, bool wav, bool bundle) {
    exportMidi_->setChecked(midi);
    exportWav_->setChecked(wav);
    exportBundle_->setChecked(bundle);
    suggestExportName();
}

bool CandidateDecisionsPanel::exportSelected() {
    const auto* c = selected();
    if (!c) return false;
    orch::CandidateExportRequest req;
    req.version = c->revision.str();
    req.expectedHash = c->hash;
    req.directory = exportFolder_->text().trimmed().toStdString();
    req.baseName = exportName_->text().trimmed().toStdString();
    req.formats = chosenFormats(exportMidi_, exportWav_, exportBundle_);
    auto r = orch::exportCandidate(*song_, req, ws::utcNow());
    if (!r.ok()) {
        status_->setText(tr("Not exported (%1): %2").arg(q(r.error().code), q(r.error().message)));
        return false;
    }
    QStringList names;
    for (const auto& f : r->files) names << q(f.name);
    QString text = tr("Exported candidate %1 (content %2) as: %3.\nThe manifest ties the files to this exact version; the song is "
                      "unchanged and no existing file was overwritten.")
                       .arg(q(r->revision.str()), q(r->contentHash), names.join(", "));
    for (const auto& line : r->mutedParts) text += QStringLiteral("\n") + q(line);  // MG-4292: each muted part that plays in the file
    detail_->setPlainText(text);
    const std::string note = privateFileNote(song_->presentPrivateMarks().marks);  // MG-4340
    status_->setText(tr("Exported %1 file(s).").arg(names.size()) + (note.empty() ? QString() : QStringLiteral(" ") + q(note)));
    suggestExportName();
    return true;
}

void CandidateDecisionsPanel::fillTracks() {
    const QSignalBlocker block(tracks_);
    tracks_->clear();
    const auto* c = selected();
    if (!c) return;
    auto snap = song_->snapshotAt(c->revision.str());
    if (!snap.ok()) return;
    for (const auto& t : snap->envelope.score.tracks) {
        auto* it = new QListWidgetItem(q(t.name), tracks_);
        it->setFlags(it->flags() | Qt::ItemIsUserCheckable);
        it->setCheckState(Qt::Unchecked);
        it->setData(Qt::UserRole, QVariant::fromValue<qulonglong>(t.id));
        it->setData(Qt::AccessibleTextRole, tr("Track %1").arg(q(t.name)));
    }
}

bool CandidateDecisionsPanel::selectedRejected() const {
    const auto* c = selected();
    if (!c) return false;
    auto d = orch::candidateDisposition(*song_, c->revision);
    return d.ok() && d->rejected;
}

void CandidateDecisionsPanel::setReason(const QString& reason) { reason_->setText(reason); }

void CandidateDecisionsPanel::showOptions(const ws::RevisionId& candidate) {
    auto o = orch::rejectionOptions(*song_, candidate);
    if (!o.ok()) return;
    QString text = detail_->toPlainText();
    text += tr("\nOptions: %1").arg(o->canReinstate ? tr("restore (Alt+Z) withdraws the rejection") : tr("the candidate is open"));
    text += o->materialRetained ? tr("; its music is kept") : tr("; its music is no longer stored");
    if (o->cleanupEligible && o->cleanupPreview)
        text += tr(".\nIt can be removed with History cleanup (explicit, confirmed): %1 version(s), %2 bytes, confirmation code %3.")
                    .arg(o->cleanupPreview->revisions.size())
                    .arg(static_cast<qulonglong>(o->cleanupPreview->freedBytes))
                    .arg(q(o->cleanupPreview->code.substr(0, 12)));
    else {
        QStringList why;
        for (const auto& r : o->cleanupReasons) why << q(r);
        text += tr(".\nIt cannot be removed now (%1).").arg(why.join(", "));
    }
    detail_->setPlainText(text);
}

bool CandidateDecisionsPanel::rejectSelected() {
    const auto* c = selected();
    if (!c) return false;
    const auto revision = c->revision;
    auto r = orch::rejectCandidate(*song_, ws::processIdGenerator(), {c->revision.str(), c->hash}, reason_->text().toStdString(), ws::Actor::user(),
                                   ws::utcNow());
    if (!r.ok()) {
        status_->setText(tr("Not rejected (%1): %2").arg(q(r.error().code), q(r.error().message)));
        return false;
    }
    detail_->setPlainText(tr("Rejected candidate %1; its music is kept.").arg(q(revision.str())));
    showOptions(revision);
    const QString detail = detail_->toPlainText();
    const int row = list_->indexOfTopLevelItem(list_->currentItem());
    refresh();
    selectRow(row);
    detail_->setPlainText(detail);
    status_->setText(tr("Rejected; the music is kept and the rejection can be withdrawn."));
    emit workspaceChanged();
    return true;
}

bool CandidateDecisionsPanel::restoreSelected() {
    const auto* c = selected();
    if (!c) return false;
    const auto revision = c->revision;
    auto r = orch::reinstateCandidate(*song_, ws::processIdGenerator(), c->revision, reason_->text().toStdString(), ws::Actor::user(), ws::utcNow());
    if (!r.ok()) {
        status_->setText(tr("Not restored (%1): %2").arg(q(r.error().code), q(r.error().message)));
        return false;
    }
    const int row = list_->indexOfTopLevelItem(list_->currentItem());
    refresh();
    selectRow(row);
    detail_->setPlainText(tr("Restored candidate %1; it is open again (the history keeps both decisions).").arg(q(revision.str())));
    status_->setText(tr("Rejection withdrawn."));
    emit workspaceChanged();
    return true;
}

void CandidateDecisionsPanel::setPersonBridge(std::function<ws::DocumentBridge*()> bridge) {
    bridge_ = std::move(bridge);
    updateButtons();
}

bool CandidateDecisionsPanel::setTrackChecked(const QString& trackName, bool checked) {
    for (int i = 0; i < tracks_->count(); ++i)
        if (tracks_->item(i)->text() == trackName) {
            tracks_->item(i)->setCheckState(checked ? Qt::Checked : Qt::Unchecked);
            return true;
        }
    return false;
}

void CandidateDecisionsPanel::setBars(int from, int to) {
    fromBar_->setValue(from);
    toBar_->setValue(to);
}

void CandidateDecisionsPanel::setIncludeChords(bool on) { chords_->setChecked(on); }

orch::AcceptanceSelection CandidateDecisionsPanel::currentSelection() const {
    orch::AcceptanceSelection sel;
    for (int i = 0; i < tracks_->count(); ++i)
        if (tracks_->item(i)->checkState() == Qt::Checked)
            sel.tracks.push_back(static_cast<StableId>(tracks_->item(i)->data(Qt::UserRole).toULongLong()));
    sel.fromBar = fromBar_->value();
    sel.toBar = toBar_->value();
    sel.chords = chords_->isChecked();
    sel.sections = sections_->isChecked();
    return sel;
}

// ---- MG-3359: parts of several candidates accepted together ----

bool CandidateDecisionsPanel::addPart() {
    const auto* c = selected();
    if (!c) return false;
    if (parts_.size() >= orch::kMaxCombinedParts) {
        status_->setText(tr("A combination holds at most %1 parts.").arg(orch::kMaxCombinedParts));
        return false;
    }
    parts_.push_back(orch::AcceptancePart{c->revision.str(), c->hash, currentSelection()});
    combined_.reset();
    status_->setText(tr("%n part(s) in the combination. Preview combined shows the result; nothing is saved.", nullptr,
                        static_cast<int>(parts_.size())));
    updateButtons();
    return true;
}

void CandidateDecisionsPanel::clearCombination() {
    parts_.clear();
    combined_.reset();
    status_->setText(tr("The combination is empty."));
    updateButtons();
}

bool CandidateDecisionsPanel::previewCombination() {
    if (parts_.empty()) return false;
    ws::DocumentBridge* person = bridge_ ? bridge_() : nullptr;
    const std::string target = person ? person->branchId().str() : std::string("main");
    auto p = orch::previewCombined(*song_, target, parts_);
    if (!p.ok()) {
        combined_.reset();
        status_->setText(tr("No combined preview (%1): %2").arg(q(p.error().code), q(p.error().message)));
        updateButtons();
        return false;
    }
    combined_ = std::move(p).take();
    detail_->setPlainText(q(combined_->summary()));
    status_->setText(combined_->safe() ? tr("Combined preview ready: nothing has been saved. Accept combined takes exactly this.")
                                       : tr("These parts cannot be accepted together; see the problems in the details."));
    updateButtons();
    return true;
}

bool CandidateDecisionsPanel::acceptCombination() {
    ws::DocumentBridge* person = bridge_ ? bridge_() : nullptr;
    if (!combined_ || !person) return false;
    if (const QString why = beforeWrite_ ? beforeWrite_() : QString(); !why.isEmpty()) {  // MG-4132, as Accept part
        status_->setText(tr("%1 Nothing was accepted.").arg(why));
        return false;
    }
    // MG-5370: only into the version of the branch that the person knows. When it has a newer one than the window shows or than
    // the preview was made on, the window shows it, the preview is made again and this press stores nothing.
    const ws::DocumentBridge* const opened = person;
    if (person->branchId() != combined_->targetId) {
        status_->setText(tr("Another song or branch was opened meanwhile. Nothing was accepted."));
        return false;
    }
    const auto head = song_->snapshot(person->branchId().str());
    if (head.ok() && !song_->readOnly() && (head->revision.id != shownVersion(*person).id || head->token.str() != combined_->currentToken)) {
        const QString branch = q(combined_->parts.front().staged.merge.target.name);
        const SeenVersion seen = shownVersion(*person);
        const QPointer<CandidateDecisionsPanel> self(this);
        emit workspaceChanged();  // the studio shows the branch as it is now
        if (!self || !bridge_ || bridge_() != opened) return false;
        if (!previewCombination()) {
            status_->setText(tr("%1 Nothing was accepted.").arg(status_->text()));
            return false;
        }
        if (const QStringList places = changedSince(seen, combined_->parts.front().staged.merge); !places.isEmpty())
            detail_->setPlainText(changedBranchText(branch, places) + "\n\n" + detail_->toPlainText());
        status_->setText(tr("Branch %1 has a new version, so the preview was made again. Nothing was accepted.").arg(branch) + " " + status_->text());
        return false;
    }
    auto r = orch::acceptCombined(*person, *combined_, combined_->previewHash, "accept parts of candidates");
    if (!r.ok()) {
        status_->setText(tr("Not accepted (%1): %2").arg(q(r.error().code), q(r.error().message)));
        return false;
    }
    detail_->setPlainText(tr("Accepted %n part(s) together as version %1 (content %2). The candidates themselves are unchanged.", nullptr,
                             static_cast<int>(parts_.size()))
                              .arg(q(r->revision.str()), q(combined_->previewHash)));
    parts_.clear();
    combined_.reset();
    status_->setText(tr("Parts accepted together as a new version."));
    updateButtons();
    emit workspaceChanged();
    return true;
}

bool CandidateDecisionsPanel::previewSelected() {
    const auto* c = selected();
    if (!c) return false;
    const orch::AcceptanceSelection sel = currentSelection();
    ws::DocumentBridge* person = bridge_ ? bridge_() : nullptr;
    const std::string target = person ? person->branchId().str() : std::string("main");
    auto p = orch::previewSelection(*song_, target, c->revision.str(), c->hash, sel);
    if (!p.ok()) {
        preview_.reset();
        status_->setText(tr("No preview (%1): %2").arg(q(p.error().code), q(p.error().message)));
        updateButtons();
        return false;
    }
    preview_ = std::move(p).take();
    detail_->setPlainText(q(preview_->summary()) + changedSinceDraftBelow(preview_->staged.changed));  // MG-4737
    status_->setText(preview_->safe() ? tr("Preview ready: nothing has been saved. Accept part (Alt+A) to take exactly this.")
                                      : tr("This part cannot be accepted safely; see the problems in the details."));
    updateButtons();
    return true;
}

// MG-5370: the branch has a newer version than the preview. True when the part may go on in the same press: the new preview is
// safe, and its result is the same as before, or it takes the same changes and the question will name what changed since `seen`.
// False: the person has to look at the new preview first (statusText() says so). The same result can be unsafe: when another
// writer took the part meanwhile, the branch is already what the old preview promised.
bool CandidateDecisionsPanel::previewAgain(const SeenVersion& seen) {
    const orch::SelectivePreview before = *preview_;
    const bool made = previewSelected();
    if (made && preview_->safe() && preview_->previewHash == before.previewHash) return true;
    if (made && preview_->safe() && preview_->staged.merge.applied == before.staged.merge.applied && !changedSince(seen, preview_->staged.merge).isEmpty())
        return true;
    // Owner wording, draft.
    status_->setText(made ? tr("Branch %1 has a new version, so the preview was made again. Nothing was accepted.").arg(q(before.staged.merge.target.name)) +
                                " " + status_->text()
                          : tr("%1 Nothing was accepted.").arg(status_->text()));
    return false;
}

bool CandidateDecisionsPanel::acceptPreviewed() {
    ws::DocumentBridge* person = bridge_ ? bridge_() : nullptr;
    if (!preview_ || !person) return false;
    // MG-4132 FR-007: an edit made just before is stored first; the preview was made on the stored song, so after a stored
    // edit the part is previewed again (MG-5370) instead of the edit being stored over the accepted part.
    if (const QString why = beforeWrite_ ? beforeWrite_() : QString(); !why.isEmpty()) {
        status_->setText(tr("%1 Nothing was accepted.").arg(why));
        return false;
    }
    // MG-5370: a part goes only into the version of the branch that the person knows. What another writer changed since the
    // studio last showed the branch is named and asked first; a yes counts for that version only.
    const ws::RevisionId shown = shownVersion(*person).id;
    SeenVersion seen = shownVersion(*person);
    const bool compare = preview_->safe() && !song_->readOnly() && preview_->staged.merge.target.id == person->branchId();
    if (compare) {
        const auto head = song_->snapshot(person->branchId().str());
        if (head.ok() && head->revision.id != preview_->staged.merge.currentRevision && !previewAgain(seen)) return false;
    }
    const QPointer<CandidateDecisionsPanel> self(this);
    const ws::BranchId target = person->branchId();
    ws::CommitResult accepted;
    for (;;) {
        const QStringList places = compare ? changedSince(seen, preview_->staged.merge) : QStringList();
        const QString branch = q(preview_->staged.merge.target.name);
        // Owner wording, draft.
        const QString question = changedBranchText(branch, places) + "\n\n" +
                                 tr("The part goes into the branch as it is now. Your yes is for this version of the branch only.") + "\n\n" +
                                 tr("Accept the part anyway?");
        const bool yes = places.isEmpty() || CompareDock::askAccept(question, this);
        if (!self) return false;
        if (!yes) {
            emit workspaceChanged();  // the studio shows the branch as it is now
            if (!self) return false;
            QString said = tr("Not accepted: branch %1 changed and you said no. Nothing was accepted.").arg(branch);
            const ws::DocumentBridge* now = bridge_ ? bridge_() : nullptr;
            if (now && shownVersion(*now).id != shown) said += " " + tr("The studio shows the branch as it is now.");
            status_->setText(said);
            return false;
        }
        if (!preview_ || !bridge_ || bridge_() != person || person->branchId() != target) {
            status_->setText(tr("Another song or branch was opened meanwhile. Nothing was accepted."));
            return false;
        }
        seen = preparedVersion(preview_->staged.merge);
        auto r = orch::acceptSelection(*person, *preview_, preview_->previewHash, "accept part of candidate");
        if (r.ok()) {
            accepted = std::move(r).take();
            break;
        }
        const auto head = song_->snapshot(person->branchId().str());
        if (!compare || r.error().code != "ws.service.stale" || !head.ok() || head->revision.id == seen.id) {
            status_->setText(tr("Not accepted (%1): %2").arg(q(r.error().code), q(r.error().message)));
            return false;
        }
        if (!previewAgain(seen)) return false;  // another version came meanwhile
    }
    detail_->setPlainText(tr("Accepted part of candidate %1 as version %2 (content %3). The candidate itself is unchanged.")
                              .arg(q(preview_->staged.candidate.str()), q(accepted.revision.str()), q(preview_->previewHash)) +
                          changedSinceDraftBelow(preview_->staged.changed));  // MG-4737
    preview_.reset();
    status_->setText(tr("Part accepted as a new version; the rest of the candidate is still available."));
    updateButtons();
    emit workspaceChanged();
    return true;
}

bool CandidateDecisionsPanel::keepSelected() {
    const auto* c = selected();
    if (!c) return false;
    const QString name = name_->text().trimmed();
    if (name.isEmpty()) {
        status_->setText(tr("Name the alternative first."));
        return false;
    }
    auto r = orch::keepAsAlternative(*song_, {c->revision.str(), c->hash}, name.toStdString(), "", "kept after comparison", ws::Actor::user());
    if (!r.ok()) {
        status_->setText(tr("Not kept (%1): %2").arg(q(r.error().code), q(r.error().message)));
        return false;
    }
    QString detail = tr("Kept as alternative \"%1\".\nCandidate version %2 by %3 (%4), content %5.\nThe song (main) is unchanged: %6.")
                         .arg(q(r->promotion.branch.name), q(r->candidate.revision.str()), q(r->candidate.role), providerText(r->candidate.provider),
                              q(r->candidate.hash), r->mainUnchanged() ? tr("yes") : tr("no"));
    if (r->candidate.record)
        detail += tr("\nTask %1, prepared against version %2.").arg(q(r->candidate.record->task.str()), q(r->candidate.record->baseRevision.str()));
    if (!r->earlierAlternatives.empty()) {
        QStringList names;
        for (const auto& n : r->earlierAlternatives) names << q(n);
        detail += tr("\nAlready kept before as: %1.").arg(names.join(", "));
    }
    detail_->setPlainText(detail);
    const QString kept = q(r->promotion.branch.name);
    refresh();
    status_->setText(tr("Kept as alternative \"%1\"; the song itself is unchanged.").arg(kept));
    emit workspaceChanged();
    return true;
}

QString CandidateDecisionsPanel::detailText() const { return detail_->toPlainText(); }
QString CandidateDecisionsPanel::statusText() const { return status_->text(); }

void CandidateDecisionsPanel::updateButtons() {
    const bool any = selected() != nullptr;
    keep_->setEnabled(any && !song_->readOnly());
    previewButton_->setEnabled(any);
    export_->setEnabled(any);
    const bool rejected = any && selectedRejected();
    reject_->setEnabled(any && !rejected && !song_->readOnly());
    restore_->setEnabled(rejected && !song_->readOnly());
    accept_->setEnabled(any && !song_->readOnly() && bridge_ && preview_ && preview_->safe());
    addPart_->setEnabled(any && parts_.size() < orch::kMaxCombinedParts);  // MG-3359
    previewCombined_->setEnabled(!parts_.empty());
    acceptCombined_->setEnabled(!song_->readOnly() && bridge_ && combined_ && combined_->safe());
    clearParts_->setEnabled(!parts_.empty());
}

}  // namespace mg::gui
