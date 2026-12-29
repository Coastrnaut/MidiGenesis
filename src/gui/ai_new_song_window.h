#pragma once
// MG-3660: Create from the main text box with no song open. The AI verbs panel works on a temporary in-memory song; no
// folder or file is written until the person applies a valid Create reply. Then a new song folder is made (in the songs
// folder, named from the description with the quick start's rule), the chart is stored there as its first version and the
// document is attached. MG-4349: the song is complete on disk before the studio asks about an unsaved song in its window, so
// Cancel there loses neither song. Close or an invalid reply writes no song. One window at a time.
// MG-4260: every Apply in this window stores the song, also that of the brief part. The window stays open, and says that the
// song is stored, while another paid answer is unsaved.
// MG-3939: when the song cannot be stored, the reply stays in the panel, and closing asks while no file holds it in full.
#include <QDialog>
#include <QString>

#include <filesystem>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include <QStringList>

#include "midigenesis/ai/api_verb_route.h"
#include "midigenesis/core/result.h"
#include "midigenesis/mgl/chart.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"

class QLabel;
class QPushButton;

namespace mg::gui {

class AiVerbPanel;
class StudioDocument;

class AiNewSongWindow : public QDialog {
    Q_OBJECT
public:
    // MG-5250: `songsFolder` is asked each time: for the line that names the folder, and when the song is saved.
    AiNewSongWindow(StudioDocument* doc, std::function<QString()> songsFolder, QWidget* parent = nullptr);
    ~AiNewSongWindow() override;

    // Create with this sentence, prepared for its preview (nothing is sent); brings the window forward.
    void prepareCreate(const QString& sentence);
    AiVerbPanel* panel() const { return panel_; }
    QString statusText() const;
    QString savedFolder() const { return saved_; }
    void showFolder();  // MG-5250: the folder may have changed in the settings
    // MG-3665: the one new-song path (also Open in the "ask for N" view): a new folder in songsFolder named from title
    // with the quick start's rule (" 2", " 3", ... until free), the chart stored there as its first version, then the
    // document attached. The reason when nothing could be stored (nothing attached). MG-4349: `notOpened` is not empty when
    // the song is stored but the window kept its own (Cancel, a failed Save): one text for the person that names the folder.
    struct StoredSong {
        QString folder;
        QString notOpened;
    };
    // MG-4146: `model` names the AI that wrote the chart: the first version is then the person's approval naming that
    // model (shown and exported as AI work); without it the chart is stored as the person's file import.
    // MG-5284 (FR-009): `storing` is called with the new song's id once its folder is made and before the song is written (the
    // first step of the `song-stored` mark).
    using Storing = std::function<void(const std::string& songId)>;
    static Result<StoredSong> storeChartSong(StudioDocument* doc, const QString& songsFolder, const QString& title,
                                             const std::string& chartText, chart::Dialect dialect, const std::string& writer,
                                             const std::optional<ws::ProviderRef>& model = std::nullopt, const Storing& storing = {});
    // MG-5284 (N4): where a New song window also looks for the song that an incomplete `song-stored` mark names: the studio's
    // recent songs (locations). Set once by the studio; without it only the songs folder is looked at.
    static void setRecentSongsSource(std::function<QStringList()> recent);

signals:
    void songStored(const QString& folder);  // the new song is attached and holds the chart
    void songKept(const QString& folder, const QString& text);  // MG-4349: it holds the chart and is not attached

public slots:
    void done(int result) override;  // MG-4803: closed for good: the answers the person let go are gone
    void reject() override;  // MG-4260: Close, Escape and the window's X; asks before a paid answer is lost

protected:
    bool event(QEvent* e) override;

private:
    // A free song folder in songsFolder named from title (made, not attached); fails when a song is already open.
    static Result<QString> newFolder(StudioDocument* doc, const QString& songsFolder, const QString& title);
    // MG-4349 for both kinds of song: `write` fills the new folder's song and the folder is closed, then the document is
    // attached (StoredSong::notOpened when that fails). chart: `write` imports a chart (for the message when it fails).
    static Result<StoredSong> storeSong(StudioDocument* doc, const QString& songsFolder, const QString& title,
                                        const std::function<Status(ws::WorkspaceService&)>& write, bool chart, const Storing& storing = {});
    // MG-5284 (FR-009, T024): when the window is made, the newest usable answer of a new song that was never stored, with the count
    // and the folder in the status line; incomplete marks resolved first (N4), taken files given back under FR-009's rule.
    void offerNewSongAnswers();
    std::map<std::string, QString> resolveStoringMarks(const std::filesystem::path& folder, std::vector<ai::apiroute::UnusedAnswer>& answers);
    bool mayCloseNow();
    void notStored(const QString& reason);
    void store(const QString& sentence, bool wholeChart);

    StudioDocument* doc_;
    std::function<QString()> songsFolder_;
    ws::MemoryWorkspaceStore staging_;
    std::optional<ws::WorkspaceService> svc_;
    AiVerbPanel* panel_ = nullptr;
    QLabel* status_ = nullptr;
    QLabel* place_ = nullptr;
    // MG-5250: an applied song that could not be saved: it is still in memory, so it can be saved without a new request.
    struct Unsaved {
        QString sentence;
        bool wholeChart = false, ofVerb = false;
    };
    std::optional<Unsaved> unsaved_;
    QPushButton* save_ = nullptr;
    QString saved_;
};

}  // namespace mg::gui
