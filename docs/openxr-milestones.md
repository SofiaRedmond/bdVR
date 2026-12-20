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

Two in-game tests completed without a crash and reached a world.

- With the Quest connected but not awake, OpenXR HMD discovery returned `-35` (`XR_ERROR_FORM_FACTOR_UNAVAILABLE`).
- With the Quest awake inside Meta Horizon Link, the runtime was identified as `Oculus`, HMD discovery succeeded, D3D11 and D3D12 extensions were enabled, and the primary stereo configuration reported two views at 2080x2096 per view.
- The OpenXR-required adapter LUID was high=0, low=73929 for both D3D APIs. DXGI adapter 0, NVIDIA GeForce RTX 4050 Laptop GPU, matched that LUID.
- The matching OpenXR adapter is not proof that RenderDragon uses that same device. Actual renderer device discovery and safe access remain pending.
- The user successfully entered a world; BedrockVR disabled cleanly at the end of the session.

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
