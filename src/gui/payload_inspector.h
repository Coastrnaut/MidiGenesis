#pragma once
// MG-487 payload inspector: shows the actual minimized wire payload of the next provider request (destination,
// provider, model, policy decision, retention summary, headers with credentials masked, the exact body after
// redaction, the redaction report and the SHA-256 digest that the approval binds) and the sharing toggles. Changing a
// toggle re-renders the payload through the caller's renderer, so only what is shown can be approved. "Do not send" is
// the default button; nothing is sent from this dialog.
// MG-3941: with an excluded-bars source the dialog also lists the bars the request leaves out (the core MG-2531 listing,
// checked against the request's context with checkExcludedBars on every render); a listing that cannot be made or does
// not match disables Send. Without a source the dialog is unchanged.
#include <QDialog>
#include <QStringList>
#include <functional>

#include "midigenesis/ai/excluded_bars.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/qt/payload.h"

class QCheckBox;
class QLabel;
class QListWidget;
class QPlainTextEdit;
class QPushButton;

namespace mg::gui {

class PayloadInspectorDialog : public QDialog {
    Q_OBJECT
public:
    // Builds the preview for the given sharing choices (title, track names); must not perform I/O.
    using Renderer = std::function<qt::PayloadPreview(bool shareTitle, bool shareTrackNames)>;

    explicit PayloadInspectorDialog(QWidget* parent = nullptr);
    void setRenderer(Renderer r);
    void setSharing(bool shareTitle, bool shareTrackNames);  // re-renders
    bool shareTitle() const;
    bool shareTrackNames() const;
    const qt::PayloadPreview& preview() const { return preview_; }
    QString previewText() const;
    bool sendChosen() const { return send_; }  // true only after "Send this payload"
    void chooseSend();                          // as if "Send this payload" was clicked
    void chooseCancel();                        // as if "Do not send" was clicked

    // MG-3941 (contracts/excluded-bars-section.md in specs/3941-mg-3941-studio-payload-excluded-bars).
    struct ExcludedBarsInput {
        mg::Result<mg::ai::ExcludedBarListing> listing = mg::Error{"excluded.none", "no listing"};
        mg::Json context;  // the request's scoped context; null: the check cannot pass
        int songBars = 0;
    };
    // Same sharing choices as the renderer; must not perform I/O.
    using ExcludedBarsSource = std::function<ExcludedBarsInput(bool shareTitle, bool shareTrackNames)>;
    void setExcludedBarsSource(ExcludedBarsSource s);  // re-renders
    bool excludedBarsShown() const;
    QStringList excludedBarRows() const;
    QString excludedBarsText() const;
    static QString excludedBarRowText(const mg::ai::ExcludedBarRow& row);

private:
    void rerender();
    bool renderExcludedBars();  // false: Send must stay unavailable
    Renderer renderer_;
    ExcludedBarsSource excluded_;
    QLabel* excludedTitle_ = nullptr;
    QListWidget* excludedList_ = nullptr;
    QLabel* excludedText_ = nullptr;
    qt::PayloadPreview preview_;
    bool send_ = false;
    QLabel* summary_ = nullptr;
    QPlainTextEdit* text_ = nullptr;
    QCheckBox* shareTitle_ = nullptr;
    QCheckBox* shareTracks_ = nullptr;
    QPushButton* sendButton_ = nullptr;
    QPushButton* cancelButton_ = nullptr;
};

}  // namespace mg::gui
