// `mg_evidence review-serve` (MG-3618, F11): the hashing and canonical JSON of the MG-3605 review package
// (scripts/experiments/review), so its Python only parses arguments and calls this tool (governance.r7_thin_wrappers).
// One process serves a whole run: the review modules call it many times per comparison, and a process start per hash
// would eat their time budget.
//
// Protocol: one JSON request per stdin line, one JSON reply per stdout line, flushed; the process ends at end of input.
//   {"op":"sha256","path":P}            -> {"sha256":H}      the file's bytes (read in full)
//   {"op":"sha256","hex":X}             -> {"sha256":H}      the bytes the lowercase hex string X spells
//   {"op":"canon","form":F,"value":V}   -> {"text":T,"sha256":H}  V in the canonical form F, H the sha256 of T's bytes
// Forms (canonjson.h): pretty, compact, compact-ascii, pretty-unicode, indent1, spaced, and indent2 (pretty without the
// trailing LF, as json.dumps(v, indent=2, sort_keys=True) writes it).
//   {"op":"rows.NAME",...}             -> {"text":T}         MG-3696: an experiment.py row helper's answer, T the JSON
//                                                             text in the old key order (experiment_rows.cpp)
//                                                             or {"raises":...}, the exception the old helper raised
//   {"op":"review.NAME",...}           -> {"text":T}         MG-3699: a review module helper's answer, same form
//                                                             (review_modules.cpp)
//   {"op":"runner.begin"|"runner.step"|"runner.end",...}       MG-3697: experiment.run()'s decisions as a step engine
//                                                             (experiment_runner.cpp; contract in specs/3697-...)
// A request that cannot be served gets {"error":REASON,"kind":"missing"|"io"|"value"}; the process keeps serving.
#include "canonjson.h"
#include "cli.h"
#include "experiment_rows.h"
#include "review_modules.h"
#include "experiment_runner.h"
#include "commands.h"
#include "files.h"

#include <cstdio>
#include <filesystem>
#include <system_error>
#include <iostream>
#include <string>
#include <vector>

#if defined(_WIN32)
#include <fcntl.h>
#include <io.h>
#endif

namespace mgevidence {

namespace {

using mg::Json;
using mg::JsonObject;

Json fault(const std::string& kind, const std::string& reason) {
    return Json(JsonObject{{"error", reason}, {"kind", kind}});
}

std::optional<std::string> fromHex(const std::string& hex) {
    if (hex.size() % 2 != 0) return std::nullopt;
    const auto nibble = [](char c) -> int {
        if (c >= '0' && c <= '9') return c - '0';
        if (c >= 'a' && c <= 'f') return c - 'a' + 10;
        return -1;
    };
    std::string out;
    out.reserve(hex.size() / 2);
    for (std::size_t i = 0; i < hex.size(); i += 2) {
        const int hi = nibble(hex[i]), lo = nibble(hex[i + 1]);
        if (hi < 0 || lo < 0) return std::nullopt;
        out.push_back(static_cast<char>(hi * 16 + lo));
    }
    return out;
}

std::optional<Form> serveForm(const std::string& name, bool& stripNewline) {
    stripNewline = false;
    if (name == "indent2") {
        stripNewline = true;
        return Form::Pretty;
    }
    if (name == "pretty-unicode") return Form::PrettyUnicode;
    if (name == "indent1") return Form::Indent1;
    if (name == "spaced") return Form::Spaced;
    return formFromName(name);
}

Json answer(const std::string& line) {
    std::string why;
    const auto request = parseJson(line, &why);
    if (!request || !request->isObject()) return fault("value", "invalid request: " + why);
    const auto& r = request->asObject();
    const auto op = r.find("op");
    if (op == r.end() || !op->second.isString()) return fault("value", "missing op");
    if (op->second.asString() == "sha256") {
        const auto path = r.find("path");
        const auto hex = r.find("hex");
        if ((path == r.end()) == (hex == r.end())) return fault("value", "sha256 needs path or hex");
        if (path != r.end()) {
            if (!path->second.isString()) return fault("value", "invalid path");
            const fs::path file = pathFromUtf8(path->second.asString());
            const auto bytes = readBytes(file);
            std::error_code ec;
            if (!bytes) return fault(fs::exists(file, ec) ? "io" : "missing", "cannot read " + path->second.asString());
            return Json(JsonObject{{"sha256", sha256(*bytes)}});
        }
        const auto bytes = hex->second.isString() ? fromHex(hex->second.asString()) : std::nullopt;
        if (!bytes) return fault("value", "invalid hex");
        return Json(JsonObject{{"sha256", sha256(*bytes)}});
    }
    if (op->second.asString() == "canon") {
        const auto form = r.find("form");
        const auto value = r.find("value");
        bool strip = false;
        const auto f = form != r.end() && form->second.isString() ? serveForm(form->second.asString(), strip) : std::nullopt;
        if (!f || value == r.end()) return fault("value", "canon needs a known form and a value");
        try {
            std::string text = dumps(value->second, *f);
            if (strip && !text.empty() && text.back() == '\n') text.pop_back();
            const std::string digest = sha256(text);
            return Json(JsonObject{{"text", std::move(text)}, {"sha256", digest}});
        } catch (const CanonError& e) {
            return fault("value", e.what());
        }
    }
    if (op->second.asString().rfind("rows.", 0) == 0) return rowsAnswer(op->second.asString().substr(5), r);
    if (op->second.asString().rfind("review.", 0) == 0) return reviewAnswer(op->second.asString().substr(7), r);
    if (op->second.asString().rfind("runner.", 0) == 0) return runnerAnswer(op->second.asString().substr(7), r);
    return fault("value", "unknown op " + op->second.asString());
}

int serve(const std::vector<std::string>& words, std::string&, std::string& err) {
    if (!words.empty()) {
        err = "usage: mg_evidence review-serve   (requests on stdin, one JSON object per line)\n";
        return kExitUsage;
    }
#if defined(_WIN32)
    _setmode(_fileno(stdin), _O_BINARY);
#endif
    std::string line;
    while (std::getline(std::cin, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty()) continue;
        const std::string reply = dumps(answer(line), Form::CompactAscii) + "\n";
        std::fwrite(reply.data(), 1, reply.size(), stdout);
        std::fflush(stdout);
    }
    return kExitOk;
}

}  // namespace

Command reviewServeCommand() {
    Command c;
    c.name = "review-serve";
    c.summary = "serve sha256 and canonical JSON to the MG-3605 review package over stdin/stdout lines (MG-3618)";
    c.schema = "mg.evidence.review_serve/1";
    c.usage = "(requests on stdin)";
    c.run = [](const Args&) -> Outcome {
        throw EvidenceError(kExitInternal, "evidence.internal", "review-serve is a raw command");
    };
    c.raw = serve;
    return c;
}

}  // namespace mgevidence
