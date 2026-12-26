#pragma once

// Where Majora's Mask 3D grows grass: one rule per ground texture, matched by
// content hash. Lawns take the whole texture; mixed ground (paths, snow,
// paving) takes only its green part; forest floors are thinner.

#include <nlohmann/json.hpp>

namespace Oot3dNativeGame {

inline nlohmann::json Mm3dTitleGrassRuleDefaults() {
    return nlohmann::json::parse(
#include "mm3d_grass_rules.inc"
    );
}

} // namespace Oot3dNativeGame
