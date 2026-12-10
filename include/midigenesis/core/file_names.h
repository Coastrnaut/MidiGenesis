#pragma once
// MG-1093b: the one file-name rule shared by the export name rule (exporter::safeFileName) and the archive import name
// rule (ws::validateArchiveEntryName). Qt-free, no I/O. Contract:
// specs/1113-mg-1093b-shared-file-name-rule/contracts/file-name-rule.md.
#include <cstddef>
#include <string>
#include <string_view>

namespace mg {

// True when `component` names a Windows device: its part before the first '.', with trailing spaces removed and ASCII
// letters compared without case, is CON, PRN, AUX, NUL, COM0-COM9, LPT0-LPT9, COM/LPT followed by a superscript 1, 2 or
// 3 (UTF-8 C2 B9, C2 B2, C2 B3), CONIN$ or CONOUT$.
bool isReservedDeviceName(std::string_view component);

// The longest prefix of `text` of at most `maxBytes` bytes that does not end inside a UTF-8 sequence (a lead byte whose
// continuation bytes do not all fit is dropped with them). `text` is expected to be valid UTF-8.
std::string cutUtf8(std::string_view text, std::size_t maxBytes);

}  // namespace mg
