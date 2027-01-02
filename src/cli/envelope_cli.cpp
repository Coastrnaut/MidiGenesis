// MG-3679: `midigenesis envelope write|check|pool` over the arm evidence envelope (arm_envelope.h).
#include "envelope_cli.h"
#include "command_usage.h"

#include <chrono>
#include <filesystem>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/output_files.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/ai/arm_envelope.h"

namespace mg::cli {

namespace {

namespace fs = std::filesystem;
namespace env = mg::envelope;

int refuse(std::ostream& err, const std::string& code, const std::string& message) {
    Json e = Json::object();
    e["error"] = Json(JsonObject{{"code", Json(code)}, {"message", Json(message)}});
    err << e.dump() << "\n";
    return 2;
}

std::int64_t nowSeconds() {
    return std::chrono::duration_cast<std::chrono::seconds>(std::chrono::system_clock::now().time_since_epoch()).count();
}

int summary(const Json& e, std::ostream& out) {
    std::int64_t delivered = 0;
    for (const auto& o : e["outcomes"].asArray())
        if (o["state"].asString() == "delivered") ++delivered;
    out << "envelope ok " << e["treatment"].asString() << " " << e["state"].asString() << " cells " << e["cells"].size()
        << " delivered " << delivered << "\n";
    const auto flags = env::flags(e);
    for (const auto& f : flags) out << "flag " << f << "\n";
    return flags.empty() ? 0 : 3;
}

int usage(std::ostream& err) {
    writeEnvelopeUsage(err);
    return 2;
}

}  // namespace

void writeEnvelopeUsage(std::ostream& os) {
    os << "usage: midigenesis envelope write --draft DRAFT.json --dir ARM_DIR\n"
          "       midigenesis envelope check ENVELOPE.json [--study]\n"
          "       midigenesis envelope pool A.json B.json ... [--out POOL.json]\n";
}

int runEnvelopeCommand(const std::vector<std::string>& args, std::ostream& out, std::ostream& err) {
    if (args.empty()) return usage(err);
    const std::string sub = args[0];
    if (sub == "write") {
        std::string draftPath, dir;
        for (std::size_t i = 1; i < args.size(); ++i) {
            if (args[i] == "--draft" && i + 1 < args.size()) draftPath = args[++i];
            else if (args[i] == "--dir" && i + 1 < args.size()) dir = args[++i];
            else return refuse(err, "cli.usage", "unknown argument " + args[i]);
        }
        if (draftPath.empty() || dir.empty()) return usage(err);
        if (const auto clash = outputClash({{"the envelope.json of --dir", pathToUtf8(pathFromUtf8(dir) / env::kFileName)}}, {{"the --draft file", draftPath}}); !clash.empty())
            return refuse(err, "cli.usage", clash);  // MG-4755
        auto draft = env::readEnvelope(pathFromUtf8(draftPath));
        if (!draft.ok()) return refuse(err, draft.error().code, draft.error().message);
        auto done = env::completeDraft(draft.value(), nowSeconds());
        if (!done.ok()) return refuse(err, done.error().code, done.error().message);
        if (auto w = env::writeEnvelope(pathFromUtf8(dir), done.value()); !w.ok()) return refuse(err, w.error().code, w.error().message);
        out << "wrote " << env::kFileName << " " << done.value()["envelope_sha256"].asString() << "\n";
        return summary(done.value(), out);
    }
    if (sub == "check") {
        std::string file;
        bool study = false;
        for (std::size_t i = 1; i < args.size(); ++i) {
            if (args[i] == "--study") study = true;
            else if (file.empty() && args[i].rfind("--", 0) != 0) file = args[i];
            else return refuse(err, "cli.usage", "unknown argument " + args[i]);
        }
        if (file.empty()) return usage(err);
        auto e = env::readEnvelope(pathFromUtf8(file));
        if (!e.ok()) return refuse(err, e.error().code, e.error().message);
        const auto problems = study ? env::checkStudy(e.value()) : env::checkEnvelope(e.value());
        if (!problems.empty()) {
            for (std::size_t i = 1; i < problems.size(); ++i) err << problems[i].code << ": " << problems[i].detail << "\n";
            return refuse(err, problems.front().code, problems.front().detail);
        }
        return summary(e.value(), out);
    }
    if (sub == "pool") {
        std::vector<Json> envelopes;
        std::string outFile;
        std::vector<NamedFile> inputs;
        for (std::size_t i = 1; i < args.size(); ++i) {
            if (args[i] == "--out" && i + 1 < args.size()) {
                outFile = args[++i];
                continue;
            }
            inputs.push_back({"an envelope it reads", args[i]});
        }
        if (const auto clash = outputClash({{"--out", outFile}}, inputs); !clash.empty()) return refuse(err, "cli.usage", clash);  // MG-4755
        for (const auto& in : inputs) {
            auto e = env::readEnvelope(pathFromUtf8(in.path));
            if (!e.ok()) return refuse(err, e.error().code, in.path + ": " + e.error().message);
            envelopes.push_back(e.value());
        }
        auto p = env::pool(envelopes);
        if (!p.ok()) return refuse(err, p.error().code, p.error().message);
        const std::string text = p.value().dump(1) + "\n";
        if (!outFile.empty()) {
            if (auto w = platform::saveAtomic(pathFromUtf8(outFile), text); !w.ok()) return refuse(err, w.error().code, w.error().message);
        }
        out << "pooled " << envelopes.size() << " " << p.value()["treatment"].asString() << " cells " << p.value()["cells"].asInt()
            << " delivered " << p.value()["delivered"].asInt() << "\n";
        return 0;
    }
    return usage(err);
}

}  // namespace mg::cli
