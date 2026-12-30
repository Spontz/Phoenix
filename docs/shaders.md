# Bundled shaders

[Documentation index](README.md) · [Scripting](scripting.md)

The shaders in `Launcher/data/resources/shaders/` can be used by any section. Copy one to `/pool/` to change it.

## Post-processing

Located in `/resources/shaders/postprocessing/`. Draw the scene into an FBO ([fboBind and fboUnbind](sections/framebuffers.md)) and run the shader with a [drawQuad](sections/images-and-quads.md#drawquad) section. The shaders read up to three channels:

| Channel | Content | Declaration in the `[shader]` block |
|---|---|---|
| `iChannel0` | Scene color | `uniform sampler2D iChannel0 fbo0` |
| `iChannel1` | Scene depth | `uniform sampler2D iChannel1 fbo0 ATTACHMENT:DEPTH` |
| `iChannel2` | Scene color with mipmaps | `uniform sampler2D iChannel2 fbo0 MIPMAP` |

If the FBO has two or more color attachments, add `ATTACHMENT:0` to `iChannel0` and `iChannel2`.

Shaders that only read `iChannel0` also work in `drawImage`, `drawVideo` and `drawFbo2`, which can place the result in 3D. Declare no sampler lines there: the section binds its own texture.

Depth based shaders treat pixels without geometry (and the sky drawn by `drawSkybox`) as background.

| Shader | Channels | Effect |
|---|---|---|
| `post_ascii` | 0 | ASCII art |
| `post_bloom` | 0, 2 | Bright areas bleed light |
| `post_blur` | 0 | Fast one-pass blur along `direction` |
| `post_cinematic` | 0 | Chromatic aberration, grading, vignette, grain and bars |
| `post_color_grade` | 0 | Saturation, contrast and tint |
| `post_comic` | 0, 1 | Ink lines, posterized colors and halftone |
| `post_crt` | 0 | Old CRT television |
| `post_depth_contours` | 0, 1 | Lines of equal distance with a moving pulse |
| `post_depth_of_field` | 0, 1, 2 | Depth of field with auto focus |
| `post_edge_detector` | 0 | Edge detector with several kernels and color modes |
| `post_edges` | 0 | Sobel edges |
| `post_electroscopia` | 0 | Left to right reveal, as a transition |
| `post_filter_blur` | 0 | Gaussian blur with adjustable spread |
| `post_fog` | 0, 1 | Distance and height fog |
| `post_glitch` | 0 | Digital glitch |
| `post_hatching` | 0 | Cross-hatching |
| `post_hologram` | 0, 1 | Science fiction hologram |
| `post_lensflare` | none | Sun and lens flares, added with `blend ONE ONE` |
| `post_night_vision` | 0 | Night vision goggles |
| `post_oil_paint` | 0 | Oil painting |
| `post_passthrough` | 0 | Shows the scene as is |
| `post_pixel_art` | 0, 2 | Low resolution and dithering |
| `post_ssao` | 0, 1 | Ambient occlusion from depth |
| `post_thermal` | 1, 2 | Thermal camera |
| `post_debug_buffers` | 0, 1, 2 | Debug: every input at once |
| `post_debug_depth` | 1 | Debug: depth buffer |
| `post_debug_normals` | 1 | Debug: normals rebuilt from depth |

Every setting is a uniform with a default value, declared at the top of each file.

Example:

```
[shader]
path /resources/shaders/postprocessing/post_fog.glsl
uniform sampler2D iChannel0 fbo0
uniform sampler2D iChannel1 fbo0 ATTACHMENT:DEPTH
uniform float fogDensity v1:=0.05;
```

## Model shaders

Located in `/resources/shaders/sections/drawScene/`, for `drawScene`, `drawSceneMatrix` and `drawSceneMatrixFolder`. All of them support skinned animation.

| Shader | Effect |
|---|---|
| `model_mega_material` | Recommended material: PBR for glTF, Blinn-Phong for OBJ, FBX and DAE, normal maps |
| `model_textured` | Diffuse texture without lighting |
| `model_basic` | Single color |
| `model_pixel_lighting` | Blinn-Phong with flat normals |
| `model_toon_material` | Cel shading with outline |
| `model_rim_lighting_material` | Soft light with a bright rim |
| `model_hatching_material` | Pencil sketch |
| `model_noise_distortion_material` | Noise displacement and dissolve |
| `model_uniforms` | Template for your own uniforms |
| `model_diagnostics` | Debug: geometry check |
| `model_debug_normals`, `model_debug_uv`, `model_debug_textures`, `model_debug_skinning`, `model_debug_playback` | Debug views |

The `legacy/` subfolder keeps older material shaders.

The lit shaders use these uniforms:

```
uniform vec3 lightPosition v1:=3; v2:=4; v3:=5;
uniform int directionalLight v1:=1;
uniform vec3 lightColor v1:=1; v2:=0.96; v3:=0.9;
```

With `directionalLight` 1, `lightPosition` is a direction; with 0 it is a point in the scene.

Translucent materials, such as glass, and files without ambient or specular color are explained in [materials](sections/models.md#materials). The lit shaders handle non-uniform and mirrored (negative) scale.

For the instanced sections (`drawSceneMatrixInstanced*`) use `/resources/shaders/sections/drawSceneInstanced/model_mega_instanced.glsl`: the mega material reading the instance matrix.

## Shared uniform values

Sections that use the same shader file share one program, so a uniform keeps the last value any of them set. Set in every section each uniform you rely on: for example, if one section sets a red `lightColor`, the others that use the same shader stay red unless they set their own.

## Section shaders

Each section also has its default shaders in `/resources/shaders/sections/` (for example `drawImage/`, `drawVolume/`, `compute3D/` and the particle folders). See the [section reference](README.md#section-reference).
