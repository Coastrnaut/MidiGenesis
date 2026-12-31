#include "storage_dialog.h"

#include <QDialogButtonBox>
#include <QDir>
#include <QFileInfo>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QVBoxLayout>

#include "document.h"
#include "midigenesis/workspace/backup_schedule.h"
#include "midigenesis/workspace_qt/project_lock.h"

namespace mg::gui {

namespace {
QString q(const std::string& s) { return QString::fromStdString(s); }
QString byteText(std::uint64_t bytes) {
    if (bytes >= 1024ull * 1024ull) return QObject::tr("%1 MiB").arg(static_cast<double>(bytes) / (1024.0 * 1024.0), 0, 'f', 1);
    if (bytes >= 1024ull) return QObject::tr("%1 KiB").arg(static_cast<double>(bytes) / 1024.0, 0, 'f', 1);
    return QObject::tr("%1 bytes").arg(bytes);
}
QString levelText(ws::BudgetLevel l, const ws::StorageReport& r, const ws::StorageBudget& b) {
    const QString nums = QObject::tr("%1 of %2 stored").arg(byteText(r.totalBytes), byteText(b.limitBytes));
    switch (l) {
        case ws::BudgetLevel::Ok: return QObject::tr("Storage within budget: %1.").arg(nums);
        case ws::BudgetLevel::Approaching:
            return QObject::tr("Storage approaching the budget (warning from %1%): %2. Nothing is removed automatically.").arg(b.warnPercent).arg(nums);
        case ws::BudgetLevel::Over: return QObject::tr("Storage over the budget: %1. Nothing is removed automatically.").arg(nums);
    }
    return {};
}
QString reasonText(const std::string& r) {
    if (r == "base_of_other_work") return QObject::tr("later work builds on it");
    if (r == "merge_parent") return QObject::tr("merged into another version");
    if (r == "branch_head_elsewhere") return QObject::tr("another branch starts or ends at it");
    if (r == "decision") return QObject::tr("a decision names it");
    if (r == "named") return QObject::tr("it has a version name");
    if (r == "content_kept_elsewhere") return QObject::tr("its music was accepted elsewhere");
    if (r == "not_alone") return QObject::tr("its branch has more versions");
    if (r == "checkpoint") return QObject::tr("a checkpoint uses its branch");
    if (r == "newest_version") return QObject::tr("it is the newest version");
    if (r == ws::kReasonRestNotMerged) return QObject::tr("only a part of it was merged");
    if (r == ws::kReasonRestUnknown) return QObject::tr("it may hold changes that were not merged");
    return q(r);
}
}  // namespace

StorageDialog::StorageDialog(StudioDocument* doc, QWidget* parent) : QDialog(parent), doc_(doc) {
    setWindowTitle(tr("Storage and cleanup"));
    setObjectName("storageDialog");
    setAccessibleName(tr("Storage and cleanup of the song history"));
    auto* lay = new QVBoxLayout(this);
    report_ = new QLabel(this);
    report_->setObjectName("storageReport");
    report_->setAccessibleName(tr("What the history stores"));
    report_->setWordWrap(true);
    report_->setFocusPolicy(Qt::TabFocus);
    lay->addWidget(report_);
    use_ = new QListWidget(this);
    use_->setObjectName("storageUse");
    use_->setAccessibleName(tr("What uses the space, largest first"));
    auto* useLabel = new QLabel(tr("What &uses the space, largest first:"), this);
    useLabel->setBuddy(use_);
    lay->addWidget(useLabel);
    lay->addWidget(use_);
    level_ = new QLabel(this);
    level_->setObjectName("storageLevel");
    level_->setAccessibleName(tr("Storage budget level"));
    level_->setWordWrap(true);
    level_->setFocusPolicy(Qt::TabFocus);
    lay->addWidget(level_);
    auto* form = new QFormLayout;
    budgetMiB_ = new QSpinBox(this);
    budgetMiB_->setObjectName("storageBudget");
    budgetMiB_->setAccessibleName(tr("Storage budget in MiB"));
    budgetMiB_->setRange(1, 1024 * 1024);
    warn_ = new QSpinBox(this);
    warn_->setObjectName("storageWarnPercent");
    warn_->setAccessibleName(tr("Warn from this percentage of the budget"));
    warn_->setRange(1, 99);
    form->addRow(tr("&Budget (MiB):"), budgetMiB_);
    form->addRow(tr("&Warn from (%):"), warn_);
    lay->addLayout(form);
    applyBudget_ = new QPushButton(tr("&Apply budget"), this);
    applyBudget_->setObjectName("storageApplyBudget");
    applyBudget_->setAccessibleName(tr("Apply the storage budget"));
    lay->addWidget(applyBudget_);
    permanent_ = new QLabel(tr("Removing a candidate is permanent. Undo and Restore version cannot bring it back."), this);
    permanent_->setObjectName("storagePermanent");
    permanent_->setAccessibleName(permanent_->text());
    permanent_->setWordWrap(true);
    permanent_->setFocusPolicy(Qt::TabFocus);
    lay->addWidget(permanent_);
    list_ = new QListWidget(this);
    list_->setObjectName("storageCandidates");
    list_->setAccessibleName(tr("Assistant candidates: check the ones to remove"));
    lay->addWidget(list_);
    auto* row = new QHBoxLayout;
    preview_ = new QPushButton(tr("&Preview removal"), this);
    preview_->setObjectName("storagePreview");
    preview_->setAccessibleName(tr("Preview what would be removed (nothing is removed)"));
    remove_ = new QPushButton(tr("Remove pre&viewed permanently"), this);
    remove_->setObjectName("storageRemove");
    remove_->setAccessibleName(tr("Remove exactly the previewed candidates permanently"));
    remove_->setEnabled(false);
    row->addWidget(preview_);
    row->addWidget(remove_);
    lay->addLayout(row);
    status_ = new QLabel(this);
    status_->setObjectName("storageStatus");
    status_->setWordWrap(true);
    status_->setFocusPolicy(Qt::TabFocus);
    lay->addWidget(status_);
    auto* box = new QDialogButtonBox(QDialogButtonBox::Close, this);
    lay->addWidget(box);
    connect(box, &QDialogButtonBox::rejected, this, &QDialog::reject);
    connect(applyBudget_, &QPushButton::clicked, this, [this] { (void)applyBudget(); });
    connect(preview_, &QPushButton::clicked, this, [this] { (void)preview(); });
    connect(remove_, &QPushButton::clicked, this, [this] { (void)removeNow(); });
    connect(list_, &QListWidget::itemChanged, this, [this] {
        plan_.reset();
        remove_->setEnabled(false);
    });
    (void)refresh();
    resize(720, 760);
}

bool StorageDialog::refresh() {
    auto* svc = doc_->workspaceService();
    plan_.reset();
    remove_->setEnabled(false);
    if (!svc) {
        status_->setText(tr("Storage information needs a song workspace."));
        return false;
    }
    auto rd = svc->store().read();
    if (!rd.ok()) {
        status_->setText(q(rd.error().code));
        return false;
    }
    auto report = ws::measureStorage(*rd.value());
    auto budget = ws::currentBudget(*rd.value(), svc->info().id);
    auto cands = ws::cleanupCandidates(*rd.value());
    if (!report.ok() || !budget.ok() || !cands.ok()) {
        status_->setText(tr("Cannot read the storage report."));
        return false;
    }
    const auto& r = report.value();
    QStringList lines;
    lines << tr("Stored: %1 in %2 items; %3 versions; %4 candidates (%5 used only by candidates); drafts %6.")
                 .arg(byteText(r.totalBytes)).arg(r.totalBlobs).arg(r.versions).arg(r.candidates).arg(byteText(r.candidateOnlyBytes), byteText(r.draftBytes));
    lines << tr("Versions refer to %1 of music data; %2 is stored because identical content is kept once (%3 shared).")
                 .arg(byteText(r.referencedBytes), byteText(r.storedVersionBytes), byteText(r.sharedBytes));
    report_->setText(lines.join("\n"));
    showUse(r);
    level_->setText(levelText(ws::budgetLevel(r, budget.value()), r, budget.value()));
    {
        const QSignalBlocker block(budgetMiB_);
        budgetMiB_->setValue(static_cast<int>(budget->limitBytes / (1024ull * 1024ull)));
        warn_->setValue(budget->warnPercent);
    }
    const QSignalBlocker block(list_);
    list_->clear();
    for (const auto& c : cands.value()) {
        QString text = tr("%1 by %2 on %3").arg(q(c.revision.str()).left(16), q(c.role), q(c.branchName));
        if (c.rejected) text += tr(" (rejected)");
        if (!c.eligible) {
            QStringList why;
            for (const auto& reason : c.reasons) why << reasonText(reason);
            text += tr(" - kept: %1").arg(why.join(", "));
            if (c.leftOver) text += tr("; %1").arg(q(ws::leftOverText(*c.leftOver)));  // MG-4263
        }
        auto* item = new QListWidgetItem(text, list_);
        item->setData(Qt::UserRole, q(c.revision.str()));
        // MG-4263: a draft that is kept only for its left-over changes can be removed on purpose, with a question of its own.
        const bool checkable = c.eligible || c.onlyLeftOver;
        item->setFlags(checkable ? (Qt::ItemIsEnabled | Qt::ItemIsSelectable | Qt::ItemIsUserCheckable) : Qt::ItemIsEnabled);
        if (checkable) item->setCheckState(Qt::Unchecked);
    }
    status_->setText(tr("Rejected and other candidates are kept until you remove them here."));
    return true;
}

void StorageDialog::showUse(const ws::StorageReport& r) {
    use_->clear();
    const auto line = [this](const QString& text) { (new QListWidgetItem(text, use_))->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable); };
    for (const auto& c : ws::storageConsumers(r)) {
        const double share = r.totalBytes ? 100.0 * static_cast<double>(c.bytes) / static_cast<double>(r.totalBytes) : 0.0;
        line(tr("%1: %2 (%3%), %4 items").arg(q(c.text), byteText(c.bytes)).arg(share, 0, 'f', 1).arg(c.count));
    }
    for (const auto& v : ws::largestVersions(r, 5)) line(tr("Version %1 added %2").arg(v.sequence).arg(byteText(v.addedBytes)));
    const QString file = QDir(doc_->workspaceFolder()).filePath(QString::fromUtf8(ws::kDatabaseFileName));
    std::uint64_t onDisk = 0;
    for (const char* companion : {"", "-wal", "-shm"}) {
        const QFileInfo info(file + QLatin1String(companion));
        if (info.exists()) onDisk += static_cast<std::uint64_t>(info.size());
    }
    line(tr("Song file on disk: %1").arg(byteText(onDisk)));
    const auto read = doc_->refreshBackups();
    const auto b = doc_->backupStatus();
    if (!read.ok()) line(tr("Backups: their folder cannot be read (%1)").arg(q(read.error().code)));
    else if (!b || b->backups == 0) line(tr("Backups: none"));
    else
        line(tr("Backups on disk: %1 in %2 backup(s)").arg(byteText(b->bytesUsed)).arg(b->backups) +
             (b->invalid ? tr("; %1 cannot be read").arg(b->invalid) : QString()));
}

bool StorageDialog::applyBudget() {
    auto* svc = doc_->workspaceService();
    if (!svc) return false;
    auto b = ws::setStorageBudget(*svc, static_cast<std::uint64_t>(budgetMiB_->value()) * 1024ull * 1024ull, warn_->value(), ws::Actor::user());
    if (!b.ok()) {
        status_->setText(tr("Budget not changed (%1): %2").arg(q(b.error().code), q(b.error().message)));
        return false;
    }
    (void)refresh();
    status_->setText(tr("Budget set to %1 MiB with a warning from %2%.").arg(budgetMiB_->value()).arg(warn_->value()));
    return true;
}

void StorageDialog::setChecked(const QString& revision, bool on) {
    for (int i = 0; i < list_->count(); ++i)
        if (list_->item(i)->data(Qt::UserRole).toString() == revision && (list_->item(i)->flags() & Qt::ItemIsUserCheckable))
            list_->item(i)->setCheckState(on ? Qt::Checked : Qt::Unchecked);
}

std::vector<ws::RevisionId> StorageDialog::checkedRevisions() const {
    std::vector<ws::RevisionId> out;
    for (int i = 0; i < list_->count(); ++i)
        if (list_->item(i)->checkState() == Qt::Checked)
            if (auto id = ws::RevisionId::parse(list_->item(i)->data(Qt::UserRole).toString().toStdString()); id.ok()) out.push_back(id.value());
    return out;
}

bool StorageDialog::preview() {
    auto* svc = doc_->workspaceService();
    plan_.reset();
    remove_->setEnabled(false);
    if (!svc) return false;
    auto rd = svc->store().read();
    if (!rd.ok()) return false;
    auto p = ws::previewCleanup(*rd.value(), checkedRevisions(), true);  // names what would be lost; removing asks for it
    if (!p.ok()) {
        status_->setText(tr("Nothing to remove (%1): %2").arg(q(p.error().code), q(p.error().message)));
        return false;
    }
    plan_ = std::move(p).take();
    remove_->setEnabled(!svc->readOnly());
    status_->setText(tr("Would remove %1 candidate(s), their %2 branch(es) and %3 content item(s), freeing %4. Removal cannot be undone.")
                         .arg(plan_->revisions.size()).arg(plan_->branches.size()).arg(plan_->blobs.size()).arg(byteText(plan_->freedBytes)) +
                     lossText());
    return true;
}

QString StorageDialog::lossText() const {
    QString out;
    if (plan_)
        for (const auto& l : plan_->losses) out += tr("\n%1: %2.").arg(q(l.branchName), q(ws::leftOverText(l.leftOver)));
    return out;
}

bool StorageDialog::removeNow(bool askConfirmation, bool loseLeftOver) {
    auto* svc = doc_->workspaceService();
    if (!svc || !plan_) return false;
    if (askConfirmation &&
        QMessageBox::question(this, tr("Remove candidates"),
                              tr("Remove %1 candidate(s) and free %2? This cannot be undone. Earlier backups may still contain them.")
                                  .arg(plan_->revisions.size()).arg(byteText(plan_->freedBytes)),
                              QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes)  // MG-4864
        return false;
    // MG-4263: changes that only these drafts hold: their own question, answered No unless the person says Yes.
    if (!plan_->losses.empty() && !loseLeftOver && askConfirmation)
        loseLeftOver = QMessageBox::question(this, tr("Remove candidates"),
                                             tr("Changes that were never merged would be lost for good:%1\nRemove them all the same?").arg(lossText()),
                                             QMessageBox::Yes | QMessageBox::No, QMessageBox::No) == QMessageBox::Yes;
    if (!plan_->losses.empty() && !loseLeftOver) {
        status_->setText(tr("Nothing was removed: changes that were never merged would be lost.") + lossText());
        return false;
    }
    auto done = svc->cleanupCandidates(plan_->revisions, plan_->code, ws::Actor::user(), loseLeftOver);
    if (!done.ok()) {
        status_->setText(tr("Not removed (%1): %2").arg(q(done.error().code), q(done.error().message)));
        return false;
    }
    const QString freed = byteText(done->freedBytes);
    (void)refresh();
    status_->setText(tr("Removed permanently; %1 freed. Every other version is unchanged.").arg(freed));
    return true;
}

QString StorageDialog::statusText() const { return status_->text(); }

QString storageWarningText(StudioDocument* doc) {
    auto* svc = doc ? doc->workspaceService() : nullptr;
    if (!svc) return {};
    auto rd = svc->store().read();
    if (!rd.ok()) return {};
    auto report = ws::measureStorage(*rd.value());
    auto budget = ws::currentBudget(*rd.value(), svc->info().id);
    if (!report.ok() || !budget.ok()) return {};
    const auto level = ws::budgetLevel(report.value(), budget.value());
    if (level == ws::BudgetLevel::Ok) return {};
    return levelText(level, report.value(), budget.value()) + QObject::tr(" See Tools > Storage and cleanup.");
}

}  // namespace mg::gui
