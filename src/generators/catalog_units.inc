// MG-3615 (F08) audited parameter units, included by catalog_metadata.cpp inside namespace mg::gen.
// unitsByName: the unit every strategy uses for a parameter name. unitOverrides: "strategy.param" where one strategy
// uses the same name with another unit. A name missing from both reads "unspecified" and fails catalog.metadata_units.
namespace {
const std::map<std::string, std::string>& unitsByName() {
    static const std::map<std::string, std::string> units{
    };
    return units;
}
const std::map<std::string, std::string>& unitOverrides() {
    static const std::map<std::string, std::string> units{
    };
    return units;
}
}  // namespace
