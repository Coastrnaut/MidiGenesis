#pragma once
// MG-487 payload inspector: shows the actual minimized wire payload of the next provider request (destination,
// provider, model, policy decision, retention summary, headers with credentials masked, the exact body after
// redaction, the redaction report and the SHA-256 digest that the approval binds) and the sharing toggles. Changing a
// toggle re-renders the payload through the caller's renderer, so only what is shown can be approved. "Do not send" is
// the default button; nothing is sent from this dialog.
#include <QDialog>
#include <functional>

#include "midigenesis/qt/payload.h"

class QCheckBox;
class QLabel;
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

private:
    void rerender();
    Renderer renderer_;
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
