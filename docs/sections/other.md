# Other sections

[Documentation index](../README.md) · [Scripting](../scripting.md)

## sound

Plays an audio file (MP3, WAV or FLAC) from `start` to `end`, synchronized with the demo time: pausing and seeking also affect the music. The audio analysis drives `beat` and the `*_freq_level` variables. The `layer` does not matter.

| Parameter | Meaning |
|---|---|
| `fVolume` | Volume, `0` to `1` |
| `sFile` | Audio file |

Audio only plays with `sound 1` in [control.spo](../configuration.md#controlspo).

Example:

<!-- example: sound -->
```spo
:::sound
id 800
start 0
end 60
enabled 1
layer 0

fVolume 0.8
sFile /pool/music/soundtrack.mp3
```

## setExpression

Evaluates its `[expression:run]` block every frame. Use it to compute values once and share them with other sections through `var0` to `var9`. Give it a **lower layer** than the sections that read them.

No parameters.

Example:

<!-- example: setExpression -->
```spo
:::setExpression
id 801
start 0
end 8
enabled 1
layer 0

[expression:run]
var0:=sin(t*2);
var1:=var0*0.5 + 0.5;
```

Another section reads them like any variable:

```
uniform float glow v1:=var1;
```

## loading

The loading screen, shown while the demo loads. Define it in `config/loader.spo`. Without it, or if the number of values is wrong, the engine uses `loadingback.jpg`, `loadingfront.jpg` and `loadingbar.jpg` from `/resources/loading/`.

The back image fades out while the front image fades in, and the bar grows from its start point to its end point. Positions go from `-1` to `1` (screen coordinates, Y up).

| Parameter | Meaning |
|---|---|
| `sBackImage` | Image shown at the start |
| `sFrontImage` | Image shown at the end |
| `sBarImage` | Image of the progress bar |
| `fBarStartX`, `fBarStartY` | Start point of the bar |
| `fBarEndX`, `fBarEndY` | End point of the bar |
| `fBarHeight` | Height of the bar |

Example:

<!-- file: config/loader.spo -->
```spo
:::loading
id loader

sBackImage /resources/loading/loadingback.jpg
sFrontImage /resources/loading/loadingfront.jpg
sBarImage /resources/loading/loadingbar.jpg

fBarStartX -0.2
fBarStartY -0.4
fBarEndX 0.2
fBarEndY -0.4
fBarHeight 0.04
```

## test

An empty section used by engine developers. It only applies the blending settings and draws nothing. No parameters.

Example:

<!-- example: test -->
```spo
:::test
id 802
start 0
end 8
enabled 1
layer 0
```
