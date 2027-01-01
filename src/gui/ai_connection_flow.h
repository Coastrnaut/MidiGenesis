#pragma once
// AI connection seam of the start screen (MG-586). The start screen's "Compose with AI" runs the registered connection
// flow; the flows themselves are built by MG-587 (paste a Claude API key, newest Opus) and MG-589 (detect a running
// loopback LM Studio model). Until one is registered the default flow reports honestly that no AI connection is
// available (not_configured fallback) and contacts nothing. Tests register clearly labelled mock flows.
//
// Contract for implementers:
//   - call policy.accept(target) for the provider the person chose BEFORE contacting anything, and contact nothing
//     while policy.mayContact(target, consentRecorded) refuses (MG-585 online-offer default);
//   - record cloud consent through the existing consent store (MG-171) before a remote provider is contacted;
//   - call `done` exactly once, on the GUI thread (synchronously or later), with Connected, Cancelled or Failed;
//   - never switch to another provider by yourself and never resend an uncertain request.
#include <QString>
#include <functional>
#include <memory>

#include "midigenesis/ai/online_offer.h"

class QWidget;

namespace mg::gui {

struct ConnectionOutcome {
    enum class Kind { Connected, Cancelled, Failed };
    Kind kind = Kind::Cancelled;
    mg::ai::ProviderTarget target;  // Connected: the provider in use (display name, kind, remote)
    mg::ai::FallbackReason reason = mg::ai::FallbackReason::ConnectionFailed;  // Failed
    bool consentRecorded = false;   // Connected: consent the provider needs is recorded
    bool isMock = false;            // a mock provider: always said in words, never reported as a real model
    bool offlineChosen = false;     // Cancelled: the person chose "Compose offline" in the flow (MG-828); the caller
                                    // chooses offline through its normal, announced path
};

class AiConnectionFlow {
public:
    virtual ~AiConnectionFlow() = default;
    virtual QString name() const = 0;
    virtual bool running() const { return false; }  // true: start() reports Cancelled at once and changes nothing
    virtual void start(QWidget* parent, mg::ai::OnlineOfferPolicy& policy, std::function<void(const ConnectionOutcome&)> done) = 0;
};

// Default flow: Failed with not_configured; opens nothing and contacts nothing.
std::unique_ptr<AiConnectionFlow> makeUnavailableConnectionFlow();

}  // namespace mg::gui
