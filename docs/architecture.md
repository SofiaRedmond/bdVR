# BedrockVR architecture

## Design principle

Keep the VR runtime separate from Minecraft-specific integration. The OpenXR side should be testable without loading Minecraft. Bedrock integration should be isolated behind a version-aware bridge.

## Components

### VR core

Owns OpenXR instance/session setup, action sets, controller tracking, headset poses, swapchains, and frame timing. The current implementation reaches runtime/HMD discovery and D3D graphics requirement queries; it does not create a session.

### Bedrock bridge

Responsible for discovering the supported client version and connecting the VR core to the game's camera and input systems. The implementation strategy is not yet selected.

### Rendering

The target Windows client uses RenderDragon. Public evidence confirms the DirectX family on Windows but does not yet establish whether Bedrock 1.26.60.5 uses D3D11 or D3D12 for its active renderer/device. The game's actual graphics device and adapter LUID must be identified before selecting an OpenXR binding.

### Loader integration

LeviLamina is the initial integration path for the prototype, not a permanent architectural requirement. A direct native integration path may also be researched.

## Open questions

- Which exact D3D API and device does RenderDragon use in Bedrock 1.26.60.5?
- Can the Bedrock renderer's device and command queue be safely shared with OpenXR?
- What stable camera/render interfaces, if any, are available?
- Which Quest PCVR OpenXR runtime and transport will be used for initial testing?

## Compatibility policy

Record every tested combination of Bedrock version, loader/integration method, Windows version, GPU, and OpenXR runtime. Do not infer compatibility from nearby version numbers or from a successful compile.

## Research

See [renderer investigation](renderer-investigation.md) for the current evidence and references.
