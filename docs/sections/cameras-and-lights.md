# Cameras and lights

[Documentation index](../README.md) · [Scripting](../scripting.md)

A camera section sets the active camera for the sections that run **after it in the same frame**, so give it a lower `layer` than the things it must affect. Without a camera section the engine uses its internal camera.

The camera sections take one parameter, the **mode**:

| Mode | Behavior |
|---|---|
| `0` Free | Uses the internal camera, moved with keyboard and mouse |
| `1` Spline | Reads every camera value from a spline file |
| `2` Formula | Sets the camera from `[expression:run]` |
| `3` Spline and formula | Reads the spline into `c*` variables, then `[expression:run]` computes the final values |

In modes 2 and 3 a variable that the expression does not assign keeps its default value.

Press **Space** to save the current camera to `<id>-camera_fps.cam` or `<id>-camera_target.cam` (`cameraFPS` in mode 0, `cameraTarget` in modes 1 to 3). The saved files can be used as splines.

Camera spline files have 12 tab-separated columns, in this order:

| Column | cameraFPS | cameraTarget |
|---|---|---|
| 1-3 | Position x, y, z | Position x, y, z |
| 4-6 | Up vector x, y, z | Target x, y, z |
| 7-9 | Yaw, pitch, roll | Yaw, pitch, roll |
| 10-12 | Field of view, near, far | Field of view, near, far |

The up vector of a `cameraFPS` file records how the camera was oriented when it was saved. Mode 1 does not apply it: the orientation comes from yaw, pitch and roll.

## cameraFPS

A first-person camera: it has a position and looks in the direction given by yaw, pitch and roll.

| Parameter | Meaning |
|---|---|
| `fCameraMode` | Mode, `0` to `3` |
| `spline` | Spline file, for modes 1 and 3 |

Expression variables:

| Variable | Default | Meaning |
|---|---|---|
| `PosX`, `PosY`, `PosZ` | `0, 0, 3` | Position |
| `Yaw` | `-90` | Horizontal angle in degrees (`-90` looks along -Z) |
| `Pitch` | `0` | Vertical angle in degrees |
| `Roll` | `0` | Rotation around the view direction, in degrees |
| `Fov` | `45` | Vertical field of view in degrees |
| `Near`, `Far` | `0.1`, `10000` | Clipping planes |
| `UpX`, `UpY`, `UpZ` | `0, 1, 0` | Direction the camera keeps upright (modes 2 and 3). For example, `UpY:=-1` turns the view upside down. `Roll` is applied on top of it |
| `cPosX` ... `cFar` | | Read only: the spline values in mode 3. `cUpX`, `cUpY`, `cUpZ` already include the roll, so copying them to `Up*` applies it twice |

Example (formula mode, orbiting the origin):

<!-- example: cameraFPS -->
```spo
:::cameraFPS
id 100
start 0
end 8
enabled 1
layer 0

fCameraMode 2

[expression:run]
PosX:=3*sin(t*0.5); PosY:=0.5; PosZ:=3*cos(t*0.5);
Yaw:=-90 - t*0.5*57.2958;
Pitch:=-9;
Fov:=50;
```

## cameraTarget

A camera placed at a position and looking at a target point.

| Parameter | Meaning |
|---|---|
| `fCameraMode` | Mode, `0` to `3` |
| `spline` | Spline file, for modes 1 and 3 |

Expression variables:

| Variable | Default | Meaning |
|---|---|---|
| `PosX`, `PosY`, `PosZ` | `0, 0, 3` | Position |
| `TargetX`, `TargetY`, `TargetZ` | `0, 0, 0` | Point the camera looks at |
| `Yaw`, `Pitch`, `Roll` | `0, 0, 0` | Extra rotation in degrees, applied on top of the look-at direction |
| `Fov` | `45` | Vertical field of view in degrees |
| `Near`, `Far` | `0.1`, `10000` | Clipping planes |
| `cPosX` ... `cFar`, `cTargetX`, `cTargetY`, `cTargetZ` | | Read only: the spline values in mode 3 |

Example (formula mode):

<!-- example: cameraTarget -->
```spo
:::cameraTarget
id 101
start 0
end 8
enabled 1
layer 0

fCameraMode 2

[expression:run]
PosX:=3*sin(t*0.5); PosY:=1; PosZ:=3*cos(t*0.5);
TargetX:=0; TargetY:=0; TargetZ:=0;
```

Example (spline mode), with the spline file it reads:

<!-- file: pool/splines/camera.spline -->
```
; posX	posY	posZ	targetX	targetY	targetZ	yaw	pitch	roll	fov	near	far
0.0	0.5	3.0	0.0	0.0	0.0	0.0	0.0	0.0	45.0	0.1	1000.0
2.0	1.0	2.0	0.0	0.0	0.0	0.0	0.0	0.0	40.0	0.1	1000.0
3.0	0.5	0.0	0.0	0.0	0.0	0.0	0.0	0.0	45.0	0.1	1000.0
```

<!-- example: cameraTargetSpline -->
```spo
:::cameraTarget
id 102
start 0
end 8
enabled 1
layer 0

fCameraMode 1
spline /pool/splines/camera.spline

[expression:run]
; Not used in mode 1. Without a block the log reports "Empty expression"
PosX:=0;
```

## light

Animates one of the four engine lights: lights `0` and `1` are spot lights, `2` and `3` point lights. Shaders do not receive light values automatically: pass them with `uniform` lines.

| Parameter | Meaning |
|---|---|
| `fLightNum` | Light to modify, `0` to `3` |
| `fLinkToCamera` | `1` places the light at the camera, pointing forward |
| `fShadowMapping` | `1` computes the light's shadow matrix |
| `fShadowNear`, `fShadowFar` | Near and far planes of the shadow projection |
| `fShadowSize` | Half size of the orthographic shadow projection |
| `fDrawLight` | `1` draws a cube at the light position, in the ambient color (useful while editing) |
| `fDrawLightSize` | Size of that cube |

An `[expression:run]` block is required. Variables: `light_posX`, `light_posY`, `light_posZ`, `light_dirX`, `light_dirY`, `light_dirZ` (the point the light aims at, used by the shadow matrix), `light_colAmbR/G/B`, `light_colDifR/G/B`, `light_colSpcR/G/B`, `light_ambientStrength`, `light_specularStrength`, `light_constant`, `light_linear`, `light_quadratic`. The `light_` prefix refers to the light chosen in `fLightNum`. All colors and strengths start at zero.

The shadow matrix of **light 0** is sent as `uniform mat4 lightSpaceMatrix` to the `drawScene` and `drawSceneMatrix*` shaders.

Example:

<!-- example: light -->
```spo
:::light
id 103
start 0
end 8
enabled 1
layer 0

fLightNum 0
fLinkToCamera 0
fShadowMapping 1
fShadowNear 0.1
fShadowFar 50
fShadowSize 5
fDrawLight 1
fDrawLightSize 0.1

[expression:run]
light_posX:=cos(t); light_posY:=0.5; light_posZ:=sin(t);
light_dirX:=0; light_dirY:=0; light_dirZ:=0;
light_colAmbR:=1; light_colAmbG:=0.8; light_colAmbB:=0.3;
light_ambientStrength:=0.3;
```

Another section's shader reads it like this:

```
uniform vec3 lightPosition v1:=light0_posX; v2:=light0_posY; v3:=light0_posZ;
```
