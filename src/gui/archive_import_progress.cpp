#include "archive_import_progress.h"

#include <QCoreApplication>
#include <QEventLoop>
#include <QMetaObject>
#include <QProgressDialog>
#include <QPushButton>
#include <atomic>
#include <cmath>
#include <exception>
#include <optional>
#include <thread>

#include "midigenesis/workspace/archive_import.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

namespace mg::gui {

namespace {
QString tr(const char* s) { return QCoreApplication::translate("ArchiveImport", s); }
QString q(const std::string& s) { return QString::fromStdString(s); }
}  // namespace

QString importArchiveWithProgress(QWidget* parent, const QString& archive, const QString& target, const ImportProgressHook& hook) {
    QProgressDialog window(parent);
    window.setObjectName("archiveImportProgress");
    window.setWindowTitle(tr("Import portable archive"));
    window.setAccessibleName(tr("Import portable archive: progress"));
    window.setWindowModality(Qt::WindowModal);
    window.setMinimumDuration(0);
    window.setAutoClose(false);
    window.setAutoReset(false);
    window.setRange(0, 100);
    window.setMinimumWidth(420);
    // The button the window already has: setCancelButton would add a second Escape shortcut, and then neither works.
    window.setCancelButtonText(tr("Cancel"));
    auto* cancel = window.findChild<QPushButton*>();
    window.setLabelText(tr("%1: %2%").arg(q(ws::importStepText(ws::ImportStep::Check))).arg(0));
    // Cancel asks the import to stop; the window stays until it has stopped and cleaned up.
    QObject::disconnect(&window, &QProgressDialog::canceled, &window, &QProgressDialog::cancel);
    std::atomic<bool> stop{false}, done{false};
    const auto ask = [&] {
        stop = true;
        cancel->setEnabled(false);
        window.setLabelText(tr("Cancelling..."));
        QMetaObject::invokeMethod(&window, &QWidget::show, Qt::QueuedConnection);  // Escape and the close button hide it
    };
    QObject::connect(&window, &QProgressDialog::canceled, &window, ask);
    QObject::connect(&window, &QDialog::rejected, &window, ask);
    window.setValue(0);
    window.show();

    std::optional<Result<ws::ImportReport>> result;
    std::exception_ptr failure;
    QEventLoop loop;
    std::thread worker([&] {
        int shownStep = -1, shownPercent = -1;
        const ws::ImportObserver observer = [&](const ws::ImportProgress& p) {
            const int step = static_cast<int>(p.step), percent = static_cast<int>(std::floor(ws::importFraction(p) * 100.0 + 1e-9));
            if (step != shownStep || percent != shownPercent) {  // the window hears about whole percents only
                shownStep = step;
                shownPercent = percent;
                QMetaObject::invokeMethod(&window, [&] {
                    if (!stop) window.setLabelText(tr("%1: %2%").arg(q(ws::importStepText(p.step))).arg(percent));
                    window.setValue(percent);
                    if (hook) hook(window, p);
                }, Qt::BlockingQueuedConnection);
            }
            return !stop.load();
        };
        try {
            result.emplace(ws::importArchiveAsNewWorkspace(archive.toUtf8().toStdString(), target.toUtf8().toStdString(), ws::kDatabaseFileName,
                                                           ws::sqliteStoreOpener(), {}, std::nullopt, observer));
        } catch (...) {
            failure = std::current_exception();
        }
        done = true;
        QMetaObject::invokeMethod(&loop, &QEventLoop::quit, Qt::QueuedConnection);
    });
    while (!done.load()) loop.exec(QEventLoop::AllEvents);
    worker.join();
    window.hide();
    if (failure) std::rethrow_exception(failure);

    const auto& r = *result;
    if (!r.ok() && r.error().code == ws::kImportCancelled)
        return tr("The import was cancelled. Nothing was created and the open song is unchanged.");
    if (!r.ok())
        return tr("The archive was not imported (%1): %2 Nothing was created and the open song is unchanged.")
            .arg(q(r.error().code), q(r.error().message));
    return tr("Imported %1 checked versions and %2 assets into a new song workspace folder. Open it as a song workspace to "
              "continue there; the open song is unchanged.")
        .arg(static_cast<qulonglong>(r.value().restore.versionsChecked))
        .arg(static_cast<qulonglong>(r.value().assets));
}

}  // namespace mg::gui
