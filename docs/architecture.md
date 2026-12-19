# Initial architecture notes

## Design principle

Keep the VR runtime separate from Minecraft-specific integration. The OpenXR side should be testable without loading Minecraft. Bedrock integration should be isolated behind a version-aware bridge.

## Proposed modules

### VR core

Owns OpenXR instance/session setup, action sets, controller tracking, headset poses, swapchains, and frame timing.

### Bedrock bridge

Responsible for discovering the supported client version and connecting the VR core to the game's camera and input systems. The implementation strategy is not yet selected.

### Rendering

Must determine the graphics API and renderer behavior of the target Bedrock build. Stereo rendering requires two correctly configured eye views and cannot be achieved by intercepting Present alone.

### Loader integration

LeviLamina may be evaluated as one integration path, but it is not a mandatory architectural dependency. A direct native integration path may also be researched.

## Open questions

- Which exact Bedrock Windows version will be the first target?
- Which graphics backend is active for that version?
- What stable camera/render interfaces, if any, are available?
- What is the current compatibility status of LeviLamina for the chosen version?
- Which Quest PCVR OpenXR runtime and transport will be used for initial testing?

## Compatibility policy

Record every tested combination of Bedrock version, loader/integration method, Windows version, GPU, and OpenXR runtime. Do not infer compatibility from nearby version numbers.
