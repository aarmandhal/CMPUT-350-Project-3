#pragma once

namespace ECSEngine {

// the treasure chest; opened becomes true when the player touches it with all three keys
struct TreasureComponent {
    bool opened = false;
};

}  // namespace ECSEngine