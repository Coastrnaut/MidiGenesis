#pragma once
// MG-3661: the studio's Song factory panel (owner decision 195). Four pages over the same Qt-free functions the
// `midigenesis factory` commands call: Briefs (MG-3653 pools), Sheets (MG-3654/3667 prompts, read only), Run (the
// MG-3656 batch runner, added by FactoryRunPage) and Songs (MG-3659 records, MG-3663 notes, MG-3672 decisions and
// rebuild, MG-3664 picks read only). The panel writes no file format of its own and sends nothing by itself.
// Contract: specs/3661-mg-3661-factory-panel/contracts/panel.md.
#include <QString>
#include <QWidget>
#include <functional>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/orchestration/factory_brief.h"
#include "midigenesis/orchestration/factory_songs.h"

class QComboBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QPlainTextEdit;
class QPushButton;
class QSpinBox;
class QTabWidget;
class QTableWidget;

namespace mg::gui {

class FactoryPanel : public QWidget {
    Q_OBJECT
public:
    // settingsFile: where the person's name is kept ("" = the studio's settings); tests pass a scratch file.
    explicit FactoryPanel(QWidget* parent = nullptr, const QString& settingsFile = QString());

    // Asks for a file path: save true for a file to write. Returns "" when cancelled. Default: a file dialog.
    using FilePicker = std::function<QString(const QString& title, const QString& filter, bool save)>;
    void setFilePicker(FilePicker f) { pickFile_ = std::move(f); }
    // Opens a record folder. Default: the desktop's file browser on the local folder.
    void setFolderOpener(std::function<void(const QString&)> f) { openFolder_ = std::move(f); }

    // Adds the Run page as the third tab (FactoryRunPage); the panel keeps the run folder in step with it.
    void setRunPage(QWidget* page);

    QTabWidget* tabs() const { return tabs_; }
    QString runDir() const;
    void setRunDir(const QString& dir);  // also refreshes the Songs page
    QString author() const;

    // The pool shown (the document as built, imported or opened); null when none.
    const Json& poolDocument() const { return poolDoc_; }
    bool poolChecked() const { return poolChecked_; }
    std::vector<factory::Problem> poolProblems() const { return problems_; }
    // The prompt view's text: the system prompt, a blank line and the user text (the user text alone when the sheet puts
    // everything in the user turn), byte for byte.
    QString promptText() const;
    const std::vector<factory::SongRow>& songs() const { return songs_; }
    QString notesText() const;
    QString lastStatus() const { return lastStatus_; }

    // Actions (the same as the buttons).
    void buildPool();
    void importPool();
    void openPool();
    void checkPool();
    bool savePool();
    void refreshSongs();
    bool addListeningNote();
    bool recordDecision();
    bool rebuildMidi();
    void openSongFolder();

signals:
    void statusPosted(const QString& text, bool assertive);
    void runDirChanged(const QString& dir);

private:
    static QString markSentence(const std::string& remark);  // MG-4188: the remark of the record and what to write instead
    QWidget* makeBriefsPage();
    QWidget* makeSheetsPage();
    QWidget* makeSongsPage();
    void showPool(Json doc, const QString& origin);
    void refreshPrompt();
    void songSelected();
    void post(const QString& text, bool assertive = false);
    bool refuse(const std::string& code, const std::string& message);
    int currentSong() const;
    QString pickFile(const QString& title, const QString& filter, bool save);

    QString settingsFile_;
    FilePicker pickFile_;
    std::function<void(const QString&)> openFolder_;
    QString lastStatus_;

    QTabWidget* tabs_ = nullptr;
    QLineEdit* runDir_ = nullptr;

    // Briefs
    QComboBox* profile_ = nullptr;
    QSpinBox* count_ = nullptr;
    QLineEdit* seed_ = nullptr;
    QPushButton* build_ = nullptr;
    QPushButton* import_ = nullptr;
    QPushButton* open_ = nullptr;
    QPushButton* check_ = nullptr;
    QPushButton* save_ = nullptr;
    QTableWidget* poolTable_ = nullptr;
    QListWidget* problemList_ = nullptr;
    QLabel* poolState_ = nullptr;
    Json poolDoc_;
    bool poolChecked_ = false;
    std::vector<factory::Problem> problems_;
    std::vector<factory::FactoryBrief> briefs_;  // the briefs that parse, in pool order

    // Sheets
    QListWidget* sheets_ = nullptr;
    QComboBox* briefPick_ = nullptr;
    QPlainTextEdit* prompt_ = nullptr;
    QLabel* variant_ = nullptr;

    // Songs
    QLineEdit* author_ = nullptr;
    QPushButton* refresh_ = nullptr;
    QTableWidget* songTable_ = nullptr;
    QPushButton* openFolderButton_ = nullptr;
    QPlainTextEdit* notes_ = nullptr;
    QPlainTextEdit* listen_ = nullptr;
    QLineEdit* listenWhere_ = nullptr;
    QPushButton* addListen_ = nullptr;
    QLineEdit* decisionRule_ = nullptr;
    QLineEdit* decisionValue_ = nullptr;
    QLineEdit* decisionReason_ = nullptr;
    QPushButton* addDecision_ = nullptr;
    QComboBox* rebuildChart_ = nullptr;
    QComboBox* rebuildMidi_ = nullptr;
    QComboBox* rebuildDialect_ = nullptr;
    QLineEdit* rebuildReason_ = nullptr;
    QPushButton* rebuild_ = nullptr;
    QListWidget* picks_ = nullptr;
    QLabel* songsState_ = nullptr;
    std::vector<factory::SongRow> songs_;
};

}  // namespace mg::gui
