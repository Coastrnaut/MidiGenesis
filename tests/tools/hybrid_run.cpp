// hybrid_run: MG-128 end-to-end hybrid composition against a LOCAL OpenAI-compatible server (e.g. LM Studio on
// 127.0.0.1). Not part of CTest: it needs a live server and a model the owner chose and loaded. Loopback only; no
// API keys, no remote hosts, no downloads. See docs/guides/ai-composer.md ("Real local run, MG-128").
//
//   hybrid_run --model ID --out-root DIR [--endpoint http://127.0.0.1:1234/v1] [--revision SHA]
//              [--max-tokens 4096] [--timeout-s 900] [--attempts 2] [--brief ID]
// Exit codes: 0 completed (accepted or fallback, see the evidence), 2 usage, 3 blocked (server or model missing),
// 4 harness error.
#include "live_call_start.h"
#include "mg_test_main.h"
#include <QCoreApplication>
#include <QStringList>
#include <QUrl>
#include <cstdio>

#include "hybrid_run_lib.h"
#include "midigenesis/ai/live_call_guard.h"

MG_TEST_MAIN_ARGS(hybrid_run, int argc, char** argv) {
    QCoreApplication app(argc, argv);
    const QStringList args = app.arguments();
    mghybrid::HybridConfig cfg;
    QString outRoot, onlyBrief;
    for (int i = 1; i < args.size(); ++i) {
        const QString a = args[i];
        const bool hasValue = i + 1 < args.size();
        if (a == "--model" && hasValue) cfg.model = args[++i];
        else if (a == "--endpoint" && hasValue) cfg.endpoint = args[++i];
        else if (a == "--out-root" && hasValue) outRoot = args[++i];
        else if (a == "--revision" && hasValue) cfg.revision = args[++i];
        else if (a == "--max-tokens" && hasValue) cfg.maxOutputTokens = args[++i].toInt();
        else if (a == "--timeout-s" && hasValue) cfg.timeoutSeconds = args[++i].toInt();
        else if (a == "--attempts" && hasValue) cfg.maxAttempts = args[++i].toInt();
        else if (a == "--brief" && hasValue) onlyBrief = args[++i];
        else {
            std::fprintf(stderr, "usage: hybrid_run --model ID --out-root DIR [--endpoint URL] [--revision SHA] [--max-tokens N] [--timeout-s N] [--attempts N] [--brief ID]\n");
            return 2;
        }
    }
    if (cfg.model.isEmpty() || outRoot.isEmpty()) {
        std::fprintf(stderr, "hybrid_run: --model and --out-root are required\n");
        return 2;
    }
    if (!onlyBrief.isEmpty()) {
        std::vector<mghybrid::Brief> keep;
        for (const auto& b : cfg.briefs)
            if (b.id == onlyBrief) keep.push_back(b);
        cfg.briefs = keep;
    }
    // MG-4879: the guard stays on here. MG_NO_LIVE_CALLS=0 opens only this one port on this computer: no keys, no programs.
    if (const QUrl url(cfg.endpoint); mg::test::liveCallsOffAsked && mg::ai::isLoopbackHost(url.host().toStdString())) {
        const int port = url.port(80);
        mg::ai::registerPlantedStandInPort(port);
        std::fprintf(stderr, "hybrid_run: MG_NO_LIVE_CALLS=0: only the model server on this computer at port %d can be reached\n", port);
    }
    auto r = mghybrid::runHybrid(cfg, outRoot);
    if (!r) {
        std::fprintf(stderr, "hybrid_run: %s: %s\n", r.error().code.c_str(), r.error().message.c_str());
        return 4;
    }
    const auto& e = r.value().evidence;
    std::printf("%s", mghybrid::summaryMarkdown(e).toUtf8().constData());
    std::printf("\nevidence: %s\n", qPrintable(r.value().runDir));
    return e.status == "completed" ? 0 : 3;
}
