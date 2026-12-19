#include "mod/BedrockVR.h"

#include "ll/api/mod/RegisterHelper.h"

namespace bedrockvr {

BedrockVR& BedrockVR::getInstance() {
    static BedrockVR instance;
    return instance;
}

bool BedrockVR::load() {
    getSelf().getLogger().info("BedrockVR scaffold loaded.");
    return true;
}

bool BedrockVR::enable() {
    if (mOpenXR.initialize()) {
        getSelf().getLogger().info("OpenXR instance initialized; runtime: {}", mOpenXR.runtimeName());
        getSelf().getLogger().info("OpenXR HMD system discovered.");
        getSelf().getLogger().info(
            "OpenXR graphics extensions: D3D11={}, D3D12={}",
            mOpenXR.supportsD3D11(),
            mOpenXR.supportsD3D12()
        );
        getSelf().getLogger().info(
            "OpenXR primary-stereo views: count={}, recommended size={}x{} per view",
            mOpenXR.viewCount(),
            mOpenXR.recommendedWidth(),
            mOpenXR.recommendedHeight()
        );
    } else {
        getSelf().getLogger().warn(
            "OpenXR initialization or HMD discovery failed (result: {}). "
            "BedrockVR will remain enabled without VR until an OpenXR runtime is available.",
            static_cast<int>(mOpenXR.lastResult())
        );
    }

    getSelf().getLogger().info("BedrockVR experimental client module enabled.");
    return true;
}

bool BedrockVR::disable() {
    mOpenXR.shutdown();
    getSelf().getLogger().info("BedrockVR client module disabled.");
    return true;
}

} // namespace bedrockvr

LL_REGISTER_MOD(bedrockvr::BedrockVR, bedrockvr::BedrockVR::getInstance());
