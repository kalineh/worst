# Vendored Dependencies

Copied from the Sakura checkout with the local changes described below.

`raylib/src/` and `raylib/LICENSE` come from upstream raylib tag
`6.0`: https://github.com/raysan5/raylib/tree/6.0 . The source is checked in so
builds never require a sibling repository or a raylib download.

Source archive: `https://codeload.github.com/raysan5/raylib/zip/refs/tags/6.0`

SHA-256: `a6770924fed7b25de9f6009ec236cd095a99577a3907026da2bfa21a27ad271a`

Raylib and its bundled dependencies retain their upstream license notices.
Sakura's glTF reader samples each animation channel with its own interpolation and holds its endpoint values.
Sakura's Windows GLFW backend enumerates attached DirectInput controllers on a worker thread. The event thread opens the discovered devices and delivers connection callbacks. XInput discovery remains synchronous.
The Windows build uses GLFW/OpenGL.

## Dear ImGui and raylib integration

Copied from Solcraft's vendored integration, retaining its buffered-renderer fix:

- `imgui/1.92.7`: Dear ImGui v1.92.7, upstream commit
  `dac07199cfd761113d966eb8ad739254e10df2fe`, MIT license.
- `rlimgui/raylib-5.5`: rlImGui Raylib_5_5, upstream commit
  `118221c8a532501a3c2c236b62950877cbefc2b4`, zlib license, **modified by Solcraft**.
  The backend retains grow-only VAO/VBO/IBO uploads and indexed draws in place of
  per-triangle rlVertex2f expansion, plus optional gamepad-feed control.
  Despite the pinned directory name, this project builds it against vendored raylib 6.0.

Only core ImGui sources are included. `NO_FONT_AWESOME` omits optional icons;
`IMGUI_DISABLE_SSE` avoids the SSE4.2 hash path. GUI code is C++ behind a small C
interface.


## Box3D

The C sources and headers in box3d/ come from Erin Catto's Box3D at commit 5d6364d7313e185e85e74674649f8e6c2ce50939, the revision used in Boatworld. The Windows build compiles the vendored sources locally. The MIT license accompanies the packaged executable.

## Typefaces

[Barlow SemiBold](https://github.com/jpt/barlow) comes from Sakura under the
SIL Open Font License. [Luckiest Guy](https://github.com/google/fonts/tree/main/apache/luckiestguy)
is from Google Fonts under Apache 2.0. Both ship with their licenses in assets/ui/.
