#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace bedrockvr::rendering {

struct GraphicsAdapterInfo {
    std::string description;
    std::uint32_t vendorId{0};
    std::uint32_t deviceId{0};
    std::uint32_t flags{0};
    std::uint32_t luidLow{0};
    std::uint32_t luidHigh{0};
};

/// Enumerates system DXGI adapters. This is an inventory only; it does not
/// identify which adapter the Bedrock renderer has selected.
[[nodiscard]] std::vector<GraphicsAdapterInfo> enumerateDxgiAdapters();

} // namespace bedrockvr::rendering
