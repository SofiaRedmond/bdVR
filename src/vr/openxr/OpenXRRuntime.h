#pragma once

#include <openxr/openxr.h>

#include <cstdint>
#include <string>

namespace bedrockvr::vr {

/// Owns the OpenXR instance and inspects the headset system/runtime.
/// Session and swapchain creation wait until a Bedrock graphics binding is known.
class OpenXRRuntime {
public:
    OpenXRRuntime() = default;
    ~OpenXRRuntime();

    OpenXRRuntime(const OpenXRRuntime&) = delete;
    OpenXRRuntime& operator=(const OpenXRRuntime&) = delete;

    [[nodiscard]] bool initialize();
    void shutdown() noexcept;

    [[nodiscard]] bool isInitialized() const noexcept { return mInstance != XR_NULL_HANDLE; }
    [[nodiscard]] bool hasHeadsetSystem() const noexcept { return mSystemId != XR_NULL_SYSTEM_ID; }
    [[nodiscard]] XrSystemId systemId() const noexcept { return mSystemId; }
    [[nodiscard]] XrResult lastResult() const noexcept { return mLastResult; }
    [[nodiscard]] const std::string& runtimeName() const noexcept { return mRuntimeName; }
    [[nodiscard]] bool supportsD3D11() const noexcept { return mSupportsD3D11; }
    [[nodiscard]] bool supportsD3D12() const noexcept { return mSupportsD3D12; }
    [[nodiscard]] std::uint32_t viewCount() const noexcept { return mViewCount; }
    [[nodiscard]] std::uint32_t recommendedWidth() const noexcept { return mRecommendedWidth; }
    [[nodiscard]] std::uint32_t recommendedHeight() const noexcept { return mRecommendedHeight; }

private:
    XrInstance mInstance{XR_NULL_HANDLE};
    XrSystemId mSystemId{XR_NULL_SYSTEM_ID};
    XrResult mLastResult{XR_SUCCESS};
    std::string mRuntimeName;
    bool mSupportsD3D11{false};
    bool mSupportsD3D12{false};
    std::uint32_t mViewCount{0};
    std::uint32_t mRecommendedWidth{0};
    std::uint32_t mRecommendedHeight{0};
};

} // namespace bedrockvr::vr
