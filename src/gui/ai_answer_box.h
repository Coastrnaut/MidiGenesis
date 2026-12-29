#pragma once
// MG-4260: the AI's answer as it came. The AI verbs panel gives every received answer to this box. It says where the
// answer is stored, saves it as a file when the person asks, and asks before a paid answer, or one that nobody could use, is
// lost. An answer that was not used (MG-3939) is shown, and can be hidden, copied and deleted. The box never
// stores anything by itself. Rules: specs/4260-mg-4260-ai-new-song-kept-with-remarks/data-model.md.
// MG-5292: the Session tab and Compose with AI show an answer here that the song could not store.
#include <QPointer>
#include <QString>
#include <QStringList>
#include <QWidget>

#include <functional>
#include <optional>
#include <string>
#include <utility>

class QLabel;
class QPlainTextEdit;
class QPushButton;

namespace mg::ai {
struct UnusedAnswer;
}

namespace mg::gui {

class AiAnswerBox : public QWidget {
    Q_OBJECT
public:
    struct Answer {
        std::string text;     // the bytes as they came
        std::string callId;   // for the suggested file name
        bool paid = false;    // from a real AI (a subscription's too), not from a stand-in
        QString routeFile;    // the file that holds all of it, written by the route ("" when there is none)
        bool storeFailed = false;  // MG-5231: the route tried to store it and couldn't
        bool heldInSong = false;   // MG-5293: the song's record of the run holds all of it, but only this box can show it
    };
    enum class Choice { Save, Discard, GoBack };
    enum class Leave { Cancel, Send, Close };  // what would drop the answer
    using QuestionRunner = std::function<bool(const QString& question)>;    // MG-3939: true = go on; empty: a message box
    using DropRunner = std::function<Choice()>;                             // the question; empty: a message box
    using SavePathRunner = std::function<QString(const QString& suggested)>;  // where to save; empty: a file dialog

    explicit AiAnswerBox(QWidget* parent = nullptr);

    void setAnswer(Answer answer);
    void clear();
    bool hasAnswer() const { return answer_.has_value(); }
    const std::string& bytes() const;  // "" without an answer
    void setUnused();                  // refused, or not storable, or not applied after all: shown, and offered to the person
    bool unused() const { return answer_ && unused_; }
    void resultGone();                 // the preview was closed another way: a paid answer stays, as unused
    bool textOpen() const;
    QString shownText() const;
    QString whereText() const;
    QString privateText() const;  // whether it holds e-mail addresses, file paths or keys; shown above Save, and in the question
    QString routeFile() const { return answer_ ? answer_->routeFile : QString(); }

    void setApplied(bool on);
    bool applied() const { return applied_; }
    void setKeptInSong(bool on);  // its edit is a kept candidate of the song
    // The song itself is only in memory (the new-song window): neither applied nor kept in it makes the answer safe.
    void setSongInMemory(bool on) { songInMemory_ = on; }
    void songStored();  // MG-4803: the song in memory that this answer was applied to has its folder now
    // The draft line of the open song that holds the song of this answer ("" when none does); said in whereText.
    void setDraftLine(const QString& line);
    static QStringList checkNotes(const ai::UnusedAnswer& answer);  // MG-5293: refused by a safety check, or a server's raw reply
    void setCopyNote(const QString& note);             // what the song's encrypted transcripts did with it

    void setSavedFile(const QString& path);            // where the person saved this answer earlier

    bool save();  // asks for a place and writes the bytes; false when nothing was written
    // Whether the answer may be dropped now; asks the person when it would be lost. Closing leaves a kept candidate in the song.
    bool mayDrop(Leave how);
    // MG-4803: the answer that mayDrop let go is gone now. Until then it is still here, so the record doesn't call it dropped.
    void letGo();

    void setQuestionRunner(QuestionRunner runner) { questionRunner_ = std::move(runner); }
    void setDropRunner(DropRunner runner) { dropRunner_ = std::move(runner); }
    void setSavePathRunner(SavePathRunner runner) { savePathRunner_ = std::move(runner); }

signals:
    void aboutToAsk();                 // MG-5292: the question whether the answer may be lost comes next; its tab comes to the front
    void said(const QString& status);  // what Copy and Delete did
    void saved(const QString& file);   // save() wrote it
    // MG-4803: once per answer: it is safe now, or the person let it go. `way` is one of ai::apiroute's (in_song, file, ...).
    void kept(const std::string& callId, const std::string& way);

private:
    void updateWhere();
    void updateControls();
    bool onDisk() const;  // a file holds all of it now
    // MG-5231 FR-006: a stored answer of the Claude API route is marked used (its file renamed); Delete then removes that file.
    void markUsed();
public:
    void markSeen() { markUsed(); }  // MG-5231 FR-016: a text that can't be applied was shown once
    // MG-5231 FR-017: marks the stored answer used before it is applied or kept; false when another window used it already.
    bool takeForUse();
    void giveBackUse();  // applying or keeping failed after takeForUse: the mark is taken back
private:
    void tellKept(const char* way);
    bool toldKept_ = false, mayGo_ = false;  // mayGo_: the person agreed to lose it, or nobody needs to be asked
    void remove();        // the person's Delete: the text here and the route's file
    Choice ask();

    std::optional<Answer> answer_;
    bool applied_ = false, keptInSong_ = false, unused_ = false, songInMemory_ = false, tookUse_ = false;
    QString savedFile_, saveError_, copyNote_, draftLine_;
    DropRunner dropRunner_;
    QuestionRunner questionRunner_;
    SavePathRunner savePathRunner_;
    QLabel *where_ = nullptr, *private_ = nullptr;
    QPlainTextEdit* text_ = nullptr;
    QPushButton *save_ = nullptr, *show_ = nullptr, *copy_ = nullptr, *delete_ = nullptr;
};

// MG-5292: a tab whose service `keeper` holds an answer that nothing could store. The box shows it, Delete drops it there too, and the
// service asks the box before its next request to a model.
template <class Keeper>
void showUnstoredAnswer(AiAnswerBox* box, Keeper* keeper) {
    const auto show = [box, keeper] {
        box->clear();
        if (const auto& answer = keeper->unstoredAnswer()) {
            box->setAnswer(*answer);
            box->setUnused();
            box->setCopyNote(keeper->unstoredAnswerNote());
        }
    };
    QObject::connect(keeper, &Keeper::unstoredAnswerChanged, box, show);
    QObject::connect(box, &AiAnswerBox::said, keeper, [box, keeper] {
        if (!box->hasAnswer()) keeper->dropUnstoredAnswer();
    });
    keeper->setAnswerDropCheck([box = QPointer<AiAnswerBox>(box)] { return !box || box->mayDrop(AiAnswerBox::Leave::Send); });
    show();
}

}  // namespace mg::gui
