# Windows renderer investigation (Bedrock 1.26.60.5)

## What is established

- Minecraft Bedrock for Windows uses the RenderDragon renderer.
- Mojang's release notes confirm RenderDragon arrived on Windows with Bedrock 1.16.200.
- Public RenderDragon references describe Windows as a DirectX platform, but the sources reviewed here do not establish whether the exact target client build 1.26.60.5 creates its primary rendering device through D3D11 or D3D12.
- Mojang's Vibrant Visuals documentation specifies Direct3D 12 Feature Level 12_1 for the Windows deferred-rendering path. That requirement applies to that graphics mode and must not be generalized into proof that every Bedrock rendering path uses D3D12.

## Why the exact API matters

OpenXR graphics binding is not selected merely because the runtime advertises an extension. For D3D11 or D3D12, the application must enable the matching OpenXR instance extension, query the runtime's graphics requirements, and provide a compatible device in the graphics binding when creating the OpenXR session.

The Khronos requirements query returns an adapter LUID and minimum feature level. BedrockVR now records these values for each D3D API advertised by the runtime. They are the runtime-side requirements; they are not the Bedrock device identity.

## Current code behavior

At mod enable time, BedrockVR:

1. Enumerates OpenXR instance extensions before creating the instance.
2. Enables the D3D11 and/or D3D12 OpenXR extensions only when advertised by the active runtime.
3. Discovers the HMD system.
4. Queries the runtime-required adapter LUID and minimum feature level for each enabled D3D extension.
5. Logs primary-stereo view count and recommended per-view dimensions.
6. Enumerates system DXGI adapters and compares their LUIDs with the OpenXR-required adapter LUIDs.

This does **not** create an OpenXR session, device, swapchain, or render pass.

## Next investigation

The next step is to identify the actual graphics device used by the target Bedrock process and compare its adapter LUID and API with the OpenXR runtime requirements. A generic DXGI adapter enumeration or the presence of `d3d11.dll`/`d3d12.dll` in the process is not sufficient evidence of which device RenderDragon uses.

The DXGI inventory is only a list of system adapters. A matching LUID tells us which local adapter the OpenXR runtime requires, not which adapter RenderDragon currently uses. The investigation must use version-specific evidence from the running Bedrock client (or reliable symbols/interface metadata) before choosing a graphics binding. Do not create a second graphics device and assume it is interchangeable with the game's renderer device.

## Sources

- Mojang, [Minecraft 1.16.200 release notes](https://feedback.minecraft.net/hc/en-us/articles/360052712132-Minecraft-1-16-200-Bedrock) — confirms RenderDragon became available on Windows.
- Mojang, [New Render Dragon Features for Creators](https://www.minecraft.net/en-us/creator/article/new-render-dragon-features-creators) — describes the deferred rendering pipeline.
- Microsoft Minecraft Creator Docs, [Enabling Deferred Technical Preview](https://learn.microsoft.com/en-us/minecraft/creator/documents/vibrantvisuals/enablingdeferredtechnicalpreview) — documents the Windows Direct3D 12 Feature Level 12_1 requirement for that mode.
- Khronos, [OpenXR Specification: D3D11 and D3D12 graphics bindings](https://registry.khronos.org/OpenXR/specs/1.1/html/xrspec.html) — defines extension enablement, adapter requirements, and graphics binding structures.
