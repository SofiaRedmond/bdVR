# Rendering

## Known facts

The target Windows client uses RenderDragon. Mojang confirmed its arrival on Windows in Bedrock 1.16.200. Public references identify DirectX as the Windows graphics family, but the exact D3D API used by the selected client build 1.26.60.5 has not yet been verified.

Vibrant Visuals' Windows deferred-rendering path has a Direct3D 12 Feature Level 12_1 requirement. This is not proof that the baseline renderer uses D3D12 in every graphics mode.

See [the renderer investigation](../../docs/renderer-investigation.md) for source links and evidence boundaries.

## Current status

- OpenXR D3D11/D3D12 runtime extension availability is detected.
- OpenXR runtime adapter LUID and minimum feature-level requirements are queried and logged for supported APIs.
- Recommended primary-stereo view dimensions are queried.
- DXGI system adapters are enumerated and their LUIDs are compared with the OpenXR-required adapter LUIDs. This does not reveal Bedrock's active device.

No Bedrock graphics device has been identified or acquired. No OpenXR session, graphics binding, swapchain, or stereo rendering implementation is present.

## Next work

1. Identify the actual RenderDragon D3D device and adapter for Bedrock 1.26.60.5.
2. Compare the game's adapter LUID and API with OpenXR's queried requirements.
3. Establish a safe integration point that shares the game's graphics device and respects its frame/resource synchronization.
4. Only then create an OpenXR session and swapchains.
