# OpenXR integration milestones

## Implemented

- OpenXR SDK dependency pinned to 1.1.49 through XMake.
- Runtime instance creation and destruction.
- Runtime name query.
- Runtime extension enumeration before instance creation.
- Conditional enablement of the D3D11 and D3D12 OpenXR graphics extensions.
- Head-mounted-display system discovery.
- D3D11/D3D12 runtime adapter LUID and minimum feature-level queries.
- Primary-stereo view configuration count and recommended per-view dimensions.
- Graceful fallback: the LeviLamina mod remains enabled if no OpenXR runtime or headset is available.
- Native LeviLamina package generation with a validated manifest.

## Not implemented

- Discovery of Bedrock's actual RenderDragon graphics device and adapter.
- Matching Bedrock's adapter with OpenXR's required adapter.
- OpenXR session creation.
- Direct3D graphics binding.
- Swapchains or stereo eye rendering.
- Head pose or controller action polling.
- Bedrock camera, input, or frame-loop integration.

## Test environment

Initial target: Minecraft Bedrock Windows client 1.26.60.5, LeviLamina 26.60.x, Windows x64, Meta Quest 3/3S through a PC OpenXR runtime.

The CI build verifies compilation and package structure only. Actual runtime discovery must be tested on a Windows machine with a configured OpenXR runtime and connected headset.
