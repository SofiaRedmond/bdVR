# VR core

The VR core is independent of Minecraft-specific camera and rendering integration.

## Current OpenXR milestone

The first implementation links Khronos OpenXR 1.1.49, creates an OpenXR instance, reads the active runtime name, and requests the head-mounted-display system. It does not create an OpenXR session, swapchains, or eye views yet.

An OpenXR session requires a graphics binding for the renderer used by the target Bedrock build. That binding must be established before attempting stereo rendering.

## Expected next milestones

1. Verify instance and HMD discovery with Quest Link and an installed OpenXR runtime.
2. Enumerate runtime extensions and graphics requirements.
3. Identify Bedrock's active graphics API and supported interception/integration points.
4. Create a session and swapchains only after a valid graphics binding is available.
