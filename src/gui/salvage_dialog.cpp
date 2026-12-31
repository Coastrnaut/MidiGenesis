// MG-5385. See salvage_dialog.h.
#include "salvage_dialog.h"

#include <QDateTime>
#include <QDialogButtonBox>
#include <QDir>
#include <QFileInfo>
#include <QLocale>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QStringList>
#include <QVBoxLayout>

#include "midigenesis/workspace/backup.h"
#include "midigenesis/workspace/migration_safety.h"
#include "midigenesis/workspace_qt/project_lock.h"

namespace mg::gui {

namespace {
QString qs(const std::string& s) { return QString::fromStdString(s); }
}  // namespace

QString salvageSource(const QString& folder) {
    for (const char* name : {ws::kDatabaseFileName, ws::kBackupDatabaseFile, ws::kMigrationBackupDatabaseFile}) {
        const QString file = QDir(folder).filePath(QString::fromLatin1(name));
        if (QFileInfo(file).isFile()) return file;
    }
    return {};
}

bool damagedCopy(const QString& code) {
    if (code == QLatin1String("ws.backup.io")) return false;
    for (const char* damage : {"ws.backup.", "ws.migration.", "ws.restore.content", "ws.blob.", "ws.envelope.", "ws.health."})
        if (code.startsWith(QLatin1String(damage))) return true;
    return false;
}

QString salvageReportText(const ws::SalvageReport& r) {
    const auto number = [](std::size_t n) { return QString::number(static_cast<qulonglong>(n)); };
    const auto version = [](std::uint64_t sequence, const std::string& branch) {
        return QObject::tr("Version %1 of %2").arg(QString::number(static_cast<qulonglong>(sequence)), qs(branch));
    };
    QStringList lines{QObject::tr("Versions of the damaged song: %1").arg(number(r.total)), QObject::tr("Saved in the new song: %1").arg(number(r.saved)),
                      QObject::tr("The same as the version before, so not saved again: %1").arg(number(r.sameAsBefore.size())),
                      QObject::tr("Lost: %1").arg(number(r.lost))};
    if (r.saved > 0)
        lines << QString() << QObject::tr("The saved versions are stored again as yours, with the time of the salvage. When they were made, and which of them "
                                          "an AI wrote, stays only in the damaged song.");
    if (r.fingerprintMismatch) lines << QString() << QObject::tr("The song file is not the one that the backup recorded.");
    const auto heading = [&](const QString& text) { lines << QString() << text; };
    if (!r.lostVersions.empty()) heading(QObject::tr("Lost versions:"));
    bool untold = false;
    for (const auto& lost : r.lostVersions) {
        // Only what the song still tells about it: of a row that is gone or can't be read it may be little.
        QString which = lost.sequence != 0 && !lost.branch.empty() ? version(lost.sequence, lost.branch)
                        : lost.sequence != 0                       ? QObject::tr("Version %1").arg(QString::number(static_cast<qulonglong>(lost.sequence)))
                        : !lost.branch.empty()                     ? QObject::tr("A version of %1").arg(qs(lost.branch))
                                                                   : QObject::tr("A version");
        if (lost.createdAt.ms != 0)
            which = QObject::tr("%1, saved %2").arg(which, QLocale().toString(QDateTime::fromMSecsSinceEpoch(lost.createdAt.ms), QLocale::ShortFormat));
        untold = untold || lost.sequence == 0 || lost.branch.empty() || lost.createdAt.ms == 0;
        const QString code = qs(lost.code);
        const bool unread = code.startsWith(QLatin1String("ws.blob.")) || code.startsWith(QLatin1String("ws.envelope.")) || code.startsWith(QLatin1String("ws.store."));
        lines << (lost.code == ws::kMissingVersionCode ? QObject::tr("%1: it is missing from the damaged song").arg(which)
                  : unread                             ? QObject::tr("%1: it can't be read (%2)").arg(which, code)
                                                       : QObject::tr("%1: the new song did not take it (%2)").arg(which, code));
    }
    if (untold) lines << QObject::tr("The damaged song no longer tells more about these versions.");
    if (r.partlyRead || r.moreMayBeMissing) lines << QString();
    if (r.partlyRead) lines << QObject::tr("Some of the damaged song's records can't be read, so this list may be incomplete.");
    if (r.moreMayBeMissing) lines << QObject::tr("More versions may be missing than are listed here.");
    if (!r.sameAsBefore.empty()) heading(QObject::tr("The same as the version before:"));
    for (const auto& same : r.sameAsBefore) lines << version(same.sequence, same.branch);
    if (!r.reforks.empty()) heading(QObject::tr("Branches that start elsewhere, because the version they started from is lost:"));
    for (const auto& fork : r.reforks)
        lines << (fork.usedInstead.empty() ? QObject::tr("%1 starts from an empty first version") : QObject::tr("%1 starts from an earlier version")).arg(qs(fork.branch));
    if (!r.droppedMergeParents.empty())
        heading(QObject::tr("Merges that no longer name the branch they took from: %1").arg(number(r.droppedMergeParents.size())));
    QStringList left;
    for (const auto& name : r.notCarried) left << qs(name);
    if (!left.isEmpty()) heading(QObject::tr("Not carried over: %1").arg(left.join(QStringLiteral(", "))));
    return lines.join(QLatin1Char('\n'));
}

bool askSalvage(QWidget* parent, const QString& refusal) {
    QMessageBox box(QMessageBox::Question, QObject::tr("Salvage restore"),
                    (refusal.isEmpty() ? QObject::tr("A backup that can be restored is the better way, because it holds every version.") : refusal) + "\n\n" +
                        QObject::tr("Salvage restore makes a new song from the versions that can still be read, and lists what was lost. The damaged song isn't changed."),
                    QMessageBox::NoButton, parent);
    box.setObjectName("salvageQuestion");
    box.setTextFormat(Qt::PlainText);
    auto* salvage = box.addButton(QObject::tr("Salvage restore"), QMessageBox::AcceptRole);
    salvage->setObjectName("salvageYes");
    salvage->setAutoDefault(false);  // Enter stays with Close
    auto* close = box.addButton(QMessageBox::Close);
    box.setDefaultButton(close);
    box.setEscapeButton(close);
    box.exec();
    return box.clickedButton() == salvage;
}

SalvageReportDialog::SalvageReportDialog(const QString& text, QWidget* parent) : QDialog(parent) {
    setObjectName("salvageReportDialog");
    setWindowTitle(tr("Salvage report"));
    setAccessibleName(tr("Salvage report"));
    auto* lay = new QVBoxLayout(this);
    auto* report = new QPlainTextEdit(text, this);
    report->setObjectName("salvageReportText");
    report->setAccessibleName(tr("What was saved and what was lost"));
    report->setReadOnly(true);
    report->setTextInteractionFlags(Qt::TextSelectableByMouse | Qt::TextSelectableByKeyboard);
    report->setTabChangesFocus(true);
    lay->addWidget(report, 1);
    auto* box = new QDialogButtonBox(QDialogButtonBox::Close, this);
    connect(box, &QDialogButtonBox::rejected, this, &QDialog::reject);
    lay->addWidget(box);
    resize(640, 420);
    report->setFocus();
}

}  // namespace mg::gui
