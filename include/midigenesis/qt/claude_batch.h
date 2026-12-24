#pragma once
// MG-3801 (CAP-0044): the batch route to Claude's Message Batches API over the one guarded transport (llm.h). It decides
// nothing about offers, limits or resending: ai::BatchSender does. Every contact checks the network mode and address, consent
// and the key first, in that order. A submission is one POST that is never repeated; when it is not clear whether the
// provider took it, the outcome is Unknown. Results are read only from the configured address: the results address in the
// provider's answer is compared, never contacted. Facts from the official documentation, read 2026-12-21 (specs/
// 3801-mg-3801-claude-live-batch-route/research.md); tested only against stand-ins, never against the provider.
// The calls block and must not run on the window's thread (the transport refuses there).
#include <QByteArray>
#include <QString>
#include <atomic>
#include <string>
#include <vector>

#include "midigenesis/ai/batch_send.h"
#include "midigenesis/qt/claude.h"

namespace mg::qt {

inline constexpr qint64 kMaxBatchStatusBytes = 64 * 1024;
inline constexpr qint64 kMaxBatchResultsBytes = 32 * 1024 * 1024;

// The address and the exact bytes of a submission; the preview (payload.h) and the route both use them.
QString batchSubmitUrl(const QString& baseUrl);
QByteArray buildBatchBody(const std::vector<mg::ai::BatchItem>& items, const ClaudeConfig& cfg);
// scheme://host:port in lower case; empty for an address that is not valid or holds a user name.
QString addressOrigin(const QString& url);

class ClaudeBatchRoute : public mg::ai::BatchRoute {
public:
    explicit ClaudeBatchRoute(ClaudeConfig cfg = {}, qint64 maxResultsBytes = kMaxBatchResultsBytes);
    void setConfig(ClaudeConfig cfg) { cfg_ = std::move(cfg); }  // not while a call runs

    std::string destination() const override { return addressOrigin(cfg_.baseUrl).toStdString(); }
    mg::ai::RetentionDisclosure retention() const override { return mg::ai::claudeBatchRetention(); }
    mg::ai::BatchSubmitReply submit(const std::vector<mg::ai::BatchItem>& items) override;
    mg::ai::BatchResultsReply results(const std::string& batchId) override;
    mg::ai::BatchStopReply cancel(const std::string& batchId) override;

private:
    struct Answer {
        std::string problem;  // empty: `body` is a 2xx answer with the key wiped
        int status = 0;
        bool left = false;    // at least a part of the request left the program
        QByteArray body;
    };
    Answer call(const QByteArray& method, const QString& url, const QByteArray& body, qint64 maxBytes, bool useGate);

    ClaudeConfig cfg_;
    qint64 maxResultsBytes_;
    std::atomic<bool> cancelled_{false};
};

}  // namespace mg::qt
