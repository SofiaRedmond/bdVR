#include "vr/openxr/OpenXRRuntime.h"

#include <cstring>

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

    XrSystemGetInfo systemInfo{XR_TYPE_SYSTEM_GET_INFO};
    systemInfo.formFactor = XR_FORM_FACTOR_HEAD_MOUNTED_DISPLAY;
    mLastResult = xrGetSystem(mInstance, &systemInfo, &mSystemId);
    if (XR_FAILED(mLastResult)) {
        mSystemId = XR_NULL_SYSTEM_ID;
        shutdown();
        return false;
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
}

} // namespace bedrockvr::vr
