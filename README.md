# BedrockVR

Experimental research project to investigate restoring a VR experience to Minecraft Bedrock for Windows, targeting Meta Quest 3/3S through PCVR and OpenXR.

> **Status: OpenXR runtime and Direct3D requirements discovery compile successfully.** GitHub Actions builds the Windows x64 client DLL and validates a native LeviLamina package. The mod enumerates and enables the runtime's available D3D11/D3D12 OpenXR extensions, discovers an HMD system, queries the runtime-required adapter LUID and minimum feature levels, and reads stereo view recommendations. It has not yet been tested inside Minecraft or with a connected Quest headset. There is no OpenXR session or stereo rendering yet.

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

The adapter LUID queried from OpenXR identifies the adapter required by the OpenXR runtime. It does not identify the graphics device used by Minecraft. The next engineering milestone is to identify Bedrock RenderDragon's actual D3D device and compare its adapter with the OpenXR requirement.

Public sources confirm RenderDragon on Windows and DirectX as the Windows graphics family, but do not yet establish whether the exact target Bedrock client 1.26.60.5 uses D3D11 or D3D12 for its active renderer. Vibrant Visuals' D3D12 requirements must not be generalized to every rendering mode. See [the renderer investigation](docs/renderer-investigation.md).

## Planned components

- **Core / OpenXR:** session lifecycle, headset tracking, controller input.
- **Bedrock bridge:** version-specific integration with the Bedrock client.
- **Rendering:** investigate stereo view rendering and graphics API compatibility.
- **Input:** map VR controllers and gestures to game actions.

## Development approach

1. Keep the Windows build and native mod package reproducible.
2. Verify OpenXR runtime and headset discovery on the target PC.
3. Identify Bedrock's actual graphics API, device, adapter, and frame lifecycle.
4. Compare the Bedrock adapter with OpenXR's required adapter.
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
