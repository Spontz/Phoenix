# Scripting

[Documentation index](README.md)

## Data folder

```
data/
  config/       global configuration, loaded first (control.spo, graphics.spo, loader.spo)
  resources/    engine shaders and textures
  pool/         your assets (any folder name works)
  output/       videos recorded from Cacablu (created when needed)
  *.spo         one section per file
```

## Script format

A section script starts with `:::` followed by the section type. The rest is one value per line:

<!-- example: format -->
```spo
:::drawImage
id 10
start 0
end 8
enabled 1
layer 1

; A comment
fClearScreenBuffer 1
fClearDepthBuffer 1
fFullscreen 1
fFitToContent 1
fFilter 1
sImage /resources/textures/tv.jpg

[shader]
path /resources/shaders/sections/drawImage/drawImage.glsl

[expression:run]
tx:=0;
```

Rules:

- Lines that start with `;`, a space or a tab are ignored.
- Separate the name and the value with a single space.
- Parameters are read **by order, not by name**. The first letter of the name gives the type:
  - `f` is a number (float). Booleans are `0` or `1`.
  - `s` is a string, such as a file path.
  - `c` (or the keyword `spline`) is a spline file.
- Write all the parameters before the first `[shader]` or `[expression:run]` block.
- A block ends at the next line that starts with `[`, or at the end of the file.
- A section whose number of parameters, strings or shader blocks is wrong is not loaded. The log says what it expected.

### Common fields

| Field | Meaning |
|---|---|
| `id` | Unique identifier of the section, used in the log and by the editor |
| `start`, `end` | Demo time, in seconds, when the section starts and ends |
| `enabled` | `1` to run it, `0` to skip it |
| `layer` | Execution order within a frame: lower layers run first, so higher layers draw on top |
| `blend` | Optional. Source and destination blend factors |
| `blendequation` | Optional. `ADD` (default), `SUBTRACT` or `REVERSE_SUBTRACT` |

In standalone mode only the sections that overlap the demo time range are loaded.

### Section state

A section is initialized again every time the demo enters its time range: playing, seeking or looping. Sections that keep a state between frames ([compute3D](sections/volumes.md#compute3d) with `fEveryFrame 0`, [efxAccum](sections/effects.md#efxaccum) and the [emitters](sections/particles.md#emitter-state)) start from zero. Pausing and resuming keeps the state.

### Blending

`blend` takes two OpenGL factors, for example `blend SRC_ALPHA ONE_MINUS_SRC_ALPHA` (alpha blending) or `blend SRC_ALPHA ONE` (additive). Valid factors:

`ZERO`, `ONE`, `SRC_COLOR`, `ONE_MINUS_SRC_COLOR`, `DST_COLOR`, `ONE_MINUS_DST_COLOR`, `SRC_ALPHA`, `ONE_MINUS_SRC_ALPHA`, `DST_ALPHA`, `ONE_MINUS_DST_ALPHA`, `CONSTANT_COLOR`, `ONE_MINUS_CONSTANT_COLOR`, `CONSTANT_ALPHA`, `ONE_MINUS_CONSTANT_ALPHA`, `SRC_ALPHA_SATURATE`.

Without `blend`, the section draws with blending disabled.

## Expressions

The `[expression:run]` block contains formulas that are evaluated while the section runs, usually every frame. They use the [ExprTk](https://github.com/ArashPartow/exprtk) syntax:

```
tx:=sin(t)*2; ty:=0; tz:=if(t > 4, 1, 0);
```

- `:=` assigns and `;` separates statements.
- Common functions: `sin`, `cos`, `tan`, `abs`, `min`, `max`, `clamp`, `sqrt`, `exp`, `log`, `floor`, `if(condition, a, b)`.
- There is no `pi` constant. Write `3.14159265`.
- Angles of positioning variables are in degrees, while `sin` and `cos` take radians.

Each section adds its own variables (position, rotation and so on). These are available in every section:

| Variable | Value |
|---|---|
| `t` | Seconds since the section started |
| `tend` | Section duration |
| `tdemo` | Demo time |
| `fps` | Current frames per second |
| `beat` | Audio beat detection (1 on a beat, then fades) |
| `beatPhase` | Musical beat phase `[0, 1)`, from `demo_bpm` |
| `low_freq_level`, `mid_freq_level`, `high_freq_level` | Audio energy by band |
| `mouseX`, `mouseY` | Mouse position |
| `vpWidth`, `vpHeight`, `aspectRatio` | Current viewport |
| `fbo0Width`, `fbo0Height` ... `fbo24Width`, `fbo24Height` | FBO sizes |
| `var0` ... `var9` | Shared variables, written by [setExpression](sections/other.md#setexpression) or any expression |
| `cam_posX/Y/Z`, `cam_upX/Y/Z`, `cam_yaw`, `cam_pitch`, `cam_roll`, `cam_fov` | Active camera |
| `lightN_posX/Y/Z`, `lightN_dirX/Y/Z` | Position and direction of light `N` (0 to 3) |
| `lightN_colAmbR/G/B`, `lightN_colDifR/G/B`, `lightN_colSpcR/G/B` | Ambient, diffuse and specular color |
| `lightN_ambientStrength`, `lightN_specularStrength` | Strengths |
| `lightN_constant`, `lightN_linear`, `lightN_quadratic` | Attenuation |

## Shader blocks

A `[shader]` block names the shader file and, optionally, sets its uniforms:

```
[shader]
path /pool/shaders/model.glsl
uniform float speed v1:=2*t;
uniform vec3 tint v1:=1; v2:=0.5; v3:=0.25;
uniform sampler2D logo /pool/textures/logo.png
```

Shader files contain every stage, separated by `#type vertex`, `#type fragment`, `#type geometry` or `#type compute` lines. Vertex attribute locations are listed in the [Vertex layout](../README.md#vertex-layout).

### Uniform lines

The format is `uniform <type> <name> <value> [options]`. Use single spaces between the first four words.

| Type | Value |
|---|---|
| `float`, `int`, `uint` | `v1:=...;` |
| `vec2`, `vec3`, `vec4` | `v1:=...; v2:=...;` and so on, one per component |
| `mat3`, `mat4` | `v1` to `v9` or `v16`, column by column |
| `sampler2D` | Image path, or `fboN` |
| `samplerCube` | Folder with `right.jpg`, `left.jpg`, `top.jpg`, `bottom.jpg`, `front.jpg` and `back.jpg` |

Values are expressions, evaluated every frame with the same variables as above. Spaces inside the value are removed, so do not use word operators such as `and` or `or`.

Options:

| Sampler | Option | Effect |
|---|---|---|
| Image | `FILTER:LINEAR`, `FILTER:NONE` | Bilinear or nearest filtering |
| Image, cubemap | `FLIP:TRUE`, `FLIP:FALSE` | Flip vertically when loading |
| FBO | `ATTACHMENT:N` | Send only color attachment `N` |
| FBO | `ATTACHMENT:DEPTH` | Send the depth buffer |
| FBO | `MIPMAP` | Send a mipmapped copy |

`uniform sampler2D name fboN` sends every color attachment of an FBO. If the FBO has more than one, the uniform must be an array: `uniform sampler2D name[2]`.

The engine also fills some uniforms on its own when a shader declares them, such as `t`, `iResolution` or `uCameraPos`. See [Uniforms supplied by the engine](../README.md#uniforms-supplied-by-the-engine).

## Spline files

Splines are text files with one keyframe per line and values separated by **tabs**:

<!-- file: pool/splines/path.spline -->
```
; x	y	z
-1.0	0.0	0.0
0.0	0.8	0.0
1.0	0.0	0.0
0.0	-0.8	0.0
-1.0	0.0	0.0
```

- Every line must have the same number of values, at most 31.
- Comments start with `;`. **Blank lines are not allowed.**
- Keyframes are spread evenly over the spline duration, which is the section duration unless the section says otherwise.
- Values between keyframes are interpolated with a smooth Hermite curve.
