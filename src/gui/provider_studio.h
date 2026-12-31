#pragma once
// MG-292 Provider studio: one panel for the model provider workflow. Mode (Offline by default, Mock demo, Local server,
// Claude), consent state and revocation (MG-171), credentials and accounts shown masked only with a manual Switch
// account (MG-169/MG-172 amendment; automatic failover only on 401/403, never on 429/spend/529), model status with an
// explicit "Check status" action, cost (user prices, worst-case estimate, session budget; MG-176) and transcript
// settings (retention off by default, sharing; MG-179).
//
// Nothing is contacted on construction, while idle or while settings are edited: the panel creates no network object,
// and its only timer (MG-4173, every 60 minutes) deletes expired local transcripts. Every Local/Claude action asks for consent for the exact destination and model first (stricter
// than the adapter minimum), then runs the shared MG-482 pipeline: validation -> audit -> privacy filter -> budget ->
// (Claude: account failover) -> adapter. Mock mode
// uses an in-process scripted provider and is always labelled as not a real model.
#include <QPointer>
#include <QDateTime>
#include <QMap>
#include <QString>
#include <QStringList>
#include <QWidget>
#include <functional>
#include <memory>
#include <optional>
#include <vector>

#include "midigenesis/ai/batch_send.h"
#include "midigenesis/ai/budget.h"
#include "midigenesis/ai/keyfile.h"
#include "midigenesis/ai/uncached_equivalent.h"
#include "midigenesis/qt/consent.h"
#include "midigenesis/qt/provider_factory.h"
#include "midigenesis/qt/studioprefs.h"
#include "midigenesis/qt/transcripts.h"

class QAbstractSpinBox;
class QCheckBox;
class QComboBox;
class QDoubleSpinBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QSpinBox;
class QTimer;

namespace mg::gui {

class ModelManager;
class NoLimitField;

class ProviderStudio : public QWidget {
    Q_OBJECT
public:
    enum class Mode { Offline, Mock, Local, Claude };
    enum class Outcome { Done, Failed, ConsentDeclined, Gated, Mock, PayloadDeclined };
    // MG-487 payload inspector: builds the exact preview for the given sharing choices (no I/O).
    using PayloadRenderer = std::function<qt::PayloadPreview(bool shareTitle, bool shareTrackNames)>;
    struct InspectorDecision {
        bool send = false;  // true only when the musician approved the shown payload
        bool shareTitle = false;
        bool shareTrackNames = false;
    };
    // Shows the payload (default: the modal PayloadInspectorDialog) and returns the musician's decision.
    using PayloadInspector = std::function<InspectorDecision(const PayloadRenderer& render, bool shareTitle, bool shareTrackNames)>;
    using ConsentPrompter = std::function<qt::ConsentScope(const qt::ConsentRequest&)>;

    // `models` and `consent` must outlive the panel. `settingsFile` empty = per-user default settings.
    ProviderStudio(ModelManager* models, qt::ConsentStore* consent, QString settingsFile, QWidget* parent = nullptr);

    ~ProviderStudio() override;

    static QString modeName(Mode m);  // Offline | Mock (offline demo) | Local server | Claude
    Mode mode() const;
    void setMode(Mode m);

    // Default: the MG-171 consent dialog (modal). Declining or closing grants nothing.
    void setConsentPrompter(ConsentPrompter p) { prompter_ = std::move(p); }
    // Asked for an attempt over a session budget limit; empty = never (fail closed).
    void setOverCapApprover(mg::ai::OverCapApprover a) { approver_ = std::move(a); }
    // MG-482: the shared provider factory (the main window passes its own; otherwise a default one is used).
    void setProviderFactory(std::shared_ptr<qt::ProviderFactory> f) { if (f) factory_ = std::move(f); }
    // MG-4287: adds the open song's cost record to a request (the main window's; a standalone panel has none).
    // MG-4735: what the window's pages used on a way; the check follows the limits with it and is booked into it.
    void setSpendCount(std::function<std::shared_ptr<mg::ai::SpendCount>(mg::ai::ProviderKind)> f) { spendCount_ = std::move(f); }
    void setSongRecord(std::function<void(qt::ProviderChainOptions&, const std::string& role)> r) { songRecord_ = std::move(r); }
    // MG-4650 (FR-016): what Start a new count does in this window (MainWindow::startNewSongCount); returns the sentence shown.
    void setNewSongCount(std::function<QString()> f) { newSongCount_ = std::move(f); }
    void setTranscriptDirectory(const QString& dir);
    QString transcriptDirectory() const { return transcriptDir_; }

    // The only action that may contact a provider, beside the batch actions below; never called by the panel itself.
    Outcome checkStatus();
    int consentPrompts() const { return prompts_; }
    // MG-4353: takes back the consent for the provider, address and model shown, and what builds on it; or every consent of this
    // person on this computer. Both stop what runs on such a consent, and say on a line below the buttons what happened.
    void revokeConsent();
    void revokeAllConsent();
    QString revokedText() const;
    // MG-4353: the AI ways of this window that this page doesn't know itself (AI verbs, Claude Code); set by the window's AI
    // connection. `model`: a Claude model whose AI verbs lose their consent; empty: every way.
    struct OtherWays {
        std::function<bool(const QString& model)> hasConsent;  // asked before the withdrawal
        struct Done {
            QStringList leftovers;  // files that kept an old entry
            bool stopped = false;   // a running request was stopped
        };
        std::function<Done(const QString& model)> obey;  // after it: clears old entries, stops what runs
    };
    void setOtherWays(OtherWays ways) { otherWays_ = std::move(ways); }

    bool loadKeyFile(const QString& path);
    bool switchAccount(const QString& selection);  // key-file e-mail or mg::ai::kCredentialManagerAccount

    // Prices per million tokens (blank = unknown) for `model`; false (unchanged) if invalid.
    bool setPrices(const QString& model, const QString& inputPerMTok, const QString& outputPerMTok, const QString& currency);
    bool setCachePrices(const QString& writePerMTok, const QString& readPerMTok);  // MG-1330: blank = unknown; false (unchanged) if invalid
    bool setBudget(int maxRequests, qint64 maxTotalTokens, double maxCost);  // 0 = unlimited; false if out of range
    // MG-4379: the person's "Use these limits": the limits shown count as theirs (0 = no limit), also those that were lost.
    void confirmLimits();
    // MG-4396: stores a limit whose typing is not finished yet; the buttons of this page call it first.
    // MG-4692: false (nothing stored, N1 shown, the button's action does not go ahead) while a limit holds an unfinished text.
    bool takeTypedLimits();
    QString lostLimitsNote() const;  // empty while every limit is known
    // Settings that were lost while this window was open: the page then shows its notes, and beside them the values it still knows.
    void readLostSettings();
    // 0 (off) .. 365. MG-4173: a lower value that would delete transcripts asks first (see below); false when invalid or
    // declined, and the old value stays.
    bool setTranscriptRetention(int days);
    void setSharing(bool title, bool trackNames);
    // MG-487: "Show the payload before sending" (persisted, off by default) and the inspector seam (tests).
    void setInspectPayload(bool on);
    // RP-179 C12-R1: "Send to a billable model without a price" (persisted, off by default): the person's recorded approval;
    // without it a billable request with no price is refused with budget.price_missing.
    void setAllowUnpricedBillable(bool on);
    void setWaitAsAsked(bool on);  // MG-1369: "Wait as long as the provider asks" (persisted, off by default)
    void setPayloadInspector(PayloadInspector i) { inspector_ = std::move(i); }
    // MG-4965: both ask first and name what goes; anything but Yes deletes nothing. The number of files deleted.
    int deleteAllTranscripts();
    // MG-4173: deletes the expired entries kept because the person said no ("Delete the kept transcripts", shown only
    // while there are some); the setting then counts as confirmed.
    qt::TranscriptExpiry deleteKeptTranscripts();
    int keptTranscriptEntries() const { return heldEntries_; }
    // MG-4173: deletes expired transcripts now (also run at creation, on a folder change, after each write and every 60
    // minutes) and shows what it removed, kept and could not delete in the transcript note. Each run reads the stored
    // retention again (another window may have changed it) and deletes nothing when it cannot be used. Under a setting
    // the person has not confirmed, it first asks with the number and the oldest and newest date; a no, or closing the
    // question, keeps the files and is not asked again until the setting changes.
    qt::TranscriptExpiry expireTranscripts();
    QString transcriptNoteText() const;
    // Test seams: the clock used for expiry (default: current UTC time) and the question before transcripts are deleted
    // (default: a Yes/No box; true = delete; closing the box = No).
    void setTranscriptClock(std::function<QDateTime()> clock) { clock_ = std::move(clock); }
    void setTranscriptDeleteConfirmation(std::function<bool(const QString&)> confirm) { confirmDelete_ = std::move(confirm); }
    // MG-1330, MG-3801: the batch route for the status-check request. offerBatch() returns the offer or the first condition
    // that is not met and contacts nothing. sendBatch() is the person's acceptance of the offer on screen and sends it once;
    // without one it sends nothing. collectBatches() asks once for the results of the open batches. Each returns what the
    // window says. Any setting change withdraws the offer.
    QString offerBatch();
    QString sendBatch();
    QString collectBatches();
    // MG-3847, MG-4316: asks the provider once to stop each open batch, with the account that sent it. Only a batch that the
    // provider has ended is closed; the note says for each what became of the stop. Never sends a batch again.
    QString stopBatches();
    // MG-3802: the folder of the open song ("" = none). Its batch records are read without contacting anything: a batch that
    // was sent is open again, one whose answer never came is uncertain. New records are kept there; without a writable
    // folder nothing is sent.
    void setSongFolder(const QString& folder, bool readOnly);
    // Another place for the records, for tests.
    void setBatchSave(mg::ai::BatchSave save) { batchSave_ = std::move(save); }
    // MG-1302 amendment 001: asks whether the key in use now is of the account that sent a batch. False: the batch is left alone.
    void setSameAccountQuestion(std::function<bool(const QString&)> ask) { askSameAccount_ = std::move(ask); }
    const qt::StudioProviderPrefs& prefs() const { return prefs_; }

    QString statusText() const;
    QString consentStateText() const;
    QString credentialText() const;
    QString costText() const;
    QString lastCheckText() const { return lastCheck_; }
    // MG-3943: the reasoning-setting verdict line of the last call made from this panel (its own audit record).
    QString reasoningVerdictText() const;
    void refresh();

protected:
    void showEvent(QShowEvent* e) override;  // MG-3799: other windows may have sent requests meanwhile

signals:
    void modeChanged();
    void prefsChanged();  // MG-4106: after every saved change of the studio provider prefs (cap, prices, currency, ...)

private:
    QPointer<ModelManager> models_;  // empty when the window has deleted it first: the last save of a batch record comes after that
    qt::ConsentStore* consent_;
    QString settingsFile_;
    QString transcriptDir_;
    QString sessionId_;
    qt::StudioProviderPrefs prefs_;
    ConsentPrompter prompter_;
    PayloadInspector inspector_;  // MG-487
    mg::ai::OverCapApprover approver_;
    std::shared_ptr<qt::ProviderFactory> factory_ = std::make_shared<qt::ProviderFactory>();  // MG-482
    std::function<void(qt::ProviderChainOptions&, const std::string& role)> songRecord_;  // MG-4287
    int prompts_ = 0;
    QString lastCheck_;
    QString transcriptError_;  // last transcript write failure (reported, never fatal)
    QString expiryNote_;       // MG-4173: the last expiry that had something to say
    std::function<QDateTime()> clock_;
    std::function<bool(const QString&)> confirmDelete_;
    QTimer* expiryTimer_ = nullptr;
    bool started_ = false;  // MG-4173: a question at creation waits until the studio runs
    bool asking_ = false;   // MG-4173: while a deletion question is open, no expiry deletes or asks
    int heldEntries_ = 0;   // MG-4173: expired entries kept because the person said no
    QDateTime heldSince_;   // when the person said no
    std::optional<mg::ai::AccountNotice> lastNotice_;
    // MG-4735: checks and batches are counted with the other pages of the window; without a window in a count of this page.
    mg::ai::BudgetTotals batchUsed_;
    mg::ai::UncachedEquivalent batchUncached_;  // MG-1330: the batches' spend as if nothing were cached
    mg::ai::UncachedEquivalent uncachedInAll() const;
    std::shared_ptr<mg::ai::SpendCount> countOf(mg::ai::ProviderKind way) const { return spendCount_ ? spendCount_(way) : ownCount_; }
    std::shared_ptr<mg::ai::SpendCount> ownCount_ = std::make_shared<mg::ai::SpendCount>();
    std::function<std::shared_ptr<mg::ai::SpendCount>(mg::ai::ProviderKind)> spendCount_;
    struct Batch;                          // MG-3801: the session's batch route, sender and offer
    std::unique_ptr<Batch> batch_;
    mg::ai::BatchSave batchSave_;
    std::function<bool(const QString&)> askSameAccount_;
    std::shared_ptr<std::atomic<bool>> stopBatchRequest_ = std::make_shared<std::atomic<bool>>(false);  // MG-4353: by a withdrawal
    OtherWays otherWays_;                  // MG-4353
    QString songFolder_;  // MG-3802
    bool songReadOnly_ = false;

    QComboBox* mode_ = nullptr;
    QLabel* status_ = nullptr;
    QLabel* lastCheckLabel_ = nullptr;
    QLabel* reasoningVerdict_ = nullptr;  // MG-3943
    QLabel* sendReport_ = nullptr;  // MG-3799
    QPushButton* check_ = nullptr;
    QLabel* consentLabel_ = nullptr;
    QLabel* retentionNote_ = nullptr;
    QPushButton* revoke_ = nullptr;
    QPushButton* revokeAll_ = nullptr;
    QLabel* revoked_ = nullptr;  // MG-4353: what the last withdrawal did
    bool withdrawalOpen_ = false;  // MG-4353: the last withdrawal could not be stored, and its line stays until one is
    QLabel* credentials_ = nullptr;
    QComboBox* accounts_ = nullptr;
    QPushButton* switch_ = nullptr;
    QLineEdit* keyFilePath_ = nullptr;
    QPushButton* loadKeyFile_ = nullptr;
    QLineEdit* priceModel_ = nullptr;
    QLineEdit* inputPrice_ = nullptr;
    QLineEdit* outputPrice_ = nullptr;
    QLineEdit* cacheWritePrice_ = nullptr;  // MG-1330
    QLineEdit* cacheReadPrice_ = nullptr;
    QLineEdit* currency_ = nullptr;
    QPushButton* applyPrices_ = nullptr;
    QLabel* pricesNote_ = nullptr;  // MG-4318: shown while typed prices are not applied
    QStringList pricesShown_;       // MG-4318: the price fields as last filled from the stored prices
    QSpinBox* maxRequests_ = nullptr;
    QSpinBox* maxTokens_ = nullptr;
    QDoubleSpinBox* maxCost_ = nullptr;
    QLabel* limitsLost_ = nullptr;       // MG-4379
    QLabel* limitsRefused_ = nullptr;    // MG-4692: N1, one line per limit field whose typed text was not taken
    QMap<QAbstractSpinBox*, QString> limitRefusals_;
    std::vector<mg::gui::NoLimitField*> limitGuards_;  // MG-4692
    void showLimitRefusal(QAbstractSpinBox* field, const QString& text);
    QPushButton* confirmLimits_ = nullptr;
    std::function<QString()> newSongCount_;  // MG-4650
    QLabel* payloadLost_ = nullptr;
    QLabel* cost_ = nullptr;
    QSpinBox* retention_ = nullptr;
    QCheckBox* shareTitle_ = nullptr;
    QCheckBox* shareTracks_ = nullptr;
    QCheckBox* inspectPayload_ = nullptr;  // MG-487
    QCheckBox* allowUnpriced_ = nullptr;   // RP-179 C12-R1
    QCheckBox* waitAsAsked_ = nullptr;     // MG-1369
    QCheckBox* batchOptIn_ = nullptr;      // MG-1330
    QPushButton* batchOffer_ = nullptr;
    QPushButton* batchSend_ = nullptr;     // MG-3801
    QPushButton* batchCollect_ = nullptr;
    QPushButton* batchStop_ = nullptr;     // MG-3847
    QLabel* batchNote_ = nullptr;
    QPushButton* deleteTranscripts_ = nullptr;
    QPushButton* deleteHeld_ = nullptr;  // MG-4173
    QLabel* transcriptNote_ = nullptr;

    void build();
    // MG-4318: every save starts from the stored settings. MG-4173: only a change of the retention itself writes it.
    void edit(const std::function<void(qt::StudioProviderPrefs&)>& change, bool writeRetention = false);
    // MG-4318: the price row is one setting. While a field of it holds text that is not applied, no field is replaced.
    QStringList priceTexts() const;
    bool pricesTyped() const { return !pricesShown_.isEmpty() && priceTexts() != pricesShown_; }
    void showPrices();
    void showPricesNote();
    qt::StoredRetention readRetention();  // the stored retention; a usable value replaces prefs_'s
    void setLastCheck(const QString& text);
    QString currentModel() const;
    std::optional<qt::ConsentRequest> currentConsentRequest() const;
    bool ensureConsent(const qt::ConsentRequest& request, const QString& feature);
    void sayRevoked(const qt::WithdrawalResult& r, const QString& taken, const QString& model, bool hadOther, bool all);
    // MG-4353: before the provider is contacted about an open batch: the question, when there is no consent. False: no.
    bool mayAskAboutBatch(const QString& feature);
    Outcome runMock();
    Outcome runProvider(Mode m);
    InspectorDecision inspectPayload(const PayloadRenderer& render);
    Batch& batch();
    void readSongBatches();
    bool canKeepBatch() const;
    Status keepBatch(const mg::ai::BatchRecord& record);
    Status keepBatchRecord(const mg::ai::BatchRecord& record);
    std::optional<qt::ClaudeConfig> batchConfig() const;  // MG-3801: empty while a condition of the window is not met
    // For Stop and Get results: the key of the account that sent this batch, never another one by itself. A batch has one note: that its
    // key was kept for one session (MG-1302 amendment 001), or the name of its account (MG-4316).
    struct OpenBatchRoute {
        std::optional<qt::ClaudeConfig> config;  // empty: nothing may be contacted
        QString account;                         // as shown; the one that is used, or the one that cannot be used
        QString accountName;                     // the account whose key is used: a key-file e-mail or mg::ai::kCredentialManagerAccount
        std::uint64_t sessionKey = 0;            // the number of the session-only key that is used; 0: another key
        bool accountKnown = false;               // it is known that this account sent the batch
        QString otherKey;                        // why this may be another account's key, so that it is used only after a yes; "" = no such sign
        QString why;                             // without a configuration: the reason
    };
    OpenBatchRoute openBatchRoute(const std::string& batchId) const;
    struct BatchToAsk {
        std::string id;
        OpenBatchRoute before;                   // as it was when the person was asked
        bool agreed = false;                     // the person said that it is the same account
    };
    // Asks what has to be asked about the open batches, and contacts nobody. `said` gets the batches that are left alone. Empty: nothing to do.
    std::vector<BatchToAsk> askAboutOpenBatches(bool stop, QStringList& said);
    OpenBatchRoute routeAfterTheQuestions(const BatchToAsk& batch) const;  // without a configuration when it is another key than before them
    static QString enterItsKeyText();
    QString batchEndText(const std::string& batchId, const mg::ai::BatchCollected& c) const;   // of a batch that is closed now
    QString batchStopText(const std::string& batchId, const mg::ai::BatchCollected& c) const;
    QString batchAccountText(const OpenBatchRoute& used, const mg::ai::BatchCollected& c) const;  // " ..." when the account is not known
    void withdrawBatchOffer();
    QString batchStateText() const;
    void saveUnsavedBatches();  // MG-4948
    void readUnsavedBatches();
    void bookBatches();                 // after each use of the sender: adds what it booked and reads what is open
    mg::ai::BudgetTotals openBatchWorst() const;
    // MG-4965: true when the person agreed to what `question` says at the end, or when it is empty (nothing would go).
    bool agreedToDelete(const std::function<QString()>& question);
    QString deletionQuestion(bool all, int retentionDays) const;  // names what would go; empty = nothing
    QString retentionQuestion(int days, const mg::qt::TranscriptExpiry& plan) const;
    void recordTranscript(const QString& provider, const QString& model, const QString& request, const QString& response);
};

}  // namespace mg::gui
