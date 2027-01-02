#pragma once
// Studio panels: MG-108 wizard, MG-114 variations, MG-115 quality, MG-116 jobs, MG-117 models, MG-118 library.
#include <QDialog>
#include <QFutureWatcher>
#include "midigenesis/core/jobs.h"
#include <QWidget>
#include <atomic>
#include <functional>
#include <memory>
#include <optional>

#include "account_in_use.h"
#include "document.h"
#include "midigenesis/analysis/analysis.h"
#include "midigenesis/evolution/evolution.h"
#include "midigenesis/qt/extensions.h"
#include "midigenesis/qt/library.h"
#include "midigenesis/qt/llm.h"
#include "midigenesis/ai/ai.h"
#include "midigenesis/ai/keyfile.h"
#include "midigenesis/ai/provider_profile.h"
#include "midigenesis/qt/provider_factory.h"
#include "midigenesis/qt/providersettings.h"

class QFormLayout;
class QCheckBox;
class QComboBox;
class QDoubleSpinBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QPlainTextEdit;
class QPushButton;
class QSlider;
class QSpinBox;
class QTableWidget;

namespace mg::gui {

// ---------------- MG-108 ----------------
class CompositionWizard : public QDialog {
    Q_OBJECT
public:
    explicit CompositionWizard(QWidget* parent = nullptr);
    QStringList validate() const;                 // empty = valid
    gen::ComposeRequest request() const;
    gen::ComposeRequest requestBeforeDials() const;  // MG-2989: the same without Complexity and Creativity
    QString barEstimateText() const;
    void applyPrompt();                           // compiles the prompt into the fields (explicit choices kept)
    QPlainTextEdit* promptEdit() const { return prompt_; }
    QComboBox* genreBox() const { return genre_; }
    QSpinBox* tempoBox() const { return tempo_; }
    QSpinBox* durationBox() const { return duration_; }
    QComboBox* keyBox() const { return key_; }
    QComboBox* scaleBox() const { return scale_; }
    QSlider* complexitySlider() const { return complexity_; }
    QSlider* creativitySlider() const { return creativity_; }
    QListWidget* instrumentList() const { return instruments_; }
    QStringList conflicts() const { return conflicts_; }
    QLabel* presetNoteLabel() const { return presetNote_; }  // MG-634: how the prompt chose the genre, or the announced fallback
    QString promptText() const;
    std::uint64_t seed() const;
    // The box "Plan with local LLM" (or the name that setPlannerName gave it): enabled only when that AI can be asked.
    void setLocalLlmAvailable(bool available, const QString& note);
    void setPlannerName(const QString& name);  // MG-1318: the shown and the spoken name of the AI that would be asked
    QCheckBox* llmCheck() const { return llm_; }
    bool planWithLlm() const;
    // MG-4341: the line about private parts of the open song, under the check box that lets an AI plan.
    void showPrivateLine(std::function<PrivateMarks()> marks);
    // MG-3830: "Drums follow the other parts" (off each time the dialog opens). request() sets the rule from it; the
    // model-planned ways build their own request, so MainWindow::composeFromWizard passes it on.
    QCheckBox* drumsFollowPartsCheck() const { return drumsFollowParts_; }

protected:
    // MG-5007 (ruling 299): Enter doesn't start a composition that asks an AI for the plan.
    void keyPressEvent(QKeyEvent* event) override;

private:
    QPushButton* ok_;
    QCheckBox* llm_;
    QCheckBox* drumsFollowParts_;
    QPlainTextEdit* prompt_;
    QComboBox *genre_, *key_, *scale_;
    QSpinBox *tempo_, *duration_, *seed_;
    QSlider *complexity_, *creativity_;
    QListWidget* instruments_;
    QLabel* estimate_;
    QLabel* presetNote_ = nullptr;
    QStringList conflicts_;
    QFormLayout* form_ = nullptr;
    void updateEstimate();
    // MG-2989: each slider rests on a stop, with its meaning in words below it. `note` is said once, until the next change.
    QLabel *complexityText_, *creativityText_;
    ai::WizardDialSteps dialSteps_;
    void refreshDialRange();
    void snapDials();
    void sayDials(const QString& complexityNote = {}, const QString& creativityNote = {});
};

// ---------------- MG-114 ----------------
class VariationBrowser : public QWidget {
    Q_OBJECT
public:
    explicit VariationBrowser(StudioDocument* doc, QWidget* parent = nullptr);
    void setCandidates(std::vector<evo::Candidate> c);
    const std::vector<evo::Candidate>& candidates() const { return cands_; }
    // metric-by-metric difference table (b - a)
    std::vector<std::pair<std::string, double>> compare(std::size_t a, std::size_t b) const;
    // MG-3576: adopts only the notes of the parts the variant changed, as one approved step; the candidate is untouched.
    // variant.unknown, variant.stale (the song changed after the variations were made), variant.other_song,
    // variant.unchanged, variant.unsaved_edits (MG-4132), and the scope check's lock refusals. The reason is shown under the table.
    Status useCandidate(std::size_t i);
    QString statusText() const;

private:
    StudioDocument* doc_;
    std::vector<evo::Candidate> cands_;
    QTableWidget* table_;
    QLabel* status_ = nullptr;
    QString baseToken_;
};

// ---------------- MG-115 ----------------
class QualityDashboard : public QWidget {
    Q_OBJECT
public:
    explicit QualityDashboard(StudioDocument* doc, QWidget* parent = nullptr);
    void refresh();
    int metricRows() const;
    int unknownWarnings() const;
    QString playingText() const;  // MG-3056: how long each part sounds, rests or plays shortened notes
    void setWeight(const std::string& metric, double w);   // recomputes the candidate ranking only
    void setCandidates(std::vector<evo::Candidate>* c) { cands_ = c; rank(); }
    std::vector<std::size_t> ranking() const { return ranking_; }
    analysis::WeightProfile profile() const { return profile_; }

private:
    StudioDocument* doc_;
    QTableWidget* table_;
    QLabel* playing_;
    analysis::WeightProfile profile_;
    std::vector<evo::Candidate>* cands_ = nullptr;
    std::vector<std::size_t> ranking_;
    void rank();
};

// ---------------- MG-116 ----------------
struct JobContext {
    std::atomic<bool>* cancel;
    std::atomic<int>* progress;
    std::function<bool(const ai::StructuredResponse&)> received = {};  // MG-4802: stores an answer of a paid AI (Compose jobs)
};
// MG-547: jobs run on a bounded mg::jobs::JobScheduler (fixed workers, bounded waiting queue, normal priority) instead of
// the process-wide pool: "queued" until a worker starts the job, a queued job cancelled never runs, a refused start
// (too many waiting, list closed) is shown as failed with the reason, and the destructor cancels and joins everything.
// A job cancelled while running ends "cancelled" and its late result is discarded.
class JobManager : public QWidget {
    Q_OBJECT
public:
    explicit JobManager(QWidget* parent = nullptr, mg::jobs::SchedulerOptions options = {});
    ~JobManager() override;
    std::size_t workerCount() const;              // MG-547
    mg::jobs::SchedulerStats schedulerStats() const;
    using JobFn = std::function<QString(JobContext)>;  // returns an error message ("" = success)
    int start(const QString& name, JobFn fn, int timeoutMs = 0, int retries = 0);
    void cancel(int id);
    QString state(int id) const;   // queued, running, done, failed, cancelled, timeout
    int progress(int id) const;
    bool waitFor(int id, int ms);
    // MG-400 (read-only): job name, last error text and the states of all jobs (actual states, no estimate).
    QString name(int id) const;
    QString errorText(int id) const;
    QStringList states() const;

signals:
    void jobFinished(int id, const QString& state);
    void jobStarted(int id);  // MG-400 (submitted; the state is "queued" until a worker starts it)
    void jobStateChanged(int id, const QString& state);  // MG-547: queued -> running

private:
    struct Job { QString name; JobFn fn; std::shared_ptr<std::atomic<bool>> cancel; std::shared_ptr<std::atomic<int>> progress; QString state; int retries; int timeoutMs; std::uint64_t task = 0; int attempt = 0; QString error; };
    std::map<int, Job> jobs_;
    int next_ = 1;
    QTableWidget* table_;
    std::unique_ptr<mg::jobs::JobScheduler> scheduler_;  // MG-547; null only if it could not start (jobs then fail)
    void launch(int id);
    void refreshRow(int id);
    void onStarted(int id, int attempt);
    void onDone(int id, int attempt, mg::jobs::JobState final, const QString& result);
};

// ---------------- MG-117 ----------------
class ModelManager : public QWidget {
    Q_OBJECT
public:
    // MG-172: `store`/`credentialTarget` default to the Windows Credential Manager entry used by MG-169.
    explicit ModelManager(const QString& settingsFile = QString(), QWidget* parent = nullptr,
                          std::shared_ptr<qt::CredentialStore> store = {}, const QString& credentialTarget = QString());
    int engineCount() const;
    // MG-139 provider networking: explicit, persisted mode and HTTPS allowlist (offline by default).
    const qt::NetworkSettings& networkSettings() const { return net_; }
    bool networkModeStored() const { return modeStored_; }  // MG-4110
    void setNetworkMode(qt::NetworkMode m);
    void addKnownProvider(const QString& host);
    bool addCustomHost(const QString& host, int port = 443);
    void removeAllowlistEntry(int index);
    QString endpointStatus() const;
    void setEndpoint(const QString& url);
    void setModelName(const QString& model);
    // Set only when the user configured a valid loopback endpoint and networking is not offline.
    std::optional<qt::LlmEndpointConfig> approvedLlm() const;
    QString llmGateReason() const;
    // Sends one tiny request to the approved endpoint and reports the outcome; refused (no network) otherwise.
    QString testConnection();
    // MG-483: the provider profiles registered on this computer (per-user settings; offline always included).
    mg::ai::ProviderProfileRegistry providerProfiles() const;
    // MG-482: the shared provider factory (the main window passes its own; a standalone panel owns a default one).
    void setProviderFactory(std::shared_ptr<qt::ProviderFactory> f) { if (f) factory_ = std::move(f); }

    // MG-4287: adds the open song's cost record to a request (the main window's; a standalone panel has none).
    using SongRecord = std::function<void(qt::ProviderChainOptions&, const std::string& role)>;
    void setSongRecord(SongRecord r) { songRecord_ = std::move(r); }

    // MG-172 provider settings (persisted in providers/*, offline by default, no built-in model id).
    const qt::ProviderSettings& providerSettings() const { return prov_; }
    // Round 4 integration: re-reads the provider and network settings another writer stored (one-step Claude connect,
    // an accepted local model, the AI settings page) so this panel never saves stale values over them.
    void reloadProviderSettings();
    void setProvider(qt::ProviderChoice c);
    bool setProviderModel(const QString& model);     // for the selected provider; false (unchanged) if invalid
    void setProviderEndpoint(const QString& url);    // for the selected provider; the policy decides at send time
    bool setLimits(const qt::ProviderLimits& l);     // false (unchanged) if out of range
    bool setWorkspaceId(const QString& id);          // empty clears; false (unchanged) if invalid
    void setCredentialStore(std::shared_ptr<qt::CredentialStore> store, const QString& target);
    bool saveApiKey(const QString& key);             // MG-169 store only; never settings, logs or labels
    void removeApiKey();
    bool hasApiKey() const;
    bool usesSessionKey() const;  // MG-1302: a Claude key that is kept until the studio closes
    QString keyStoreProblem() const;  // MG-4855: the key store can't be read, so no one is asked to enter a key; else empty
    QString storedKeyProblem() const;  // MG-4060: why a stored value is not a usable Claude key; empty when none is stored or it is usable
    bool addLocalProfile(const QString& host, int port, const QString& label);  // MG-170 private-network approval
    void removeLocalProfile(int index);
    QString providerGateReason() const;              // empty = the selected provider may be asked (after consent)
    // Claude adapter configuration for the selected settings (credential source from the store), or nullopt.
    std::optional<qt::ClaudeConfig> claudeConfig(qt::ConsentCheck consent) const;
    const qt::ProviderMigrationReport& migrationReport() const { return migration_; }
    // MG-175: Claude streaming (persisted, off by default) and the stream idle timeout (advanced; default 30 s).
    void setStreaming(bool on);
    // MG-1330: cache the repeated part of Claude requests, and the opt-in to the batch route (persisted, off by default).
    void setCachePrompts(bool on);
    void setBatchOptIn(bool on);
    // MG-486: explicit consent policy for model servers on this computer (persisted; default off = MG-171 exemption).
    void setLoopbackConsentRequired(bool on);
    bool loopbackConsentRequired() const { return prov_.loopbackConsent == mg::ai::LoopbackConsent::Require; }
    void setStreamIdleTimeoutMs(int ms) { streamIdleMs_ = ms > 0 ? ms : 30000; }

    // MG-169/MG-172 amendment (owner decision 2026-11-30): optional git-ignored key file with one account per block.
    // Precedence: explicit selection (Switch account) > first key-file account > Credential Manager key. Only the
    // e-mail of an explicit selection and the file path are persisted, never a key.
    bool loadKeyFile(const QString& path);           // sets and persists the path; true when at least one account loaded
    void stopUsingKeyFile();                         // clears the path, the accounts and an e-mail selection
    bool reloadKeyFile();                            // re-reads the configured file (keeps a still-valid selection)
    bool switchAccount(const QString& selection);    // key-file e-mail or mg::ai::kCredentialManagerAccount; persisted
    bool saveAccountToKeyFile(const QString& email, const QString& key);
    bool saveAccountToCredentialManager(const QString& key);
    std::shared_ptr<mg::ai::AccountPool> accountPool() const { return pool_; }
    mg::ai::KeySource keySource() const { return keySource_; }
    QString activeAccountEmail() const;
    QString keyFileIssues() const { return keyFileIssues_; }
    bool hasUsableKey() const;                       // the chosen account can be used (MG-4286: never another one)
    // MG-4281: the chosen Claude account for requests that never use another one. The problem names the account, the key file
    // and the reason ("" = usable, or the Credential Manager key is the choice). The source follows the choice at every send:
    // the active key-file account, `credentialManager` where that key is the choice, else no key.
    bool credentialManagerChosen() const { return *claudeKeyChoice_ == ClaudeKeyChoice::CredentialManager; }
    QString chosenAccountProblem() const;
    qt::CredentialSource chosenAccountKey(qt::CredentialSource credentialManager) const;
    // MG-4316: a named account, for what an account began (an open batch), without touching the choice. The name is a key-file
    // e-mail or mg::ai::kCredentialManagerAccount. The problem is "" when its key can be used; the source gives that account's
    // key or none, never another one.
    QString chosenAccountName() const;               // "" when the choice cannot be used
    QString accountProblem(const QString& account) const;
    std::optional<qt::ClaudeConfig> claudeConfigFor(const QString& account, qt::ConsentCheck consent) const;
    QString claudeGateReason() const;                // as providerGateReason for Claude, without its question about the account
    // MG-1302 amendment 001: the number of the session-only key (SessionOnlyKey::number) that every request with the credential store's key
    // uses while it is held, whatever account is chosen; 0: none.
    std::uint64_t heldSessionKeyNumber() const;
    const qt::SessionOnlyKey* sessionKey() const { return store_->sessionKey(); }
    // `key`, the one of the credential store, but no key at all once heldSessionKeyNumber() is another than `number`.
    qt::CredentialSource onlyWithKey(std::uint64_t number, qt::CredentialSource key) const;
    QString keyInUseText(const QString& account) const;  // for the person: the key that a request with this account would use now
    // MG-4337: the same choice with the name that the window shows, read in one go; callable from the thread that sends. Without a
    // usable key the key is empty.
    std::function<mg::ai::PayingAccount()> chosenAccount(qt::CredentialSource credentialManager) const;
    // MG-5429: the same account, with the question that comes before another one pays.
    AccountInUse accountInUse() const;
    // Ruling 620: the same account named from the stored choice only (the Credential Manager key is read first by the press).
    AccountInUse accountNamedOnly() const;
    void setAccountAsk(AccountInUse::Ask ask) { accountAsk_ = std::move(ask); }  // in place of the question box
    static QString storedKeyName();  // the name of the one key that is stored on this computer
    // Shows a failover or usage-limit notice (GUI thread); also kept in accountNotices().
    void showAccountNotice(const mg::ai::AccountNotice& n);
    const QStringList& accountNotices() const { return notices_; }

signals:
    void llmAvailabilityChanged();
    void providerChanged();

private:
    QString settingsFile_;
    qt::NetworkSettings net_;
    QComboBox* mode_ = nullptr;
    QListWidget* allowlist_ = nullptr;
    bool modeStored_ = false;            // MG-4110: the settings file holds a network mode
    QLabel* modeUnchosen_ = nullptr;     // MG-4110: the note while none is stored
    void refreshModeNote();
    void showMode();                     // MG-4436: the list shows the chosen mode, or "Not chosen yet"
    void persistNetwork();
    void refreshAllowlist();
    // MG-4318: another page or another program may have stored newer settings. Every change here reads them, changes only what
    // the person changed, stores and shows the result.
    qt::ProviderSettings readStored();  // returns the provider settings shown until now
    void showStored(const qt::ProviderSettings& before);
    void editProvider(const std::function<void(qt::ProviderSettings&)>& change);
    void editNetwork(const std::function<void(qt::NetworkSettings&)>& change);
    QLineEdit* endpoint_;
    QLineEdit* model_;
    QPushButton* test_;
    QLabel* status_;
    QLabel* testResult_;
    void refreshLlmGate();
    // MG-172
    qt::ProviderSettings prov_;
    qt::ProviderMigrationReport migration_;
    std::shared_ptr<qt::CredentialStore> store_;
    QString credentialTarget_;
    AccountInUse::Ask accountAsk_;  // MG-5429
    AccountInUse makeAccount(bool namedOnly) const;
    QComboBox* providerKind_ = nullptr;
    QLineEdit* providerModel_ = nullptr;
    QLineEdit* providerEndpoint_ = nullptr;
    QSpinBox* maxTokens_ = nullptr;
    QSpinBox* timeout_ = nullptr;
    QSpinBox* maxRequests_ = nullptr;
    QLabel* limitsRefused_ = nullptr;  // MG-4692: N1 for Max requests (MG-4650: the words "per session" are no longer true)
    QLabel* capabilities_ = nullptr;
    QLabel* providerStatus_ = nullptr;
    QLineEdit* workspace_ = nullptr;
    QLineEdit* apiKey_ = nullptr;
    QLabel* apiKeyStatus_ = nullptr;
    QListWidget* localProfiles_ = nullptr;
    QCheckBox* streaming_ = nullptr;
    QCheckBox* cachePrompts_ = nullptr;  // MG-1330
    QCheckBox* loopbackConsent_ = nullptr;  // MG-486
    int streamIdleMs_ = 30000;
    void persistProvider();
    void refreshProvider();
    void refreshLocalProfiles();
    // Key-file amendment
    std::shared_ptr<mg::ai::AccountPool> pool_ = std::make_shared<mg::ai::AccountPool>();
    std::shared_ptr<qt::ProviderFactory> factory_ = std::make_shared<qt::ProviderFactory>();  // MG-482
    SongRecord songRecord_;
    std::shared_ptr<mg::ai::SpendCount> testSpend_ = std::make_shared<mg::ai::SpendCount>();  // MG-4287: all connection tests, without a window
    mg::ai::KeySource keySource_ = mg::ai::KeySource::None;
    enum class ClaudeKeyChoice { CredentialManager, KeyFile, Unusable };
    // MG-4281: shared with the key sources, which read it on the requests' threads.
    std::shared_ptr<std::atomic<ClaudeKeyChoice>> claudeKeyChoice_ = std::make_shared<std::atomic<ClaudeKeyChoice>>(ClaudeKeyChoice::CredentialManager);
    int resolvedIndex_ = -1;
    QString keyFileIssues_;
    QString keySelectionNote_;
    QStringList notices_;
    QLineEdit* keyFilePath_ = nullptr;
    QComboBox* accounts_ = nullptr;
    QLabel* activeAccount_ = nullptr;
    QLabel* keyFileStatus_ = nullptr;
    QLabel* accountNotice_ = nullptr;
    QLineEdit* accountEmail_ = nullptr;
    QLineEdit* accountKey_ = nullptr;
    void applyKeySelection();
    void refreshAccounts();
};

// ---------------- MG-118 ----------------
class LibraryPanel : public QWidget {
    Q_OBJECT
public:
    LibraryPanel(qt::LibraryDb* db, QWidget* parent = nullptr);
    void search(const QString& text);
    int rows() const;
    QString idAt(int row) const;
    QString pathAt(int row) const;
    bool deleteSelected(int row);          // asks the confirm callback first
    void setConfirm(std::function<bool(const QString&)> f) { confirm_ = std::move(f); }
    void toggleFavorite(int row);
    void refresh();                        // re-runs the current search
    void openRow(int row);                 // emits openRequested(path)

signals:
    void openRequested(const QString& path);

private:
    qt::LibraryDb* db_;
    QLineEdit* query_;
    QTableWidget* table_;
    std::function<bool(const QString&)> confirm_;
};

// ---------------- MG-120 ----------------
// Lists extensions discovered under a folder (manifests only), shows why invalid ones are refused, and starts or
// stops an extension only on an explicit Enable/Disable.
class ExtensionsDialog : public QDialog {
    Q_OBJECT
public:
    ExtensionsDialog(qt::ExtensionHost* host, QString dir, QWidget* parent = nullptr);
    void rescan();
    int rows() const;
    QString idAt(int row) const;
    QString problemAt(int row) const;
    Status enableRow(int row);
    void disableRow(int row);
    QString lastMessage() const;

private:
    qt::ExtensionHost* host_;
    QString dir_;
    std::vector<qt::ExtensionManifest> found_;
    QTableWidget* table_;
    QLabel* message_;
    void refreshRow(int row);
};

}  // namespace mg::gui
