# OpenXR integration milestones

## Implemented

- OpenXR SDK dependency pinned to 1.1.49 through XMake.
- Runtime instance creation and destruction.
- Runtime name query.
- Head-mounted-display system discovery.
- Graceful fallback: the LeviLamina mod remains loaded if no OpenXR runtime or headset is available.

## Not implemented

- OpenXR session creation.
- Direct3D graphics binding.
- Swapchains or stereo eye rendering.
- Head pose or controller action polling.
- Bedrock camera, input, or frame-loop integration.

## Test environment

Initial target: Minecraft Bedrock Windows client 1.26.60.5, LeviLamina 26.60.x, Windows x64, Meta Quest 3/3S through a PC OpenXR runtime.

The CI build verifies compilation and packaging only. Actual runtime detection must be tested on a Windows machine with a configured OpenXR runtime and connected headset.
