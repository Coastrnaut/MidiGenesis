// Planted (MG-966): declares and calls a product function without its header.
#include <string>
namespace mg::core { std::string toJsonText(int); }
int planted() { return static_cast<int>(mg::core::toJsonText(1).size()); }
