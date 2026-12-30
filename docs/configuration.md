# Configuration

[Documentation index](README.md)

The files in `data/config/` are read before the sections. Each line is `name value`. Comments start with `;`.

## control.spo

<!-- file: config/control.spo -->
```spo
demo_name My demo
debug 1
debugFontSize 1.0
debugEnableFloor 0
debugEnableAxis 0
loop 1
sound 1
demo_start 0
demo_end 60
demo_bpm 120
slave 0
log_detail 2
```

| Name | Meaning |
|---|---|
| `demo_name` | Window title |
| `debug` | `1` shows the debug overlay and writes `demo_log.txt`. In debug mode the demo pauses at the end instead of closing |
| `debugFontSize` | Scale of the overlay font |
| `debugEnableFloor`, `debugEnableAxis` | Draw a reference grid and axis (debug mode) |
| `loop` | `1` restarts the demo when it reaches the end |
| `sound` | `1` enables audio |
| `demo_start`, `demo_end` | Demo time range, in seconds |
| `demo_bpm` | Tempo used by `beatPhase` |
| `slave` | `1` enables the editor API at `ws://127.0.0.1:29100/ws` and loads every section |
| `log_detail` | `0` nothing, `1` important messages, `2` more detail, `3` everything. Each line is written to `demo_log.txt` at once, so the log is complete even if the demo crashes or hangs |

## graphics.spo

<!-- example: graphics -->
```
gl_fullscreen 0
gl_width 1280
gl_height 720
gl_aspect 1.7777
gl_vsync 1
gl_multisample 1
gl_stencil 0
gl_colorDepth 32

; FBOs 0 to 19 are sized as the window divided by "ratio"
fbo_0_ratio 1
fbo_0_format RGBA_16F
fbo_0_colorAttachments 2
fbo_0_useFilter 1

; FBOs 20 to 24 have a fixed size
fbo_20_width 512
fbo_20_height 512
fbo_20_format RGB
fbo_20_colorAttachments 1
fbo_20_useFilter 1

; Runtime 3D textures, used by compute3D and drawVolume
volume3d_count 1
volume3d_width 128
volume3d_height 128
volume3d_depth 128
volume3d_format R16F
volume3d_useFilter 1
```

This is an excerpt: **all 25 FBOs (0 to 24) must be defined**. Start from the file in [Launcher/data/config/graphics.spo](../Launcher/data/config/graphics.spo).

| Name | Meaning |
|---|---|
| `gl_fullscreen` | Fullscreen window |
| `gl_width`, `gl_height` | Window size |
| `gl_aspect` | Aspect ratio of the demo |
| `gl_vsync` | Vertical sync (`0` or `1`) |
| `gl_multisample` | Multisample antialiasing |
| `gl_stencil`, `gl_colorDepth` | Stencil buffer and color depth |
| `fbo_N_ratio` | Size of FBO `N` (0 to 19): window size divided by this integer |
| `fbo_N_width`, `fbo_N_height` | Size of FBO `N` (20 to 24) |
| `fbo_N_format` | `RGB`, `RGBA`, `RGB_16F`, `RGBA_16F`, `RGB_32F`, `RGBA_32F`, `RG_16F` or `DEPTH` |
| `fbo_N_colorAttachments` | Number of color textures (1 to 4) |
| `fbo_N_useFilter` | Bilinear filtering when the FBO is sampled (`drawFbo2` uses its own `fFilter`) |
| `volume3d_count` | Number of runtime 3D textures |
| `volume3d_width`, `volume3d_height`, `volume3d_depth` | Size of each one |
| `volume3d_format` | `R16F`, `R32F`, `RGBA16F` or `RGBA32F` |
| `volume3d_useFilter` | Trilinear filtering |

## loader.spo

This file defines the loading screen. It is a [loading](sections/other.md#loading) section.
