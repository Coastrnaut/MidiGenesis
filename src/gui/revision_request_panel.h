#pragma once
// MG-505 revision request panel: the person asks for a change to one stored candidate over a region (bars, tracks) -
// either a typed offline edit applied now, or a request in words for a provider profile. The exact text a provider
// would receive (region notes only, plus the annotation note or preference reasons only when ticked) is previewed with
// its size and fingerprint. Save and apply / Save and send stores the request first; sending asks the host's consent
// check and hands the exact payload to the host's provider sender (the provider factory); without a sender the provider
// route is unavailable. The result is always a new candidate; the original is unchanged. The task's requests are listed
// with their state, including "sent, outcome unknown" which is never resent without the person's acknowledgement.
// The host's sender runs on a worker thread; the dispatch is recorded before and finished after on the UI thread
// (store access stays on the thread that owns the song), and revisionFinished reports the outcome.
// MG-4956: with a store opener the worker stores the outcome itself, through a connection of its own, so a paid answer is
// in the song also when this panel, its window or the open song is gone. This panel stores only when the worker could not.
// While an answer is awaited, no panel of this program sends the same request again.
// MG-3945: when the request goes to another profile, model or mock flag than the one that made the candidate, the
// "Role model change" area above the preview holds the core's MG-2515 line; a send whose line was not on screen when the
// send was asked for is refused once (nothing saved or sent) and the line is shown.
#include <functional>
#include <memory>

#include <QString>
#include <QStringList>
#include <QWidget>

#include "midigenesis/orchestration/revision_request.h"

class QCheckBox;
class QComboBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QPlainTextEdit;
class QPushButton;
class QSpinBox;

namespace mg::gui {

class RevisionRequestPanel : public QWidget {
    Q_OBJECT
public:
    using Sender = std::function<Result<orch::RevisionReply>(const orch::RevisionDispatch&)>;
    using ConsentCheck = std::function<bool(const QString& profile, const QString& payload)>;
    using ChargeAcknowledgement = std::function<bool(const QString& question)>;

    // MG-4956: opens the song's store on the calling thread. Asked for before each send, because the song may be closed
    // when the answer arrives.
    using StoreOpener = std::function<Result<std::unique_ptr<ws::WorkspaceStore>>()>;

    explicit RevisionRequestPanel(ws::WorkspaceService& song, QWidget* parent = nullptr);
    void setSender(Sender sender);  // the host's provider path; none = provider route unavailable
    void setStoreOpener(std::function<StoreOpener()> opener);  // none = the outcome is stored by this panel only
    void setConsentCheck(ConsentCheck check);
    void setChargeAcknowledgement(ChargeAcknowledgement ack);
    bool setCandidate(const QString& recordHash);
    void setText(const QString& text);
    void setBars(int fromBar, int toBar);
    void setTracks(const QStringList& names);
    void setOfflineEdit(orch::NativeCorrectionKind kind, int amount);
    void setProvider(const QString& profile, const QString& model, bool mock);
    void setInclude(bool annotation, bool preferenceReasons);
    QString previewText();  // refreshes and returns the payload preview
    // Save, then apply (offline: true when a child was stored) or start a send (provider: true when the send started;
    // revisionFinished follows).
    bool submit();
    bool resend(const QString& requestId);  // provider: an uncertain or saved request, with acknowledgement
    bool busy() const { return busy_; }
    QString lastChild() const { return lastChild_; }
    QStringList requestLines() const;
    QString statusText() const;
    QString modelChangeText() const;  // MG-3945: the "Role model change" area; empty when nothing changes

signals:
    void revisionFinished(bool stored);

private:
    orch::RevisionRequestSpec spec() const;
    bool send(const QString& requestId, bool acknowledge);
    void refreshList();
    QString modelChangeLine(const QString& candidate, const QString& profile, const QString& model, bool mock) const;
    bool modelChangeGate(const QString& candidate, const QString& profile, const QString& model, bool mock, const QString& shown);

    ws::WorkspaceService* song_;
    Sender sender_;
    std::function<StoreOpener()> storeOpener_;
    ConsentCheck consent_;
    ChargeAcknowledgement ack_;
    QString parent_, lastChild_;
    ws::TaskId task_;
    bool have_ = false;
    QLabel* parentLabel_ = nullptr;
    QLabel* modelChange_ = nullptr;
    QLineEdit* text_ = nullptr;
    QSpinBox* fromBar_ = nullptr;
    QSpinBox* toBar_ = nullptr;
    QLineEdit* tracks_ = nullptr;
    QComboBox* route_ = nullptr;
    QComboBox* editKind_ = nullptr;
    QSpinBox* amount_ = nullptr;
    QLineEdit* profile_ = nullptr;
    QLineEdit* model_ = nullptr;
    bool mock_ = false;
    bool busy_ = false;
    QCheckBox* includeNote_ = nullptr;
    QCheckBox* includeReasons_ = nullptr;
    QPlainTextEdit* preview_ = nullptr;
    QPushButton* submit_ = nullptr;
    QListWidget* requests_ = nullptr;
    QLabel* status_ = nullptr;
};

}  // namespace mg::gui
