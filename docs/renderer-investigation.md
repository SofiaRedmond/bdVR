# Windows renderer investigation (Bedrock 1.26.60.5)

## What is established

- Minecraft Bedrock for Windows uses the RenderDragon renderer.
- Mojang's release notes confirm RenderDragon arrived on Windows with Bedrock 1.16.200.
- Public RenderDragon references describe Windows as a DirectX platform, but the sources reviewed here do not establish whether the exact target client build 1.26.60.5 creates its primary rendering device through D3D11 or D3D12.
- LeviLamina's current client headers expose RenderDragon and bgfx renderer interfaces, including D3D11 and D3D12 context types. This is a much more direct investigation path than inferring the backend from loaded DLLs.
- The exact runtime backend and device used by the target Bedrock build are still not confirmed by this repository's own runtime telemetry.

## LeviLamina renderer-access findings

The LeviLamina **v26.60.14 release-tag headers** (the exact dependency pinned by BedrockVR) expose the following chain:

1. `dragon::platform::RenderAPI` defines `D3d11`, `D3d12`, and `D3d12rtx` values (alongside other platform APIs). This proves the API surface models these renderer types; it does not prove which one the target game selected.
2. The global `renderDragonFrameBuilder()` returns an `mce::framebuilder::FrameBuilder*`.
3. `FrameBuilder::getSupportedRenderers()` returns a vector of supported `RenderAPI` values. The method name and return type describe supported renderers, not an authoritative selected/current renderer query.
4. LeviLamina also exposes `bgfx::RendererContextI::getRendererType()`. The concrete `bgfx::d3d11::RendererContextD3D11` and `bgfx::d3d12::RendererContextD3D12` classes each implement this method. Their headers declare device members (`ID3D11Device*` / `ID3D12Device*`) in typed storage.
5. `bgfx::s_ctx()` returns a reference to the global bgfx `Context*`. In the pinned headers, `Context::m_renderCtx` and `Context::m_renderMain` are declared as `ll::TypedStorage<..., RendererContextI*>`; the `TypedStorage` alias resolves directly to the pointer type for scalar pointers, so the fields can be read through the declared C++ members rather than guessed offsets.

The current diagnostic calls `bgfx::s_ctx()` and, when the global context exists, reads the declared `m_renderCtx` and `m_renderMain` pointers. For each non-null pointer it calls the virtual `getRendererType()` and `getRendererName()` methods and logs the result. If neither context is ready when the mod enables, a `ClientLevelTickEvent` listener retries until one becomes available, avoiding repeated log spam and removing the listener when the mod disables. When the backend name is exactly `Direct3D 11` or `Direct3D 12`, the current code also downcasts to the matching concrete context type declared in the pinned headers and reads its public `m_device` member. For D3D11 it queries `IDXGIDevice` and `IDXGIAdapter` to log the native adapter LUID. For D3D12 it currently logs only that the native device pointer is present: including the full Windows SDK `d3d12.h` in this translation unit conflicts with LeviLamina's generated forward declarations, so a safe LUID query is deferred. The D3D11 path is the first code path intended to identify the adapter behind the actual bgfx context rather than merely inventorying system adapters. These are version-pinned internal fields, not a stable supported plugin API; BedrockVR does not guess offsets, reinterpret storage, retain pointers, or modify the renderer. A runtime test must still confirm that the slots are populated at the mod's enable point and that the reported contexts correspond to RenderDragon's active device.

The XMake package recipe for LeviLamina 26.60.14 selects `bedrockdata v26.60.5-client.22`, matching the target Bedrock 1.26.60.5 client data. The renderer declarations listed above were also fetched from the `v26.60.14` release tag, rather than inferred only from the moving `main` branch. This closes the source-version mismatch for the inspected declarations; it does not prove that the current process exposes a safe public accessor to the live renderer context.

## Why the exact API matters

OpenXR graphics binding is not selected merely because the runtime advertises an extension. For D3D11 or D3D12, the application must enable the matching OpenXR instance extension, query the runtime's graphics requirements, and provide a compatible device in the graphics binding when creating the OpenXR session.

The Khronos requirements query returns an adapter LUID and minimum feature level. BedrockVR records these values for each D3D API advertised by the runtime. They are the runtime-side requirements; they are not the Bedrock device identity.

## Current code behavior

At mod enable time, BedrockVR:

1. Enumerates OpenXR instance extensions before creating the instance.
2. Enables the D3D11 and/or D3D12 OpenXR extensions only when advertised by the active runtime.
3. Discovers the HMD system.
4. Queries the runtime-required adapter LUID and minimum feature level for each enabled D3D extension.
5. Logs primary-stereo view count and recommended per-view dimensions.
6. Queries `renderDragonFrameBuilder()->getSupportedRenderers()` when the public FrameBuilder pointer is available, and logs each supported RenderDragon API. This is a capability list, not proof of the selected backend.
7. Queries `bgfx::s_ctx()` and logs `getRendererName()` / `getRendererType()` for its declared `m_renderCtx` and `m_renderMain` slots when non-null. If neither slot is ready at enable time, a client-level-tick listener retries until a context appears. This is a version-pinned diagnostic, not a stable public API.
8. For exact D3D11/D3D12 backend names, reads the matching concrete context's declared native device pointer. D3D11 obtains and logs the adapter LUID through IDXGIDevice/IDXGIAdapter; D3D12 currently logs only that its native device pointer is present because including the full Windows SDK D3D12 header conflicts with LeviLamina's generated forward declarations.
9. Enumerates system DXGI adapters and compares their LUIDs with the OpenXR-required adapter LUIDs.

This diagnostic build has compiled and its installable client package has passed the CI package checks. It has not yet been run inside Minecraft. It does **not** create an OpenXR session, device, swapchain, or render pass. Runtime installation testing is now needed to confirm which context slots are populated and whether the backend/device details match the active RenderDragon renderer.

## Next investigation

1. Install the current diagnostic package into an isolated LeviLauncher instance and launch a world; confirm which context slots are non-null and what backend names/types they report.
2. For D3D11, confirm the native device pointer and adapter LUID in the live Bedrock process, then compare that LUID with the OpenXR runtime requirement. For D3D12, the current build only confirms that the native device pointer exists; adapter LUID and a compatible command queue are still required.
3. Once the graphics API, device, adapter, and required queue are validated, implement the OpenXR graphics binding, session, and swapchains.

A generic DXGI adapter enumeration or the presence of `d3d11.dll`/`d3d12.dll` in the process is not sufficient evidence of which device RenderDragon uses. Do not create a second graphics device and assume it is interchangeable with the game's renderer device.

## Sources

- LeviLamina, [RenderAPI.h](https://levimc.org/LeviLamina/api/de/de6/RenderAPI_8h_source.html) — renderer API enum.
- LeviLamina, [FrameBuilder API](https://levimc.org/LeviLamina/api/da/d9d/classmce_1_1framebuilder_1_1FrameBuilder.html) — exposes `getSupportedRenderers()`.
- LeviLamina, [FrameBuilder.h](https://github.com/LiteLDev/LeviLamina/blob/v26.60.14/src/client/common/mc/deps/minecraft_renderer/framebuilder/FrameBuilder.h) — client interface declaration.
- LeviLamina, [Globals.h](https://github.com/LiteLDev/LeviLamina/blob/v26.60.14/src/common/common/mc/common/Globals.h) — declares `renderDragonFrameBuilder()`.
- LeviLamina, [bgfx.h](https://github.com/LiteLDev/LeviLamina/blob/v26.60.14/src/client/common/mc/external/bgfx/bgfx.h) — declares `s_ctx()`.
- LeviLamina, [Context.h](https://github.com/LiteLDev/LeviLamina/blob/v26.60.14/src/client/common/mc/external/bgfx/Context.h) — declares renderer-context storage.
- LeviLamina, [RendererContextI.h](https://github.com/LiteLDev/LeviLamina/blob/v26.60.14/src/client/common/mc/external/bgfx/RendererContextI.h) — declares `getRendererType()`.
- LeviLamina v26.60.14, [release](https://github.com/LiteLDev/LeviLamina/releases/tag/v26.60.14) — exact pinned release used by this project.
- LiteLDev XMake repository, [LeviLamina 26.60.14 package recipe](https://github.com/LiteLDev/xmake-repo/blob/main/packages/l/levilamina/versions/26_60_14.lua) — pins `bedrockdata v26.60.5-client.22` for the client.
- LeviLamina, [RendererContextD3D11.h](https://github.com/LiteLDev/LeviLamina/blob/v26.60.14/src/client/common/mc/external/bgfx/RendererContextD3D11.h) and [RendererContextD3D12.h](https://github.com/LiteLDev/LeviLamina/blob/v26.60.14/src/client/common/mc/external/bgfx/RendererContextD3D12.h) — concrete context declarations and device fields.
- Mojang, [Minecraft 1.16.200 release notes](https://feedback.minecraft.net/hc/en-us/articles/360052712132-Minecraft-1-16-200-Bedrock) — confirms RenderDragon became available on Windows.
- Mojang, [New Render Dragon Features for Creators](https://www.minecraft.net/en-us/creator/article/new-render-dragon-features-creators) — describes the deferred rendering pipeline.
- Khronos, [OpenXR Specification: D3D11 and D3D12 graphics bindings](https://registry.khronos.org/OpenXR/specs/1.1/html/xrspec.html) — defines extension enablement, adapter requirements, and graphics binding structures.
