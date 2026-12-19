# Windows build environment

The current LeviLamina 26.x development guide lists these requirements for Windows client mod development:

- Windows x64.
- Visual Studio 2022 or Build Tools with the **Desktop development with C++** workload and Windows SDK.
- LLVM/Clang with `clang-cl` available on `PATH`.
- XMake 3.0.0 or newer.
- Git.

References:
- [LeviLamina build toolchain FAQ](https://levimc.org/faq/develop/levilamina/build/)
- [LeviLamina install and mod project guide](https://levimc.org/LeviLamina/install/)

The GitHub Actions workflow in this repository checks whether a clean Windows runner can provide these tools and stores a diagnostic report. It does not yet compile BedrockVR: the exact Minecraft Bedrock client version and matching LeviLamina release must be selected first.

Do not assume that the newest LeviLamina release supports every Minecraft release. LeviLamina is tied to specific game versions; select a matching pair before pinning the dependency in `xmake.lua` and the package manifest.
