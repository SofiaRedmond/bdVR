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
#include "mc/external/bgfx/bgfx.h"
#include "mc/external/bgfx/Context.h"
#include "mc/external/bgfx/RendererContextI.h"
#include "mc/external/bgfx/RendererContextD3D11.h"
#include "mc/external/bgfx/RendererContextD3D12.h"

#include <d3d11.h>
#include <dxgi.h>
#include <cstring>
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

void logNativeRendererAdapter(char const* slot, bgfx::RendererContextI* renderer, char const* rendererName) {
    auto& logger = BedrockVR::getInstance().getSelf().getLogger();

    // The pinned LeviLamina headers expose these concrete context classes
    // and their device members. Downcast only after the virtual backend name
    // identifies the corresponding BGFX implementation.
    if (std::strcmp(rendererName, "Direct3D 11") == 0) {
        auto* context = static_cast<bgfx::d3d11::RendererContextD3D11*>(renderer);
        ID3D11Device* device = context->m_device;
        if (!device) {
            logger.warn("bgfx renderer context '{}': D3D11 device pointer is null.", slot);
            return;
        }

        IDXGIDevice* dxgiDevice = nullptr;
        HRESULT hr = device->QueryInterface(IID_PPV_ARGS(&dxgiDevice));
        if (FAILED(hr) || !dxgiDevice) {
            logger.warn("bgfx renderer context '{}': QueryInterface(IDXGIDevice) failed: 0x{:08X}.", slot, static_cast<unsigned int>(hr));
            return;
        }

        IDXGIAdapter* adapter = nullptr;
        hr = dxgiDevice->GetAdapter(&adapter);
        dxgiDevice->Release();
        if (FAILED(hr) || !adapter) {
            logger.warn("bgfx renderer context '{}': GetAdapter failed: 0x{:08X}.", slot, static_cast<unsigned int>(hr));
            return;
        }

        DXGI_ADAPTER_DESC description{};
        hr = adapter->GetDesc(&description);
        adapter->Release();
        if (FAILED(hr)) {
            logger.warn("bgfx renderer context '{}': GetDesc failed: 0x{:08X}.", slot, static_cast<unsigned int>(hr));
            return;
        }

        logger.info(
            "bgfx renderer context '{}': native D3D11 adapter LUID high={}, low={}, vendor={}, device={}.",
            slot,
            static_cast<unsigned int>(description.AdapterLuid.HighPart),
            description.AdapterLuid.LowPart,
            description.VendorId,
            description.DeviceId
        );
        return;
    }

    if (std::strcmp(rendererName, "Direct3D 12") == 0) {
        auto* context = static_cast<bgfx::d3d12::RendererContextD3D12*>(renderer);
        ID3D12Device* device = context->m_device;
        if (!device) {
            logger.warn("bgfx renderer context '{}': D3D12 device pointer is null.", slot);
            return;
        }

        // LeviLamina's generated D3D12 headers intentionally forward-declare
        // some SDK structures; including the full Windows SDK d3d12.h here
        // causes type redefinitions. Keep this branch to safe device-presence
        // diagnostics until an ABI-compatible adapter query is available.
        logger.info(
            "bgfx renderer context '{}': native D3D12 device is present at {}. Adapter LUID query is deferred.",
            slot,
            static_cast<void*>(device)
        );
        return;
    }

    logger.info("bgfx renderer context '{}': native adapter query not implemented for backend '{}'.", slot, rendererName);
}

void logBgfxRendererContext(char const* slot, bgfx::RendererContextI* renderer) {
    if (!renderer) {
        BedrockVR::getInstance().getSelf().getLogger().info("bgfx renderer context '{}': not initialized / null.", slot);
        return;
    }

    const char* rendererName = renderer->getRendererName();
    const auto rendererType = renderer->getRendererType();
    BedrockVR::getInstance().getSelf().getLogger().info(
        "bgfx renderer context '{}': backend='{}', renderer type={}.",
        slot,
        rendererName ? rendererName : "(unnamed)",
        static_cast<int>(rendererType)
    );

    if (rendererName) {
        logNativeRendererAdapter(slot, renderer, rendererName);
    }
}

bool logActiveBgfxRendererContexts() {
    // These are version-pinned LeviLamina/bgfx internals, not a stable public
    // API. Read only the declared fields from the exact 26.60.14 headers;
    // never infer offsets or retain these pointers beyond this diagnostic.
    bgfx::Context* context = bgfx::s_ctx();
    if (!context) {
        return false;
    }

    auto* renderContext = context->m_renderCtx;
    auto* mainContext = context->m_renderMain;
    if (!renderContext && !mainContext) {
        return false;
    }
    if (renderContext) {
        logBgfxRendererContext("render", renderContext);
    }
    if (mainContext) {
        logBgfxRendererContext("main", mainContext);
    }
    return true;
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
    } else {
        getSelf().getLogger().warn(
            "OpenXR initialization or HMD discovery failed (result: {}). "
            "BedrockVR will remain enabled without VR until an OpenXR runtime is available.",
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

    // bgfx's live renderer contexts expose the selected backend name/type.
    // This reads version-pinned fields from LeviLamina 26.60.14 and is a
    // diagnostic only; it does not take ownership of or modify the contexts.
    mRendererDiagnosticsComplete = logActiveBgfxRendererContexts();
    if (!mRendererDiagnosticsComplete) {
        getSelf().getLogger().info("BGFX renderer context is not ready yet; will retry the read-only diagnostic on client level ticks.");
        mRendererRetryListener = ll::event::EventBus::getInstance().emplaceListener<ll::event::ClientLevelTickEvent>(
            [this](ll::event::ClientLevelTickEvent&) {
                if (mRendererDiagnosticsComplete) {
                    return;
                }
                if (logActiveBgfxRendererContexts()) {
                    mRendererDiagnosticsComplete = true;
                    getSelf().getLogger().info("BGFX renderer context diagnostic completed after renderer initialization.");
                }
            }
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
