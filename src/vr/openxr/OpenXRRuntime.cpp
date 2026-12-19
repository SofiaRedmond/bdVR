#include "vr/openxr/OpenXRRuntime.h"

#include <openxr/openxr_platform.h>

#include <cstring>
#include <vector>

namespace bedrockvr::vr {

OpenXRRuntime::~OpenXRRuntime() {
    shutdown();
}

bool OpenXRRuntime::initialize() {
    if (isInitialized()) {
        return hasHeadsetSystem();
    }

    XrInstanceCreateInfo createInfo{XR_TYPE_INSTANCE_CREATE_INFO};
    constexpr char appName[] = "BedrockVR";
    constexpr char engineName[] = "BedrockVR Core";
    std::memcpy(createInfo.applicationInfo.applicationName, appName, sizeof(appName));
    std::memcpy(createInfo.applicationInfo.engineName, engineName, sizeof(engineName));
    createInfo.applicationInfo.applicationVersion = 1;
    createInfo.applicationInfo.engineVersion = 1;
    createInfo.applicationInfo.apiVersion = XR_CURRENT_API_VERSION;

    mLastResult = xrCreateInstance(&createInfo, &mInstance);
    if (XR_FAILED(mLastResult)) {
        mInstance = XR_NULL_HANDLE;
        return false;
    }

    XrInstanceProperties properties{XR_TYPE_INSTANCE_PROPERTIES};
    mLastResult = xrGetInstanceProperties(mInstance, &properties);
    if (XR_SUCCEEDED(mLastResult)) {
        mRuntimeName = properties.runtimeName;
    }

    // Inspect available graphics extensions without enabling one yet. The
    // correct binding depends on the graphics device owned by Bedrock.
    std::uint32_t extensionCount = 0;
    mLastResult = xrEnumerateInstanceExtensionProperties(nullptr, 0, &extensionCount, nullptr);
    if (XR_SUCCEEDED(mLastResult) && extensionCount > 0) {
        std::vector<XrExtensionProperties> extensions(extensionCount);
        for (auto& extension : extensions) {
            extension = XrExtensionProperties{XR_TYPE_EXTENSION_PROPERTIES};
        }
        mLastResult = xrEnumerateInstanceExtensionProperties(
            nullptr,
            extensionCount,
            &extensionCount,
            extensions.data()
        );
        if (XR_SUCCEEDED(mLastResult)) {
            for (const auto& extension : extensions) {
                mSupportsD3D11 = mSupportsD3D11
                    || std::strcmp(extension.extensionName, XR_KHR_D3D11_ENABLE_EXTENSION_NAME) == 0;
                mSupportsD3D12 = mSupportsD3D12
                    || std::strcmp(extension.extensionName, XR_KHR_D3D12_ENABLE_EXTENSION_NAME) == 0;
            }
        }
    }

    XrSystemGetInfo systemInfo{XR_TYPE_SYSTEM_GET_INFO};
    systemInfo.formFactor = XR_FORM_FACTOR_HEAD_MOUNTED_DISPLAY;
    mLastResult = xrGetSystem(mInstance, &systemInfo, &mSystemId);
    if (XR_FAILED(mLastResult)) {
        mSystemId = XR_NULL_SYSTEM_ID;
        shutdown();
        return false;
    }

    // Read the runtime's recommended primary-stereo dimensions. These are
    // useful for planning swapchains, but do not create a session or render.
    std::uint32_t viewConfigurationCount = 0;
    mLastResult = xrEnumerateViewConfigurations(mInstance, mSystemId, 0, &viewConfigurationCount, nullptr);
    if (XR_SUCCEEDED(mLastResult) && viewConfigurationCount > 0) {
        std::vector<XrViewConfigurationType> viewConfigurations(viewConfigurationCount);
        mLastResult = xrEnumerateViewConfigurations(
            mInstance,
            mSystemId,
            viewConfigurationCount,
            &viewConfigurationCount,
            viewConfigurations.data()
        );
        if (XR_SUCCEEDED(mLastResult)) {
            for (const auto viewConfiguration : viewConfigurations) {
                if (viewConfiguration != XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO) {
                    continue;
                }

                std::uint32_t count = 0;
                mLastResult = xrEnumerateViewConfigurationViews(mInstance, mSystemId, viewConfiguration, 0, &count, nullptr);
                if (XR_FAILED(mLastResult) || count == 0) {
                    break;
                }

                std::vector<XrViewConfigurationView> views(count);
                for (auto& view : views) {
                    view = XrViewConfigurationView{XR_TYPE_VIEW_CONFIGURATION_VIEW};
                }
                mLastResult = xrEnumerateViewConfigurationViews(
                    mInstance,
                    mSystemId,
                    viewConfiguration,
                    count,
                    &count,
                    views.data()
                );
                if (XR_SUCCEEDED(mLastResult)) {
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
    mViewCount = 0;
    mRecommendedWidth = 0;
    mRecommendedHeight = 0;
}

} // namespace bedrockvr::vr
