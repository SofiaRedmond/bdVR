# OpenXR integration milestones

## Implemented

- OpenXR SDK dependency pinned to 1.1.49 through XMake.
- Runtime extension enumeration and conditional D3D11/D3D12 extension enablement.
- OpenXR instance creation/destruction and runtime name query.
- HMD system discovery request through `xrGetSystem`.
- D3D11/D3D12 runtime adapter LUID and minimum feature-level queries, when HMD discovery succeeds.
- Primary-stereo view count and recommended per-view dimensions, when HMD discovery succeeds.
- Graceful fallback: the LeviLamina mod remains enabled when OpenXR cannot provide an HMD system.
- Native LeviLamina package generation with a validated manifest.
- Successful in-game load and enable test on Minecraft Bedrock 1.26.60.5 / LeviLamina 26.60.14.

## Current runtime test

The first in-game test after disabling unsafe private BGFX context inspection completed without a crash and reached a world. OpenXR HMD discovery returned `-35` (`XR_ERROR_FORM_FACTOR_UNAVAILABLE`). The user confirmed that Meta Horizon Link was configured as the active OpenXR runtime, but the Quest was connected and not being worn/awake during that test. Retest with the headset awake inside the active Link PCVR environment is pending.

## Not implemented

- Discovery of Bedrock's actual RenderDragon graphics device and adapter.
- Matching Bedrock's adapter with OpenXR's required adapter.
- OpenXR session creation and graphics binding.
- Swapchains or stereo eye rendering.
- Head pose or controller action polling.
- Bedrock camera, input, or frame-loop integration.

## Test environment

Initial target: Minecraft Bedrock Windows client 1.26.60.5, LeviLamina 26.60.14, Windows x64, Meta Quest 3/3S through Meta Horizon Link.

CI verifies compilation and package structure only. Runtime compatibility is recorded only after in-game tests.
