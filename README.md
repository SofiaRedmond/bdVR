# BedrockVR

Experimental research project to investigate restoring a VR experience to Minecraft Bedrock for Windows, targeting Meta Quest 3/3S through PCVR and OpenXR.

> **Status: diagnostic client build succeeds; ready for the first in-launcher loading test.** The current build creates an OpenXR instance, discovers the HMD system when a runtime is available, queries graphics requirements and stereo view recommendations, and inspects BGFX's live renderer contexts. It reads the native D3D11 device and adapter LUID when that backend is reported; for D3D12 it currently confirms the native device pointer only. If BGFX is not initialized when the mod enables, a client-level-tick listener retries the read-only diagnostic. This build has not yet been tested inside Minecraft or with a connected Quest headset. It does not create an OpenXR session, swapchains, or stereo rendering.

## Current milestone

- Reproducible Windows x64 build with XMake, clang-cl, and MSVC.
- Target compatibility pinned to LeviLamina 26.60.14 / Minecraft Bedrock 1.26.60.5.
- OpenXR SDK 1.1.49 linked into the mod.
- OpenXR instance creation and runtime name query.
- Runtime extension enumeration before instance creation.
- Conditional enablement of D3D11 and D3D12 graphics extensions.
- HMD system discovery.
- Runtime-required D3D adapter LUID and minimum feature-level queries.
- Primary-stereo view count and recommended per-view dimensions.
- Native mod manifest generation and CI validation.
- A clean installable package ZIP is produced by CI.

## Important distinction

The adapter LUID queried from OpenXR identifies the adapter required by the OpenXR runtime. It does not identify the graphics device used by Minecraft. The immediate next milestone is to install this diagnostic build in the target LeviLauncher instance and inspect its runtime logs. This will confirm whether the active BGFX context and native device can be read safely at runtime, and whether the D3D11 adapter matches OpenXR's requirement. D3D12 adapter identification and its required command queue remain unresolved.

Public sources confirm RenderDragon on Windows and DirectX as the Windows graphics family, but do not yet establish whether the exact target Bedrock client 1.26.60.5 uses D3D11 or D3D12 for its active renderer. Vibrant Visuals' D3D12 requirements must not be generalized to every rendering mode. See [the renderer investigation](docs/renderer-investigation.md).

## Planned components

- **Core / OpenXR:** session lifecycle, headset tracking, controller input.
- **Bedrock bridge:** version-specific integration with the Bedrock client.
- **Rendering:** investigate stereo view rendering and graphics API compatibility.
- **Input:** map VR controllers and gestures to game actions.

## Development approach

1. Keep the Windows build and native mod package reproducible.
2. Verify OpenXR runtime and headset discovery on the target PC.
3. Run the first in-launcher diagnostic test and identify Bedrock's active graphics API/device.
4. Confirm the Bedrock adapter matches OpenXR's required adapter (D3D11 path first; D3D12 still needs queue/adapter work).
5. Establish a valid OpenXR graphics binding and session.
6. Add stereo rendering, camera pose, and controller input incrementally.

## Important limitations

The current implementation does not create an OpenXR session, swapchains, or eye views. It does not yet read headset pose or controller state. A successful CI build proves compilation and package structure only; it does not prove the mod loads in Minecraft or that VR works.

Hooking the graphics presentation function alone does not create stereo rendering. A complete implementation must correctly provide two eye views, projection and view matrices, render targets, frame timing, and input integration. Minecraft updates may break internal hooks.

## Repository layout

```
src/
  bridge/       Bedrock integration research
  input/        VR input mapping
  mod/          Mod entry point and lifecycle
  rendering/    Stereo rendering research
  vr/openxr/    OpenXR runtime and graphics requirement discovery
docs/           Design notes and compatibility records
```

## Build output

The Windows client workflow validates the DLL and generated `bin/BedrockVR/manifest.json`, then creates `BedrockVR-client-windows-x64.zip` containing the installable native mod package. Download it from the latest successful [Windows build](https://github.com/SofiaRedmond/bdVR/actions/workflows/windows-build.yml).

## Contributions

This is an experimental engineering project. Please include exact game version, Windows build, GPU, and relevant logs when reporting compatibility issues. Never commit credentials, tokens, private keys, or personal files.
