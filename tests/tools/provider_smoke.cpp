// provider_smoke: MG-181 real provider smoke. Sends ONE fixed original brief to the real Claude API inside the
// owner-approved scope (key-file account 1, Claude Opus 5.5, one model listing, at most one plan request plus one
// repair turn, 2048 output tokens per request) and to the approved local model on loopback. Not part of CTest: it
// contacts real providers and spends the owner's tokens; run it once, only with the owner's approval. See
// docs/guides/ai-composer.md ("Real provider smoke, MG-181").
//
//   provider_smoke --authorization FILE --share research|engineering --key-file PATH --out-root DIR [--revision SHA]
//                  [--skip-claude] [--skip-local]
//                  [--local-endpoint http://127.0.0.1:1234/v1]
// MG-4538: --authorization names an approval record (mg.auth/1) that fits this run (command provider-smoke, the model used);
// without it nothing is read or sent. With --skip-claude the record is one for the local model and --share is not needed.
// Exit codes: 0 completed, 2 usage, 3 no fitting approval or a section blocked (see the evidence), 4 tool error.
#include "mg_test_main.h"
#include <QCoreApplication>
#include <QDir>
#include <QStandardPaths>
#include <QStringList>
#include <cstdio>

#include "provider_smoke_lib.h"

MG_TEST_MAIN_ARGS(provider_smoke, int argc, char** argv) {
    QCoreApplication app(argc, argv);
    const QStringList args = app.arguments();
    mgsmoke::SmokeConfig cfg;
    QString outRoot;
    for (int i = 1; i < args.size(); ++i) {
        const QString a = args[i];
        const bool hasValue = i + 1 < args.size() && !args[i + 1].startsWith("--");  // "--revision --skip-claude" has no value
        if (a == "--key-file" && hasValue) cfg.keyFilePath = args[++i];
        else if (a == "--authorization" && hasValue) cfg.authorizationFile = args[++i];
        else if (a == "--share" && hasValue) cfg.share = args[++i];
        else if (a == "--out-root" && hasValue) outRoot = args[++i];
        else if (a == "--revision" && hasValue) cfg.revision = args[++i];
        else if (a == "--local-endpoint" && hasValue) cfg.localEndpoint = args[++i];
        else if (a == "--skip-claude") cfg.runClaude = false;
        else if (a == "--skip-local") cfg.runLocal = false;
        else {
            std::fprintf(stderr, "usage: provider_smoke --authorization FILE --share research|engineering --key-file PATH --out-root DIR [--revision SHA] [--skip-claude] [--skip-local] [--local-endpoint URL]\n");
            return 2;
        }
    }
    cfg.usedDir = QDir(QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation)).filePath("MidiGenesis/MidiGenesis Studio/used-approvals");
    if (outRoot.isEmpty() || (cfg.runClaude && cfg.keyFilePath.isEmpty())) {
        std::fprintf(stderr, "provider_smoke: --out-root and (unless --skip-claude) --key-file are required\n");
        return 2;
    }
    auto r = mgsmoke::runSmoke(cfg, outRoot);
    if (!r) {
        std::fprintf(stderr, "provider_smoke: %s: %s\n", r.error().code.c_str(), r.error().message.c_str());
        return r.error().code.rfind("auth.", 0) == 0 ? 3 : 4;
    }
    const auto& e = r.value().evidence;
    std::printf("%s", mgsmoke::summaryMarkdown(e).toUtf8().constData());
    std::printf("\nevidence: %s\n", qPrintable(r.value().runDir));
    const bool blocked = e.claude.status == "blocked" || e.local.status == "blocked";
    return blocked ? 3 : 0;
}
