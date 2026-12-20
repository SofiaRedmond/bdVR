# Windows renderer investigation (Bedrock 1.26.60.5)

## Established facts

- Minecraft Bedrock for Windows uses RenderDragon.
- The target client reports support for multiple RenderDragon renderer APIs, including D3D11 and D3D12. This list is not the active backend.
- The user's system inventory reports an NVIDIA GeForce RTX 4050 Laptop GPU and Intel UHD Graphics. DXGI enumeration alone does not identify which adapter Bedrock uses.
- Meta Horizon Link is configured as the active OpenXR runtime on the test PC (confirmed by the user's settings screenshot).
- BedrockVR's latest runtime log reports OpenXR result -35 while attempting HMD system discovery. In OpenXR 1.1 this is `XR_ERROR_FORM_FACTOR_UNAVAILABLE`; it is not `XR_ERROR_RUNTIME_UNAVAILABLE`.

## Runtime test results

Two in-game tests were completed on Minecraft Bedrock 1.26.60.5 with LeviLamina 26.60.14.

### Test with headset connected but not awake

- BedrockVR loaded and enabled without a crash.
- OpenXR HMD discovery returned -35 (`XR_ERROR_FORM_FACTOR_UNAVAILABLE`).
- Minecraft reached a world and BedrockVR disabled cleanly.

### Test with Quest awake and Meta Horizon Link active

The subsequent `latest.log` confirms successful OpenXR HMD discovery:

- Runtime name: `Oculus`.
- HMD system discovery succeeded.
- D3D11 and D3D12 OpenXR graphics extensions were both advertised and enabled.
- Primary stereo configuration: 2 views, recommended per-view dimensions 2080x2096.
- Both D3D11 and D3D12 requirements report adapter LUID high=0, low=73929.
- DXGI adapter 0 is NVIDIA GeForce RTX 4050 Laptop GPU, LUID high=0, low=73929; it matches both OpenXR requirements.
- Intel UHD Graphics does not match the OpenXR-required LUID.
- RenderDragon reports support for D3D11 and D3D12 among other APIs. This list does not establish which backend/device the game actually selected.
- Minecraft reached a world and BedrockVR disabled cleanly.

This confirms that the active Oculus OpenXR runtime and Quest HMD are available, and that the runtime's required adapter is the RTX 4050. It does **not** yet prove that RenderDragon itself is using that adapter. BGFX private renderer-context inspection remains disabled because a previous virtual call through an invalid non-null sentinel pointer caused an access violation.

## LeviLamina 26.60.14 header findings

Inspection of the exact v26.60.14 generated headers found:

- `mce::framebuilder::FrameBuilder` exposes supported renderer APIs, render-resolution information, frame lifecycle methods, and resource wrapping APIs, but no public getter for the active D3D device or command queue.
- `FrameBuilderInitDependencies` and `FrameBuilderContext` expose opaque `UntypedStorage` fields rather than named device members. Their layout is not a supported device-access contract.
- BGFX's D3D11 renderer-context class contains an `ID3D11Device*` member; the D3D12 renderer-context class contains an `ID3D12Device*` member and internal command-queue state. These are private implementation details.
- The previously observed BGFX context slots included a non-null invalid sentinel. Therefore, obtaining a pointer from a private global/context slot and immediately treating it as a polymorphic renderer object is unsafe. A null check is insufficient.
- BGFX `PlatformData` and `InternalData` declarations in these generated headers are empty wrappers, so they do not provide a useful typed public accessor in this LeviLamina build.

### Integration decision

Do not add a device getter by reading private `TypedStorage` fields or casting the BGFX context slots. The header declarations establish where device state exists in BGFX's implementation, but do not establish a safe object pointer, synchronization point, or lifetime guarantee.

Before attempting a graphics binding, investigate a version-pinned and lifecycle-safe route such as an existing supported renderer callback or a carefully validated hook around renderer initialization. Any candidate must prove that it runs on the correct render thread, after device creation and before device destruction, and must validate the active renderer type and device LUID without dereferencing an unverified pointer.

## Current renderer investigation

The next blocker is identifying RenderDragon's actual D3D device/backend and safely obtaining the device/queue needed by the OpenXR graphics binding. Do not infer the selected backend from the supported-renderer list or from the matching system adapter alone.

## Renderer access safety

LeviLamina v26.60.14 headers expose BGFX renderer-context declarations, but the first attempt to call virtual methods on the context slots crashed in the target process. A non-null value in those slots was not necessarily a valid object pointer. The current code therefore does not dereference the private BGFX renderer-context fields.

Do not restore that diagnostic by checking only for null. Any future renderer inspection must establish object validity and lifecycle/ownership first, or use a safer supported integration point.

The public `renderDragonFrameBuilder()->getSupportedRenderers()` query remains a capability list only. It cannot be used to infer the selected backend.

## OpenXR graphics requirements

OpenXR D3D11/D3D12 graphics binding requires the matching extension, the runtime's graphics requirements, and a compatible graphics device. The runtime adapter LUID must be compared with the actual device used by RenderDragon. A separately created device or generic DXGI adapter inventory is not sufficient.

## Current code behavior

At mod enable time, BedrockVR:

1. Enumerates OpenXR instance extensions.
2. Enables advertised D3D11/D3D12 OpenXR graphics extensions.
3. Creates an OpenXR instance and requests the HMD system.
4. If HMD discovery succeeds, queries graphics adapter requirements and stereo view dimensions.
5. Logs RenderDragon's supported renderer API list.
6. Avoids dereferencing private BGFX renderer-context slots.
7. Enumerates system DXGI adapters for later LUID comparison.

The code does not yet create an OpenXR session, graphics binding, swapchain, or stereo render pass.

## Next steps

1. Retest with the Quest awake and actively inside Meta Horizon Link.
2. If HMD discovery succeeds, record runtime name, supported graphics extensions, required adapter LUIDs, and stereo view dimensions.
3. Identify RenderDragon's actual D3D device and adapter through a safe, version-pinned lifecycle integration point.
4. Compare the actual Bedrock adapter with OpenXR's required adapter.
5. Only then implement a graphics binding, OpenXR session, and swapchains.

## Sources

- Khronos, [OpenXR 1.1 specification](https://registry.khronos.org/OpenXR/specs/1.1/html/xrspec.html).
- LeviLamina v26.60.14, [release](https://github.com/LiteLDev/LeviLamina/releases/tag/v26.60.14).
- LeviLamina, [FrameBuilder API](https://levimc.org/LeviLamina/api/da/d9d/classmce_1_1framebuilder_1_1FrameBuilder.html).
- Mojang, [Minecraft 1.16.200 release notes](https://feedback.minecraft.net/hc/en-us/articles/360052712132-Minecraft-1-16-200-Bedrock).


## Additional lifecycle/API audit

A follow-up audit of the LeviLamina v26.60.14 client headers checked the exposed FrameBuilder interface and the available render events:

- `mce::framebuilder::FrameBuilder` is an abstract interface with frame lifecycle calls (`startFrame`, `endFrame`, `discardFrame`), capability queries, and resource APIs. Its public virtual interface still contains no accessor for the active D3D11 device, D3D12 device, or command queue.
- `ll::event::render::RenderEvent` is an empty base event.
- The exposed `BeforeUIRenderEvent` and `AfterUIRenderEvent` carry UI screen and UI render-context references. They are not a general RenderDragon frame/device lifecycle callback and do not provide a documented D3D device accessor.
- The candidate `BgfxFrameBuilder.h` path is not present at the expected location in the v26.60.14 source tree; the generated public `FrameBuilder.h` remains the relevant interface declaration inspected here.

### Consequence

The available public FrameBuilder and LeviLamina render-event interfaces do not currently provide the device pointer or a safe point to retrieve it. The UI render events are not suitable for creating the OpenXR graphics binding because their context is UI-specific and no device ownership/lifetime contract is exposed.

Do not create an OpenXR session from `BeforeUIRenderEvent` or `AfterUIRenderEvent`, and do not infer that a UI callback runs at a safe point for the main RenderDragon device.

### Next investigation path

The next source-level target is the Minecraft client-side owner/constructor path that creates and stores the `FrameBuilder` instance, plus the RenderDragon initialization path that receives the D3D device. Search for a version-pinned hook point at that construction/initialization boundary, then validate thread, device lifetime, renderer type, and adapter LUID. If no reliable owner/access path is exposed in the generated headers, the remaining work may require a narrowly scoped binary signature/hook tied to the exact Bedrock build rather than a generic LeviLamina event.


## Follow-up: GameRenderer and render-device ownership audit

A further audit of the exact LeviLamina v26.60.14 client headers traced the nearby graphics objects:

- `GameRenderer` stores a typed reference to `MinecraftGraphics`, a typed `mce::RenderGraph`, and an optional reference to `CommandListQueue`. Its exposed methods include construction, `createRenderGraph(RenderContext&, bool)`, and `renderCurrentFrame(float)`; no public getter for a D3D device or graphics queue is declared.
- `MinecraftGraphics` is constructed with an `mce::RenderContext&`. Its declared members are shader/quad/immediate-buffer/PBR/image-loader and gameplay-graphics resources. Its public API does not expose a D3D device.
- The client `CommandListQueue` constructor takes an `mce::RenderDevice&`, which confirms that the renderer's command-list infrastructure is initialized with a RenderDevice reference. However, the class exposes command-list scheduling/processing methods only; it has no public RenderDevice accessor.
- `mce::RenderDevice` is a singleton/resource-base type in the generated header, but its own storage is an opaque `UntypedStorage` field and the header declares no public D3D11/D3D12 device accessor. `mce::RenderContext` similarly exposes only a frame-state field and viewport helper in this header.

### Updated assessment

The headers establish a useful ownership chain around GameRenderer and CommandListQueue, and show that a RenderDevice is passed into command-list queue construction. They do not expose a supported route from those objects to the underlying native D3D device. The fact that the relevant members are typed as `TypedStorage` or `UntypedStorage` does not establish safe access to their internal representation.

Do not reinterpret the opaque RenderDevice storage, the GameRenderer optional reference, or RenderContext storage as native pointers. The next investigation should focus on the exact initialization implementation/symbol boundary where `CommandListQueue` receives its `mce::RenderDevice&`, or on a documented RenderDevice resource interface inherited through `ResourceBase`. Any hook must be pinned to Minecraft 1.26.60.05 and validated for render-thread execution and device lifetime before it is used for OpenXR.

This remains an investigation only: no OpenXR graphics binding or session is created, and no code path was changed as part of this audit.


## Follow-up: RenderGraph and render-pass API audit

The exact v26.60.14 client headers for the adjacent render-graph layer were inspected:

- `mce::RenderGraph` contains opaque storage and exposes only `preRenderUpdate(ScreenContext&)`; no device or command-queue accessor is declared.
- `rendergraph::RenderContext` contains references to `BaseActorRenderContext` and `FrameRenderObject`, not an exposed D3D device.
- `rendergraph::Pass` and `RenderPass` expose execution/render virtual methods receiving that render-graph context. The context's declared contract does not provide a graphics-device accessor.
- `mce::RenderContextBase` contains opaque storage only in the generated header. No public D3D interface is declared there.

### Updated conclusion

The public/generated header surface audited so far does not expose the native D3D device through GameRenderer, MinecraftGraphics, RenderGraph, rendergraph::RenderContext, CommandListQueue, mce::RenderContext, or mce::RenderDevice. Render-pass callbacks are not a supported substitute for an OpenXR graphics binding: the rendergraph context does not expose the D3D device, and adding a callback alone would not establish the correct device lifetime, frame synchronization, or swapchain integration.

The strongest remaining route is to inspect the exact Minecraft 1.26.60.05 binary's exported/imported symbols and disassembly around the CommandListQueue constructor and RenderDevice initialization, then determine whether a stable version-pinned hook can capture the RenderDevice pointer at construction. Do not infer the D3D device from opaque storage or call undocumented vtable slots. No code change or OpenXR session was made in this audit.

## Follow-up: RenderDevice constructor availability and hook constraints (2026-12-19)

The exact LeviLamina v26.60.14 client headers were inspected:

- `mce::RenderDevice` declares a default constructor and destructor marked `MCNAPI`.
- `CommandListQueue` declares a constructor taking `mce::RenderDevice&`, but that declaration is also marked `MCNAPI`.
- `RenderDeviceBase` and `RenderDeviceNull` expose only generated opaque storage; neither declares a native D3D accessor.
- `ResourceBase<T>` and `Singleton<T>` are empty generated template declarations in the shipped headers. They do not provide a usable public `getInstance()` API in this header set.

LeviLamina's own `AGENTS.md` explicitly defines `MCNAPI` as a symbol that is deliberately unavailable and says not to call it. Therefore, the constructor declaration is not a supported direct-call integration point. A detour might theoretically target a version-specific implementation address, but no exact symbol/address or machine-code signature has been established for Minecraft 1.26.60.05. Do not install such a hook based on a guessed mangled name or offset.

LeviLamina does expose a generic hook facility (`ll::memory::hook`, `hookEx`, and the `LL_*_HOOK` macros) that accepts a function pointer, signature, symbol, or address. This only supplies the detour mechanism; it does not identify or validate the target function. The MCNAPI restriction remains.

The generated BGFX DXGI headers (`bgfx/Dxgi.h`, `bgfx/SwapChainDesc.h`) are empty wrappers and do not provide a public swap-chain/device getter. The BGFX private renderer-context slots remain unsafe and must not be probed.

### Candidate next investigation

Investigate whether the actual RenderDragon presentation path can be observed through a supported DXGI/D3D interface, without assuming that a generic `Present` hook is sufficient. Before implementing a hook, establish:

1. the actual presentation API and target function used by this exact Minecraft build;
2. the swap-chain/device ownership and lifetime;
3. whether the hook runs on the render thread and at a point where OpenXR frame submission can be synchronized safely;
4. the exact D3D device obtained from the swap chain, then compare its adapter LUID against OpenXR's graphics requirements.

If those facts cannot be established from public headers and source, the next required artifact is the exact installed `Minecraft.Windows.exe` (or a matching symbol/disassembly package) for version 1.26.60.05. ChatGPT's GitHub connection cannot inspect the user's local game binary. No offsets or function signatures should be inferred from the version number alone.

No runtime hook or OpenXR session was added in this investigation.
