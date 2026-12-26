#pragma once
// MG-4850: a batch of songs that the end of a Windows session paused, or that waited then, is named again at the next start of the
// studio. Nobody was asked about it, so it must not drop out of sight. Nothing is sent from here.
#include <QObject>
#include <QPointer>
#include <QSettings>
#include <QString>
#include <QStringList>

#include <functional>
#include <memory>

class QMainWindow;
class QToolButton;

namespace mg::gui {

// Keeps the folder of a batch in the person's settings until the batch is finished or the person puts the notice away.
// true: it was not kept before.
bool rememberHeldBatch(QSettings& settings, const QString& folder, bool runPage);
void forgetHeldBatch(QSettings& settings, const QString& folder, bool runPage);  // the session didn't end after all

class FactoryBatchNotice : public QObject {
    Q_OBJECT
public:
    using Settings = std::function<std::unique_ptr<QSettings>()>;
    FactoryBatchNotice(QMainWindow* window, Settings settings);  // looks once; a button in the status bar only when there is something to say

private:
    void open();

    QMainWindow* window_;
    Settings settings_;
    QStringList texts_;
    QPointer<QToolButton> button_;
};

}  // namespace mg::gui
