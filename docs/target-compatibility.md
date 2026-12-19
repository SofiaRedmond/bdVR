# Initial target compatibility

## Selected target

- Minecraft Bedrock for Windows (client): **1.26.60.05** (version notation in LeviLamina's compatibility table: **1.26.60.5**).
- LeviLamina line: **26.60.x**.
- Platform: Windows x64.
- Integration path for the first prototype: LeviLamina client mod.
- VR runtime target: OpenXR, initially through Meta Quest PCVR.

The official LeviLamina compatibility table lists client 1.26.60.5 under LeviLamina 26.60.x. The game and loader versions must be treated as a matched pair.

## Build dependency policy

- XMake dependency: `levilamina 26.60.*`.
- The Lip client package range is restricted to LeviLamina releases newer than 26.60.6 and below 26.61.0, because the client variant is represented in the newer `lip.toml` package format.
- Re-check the official compatibility table and package metadata before changing either range.

## Important distinction

This target selection only establishes the intended loader/game compatibility. It does **not** establish that BedrockVR's VR rendering integration works. The current C++ source is a minimal LeviLamina client module that logs lifecycle messages; it does not create an OpenXR session, render stereo views, or communicate with a headset.

## References

- [LeviLamina supported versions](https://levimc.org/LeviLamina/versions/)
- [LeviLamina C++ mod build tutorial](https://levimc.org/tutorials/develop/first-mod/)
- [LeviLamina releases](https://github.com/LiteLDev/LeviLamina/releases)
