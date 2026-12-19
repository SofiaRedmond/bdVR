# VR core

The VR core is independent of Minecraft-specific camera and rendering integration.

## Current OpenXR milestone

The implementation links Khronos OpenXR 1.1.49 and:

- Creates and destroys an OpenXR instance.
- Reads the active runtime name.
- Discovers the head-mounted-display system.
- Enumerates runtime extensions and reports D3D11/D3D12 graphics-extension availability.
- Reads the primary-stereo view count and recommended per-view image dimensions.

It does not create an OpenXR session, swapchains, or eye views yet. The graphics extensions are inspected but not enabled because the correct binding depends on the graphics device owned by Bedrock.

## Expected next milestones

1. Identify Bedrock's active graphics API, device, and command queue.
2. Enable the matching OpenXR graphics extension and query its graphics requirements.
3. Create a session and swapchains using a valid Bedrock graphics binding.
4. Integrate frame timing, eye views, camera pose, and controller actions.
