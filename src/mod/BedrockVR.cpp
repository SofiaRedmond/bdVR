#include "mod/BedrockVR.h"

// LeviLamina rejects native mods that do not export its unified allocator marker.
// This header must be included in exactly one translation unit.
#define LL_MEMORY_OPERATORS
#include "ll/api/memory/MemoryOperators.h"

#include "ll/api/mod/RegisterHelper.h"
#include "ll/api/event/EventBus.h"
#include "ll/api/event/world/ClientLevelTickEvent.h"
#include "mc/common/Globals.h"
#include "mc/deps/minecraft_renderer/framebuilder/FrameBuilder.h"
#include "mc/external/render_dragon/platform/RenderAPI.h"

#include <d3d11.h>
#include <dxgi.h>
#include "rendering/DxgiAdapterProbe.h"

namespace bedrockvr {
namespace {

const char* renderApiName(dragon::platform::RenderAPI api) noexcept {
    using dragon::platform::RenderAPI;
    switch (api) {
    case RenderAPI::Default: return "Default";
    case RenderAPI::D3d11: return "D3D11";
    case RenderAPI::D3d12: return "D3D12";
    case RenderAPI::D3d12rtx: return "D3D12-RTX";
    case RenderAPI::Gnm: return "GNM";
    case RenderAPI::Agc: return "AGC";
    case RenderAPI::Metal: return "Metal";
    case RenderAPI::Noop: return "Noop";
    case RenderAPI::OpenGL: return "OpenGL";
    case RenderAPI::OpenGLES: return "OpenGL ES";
    case RenderAPI::Vulkan: return "Vulkan";
    case RenderAPI::Vulkan13: return "Vulkan 1.3";
    default: return "Unknown";
    }
}


} // namespace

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
    } else if (mOpenXR.lastResult() == XR_ERROR_FORM_FACTOR_UNAVAILABLE) {
        getSelf().getLogger().warn(
            "OpenXR xrGetSystem failed: XR_ERROR_FORM_FACTOR_UNAVAILABLE ({}). "
            "The runtime was found, but it did not provide an available HMD system. "
            "Make sure the Quest is awake and the active Link session is running. "
            "BedrockVR will remain enabled without VR.",
            static_cast<int>(mOpenXR.lastResult())
        );
    } else {
        getSelf().getLogger().warn(
            "OpenXR initialization failed (result: {}). "
            "BedrockVR will remain enabled without VR.",
            static_cast<int>(mOpenXR.lastResult())
        );
    }

    // The public FrameBuilder API reports renderer backends supported by
    // RenderDragon. This is not the same as the backend selected for this run.
    if (auto* frameBuilder = renderDragonFrameBuilder()) {
        const auto supportedRenderers = frameBuilder->getSupportedRenderers();
        getSelf().getLogger().info(
            "RenderDragon reports {} supported renderer API(s); this list does not identify the active backend.",
            supportedRenderers.size()
        );
        for (const auto api : supportedRenderers) {
            getSelf().getLogger().info(
                "RenderDragon supported renderer API: {} (enum={})",
                renderApiName(api),
                static_cast<unsigned int>(api)
            );
        }
    } else {
        getSelf().getLogger().warn(
            "RenderDragon FrameBuilder is not available; supported renderer APIs could not be queried."
        );
    }

    // Do not dereference BGFX's private renderer-context pointers here.
    // On this Bedrock/LeviLamina build one slot contains a non-null sentinel,
    // not a valid RendererContextI object; probing it caused an access violation.
    getSelf().getLogger().info(
        "BGFX private renderer-context inspection is disabled; active backend identification is deferred."
    );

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
    if (mRendererRetryListener) {
        ll::event::EventBus::getInstance().removeListener(mRendererRetryListener);
        mRendererRetryListener.reset();
    }
    mRendererDiagnosticsComplete = false;
    mOpenXR.shutdown();
    getSelf().getLogger().info("BedrockVR client module disabled.");
    return true;
}

} // namespace bedrockvr

LL_REGISTER_MOD(bedrockvr::BedrockVR, bedrockvr::BedrockVR::getInstance());
