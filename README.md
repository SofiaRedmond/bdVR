# BedrockVR

Experimental research project to investigate restoring a VR experience to Minecraft Bedrock for Windows, targeting Meta Quest 3/3S through PCVR and OpenXR.

> **Status: early scaffold.** This repository does not yet contain a working VR implementation, a compiled DLL, or verified Minecraft integration.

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

1. Establish a reproducible Windows build environment.
2. Verify the target Minecraft Bedrock version and compatible integration method.
3. Build and test the OpenXR layer independently.
4. Research Bedrock rendering and camera integration.
5. Add version-specific integration only after the interfaces are understood.

## Important limitations

Hooking the graphics presentation function alone does not create stereo rendering. A complete implementation must correctly provide two eye views, projection and view matrices, render targets, frame timing, and input integration. Minecraft updates may break internal hooks.

No compatibility claim is made until it has been tested against an exact Bedrock build.

## Repository layout

```
src/
  bridge/       Bedrock integration research
  input/        VR input mapping
  mod/          Mod entry point and lifecycle
  rendering/    Stereo rendering research
  vr/           OpenXR runtime integration
docs/           Design notes and compatibility records
```

## Contributions

This is an experimental engineering project. Please include exact game version, Windows build, GPU, and relevant logs when reporting compatibility issues. Never commit credentials, tokens, private keys, or personal files.
