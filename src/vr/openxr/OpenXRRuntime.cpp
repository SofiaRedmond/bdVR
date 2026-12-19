#include "vr/openxr/OpenXRRuntime.h"

#define XR_USE_GRAPHICS_API_D3D11
#define XR_USE_GRAPHICS_API_D3D12
#include <windows.h>
#include <d3d11.h>
#include <d3d12.h>
#include <openxr/openxr_platform.h>

#include <cstring>
#include <vector>

namespace bedrockvr::vr {

namespace {

constexpr char kD3D11Extension[] = "XR_KHR_D3D11_enable";
constexpr char kD3D12Extension[] = "XR_KHR_D3D12_enable";

} // namespace

OpenXRRuntime::~OpenXRRuntime() {
    shutdown();
}

bool OpenXRRuntime::initialize() {
    if (isInitialized()) {
        return hasHeadsetSystem();
    }

    // Extensions must be enumerated before instance creation. Enable only
    // graphics bindings actually advertised by the active OpenXR runtime.
    std::uint32_t extensionCount = 0;
    XrResult extensionResult =
        xrEnumerateInstanceExtensionProperties(nullptr, 0, &extensionCount, nullptr);

    std::vector<XrExtensionProperties> extensions;
    if (XR_SUCCEEDED(extensionResult) && extensionCount > 0) {
        extensions.resize(extensionCount);
        for (auto& extension : extensions) {
            extension = XrExtensionProperties{XR_TYPE_EXTENSION_PROPERTIES};
        }

        extensionResult = xrEnumerateInstanceExtensionProperties(
            nullptr,
            extensionCount,
            &extensionCount,
            extensions.data()
        );
    }

    if (XR_SUCCEEDED(extensionResult)) {
        for (const auto& extension : extensions) {
            mSupportsD3D11 = mSupportsD3D11
                || std::strcmp(extension.extensionName, kD3D11Extension) == 0;
            mSupportsD3D12 = mSupportsD3D12
                || std::strcmp(extension.extensionName, kD3D12Extension) == 0;
        }
    }

    std::vector<const char*> enabledExtensions;
    if (mSupportsD3D11) {
        enabledExtensions.push_back(kD3D11Extension);
    }
    if (mSupportsD3D12) {
        enabledExtensions.push_back(kD3D12Extension);
    }

    XrInstanceCreateInfo createInfo{XR_TYPE_INSTANCE_CREATE_INFO};
    constexpr char appName[] = "BedrockVR";
    constexpr char engineName[] = "BedrockVR Core";
    std::memcpy(createInfo.applicationInfo.applicationName, appName, sizeof(appName));
    std::memcpy(createInfo.applicationInfo.engineName, engineName, sizeof(engineName));
    createInfo.applicationInfo.applicationVersion = 1;
    createInfo.applicationInfo.engineVersion = 1;
    createInfo.applicationInfo.apiVersion = XR_CURRENT_API_VERSION;
    createInfo.enabledExtensionCount = static_cast<std::uint32_t>(enabledExtensions.size());
    createInfo.enabledExtensionNames = enabledExtensions.empty() ? nullptr : enabledExtensions.data();

    mLastResult = xrCreateInstance(&createInfo, &mInstance);
    if (XR_FAILED(mLastResult)) {
        mInstance = XR_NULL_HANDLE;
        return false;
    }

    XrInstanceProperties properties{XR_TYPE_INSTANCE_PROPERTIES};
    if (XR_SUCCEEDED(xrGetInstanceProperties(mInstance, &properties))) {
        mRuntimeName = properties.runtimeName;
    }

    XrSystemGetInfo systemInfo{XR_TYPE_SYSTEM_GET_INFO};
    systemInfo.formFactor = XR_FORM_FACTOR_HEAD_MOUNTED_DISPLAY;
    mLastResult = xrGetSystem(mInstance, &systemInfo, &mSystemId);
    if (XR_FAILED(mLastResult)) {
        mSystemId = XR_NULL_SYSTEM_ID;
        shutdown();
        return false;
    }

    // Query the adapter LUID and minimum feature level required by the OpenXR
    // runtime. This is NOT yet proof of Bedrock's adapter; the two must be
    // compared once the game's actual D3D device is identified.
    if (mSupportsD3D11) {
        PFN_xrGetD3D11GraphicsRequirementsKHR getRequirements = nullptr;
        mD3D11RequirementsResult = xrGetInstanceProcAddr(
            mInstance,
            "xrGetD3D11GraphicsRequirementsKHR",
            reinterpret_cast<PFN_xrVoidFunction*>(&getRequirements)
        );
        if (XR_SUCCEEDED(mD3D11RequirementsResult) && getRequirements != nullptr) {
            XrGraphicsRequirementsD3D11KHR requirements{
                XR_TYPE_GRAPHICS_REQUIREMENTS_D3D11_KHR
            };
            mD3D11RequirementsResult = getRequirements(mInstance, mSystemId, &requirements);
            if (XR_SUCCEEDED(mD3D11RequirementsResult)) {
                mD3D11AdapterLuidLow = requirements.adapterLuid.LowPart;
                mD3D11AdapterLuidHigh = static_cast<std::uint32_t>(requirements.adapterLuid.HighPart);
                mD3D11MinFeatureLevel = static_cast<std::uint32_t>(requirements.minFeatureLevel);
            }
        }
    }

    if (mSupportsD3D12) {
        PFN_xrGetD3D12GraphicsRequirementsKHR getRequirements = nullptr;
        mD3D12RequirementsResult = xrGetInstanceProcAddr(
            mInstance,
            "xrGetD3D12GraphicsRequirementsKHR",
            reinterpret_cast<PFN_xrVoidFunction*>(&getRequirements)
        );
        if (XR_SUCCEEDED(mD3D12RequirementsResult) && getRequirements != nullptr) {
            XrGraphicsRequirementsD3D12KHR requirements{
                XR_TYPE_GRAPHICS_REQUIREMENTS_D3D12_KHR
            };
            mD3D12RequirementsResult = getRequirements(mInstance, mSystemId, &requirements);
            if (XR_SUCCEEDED(mD3D12RequirementsResult)) {
                mD3D12AdapterLuidLow = requirements.adapterLuid.LowPart;
                mD3D12AdapterLuidHigh = static_cast<std::uint32_t>(requirements.adapterLuid.HighPart);
                mD3D12MinFeatureLevel = static_cast<std::uint32_t>(requirements.minFeatureLevel);
            }
        }
    }

    // Read the runtime's recommended primary-stereo dimensions. This does not
    // create a session, swapchains, or eye views.
    std::uint32_t viewConfigurationCount = 0;
    XrResult viewResult = xrEnumerateViewConfigurations(
        mInstance,
        mSystemId,
        0,
        &viewConfigurationCount,
        nullptr
    );

    if (XR_SUCCEEDED(viewResult) && viewConfigurationCount > 0) {
        std::vector<XrViewConfigurationType> viewConfigurations(viewConfigurationCount);
        viewResult = xrEnumerateViewConfigurations(
            mInstance,
            mSystemId,
            viewConfigurationCount,
            &viewConfigurationCount,
            viewConfigurations.data()
        );

        if (XR_SUCCEEDED(viewResult)) {
            for (const auto viewConfiguration : viewConfigurations) {
                if (viewConfiguration != XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO) {
                    continue;
                }

                std::uint32_t count = 0;
                viewResult = xrEnumerateViewConfigurationViews(
                    mInstance,
                    mSystemId,
                    viewConfiguration,
                    0,
                    &count,
                    nullptr
                );
                if (XR_FAILED(viewResult) || count == 0) {
                    break;
                }

                std::vector<XrViewConfigurationView> views(count);
                for (auto& view : views) {
                    view = XrViewConfigurationView{XR_TYPE_VIEW_CONFIGURATION_VIEW};
                }
                viewResult = xrEnumerateViewConfigurationViews(
                    mInstance,
                    mSystemId,
                    viewConfiguration,
                    count,
                    &count,
                    views.data()
                );

                if (XR_SUCCEEDED(viewResult)) {
                    mViewCount = count;
                    for (const auto& view : views) {
                        if (view.recommendedImageRectWidth > mRecommendedWidth) {
                            mRecommendedWidth = view.recommendedImageRectWidth;
                        }
                        if (view.recommendedImageRectHeight > mRecommendedHeight) {
                            mRecommendedHeight = view.recommendedImageRectHeight;
                        }
                    }
                }
                break;
            }
        }
    }

    mLastResult = XR_SUCCESS;
    return true;
}

void OpenXRRuntime::shutdown() noexcept {
    if (mInstance != XR_NULL_HANDLE) {
        xrDestroyInstance(mInstance);
        mInstance = XR_NULL_HANDLE;
    }

    mSystemId = XR_NULL_SYSTEM_ID;
    mRuntimeName.clear();

    mSupportsD3D11 = false;
    mSupportsD3D12 = false;
    mD3D11RequirementsResult = XR_ERROR_EXTENSION_NOT_PRESENT;
    mD3D12RequirementsResult = XR_ERROR_EXTENSION_NOT_PRESENT;
    mD3D11AdapterLuidLow = 0;
    mD3D11AdapterLuidHigh = 0;
    mD3D11MinFeatureLevel = 0;
    mD3D12AdapterLuidLow = 0;
    mD3D12AdapterLuidHigh = 0;
    mD3D12MinFeatureLevel = 0;

    mViewCount = 0;
    mRecommendedWidth = 0;
    mRecommendedHeight = 0;
}

} // namespace bedrockvr::vr
