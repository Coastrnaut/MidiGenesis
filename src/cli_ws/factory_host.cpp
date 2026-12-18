// MG-3656: the routes `midigenesis_ws factory` offers. MG-3661 moved the resolver into the Qt support library
// (include/midigenesis/qt/factory_routes.h) so the studio's Song factory panel runs the same routes.
#include "factory_host.h"

#include "midigenesis/qt/factory_routes.h"

namespace mg::wscli {

mg::cli::HostRoutes factoryHostRoutes() {
    return [](const mg::ai::factory::Arm& arm, const std::filesystem::path&, const std::map<std::string, std::string>& opt) {
        return mg::qt::resolveFactoryRoute(arm, opt);
    };
}

}  // namespace mg::wscli
