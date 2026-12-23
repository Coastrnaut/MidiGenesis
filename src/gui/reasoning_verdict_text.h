#pragma once
// MG-3943 reasoning-setting verdict line (contract: specs/3943-mg-3943-studio-verdict-display/contracts/verdict-line.md).
// Turns one audit record into the line the provider studio shows under "Last status check": the record's own core
// verdict (MG-2596 effortAccepted; empty reads "not audited", never a pass) and its reasons in words, built only from the
// setting handed over and the reasoning-token report. No reasoning, prompt or answer text, key or credential is read.
#include <QString>

#include "midigenesis/ai/audit.h"

namespace mg::gui {

QString reasoningVerdictLine(const mg::ai::AuditRecord& r);
QString noCallYetLine();

}  // namespace mg::gui
