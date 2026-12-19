#pragma once

#include <openxr/openxr.h>

#include <string>

namespace bedrockvr::vr {

/// Owns the OpenXR instance and discovers the headset system.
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

private:
    XrInstance mInstance{XR_NULL_HANDLE};
    XrSystemId mSystemId{XR_NULL_SYSTEM_ID};
    XrResult mLastResult{XR_SUCCESS};
    std::string mRuntimeName;
};

} // namespace bedrockvr::vr
