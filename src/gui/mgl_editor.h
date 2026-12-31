#pragma once
// MGL studio editor (MG-162): plain-text plan editor with lexer-based highlighting, context completion, live diagnostics,
// a generator-free preview and reversible apply. All language logic is in the Qt-free core (midigenesis/mgl/editor.h);
// apply goes through StudioDocument::apply (one undo step) and compiles over the open composition whenever it holds a lock,
// so the compiler keeps locks exactly or refuses. Contract: specs/162-mg-162-mgl-studio-editor/contracts/editor.md.
#include <QSyntaxHighlighter>
#include <QTextCharFormat>
#include <QWidget>
#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "document.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/diagnostic.h"
#include "midigenesis/mgl/editor.h"

class QCompleter;
class QLabel;
class QListWidget;
class QPlainTextEdit;
class QPushButton;
class QSpinBox;
class QStringListModel;
class QTimer;

namespace mg::gui {

class MglHighlighter : public QSyntaxHighlighter {
    Q_OBJECT
public:
    explicit MglHighlighter(QTextDocument* doc);
    static QTextCharFormat formatFor(mgl::HighlightKind k);

protected:
    void highlightBlock(const QString& text) override;
};

class MglEditorPanel : public QWidget {
    Q_OBJECT
public:
    explicit MglEditorPanel(StudioDocument* doc, QWidget* parent = nullptr);

    QPlainTextEdit* textEdit() const { return text_; }
    QListWidget* diagnosticsList() const { return list_; }
    QPlainTextEdit* previewView() const { return preview_; }
    QPushButton* applyButton() const { return applyBtn_; }
    QSpinBox* seedBox() const { return seed_; }
    QCompleter* completer() const { return completer_; }
    MglHighlighter* highlighter() const { return highlighter_; }

    void setPlanText(const QString& text);
    void setAppliedText(const QString& text);  // MG-5220: a version was made from exactly this text, so it is no draft; empty: none
    // MG-4469: shows the plan text that the song has for the branch in the window. Nothing is written; what was found out about the text before
    // goes, its undo steps too. A text that the song doesn't have (`keepShown`) is offered below the editor instead of being dropped.
    void showStored(const QString& text, bool keepShown = false);
    void forgetTextUndo();  // after a switch of branch: Undo in the editor never brings the other branch's text back
    QString planText() const;
    void setSeed(int seed);
    std::uint64_t seed() const;

    // Synchronous check (also run 400 ms after the last edit). Returns true when the plan has no errors.
    bool check();
    // Replaces the text by its canonical form when the plan is valid; otherwise mgl.editor.invalid_plan, text unchanged.
    bool formatPlan();
    // Generator-free preview; records the (plan, composition) revision that Apply requires.
    bool previewPlan();
    // Compiles with the seed and replaces the composition as one undo step. Refused (nothing changes) when the plan is
    // invalid, when there is no current preview (mgl.editor.stale_preview, a fresh preview is shown) or by the compiler.
    bool applyPlan();
    // Computes completion for the word at the caret and shows the popup; returns the candidate texts.
    QStringList completeAtCursor();
    // Moves the caret to the location of a diagnostics row.
    void activateDiagnostic(int row);
    // MG-1397: applies the MG-750 text fix of a diagnostics row as one undo step (only the fix's edit ranges change), then
    // checks at once. Refused, text unchanged: mgl.editor.no_fix (no row or no text fix), mgl.editor.stale_fix (the text
    // changed since the diagnostics were computed), or the core's fix.range / fix.overlap / fix.form.
    bool applyFix(int row);
    QPushButton* fixButton() const { return fixBtn_; }
    // MG-2708: shows in the preview area what the row's fix would change (lines, metre, locked music, notes) over the open song,
    // for the bars of the section whose lines hold the caret, else for the whole song. Changes neither the text nor the song.
    // False when nothing could be shown; a fix that is not safe is shown and named in the status line.
    bool previewFix(int row);
    QPushButton* previewFixButton() const { return previewFixBtn_; }
    // Hands the text to the song as its draft for the next checkpoint; what the song refuses is said beside the plan state.
    void offerDraft();
    // MG-4942, MG-5019: the text that somebody typed and that neither a song nor the piece has; none when it is empty or stored.
    std::optional<QString> textOnlyHere() const;
    QString textAside() const { return aside_; }  // MG-4469: the text that another one replaced; only this window holds it
    // MG-328: saves the editor text as the workspace draft "mgl.source" (never the accepted plan); refused without a
    // workspace. planStateText() describes the accepted/detached plan and whether the editor text is an uncompiled draft.
    bool saveDraft();
    QString planStateText() const;
    QPushButton* saveDraftButton() const { return saveDraftBtn_; }
    // MG-464: true while a compile that would replace hand-edited music (or music without an accepted plan) waits for
    // the second Apply; cleared by any source edit, and superseded when the source, song version or seed changes.
    bool confirmationPending() const { return !armedKey_.empty(); }

    const std::vector<mgl::Diagnostic>& diagnostics() const { return diags_; }
    bool hasCurrentPreview() const;
    QString statusText() const;
    int debounceMs() const { return 400; }

signals:
    void checked(bool ok);
    void applied();

protected:
    bool eventFilter(QObject* obj, QEvent* ev) override;

private:
    StudioDocument* doc_;
    QPlainTextEdit* text_;
    QListWidget* list_;
    QPlainTextEdit* preview_;
    QPushButton *checkBtn_, *formatBtn_, *previewBtn_, *applyBtn_, *completeBtn_, *saveDraftBtn_, *fixBtn_, *previewFixBtn_;
    QString appliedText_;         // MG-5220
    QLabel* planState_;           // MG-328
    bool unstored_ = false;       // MG-4942: typed, and in no draft
    bool showing_ = false;        // setPlanText puts in a text of the program
    QString refusal_;             // MG-5023: why the song did not take the text as a draft; empty: it did
    QString previewToken_;        // MG-328: document revision token at the last preview
    QSpinBox* seed_;
    QLabel* status_;
    QTimer* debounce_;
    MglHighlighter* highlighter_;
    QCompleter* completer_;
    QStringListModel* completionModel_;
    std::vector<mgl::Diagnostic> diags_;
    QString checkedText_;          // MG-1397: the text diags_ were computed from
    std::string previewRevision_;  // empty = no preview
    std::string armedKey_;         // MG-464: confirmation key of the pending replace confirmation (transient)
    bool lastOk_ = false;
    std::size_t completionFrom_ = 0, completionTo_ = 0;  // UTF-16 positions of the word being completed

    std::optional<std::string> currentRevision() const;  // revision of (parsed plan, composition); none if invalid
    const Composition* lockBase() const;                  // the composition when it holds locks, else null
    // MG-3933: the song that `plan` makes with the chosen seed, over the open song when that has locks. When it would change
    // something locked, there is no song but the problem "locks.refused" with the reason of the check before saving.
    mgl::CompileResult compileChecked(const mgl::Document& plan) const;
    void showDiagnostics(const std::vector<mgl::Diagnostic>& ds);
    void refuse(const std::string& code, const std::string& message, const std::string& hint = {});
    void setStatus(const QString& s);
    void insertCompletion(const QString& text);
    void refreshPlanState();
    void showAside();
    void useAside();
    QLabel* asideText_;     // MG-4469: the text that another one replaced, kept until the window is closed
    QPushButton* asideUse_;
    QString aside_;
    bool filling_ = false;  // MG-4469: a stored text is being shown: nothing is typed
    const mgl::Fix* textFixOf(int row) const;  // MG-1397: the row's fix when every edit is a text edit
    void refreshFixButton();
    std::pair<int, int> barsAtCaret() const;  // MG-2708: first and last bar of the section at the caret, or 0 and 0
};

}  // namespace mg::gui
