#pragma once
// MG-4260: the AI's answer as it came. The AI verbs panel gives every received answer to this box. It says where the
// answer is stored, saves it as a file when the person asks, and asks before a paid answer with music is lost. It never
// stores anything by itself. Rules: specs/4260-mg-4260-ai-new-song-kept-with-remarks/data-model.md.
#include <QString>
#include <QWidget>

#include <functional>
#include <optional>
#include <string>

class QLabel;
class QPlainTextEdit;
class QPushButton;

namespace mg::gui {

class AiAnswerBox : public QWidget {
    Q_OBJECT
public:
    struct Answer {
        std::string text;     // the bytes as they came
        std::string callId;   // for the suggested file name
        bool music = false;   // it is for a song or an edit
        bool paid = false;    // from a real AI (a subscription's too), not from a stand-in
        QString routeFile;    // the file in which the route stored it ("" when it stored none)
    };
    enum class Choice { Save, Discard, GoBack };
    using DropRunner = std::function<Choice()>;                             // the question; empty: a message box
    using SavePathRunner = std::function<QString(const QString& suggested)>;  // where to save; empty: a file dialog

    explicit AiAnswerBox(QWidget* parent = nullptr);

    void setAnswer(Answer answer);
    void clear();
    bool hasAnswer() const { return answer_.has_value(); }
    const std::string& bytes() const;  // "" without an answer
    void openText();                   // shows the whole answer (after any refusal)
    bool textOpen() const;
    QString shownText() const;
    QString whereText() const;

    void setMusic(bool on);
    void setApplied(bool on) { applied_ = on; }
    bool applied() const { return applied_; }
    void setKeptInSong(bool on) { keptInSong_ = on; }  // its edit is a kept candidate of the song
    void setCopyNote(const QString& note);             // what the song's encrypted transcripts did with it

    bool save();  // asks for a place and writes the bytes; false when nothing was written
    // Whether the answer may be dropped now; asks the person when it would be lost. candidateStays: the action leaves a
    // kept candidate in the song (closing does; Cancel and the next Prepare discard it).
    bool mayDrop(bool candidateStays);

    void setDropRunner(DropRunner runner) { dropRunner_ = std::move(runner); }
    void setSavePathRunner(SavePathRunner runner) { savePathRunner_ = std::move(runner); }

private:
    void updateWhere();
    Choice ask();

    std::optional<Answer> answer_;
    bool applied_ = false, keptInSong_ = false;
    QString savedFile_, saveError_, copyNote_;
    DropRunner dropRunner_;
    SavePathRunner savePathRunner_;
    QLabel* where_ = nullptr;
    QPlainTextEdit* text_ = nullptr;
    QPushButton* save_ = nullptr;
};

}  // namespace mg::gui
