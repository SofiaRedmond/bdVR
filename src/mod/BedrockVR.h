#pragma once

#include "ll/api/mod/NativeMod.h"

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
};

} // namespace bedrockvr
