#pragma once
// Local model auto-detect (MG-589). Contract: specs/589-mg-589-local-model-auto-detect/contracts/local-detect.md.
// Looks for an LM Studio (or other OpenAI-compatible) server on THIS computer only: the loopback literal 127.0.0.1 on
// port 1234 and on the configured local endpoint's port, never another host and never a name lookup. Each port is
// asked, in order, for LM Studio's native model list (REST v1 `GET /api/v1/models`, then the beta `GET
// /api/v0/models`) and finally the OpenAI-compatible `GET /v1/models`, through the single guarded transport in
// local-only network mode with a short timeout. Embedding models are never offered. The first loaded chat model and its
// LOADED context length become the offer "Use local model <name>", with parameters from the shared derivation (MG-588
// seam). Probing only happens after the person accepted AI (MG-585 seam) or opened the AI settings: at a plain launch
// detection makes zero connections. Results are not persisted; an accepted offer only becomes provider settings, and
// nothing is sent to the model. Owner decision 2026-12-01 "Yes, auto-detect".
#include <QByteArray>
#include <QFutureWatcher>
#include <QObject>
#include <QString>
#include <atomic>
#include <functional>
#include <memory>
#include <optional>
#include <vector>

#include "midigenesis/ai/consent_policy.h"
#include "midigenesis/core/result.h"
#include "midigenesis/qt/llm.h"
#include "midigenesis/qt/netpolicy.h"
#include "midigenesis/qt/providersettings.h"

namespace mg::qt {

inline constexpr int kLmStudioDefaultPort = 1234;
inline constexpr int kDetectRequestTimeoutMs = 1500;
inline constexpr qint64 kDetectMaxResponseBytes = 512 * 1024;
inline constexpr const char* kDetectHost = "127.0.0.1";

// What started a detection. PlainLaunch is never allowed (zero connections before acceptance).
enum class ProbeTrigger { PlainLaunch, AiAccepted, AiSettingsOpened };
QString probeTriggerName(ProbeTrigger t);  // plain_launch | ai_accepted | ai_settings_opened

// MG-585 seam: true once the person accepted AI on the start screen. Unset counts as not accepted (fail closed).
using AiAcceptanceGate = std::function<bool()>;
bool probeAllowed(ProbeTrigger t, const AiAcceptanceGate& accepted);

enum class ListSource { NativeV1, NativeV0, OpenAiCompatible };
QString listSourceName(ListSource s);  // native_v1 | native_v0 | openai_compatible

struct LocalModelFacts {
    QString id;           // id used for chat requests (v1: loaded instance id, else key)
    QString displayName;  // v1 display_name, else id
    QString type;         // raw server type ("llm", "vlm", "embedding", "embeddings", "decision" or empty)
    bool chat = true;     // false: embedding / decision model
    bool loaded = false;
    bool loadedKnown = false;      // false for the OpenAI-compatible list (no loaded state)
    int loadedContextTokens = 0;   // the LOADED context length; 0 = unknown
    int maxContextTokens = 0;      // the model's maximum; 0 = unknown
    std::optional<bool> toolUse;   // v1 capabilities.trained_for_tool_use
    std::optional<bool> reasoning; // v1 capabilities.reasoning (a bool, or an options object = reasoning model)
    QString baseUrl;               // http://127.0.0.1:<port>/v1 (the compatible chat base)
    ListSource source = ListSource::OpenAiCompatible;
    QString note;                  // why it is not offered (embedding, not loaded, invalid id)
};

// Parameters for an offer. Invariant: they pass validateLimits() and validateLocalModelSettings().
struct DerivedLocalParameters {
    int contextTokens = 0;
    int maxOutputTokens = 2048;
    int timeoutSeconds = 300;
    bool supportsTools = true;
    bool supportsStructuredOutput = true;
    QString origin = QStringLiteral("interim");  // "mg-588" from deriveLocalParameters; "interim" for the fallback rule
};
// MG-588 seam: the shared derivation. Empty -> deriveLocalParameters (the MG-588 rule; Round 4 integration).
using LocalParameterDeriver = std::function<DerivedLocalParameters(const LocalModelFacts&)>;
// Round 4 integration (MG-588 as MG-589's parameter seam): mg::ai::metadataFromLocalModel + mg::ai::deriveParameters
// over the LOADED context and the reported tool flag; origin "mg-588". A context above kMaxLocalContextTokens counts
// as unknown. Falls back to interimDeriveLocalParameters only when the derivation refuses (a context too small to leave
// room for input). Invariant as above: the result passes validateLimits() and validateLocalModelSettings().
DerivedLocalParameters deriveLocalParameters(const LocalModelFacts& m);
// Interim rule (spec clarification 5): output = context/4 clamped to 1024..16384 and below the context; 2048 when the
// context is unknown; timeout 300 s; tools = the server's flag when reported, else on; structured output on.
DerivedLocalParameters interimDeriveLocalParameters(const LocalModelFacts& m);

struct LocalModelOffer {
    QString label;  // "Use local model <displayName>"
    LocalModelFacts model;
    DerivedLocalParameters params;
};

// SeveralModels: only an OpenAI-compatible list (no loaded state) with more than one chat model: the person chooses.
enum class DetectState { NotAllowed, ConsentRequired, Cancelled, NoServer, TokenRequired, Malformed, NoChatModel, SeveralModels, Found,
                         Offline };  // MG-5361: the network mode is Offline, or it was chosen while the look ran
QString detectStateName(DetectState s);  // not_allowed | consent_required | cancelled | no_server | ...
QString detectStateText(DetectState s);  // one short sentence for the person

struct LocalDetectResult {
    DetectState state = DetectState::NoServer;
    ProbeTrigger trigger = ProbeTrigger::PlainLaunch;
    std::vector<QString> probed;          // every requested URL (no secrets), in order
    std::vector<LocalModelFacts> models;  // every model reported, all ports, server order
    std::vector<QString> keyNeeded;       // MG-4734: base URLs that answered 401 or 403, in the order asked (never a key)
    std::optional<LocalModelOffer> offer;
    int requests = 0;
    qint64 elapsedMs = 0;
    QString detail;  // short, redacted
};

// {1234, the configured endpoint's port when that endpoint is loopback and the port differs}; each port once.
std::vector<int> detectPorts(const QString& configuredEndpoint);
// http://127.0.0.1:<port>/v1
QString detectBaseUrl(int port);

// Pure parsers (no I/O). Errors: detect.malformed (not the expected shape).
Result<std::vector<LocalModelFacts>> parseNativeV1Models(const QByteArray& body, const QString& baseUrl);
Result<std::vector<LocalModelFacts>> parseNativeV0Models(const QByteArray& body, const QString& baseUrl);
Result<std::vector<LocalModelFacts>> parseCompatibleModels(const QByteArray& body, const QString& baseUrl);
// First loaded chat model; with only an OpenAI-compatible list, the single chat model (none when several).
std::optional<LocalModelOffer> chooseOffer(const std::vector<LocalModelFacts>& models, const LocalParameterDeriver& deriver);
QString offerLabel(const LocalModelFacts& m);

struct LocalDetectOptions {
    ProbeTrigger trigger = ProbeTrigger::PlainLaunch;
    AiAcceptanceGate accepted;    // MG-585 seam
    QString configuredEndpoint;   // ProviderSettings::localEndpoint (only its loopback port is used)
    std::vector<int> ports;       // test override of detectPorts(); the host is always 127.0.0.1
    int requestTimeoutMs = kDetectRequestTimeoutMs;  // clamped to 100..2000
    mg::ai::ConsentPolicy consentPolicy;  // MG-486: "require" asks before contacting loopback servers too
    ConsentCheck consent;
    // MG-4734: empty = a first look, which never reads or sends a stored token. Set to one entry of a first look's keyNeeded
    // (http://127.0.0.1:<port>/v1) after the person picked that server: only this address is asked, with its own token. Any
    // other form is refused (NotAllowed) before anything is read or sent.
    QString pickedServer;
    // MG-178 optional LM Studio token per endpoint (e.g. makeCompatibleTokenSource for compatibleTokenTarget(base)). Read only
    // for pickedServer (MG-4734).
    std::function<SecretSource(const QString& baseUrl)> tokenFor;
    LocalParameterDeriver deriver;  // MG-588 seam
    // MG-5361: the person's network settings, read before the look, before each request and while one runs. Offline, or settings
    // that cannot be read, ends the look (DetectState::Offline). Called from the look's thread too. Empty: no check (the look
    // that the person allowed in Connect AI or Compose with AI).
    NetworkSettingsSource liveNetwork;
};
// Blocking; never on the window's thread (the transport refuses it). Thread-safe: no shared state.
LocalDetectResult detectLocalModels(const LocalDetectOptions& o, const std::atomic<bool>& cancel);

// Provider settings for an accepted offer: local-compatible provider, model, endpoint, output limit, context, timeout
// and capability flags. Claude settings, key file, account selection and consent policy are unchanged. No I/O.
ProviderSettings applyLocalOffer(ProviderSettings base, const LocalModelOffer& offer);

// Runs one detection at a time on the thread pool and reports it on the owning (GUI) thread. Used by the start screen
// (MG-586) and the AI settings page (MG-591). A custom runner replaces detectLocalModels (tests, other front ends).
class LocalDetectService : public QObject {
    Q_OBJECT
public:
    using Runner = std::function<LocalDetectResult(const LocalDetectOptions&, const std::atomic<bool>&)>;
    explicit LocalDetectService(QObject* parent = nullptr, Runner runner = {});
    ~LocalDetectService() override;
    // false when a run is already in progress, the trigger is not allowed or the network mode is Offline (then `finished` is
    // emitted with NotAllowed or Offline immediately, without any thread or connection).
    bool start(const LocalDetectOptions& o);
    void cancel();
    bool running() const;
    const std::optional<LocalDetectResult>& last() const { return last_; }

signals:
    void started();
    void finished(const mg::qt::LocalDetectResult& result);

private:
    Runner runner_;
    std::shared_ptr<std::atomic<bool>> cancel_;
    QFutureWatcher<LocalDetectResult>* watcher_ = nullptr;
    std::optional<LocalDetectResult> last_;
    bool running_ = false;
};

}  // namespace mg::qt

Q_DECLARE_METATYPE(mg::qt::LocalDetectResult)
