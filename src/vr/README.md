# VR core

The VR core is independent of Minecraft-specific camera and rendering integration.

## Current OpenXR milestone

The implementation links Khronos OpenXR 1.1.49 and:

- Creates and destroys an OpenXR instance.
- Enumerates runtime extensions before instance creation.
- Enables D3D11 and/or D3D12 graphics extensions only when advertised.
- Reads the active runtime name.
- Discovers the head-mounted-display system.
- Queries the runtime-required adapter LUID and minimum feature level for each enabled D3D API.
- Reads the primary-stereo view count and recommended per-view image dimensions.

The adapter requirements belong to the OpenXR runtime. They do not identify Bedrock's renderer device, which must be independently discovered and compared.

The implementation does not create an OpenXR session, swapchains, or eye views. The graphics binding must use a compatible graphics device from the game's renderer and must obey the game's resource and frame synchronization.

## Expected next milestones

1. Identify Bedrock's active graphics API, device, adapter LUID, and command queue.
2. Compare the Bedrock adapter with the OpenXR runtime requirements.
3. Establish the matching OpenXR graphics binding.
4. Create a session and swapchains.
5. Integrate frame timing, eye views, camera pose, and controller actions.
