#pragma once
// Studio 2.0 shared presentation layer, Qt adapter (MG-392). Owns the Qt-free mg::shell::PresentationModel and
// CommandDispatcher of one studio window and keeps the model's song view equal to the studio document: it publishes the
// document's revision token, its current song (non-owning) and the read-only state at construction and after every
// StudioDocument::changed. It owns no music; the document (legacy) or the song workspace (attached, MG-327) does.
#include <QObject>
#include <QString>
#include <optional>

#include "midigenesis/shell/commands.h"
#include "midigenesis/shell/presentation.h"

namespace mg::gui {

class StudioDocument;

class ShellPresentation : public QObject {
    Q_OBJECT
public:
    explicit ShellPresentation(StudioDocument* doc, QObject* parent = nullptr);
    mg::shell::PresentationModel& model() { return model_; }
    const mg::shell::PresentationModel& model() const { return model_; }
    mg::shell::CommandDispatcher& dispatcher() { return dispatcher_; }
    // Dispatches `id`; on refusal stores the message (lastRefusal()) and emits commandRefused. Disabled commands are
    // refused silently (no message), as a disabled menu entry would do nothing.
    bool dispatch(const QString& id, mg::shell::CommandSource source, std::optional<QString> expectedRevision = std::nullopt);
    QString lastRefusal() const { return lastRefusal_; }
    QString revision() const { return QString::fromStdString(model_.current().revision); }

public slots:
    void republish();  // publishes the document's current revision (no-op when unchanged)

signals:
    void songPublished(const QString& revision);
    void viewStateChanged();
    void commandRefused(const QString& id, const QString& code, const QString& message);

private:
    StudioDocument* doc_;
    mg::shell::PresentationModel model_;
    mg::shell::CommandDispatcher dispatcher_{model_};
    QString lastRefusal_;
};

}  // namespace mg::gui
