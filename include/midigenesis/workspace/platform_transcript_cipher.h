#pragma once
// The platform transcript cipher seam for programs outside the service layer (the workspace command line, ADR 0008
// rule wscli-no-gui-network). Declared here without Qt, defined by mg_qtsupport (src/qt/transcript_cipher.cpp, the same
// object as mg::qt::makePlatformTranscriptCipher): DPAPI (dpapi-user-v1) on Windows, the unavailable cipher elsewhere.
// Only targets that link mg_qtsupport may call it; mg_core itself never does.
#include <memory>

#include "midigenesis/workspace/transcripts.h"

namespace mg::ws {

std::unique_ptr<TranscriptCipher> makePlatformTranscriptCipher();

}  // namespace mg::ws
