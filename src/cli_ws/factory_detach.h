#pragma once
// MG-3669: `factory run|rerun --detach` in midigenesis_ws: this program starts itself once more, detached.
#include "../cli/factory_batch_cli.h"

namespace mg::wscli {
mg::cli::Detacher factoryDetacher();
}  // namespace mg::wscli
