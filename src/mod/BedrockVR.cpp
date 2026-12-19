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
    getSelf().getLogger().info("BedrockVR experimental client module enabled.");
    return true;
}

bool BedrockVR::disable() {
    getSelf().getLogger().info("BedrockVR client module disabled.");
    return true;
}

} // namespace bedrockvr

LL_REGISTER_MOD(bedrockvr::BedrockVR, bedrockvr::BedrockVR::getInstance());
