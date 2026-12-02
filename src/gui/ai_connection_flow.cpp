// MG-586 AI connection seam: the default (unavailable) flow. See ai_connection_flow.h.
#include "ai_connection_flow.h"

namespace mg::gui {

namespace {
class UnavailableConnectionFlow final : public AiConnectionFlow {
public:
    QString name() const override { return QStringLiteral("unavailable"); }
    void start(QWidget*, mg::ai::OnlineOfferPolicy&, std::function<void(const ConnectionOutcome&)> done) override {
        ConnectionOutcome o;
        o.kind = ConnectionOutcome::Kind::Failed;
        o.reason = mg::ai::FallbackReason::NotConfigured;
        if (done) done(o);
    }
};
}  // namespace

std::unique_ptr<AiConnectionFlow> makeUnavailableConnectionFlow() { return std::make_unique<UnavailableConnectionFlow>(); }

}  // namespace mg::gui
