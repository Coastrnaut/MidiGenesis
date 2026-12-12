#pragma once
// JSON form of the bounded child run (MG-1027, Round 8 F08-5, R8F08-AC04). Header-only on the core side, because
// mg_platform does not link the JSON parser. The run outcome and the parse result are reported separately: a run that
// did not end in `exited` is not parsed, and its JSON part carries the registry code of the run outcome (proc.timeout,
// proc.output_cap, proc.start); a run that exited is parsed with Json::parse, whose own json.* code reports a parse
// failure. The exit code is not judged here (a caller decides what a non-zero code means). Never throws.
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/core/errors.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/core/result.h"

namespace mg {

struct BoundedJson {
    platform::BoundedResult run;
    Result<Json> json;
};

inline BoundedJson runBoundedJson(const std::string& program, const std::vector<std::string>& args,
                                  const platform::BoundedOptions& options = {}) {
    platform::BoundedResult run = platform::runBounded(program, args, options);
    switch (run.kind) {
        case platform::RunKind::Exited: {
            Result<Json> parsed = Json::parse(run.out);
            return BoundedJson{std::move(run), std::move(parsed)};
        }
        case platform::RunKind::Timeout: {
            Result<Json> failed = Result<Json>::fail(std::string(err::kProcTimeout), run.message);
            return BoundedJson{std::move(run), std::move(failed)};
        }
        case platform::RunKind::OutputCap: {
            Result<Json> failed = Result<Json>::fail(std::string(err::kProcOutputCap), run.message);
            return BoundedJson{std::move(run), std::move(failed)};
        }
        case platform::RunKind::StartFailed:
            break;
    }
    Result<Json> failed = Result<Json>::fail(std::string(err::kProcStart), run.message);
    return BoundedJson{std::move(run), std::move(failed)};
}

}  // namespace mg
