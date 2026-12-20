# Windows renderer investigation (Bedrock 1.26.60.5)

## Established facts

- Minecraft Bedrock for Windows uses RenderDragon.
- The target client reports support for multiple RenderDragon renderer APIs, including D3D11 and D3D12. This list is not the active backend.
- The user's system inventory reports an NVIDIA GeForce RTX 4050 Laptop GPU and Intel UHD Graphics. DXGI enumeration alone does not identify which adapter Bedrock uses.
- Meta Horizon Link is configured as the active OpenXR runtime on the test PC (confirmed by the user's settings screenshot).
- BedrockVR's latest runtime log reports OpenXR result -35 while attempting HMD system discovery. In OpenXR 1.1 this is `XR_ERROR_FORM_FACTOR_UNAVAILABLE`; it is not `XR_ERROR_RUNTIME_UNAVAILABLE`.

## Runtime test results

The build containing commit `f756d739` was installed and tested in Minecraft Bedrock 1.26.60.5 with LeviLamina 26.60.14.

Observed in `latest.log`:

- BedrockVR loaded successfully.
- BedrockVR's `enable()` callback ran and returned successfully.
- OpenXR initialization/HMD discovery returned -35.
- RenderDragon's supported renderer API list was logged.
- BGFX private renderer-context inspection was deliberately disabled after an earlier build crashed by calling a virtual method through an invalid non-null sentinel pointer.
- DXGI enumerated two NVIDIA/Intel adapter pairs plus Microsoft Basic Render Driver. None matched an OpenXR adapter LUID because HMD discovery failed before graphics requirements could be queried.
- Minecraft continued into a world and BedrockVR disabled cleanly.

The user subsequently confirmed that the Quest headset was connected to the PC but was not being worn/awake during this test. This is a plausible explanation for the unavailable HMD form factor, but it is not yet proven. The next runtime test should be performed with the headset awake and inside the active Meta Horizon Link PCVR environment.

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
