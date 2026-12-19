# Initial target compatibility

## Selected target

- Minecraft Bedrock for Windows (client): **1.26.60.05** (version notation in LeviLamina's compatibility table: **1.26.60.5**).
- LeviLamina line: **26.60.x**.
- Platform: Windows x64.
- Integration path for the first prototype: LeviLamina client mod.
- VR runtime target: OpenXR, initially through Meta Quest PCVR.

The official LeviLamina compatibility table lists client 1.26.60.5 under LeviLamina 26.60.x. The game and loader versions must be treated as a matched pair.

## Build dependency policy

- XMake dependency: `levilamina 26.60.14`.
- The Lip client package range is restricted to LeviLamina releases newer than 26.60.6 and below 26.61.0, because the client variant is represented in the newer `lip.toml` package format.
- OpenXR SDK dependency: 1.1.49.
- Re-check the official compatibility table and package metadata before changing either range.

## Current implementation

BedrockVR is a native LeviLamina client mod with an initial OpenXR runtime-discovery layer. On enable, it attempts to create an OpenXR instance, enable available D3D11/D3D12 graphics extensions, discover an HMD system, query runtime adapter requirements, and read stereo view recommendations.

This target selection and successful CI compilation do **not** establish that the mod has been loaded in Minecraft, that a headset is connected, or that VR rendering works.

## References

- [LeviLamina supported versions](https://levimc.org/LeviLamina/versions/)
- [LeviLamina C++ mod build tutorial](https://levimc.org/tutorials/develop/first-mod/)
- [LeviLamina releases](https://github.com/LiteLDev/LeviLamina/releases)
- [OpenXR and RenderDragon research](renderer-investigation.md)
