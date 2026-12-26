#pragma once
// MG-4802: the answers of a paid AI for Generate > Compose. Each one is a file on this computer before it is checked, so a
// crash, a late Cancel or a failed Compose does not lose it; the person can read it here and make the song from it without
// another request. The files lie outside every song. Contract: specs/4802-mg-4802-paid-plan-kept/contracts/kept-plans.md.
#include <QDialog>
#include <QString>

#include <functional>
#include <string>
#include <vector>

#include "midigenesis/ai/ai.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/core/result.h"

class QLabel;
class QListWidget;
class QPushButton;

namespace mg::gui {

class AiAnswerBox;

struct KeptPlan {
    QString file;         // "" when the text is only in the window (denied, or it could not be written)
    qint64 when = 0;      // arrival, milliseconds since 1970
    bool used = false;    // its song was put in place
    std::string text;
    bool denied = false;    // a safety check refused it, so its text is never written to a file (MG-4612)
    QString savedAs = {};   // the file that the person saved it in; only for a text that is only in the window
    QString problem = {};   // why its file cannot be read
};

QString keptPlansFolder(const QString& libraryPath);  // beside the library of the person
bool canKeepPlans(const QString& folder);             // writes and removes one small file
std::vector<KeptPlan> keptPlans(const QString& folder);  // newest first; a file that cannot be read is listed with the reason
void markPlanUsed(const KeptPlan& plan);              // renames its file; a failure only means that it is offered again

// The answers of one Compose. receive() runs on the job's thread; the window reads after the job has ended.
class PlanAnswers {
public:
    explicit PlanAnswers(QString folder) : folder_(std::move(folder)) {}
    bool receive(const ai::StructuredResponse& answer);  // false: it could not be stored, so nothing more may be asked
    const std::vector<KeptPlan>& plans() const { return plans_; }

private:
    QString folder_;
    std::vector<KeptPlan> plans_;
};

// "Kept AI plans": the list, the answer and one button. It sends nothing.
class KeptPlansWindow : public QDialog {
    Q_OBJECT
public:
    using Lister = std::function<std::vector<KeptPlan>()>;
    using Maker = std::function<void(const KeptPlan&, const ai::SongPlan&)>;
    KeptPlansWindow(Lister list, Maker make, QWidget* parent);
    void refresh();
    bool mayClose();  // the studio is closing: asks about each answer that is only in the window; false: the person goes back
    QListWidget* list() const { return list_; }
    AiAnswerBox* answer() const { return box_; }
    QPushButton* makeButton() const { return make_; }
    QLabel* reasonLabel() const { return reason_; }

signals:
    void removed(const mg::gui::KeptPlan& plan);  // the person deleted it
    void savedAs(const mg::gui::KeptPlan& plan, const QString& file);  // the person saved an answer that was only in the window

private:
    void showChosen();

    Lister lister_;
    Maker maker_;
    std::vector<KeptPlan> plans_;
    QListWidget* list_;
    AiAnswerBox* box_;
    QLabel* reason_;
    QPushButton* make_;
};

}  // namespace mg::gui
