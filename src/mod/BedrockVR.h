#pragma once

#include "ll/api/mod/NativeMod.h"
#include "vr/openxr/OpenXRRuntime.h"

namespace bedrockvr {

class BedrockVR {
public:
    static BedrockVR& getInstance();

    BedrockVR() : mSelf(*ll::mod::NativeMod::current()) {}

    [[nodiscard]] ll::mod::NativeMod& getSelf() const { return mSelf; }

    bool load();
    bool enable();
    bool disable();

private:
    ll::mod::NativeMod& mSelf;
    vr::OpenXRRuntime mOpenXR;
};

} // namespace bedrockvr
