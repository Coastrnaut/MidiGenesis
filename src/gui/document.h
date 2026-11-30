#pragma once
// Studio document model (MG-107, MG-122): owns the composition, undo history, file path, dirty state and the
// recovery journal. Widgets observe it through the changed() signal and mutate it through apply().
#include <QObject>
#include <QString>
#include <functional>
#include <optional>

#include "midigenesis/core/project.h"
#include "midigenesis/generators/song.h"

namespace mg::gui {

class StudioDocument : public QObject {
    Q_OBJECT
public:
    explicit StudioDocument(QObject* parent = nullptr);
    const Composition& comp() const { return comp_; }
    // Applies a mutation as one undoable step; returns false (and leaves the document unchanged) on failure.
    bool apply(const QString& label, const std::function<Status(Composition&)>& op, QString* error = nullptr);
    void setComposition(const Composition& c, const QString& label);
    bool canUndo() const { return history_.canUndo(); }
    bool canRedo() const { return history_.canRedo(); }
    void undo();
    void redo();
    bool dirty() const { return dirty_; }
    QString path() const { return path_; }
    // Forgets the file path so the next Save asks for a location (New, or material opened from a bundle).
    void detachPath() { path_.clear(); }
    // The compose request that generated the composition (stored like the CLI in metadata["request"], so it
    // survives save/load and undo). Empty for hand-made or imported material.
    std::optional<gen::ComposeRequest> composeRequest() const;
    Status save(const QString& path);
    Status load(const QString& path);
    // Recovery journal (autosave). Cleared on successful save and on clean shutdown.
    void setJournalPath(const QString& p) { journalPath_ = p; }
    QString journalPath() const { return journalPath_; }
    Status autosave();
    bool hasRecovery() const;
    Status recover();
    void clearJournal();

signals:
    void changed();

private:
    Composition comp_;
    UndoHistory history_{200};
    QString path_, journalPath_;
    bool dirty_ = false;
};

}  // namespace mg::gui
