#include "mod/BedrockVR.h"

#include "ll/api/mod/RegisterHelper.h"
#include "rendering/DxgiAdapterProbe.h"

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
            "OpenXR graphics extensions enabled: D3D11={}, D3D12={}",
            mOpenXR.supportsD3D11(),
            mOpenXR.supportsD3D12()
        );
        getSelf().getLogger().info(
            "OpenXR primary-stereo views: count={}, recommended size={}x{} per view",
            mOpenXR.viewCount(),
            mOpenXR.recommendedWidth(),
            mOpenXR.recommendedHeight()
        );

        if (XR_SUCCEEDED(mOpenXR.d3d11RequirementsResult())) {
            getSelf().getLogger().info(
                "OpenXR D3D11 adapter requirement: LUID high={}, low={}, minimum feature level={}",
                mOpenXR.d3d11AdapterLuidHigh(),
                mOpenXR.d3d11AdapterLuidLow(),
                mOpenXR.d3d11MinFeatureLevel()
            );
        } else if (mOpenXR.supportsD3D11()) {
            getSelf().getLogger().warn(
                "OpenXR D3D11 adapter requirements query failed: {}",
                static_cast<int>(mOpenXR.d3d11RequirementsResult())
            );
        }

        if (XR_SUCCEEDED(mOpenXR.d3d12RequirementsResult())) {
            getSelf().getLogger().info(
                "OpenXR D3D12 adapter requirement: LUID high={}, low={}, minimum feature level={}",
                mOpenXR.d3d12AdapterLuidHigh(),
                mOpenXR.d3d12AdapterLuidLow(),
                mOpenXR.d3d12MinFeatureLevel()
            );
        } else if (mOpenXR.supportsD3D12()) {
            getSelf().getLogger().warn(
                "OpenXR D3D12 adapter requirements query failed: {}",
                static_cast<int>(mOpenXR.d3d12RequirementsResult())
            );
        }
    } else {
        getSelf().getLogger().warn(
            "OpenXR initialization or HMD discovery failed (result: {}). "
            "BedrockVR will remain enabled without VR until an OpenXR runtime is available.",
            static_cast<int>(mOpenXR.lastResult())
        );
    }

    // DXGI inventory helps map the OpenXR-required LUID to a local adapter.
    // It is deliberately not described as Bedrock's active renderer device.
    const auto adapters = rendering::enumerateDxgiAdapters();
    getSelf().getLogger().info(
        "DXGI system adapter inventory: {} adapter(s). This does not identify Bedrock's selected renderer device.",
        adapters.size()
    );

    for (std::size_t index = 0; index < adapters.size(); ++index) {
        const auto& adapter = adapters[index];
        const bool matchesOpenXrD3D11 =
            XR_SUCCEEDED(mOpenXR.d3d11RequirementsResult())
            && adapter.luidLow == mOpenXR.d3d11AdapterLuidLow()
            && adapter.luidHigh == mOpenXR.d3d11AdapterLuidHigh();
        const bool matchesOpenXrD3D12 =
            XR_SUCCEEDED(mOpenXR.d3d12RequirementsResult())
            && adapter.luidLow == mOpenXR.d3d12AdapterLuidLow()
            && adapter.luidHigh == mOpenXR.d3d12AdapterLuidHigh();

        getSelf().getLogger().info(
            "DXGI adapter {}: '{}' vendor={}, device={}, LUID high={}, low={}, flags={}, OpenXR D3D11 match={}, D3D12 match={}",
            index,
            adapter.description,
            adapter.vendorId,
            adapter.deviceId,
            adapter.luidHigh,
            adapter.luidLow,
            adapter.flags,
            matchesOpenXrD3D11,
            matchesOpenXrD3D12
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
