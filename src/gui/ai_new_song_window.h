#pragma once
// MG-3660: Create from the main text box with no song open. The AI verbs panel works on a temporary in-memory song; no
// folder or file is written until the person applies a valid Create reply. Then a new song folder is made (in the songs
// folder, named from the description with the quick start's rule), the document is attached there and the chart is
// stored as its first version; the window closes. Close or an invalid reply writes no song. One window at a time.
// MG-4260: every Apply in this window stores the song, also that of the brief part. The window stays open, and says that the
// song is stored, while another paid answer is unsaved.
// MG-3939: when the song cannot be stored, the reply stays in the panel, and closing asks while no file holds it in full.
#include <QDialog>
#include <QString>

#include <memory>
#include <optional>

#include "midigenesis/core/result.h"
#include "midigenesis/mgl/chart.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"

class QLabel;

namespace mg::gui {

class AiVerbPanel;
class StudioDocument;

class AiNewSongWindow : public QDialog {
    Q_OBJECT
public:
    AiNewSongWindow(StudioDocument* doc, QString songsFolder, QWidget* parent = nullptr);
    ~AiNewSongWindow() override;

    // Create with this sentence, prepared for its preview (nothing is sent); brings the window forward.
    void prepareCreate(const QString& sentence);
    AiVerbPanel* panel() const { return panel_; }
    QString statusText() const;
    QString savedFolder() const { return saved_; }
    // MG-3665: the one new-song path (also Open in the "ask for N" view): a new folder in songsFolder named from title
    // with the quick start's rule (" 2", " 3", ... until free), the document attached there and the chart stored as its
    // first version. Returns the folder, or the reason (nothing attached when the folder cannot be made).
    static Result<QString> storeChartSong(StudioDocument* doc, const QString& songsFolder, const QString& title,
                                          const std::string& chartText, chart::Dialect dialect, const std::string& writer);

signals:
    void songStored(const QString& folder);  // the new song is attached and holds the chart

public slots:
    void reject() override;  // MG-4260: Close, Escape and the window's X; asks before a paid answer is lost

private:
    static Result<QString> newFolder(StudioDocument* doc, const QString& songsFolder, const QString& title);  // made and attached
    bool mayCloseNow();
    void notStored(const QString& reason);
    void store(const QString& sentence, bool wholeChart);

    StudioDocument* doc_;
    QString songsFolder_;
    ws::MemoryWorkspaceStore staging_;
    std::optional<ws::WorkspaceService> svc_;
    AiVerbPanel* panel_ = nullptr;
    QLabel* status_ = nullptr;
    QString saved_;
};

}  // namespace mg::gui
