// SHA-256 of the independent file-format oracles (MG-861, R6-286). FIPS 180-4, standard C++20 only.
// Independence rule: no product library, include directory, header or copied code.
#pragma once

#include <string>
#include <string_view>

namespace oracle {

// Lower-case hexadecimal SHA-256 of the given bytes.
std::string sha256Hex(std::string_view bytes);

}  // namespace oracle
