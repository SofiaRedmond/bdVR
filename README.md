# BedrockVR

Experimental research project to investigate restoring a VR experience to Minecraft Bedrock for Windows, targeting Meta Quest 3/3S through PCVR and OpenXR.

> **Status: OpenXR discovery scaffold builds successfully.** GitHub Actions compiles the Windows x64 client DLL and generates a native LeviLamina package under `bin/BedrockVR/`. The code creates an OpenXR instance, discovers an HMD system, and inspects runtime graphics extensions and primary-stereo view recommendations. It has not yet been tested inside Minecraft or with a connected Quest headset. There is no VR session or stereo rendering yet.

## Current milestone

- Reproducible Windows x64 build with XMake, clang-cl, and MSVC.
- Target compatibility pinned to LeviLamina 26.60.14 / Minecraft Bedrock 1.26.60.5.
- OpenXR SDK 1.1.49 linked into the mod.
- OpenXR instance creation and runtime name query.
- HMD system discovery.
- D3D11/D3D12 extension availability inspection.
- Primary-stereo view count and recommended per-view dimensions.
- Native mod manifest generation and CI validation.

## Goals

- Investigate an OpenXR-based VR runtime for Meta Quest PCVR.
- Research how to obtain and update Minecraft Bedrock camera/view data safely.
- Explore rendering and input integration without assuming undocumented Bedrock internals.
- Keep the VR core independent from any specific mod loader where practical.
- Automate builds and diagnostics through GitHub Actions.

## Planned components

- **Core / OpenXR:** session lifecycle, headset tracking, controller input.
- **Bedrock bridge:** version-specific integration with the Bedrock client.
- **Rendering:** investigate stereo view rendering and graphics API compatibility.
- **Input:** map VR controllers and gestures to game actions.

## Development approach

1. Keep the Windows build and native mod package reproducible.
2. Verify OpenXR runtime and headset discovery on the target PC.
3. Identify Bedrock's actual graphics API, device, queue, and frame lifecycle.
4. Establish a valid OpenXR graphics binding and session.
5. Add stereo rendering, camera pose, and controller input incrementally.

## Important limitations

OpenXR extension availability and recommended stereo dimensions do not prove that a headset is connected or that a session can be created. The current implementation does not create an OpenXR session, swapchains, or eye views.

Hooking the graphics presentation function alone does not create stereo rendering. A complete implementation must correctly provide two eye views, projection and view matrices, render targets, frame timing, and input integration. Minecraft updates may break internal hooks.

No compatibility claim is made until it has been tested against an exact Bedrock build and real PCVR runtime.

## Repository layout

```
src/
  bridge/       Bedrock integration research
  input/        VR input mapping
  mod/          Mod entry point and lifecycle
  rendering/    Stereo rendering research
  vr/openxr/    OpenXR runtime discovery
docs/           Design notes and compatibility records
```

## Build output

The Windows client workflow validates the DLL and the generated `bin/BedrockVR/manifest.json` package. Download the `bedrockvr-windows-x64-build` artifact from the latest successful [Windows build](https://github.com/SofiaRedmond/bdVR/actions/workflows/windows-build.yml).

## Contributions

This is an experimental engineering project. Please include exact game version, Windows build, GPU, and relevant logs when reporting compatibility issues. Never commit credentials, tokens, private keys, or personal files.
