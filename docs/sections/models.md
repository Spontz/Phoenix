# Model sections

[Documentation index](../README.md) · [Scripting](../scripting.md)

These sections draw 3D models (glTF/GLB, FBX, OBJ and the other formats supported by Assimp) with your own shader. Each mesh sets its material uniforms and textures, listed in [Model draws](../../README.md#model-draws-drawscene-and-drawscenematrix).

The models are seen through the active camera, unless the model has its own cameras and `drawScene` selects one with `CameraNumber`.

All five need one `[shader]` block and an `[expression:run]` block.

The engine ships ready made [model shaders](../shaders.md#model-shaders), including `model_mega_material`.

## Materials

Each mesh sends the values declared by its file. Missing ones get the same defaults as the Shader Editor: `Mat_Kd` white, `Mat_Ka` and `Mat_Ks` black (glTF declares neither), `Mat_KsStrenght` `0`.

Translucent materials (opacity or glTF transmission below 1) are drawn after the opaque ones of the same model, without writing depth. If the section has no `blend`, they are blended with `SRC_ALPHA ONE_MINUS_SRC_ALPHA`, so the shader must output the alpha, as `model_mega_material` does. Draw backgrounds (skybox) on a lower layer. An opacity of 0, a common export mistake, is read as opaque.

## Writing your own shaders

- Treat vertices with zero bone weights as not skinned, as the example below does.
- With non-uniform or negative scale, normals need the inverse transpose of the model matrix (`transpose(inverse(mat3(world)))`), not `mat3(world)`.
- To handle files without ambient or specular color, fall back to the diffuse color, and use `max(Mat_KsStrenght, 1.0)` as exponent.

## Example shaders

The examples below use this shader. It reads the model textures and applies skinning:

<!-- file: pool/shaders/model.glsl -->
```glsl
#type vertex
#version 450 core

layout(location = 0) in vec3 aPos;
layout(location = 1) in vec3 aNormal;
layout(location = 2) in vec2 aTexCoords;
layout(location = 5) in uvec4 aBoneID;
layout(location = 6) in vec4 aBoneWeight;

out vec3 vNormal;
out vec2 vTexCoords;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
uniform mat4 gBones[100];

void main()
{
	mat4 skin = mat4(1.0);
	if (dot(aBoneWeight, vec4(1.0)) > 0.0)
		skin = gBones[aBoneID.x] * aBoneWeight.x + gBones[aBoneID.y] * aBoneWeight.y
			 + gBones[aBoneID.z] * aBoneWeight.z + gBones[aBoneID.w] * aBoneWeight.w;

	mat4 world = model * skin;
	vNormal = mat3(world) * aNormal;
	vTexCoords = aTexCoords;
	gl_Position = projection * view * world * vec4(aPos, 1.0);
}

#type fragment
#version 450 core

in vec3 vNormal;
in vec2 vTexCoords;

out vec4 FragColor;

uniform sampler2D texture_diffuse1;
uniform bool hasDiffuseTexture;
uniform vec3 tint;

void main()
{
	vec3 albedo = hasDiffuseTexture ? texture(texture_diffuse1, vTexCoords).rgb : vec3(0.8);
	float light = max(dot(normalize(vNormal), normalize(vec3(0.4, 0.8, 0.6))), 0.0);
	FragColor = vec4(albedo * tint * (0.3 + 0.7 * light), 1.0);
}
```

The instanced sections need the instance matrix at location 7:

<!-- file: pool/shaders/model_instanced.glsl -->
```glsl
#type vertex
#version 450 core

layout(location = 0) in vec3 aPos;
layout(location = 1) in vec3 aNormal;
layout(location = 7) in mat4 aInstanceMatrix;

out vec3 vNormal;

uniform mat4 view;
uniform mat4 projection;

void main()
{
	vNormal = mat3(aInstanceMatrix) * aNormal;
	gl_Position = projection * view * aInstanceMatrix * vec4(aPos, 1.0);
}

#type fragment
#version 450 core

in vec3 vNormal;

out vec4 FragColor;

void main()
{
	float light = max(dot(normalize(vNormal), normalize(vec3(0.4, 0.8, 0.6))), 0.0);
	FragColor = vec4(vec3(0.3 + 0.7 * light), 1.0);
}
```

## Uniforms set by these sections

| Uniform | Sections | Value |
|---|---|---|
| `view`, `projection` | All | Camera matrices |
| `prev_view`, `prev_projection` | All | Camera matrices of the previous frame, for motion blur |
| `model`, `prev_model` | `drawScene`, `drawSceneMatrix`, `drawSceneMatrixFolder` | Mesh matrix, current and previous frame |
| `gBones` | All | Skinning matrices |
| `lightSpaceMatrix` | All | Shadow matrix of light 0 |
| `n`, `n_pos`, `n_polar` | `drawSceneMatrix`, `drawSceneMatrixFolder` | Copy index and reference position (Cartesian and polar) |
| `n_total` | All except `drawScene` | Number of copies |

## drawScene

Draws one model, with optional animation and model camera.

| Parameter | Meaning |
|---|---|
| `fClearDepthBuffer` | Clear the depth buffer before drawing |
| `fDisableDepthTest` | Draw without depth test |
| `fDisableDepthMask` | Do not write to the depth buffer |
| `fWireframe` | Draw as wireframe |
| `fEnableAnimation` | Play the model animation |
| `fAnimationNumber` | Animation to play, from `0` |
| `sModel` | Model file |

Expression variables:

| Variable | Default | Meaning |
|---|---|---|
| `tx`, `ty`, `tz` | `0` | Translation |
| `rx`, `ry`, `rz` | `0` | Rotation in degrees (X, then Y, then Z) |
| `sx`, `sy`, `sz` | `1` | Scale |
| `AnimationTime` | `0` | Time of the animation in seconds, usually `t` |
| `AnimationDuration` | | Length of the animation in seconds (read only, `0` without one). `AnimationTime:=min(t, AnimationDuration*0.999);` holds the last frame instead of looping |
| `CameraNumber` | `-1` | Camera stored in the model file, from `0`. `-1` uses the active camera |

Example:

<!-- example: drawScene -->
```spo
:::drawScene
id 200
start 0
end 8
enabled 1
layer 1

fClearDepthBuffer 0
fDisableDepthTest 0
fDisableDepthMask 0
fWireframe 0
fEnableAnimation 1
fAnimationNumber 0
sModel /pool/models/fox.glb

[shader]
path /pool/shaders/model.glsl
uniform vec3 tint v1:=1; v2:=0.9+0.1*sin(t); v3:=0.8;

[expression:run]
tx:=0; ty:=-0.6; tz:=0;
ry:=60+t*20;
sx:=0.015; sy:=0.015; sz:=0.015;
AnimationTime:=t;
CameraNumber:=-1;
```

## drawSceneMatrix

Draws one copy of a model at the position of every unique vertex of a **reference model**. Each copy is one draw call, so keep the reference model small or use the instanced version.

| Parameter | Meaning |
|---|---|
| `fClearDepthBuffer` | Clear the depth buffer before drawing |
| `fDisableDepthTest` | Draw without depth test |
| `fWireframe` | Draw as wireframe |
| `fUpdateFormulas` | `1` moves the copies every frame, `0` places them only at load time |
| `fEnableAnimation` | Play the model animation |
| `fAnimationNumber` | Animation to play |
| `sReferenceModel` | Model whose vertices give the positions |
| `sModel` | Model to draw |

Expression variables, evaluated once per copy:

| Variable | Meaning |
|---|---|
| `n`, `n_total` | Index of the copy (from 0) and number of copies |
| `x`, `y`, `z` | Position of the reference vertex |
| `a`, `b`, `r` | The same position in polar coordinates (angles `a`, `b` and distance `r`) |
| `tx`, `ty`, `tz` | Translation of this copy, added to the reference position |
| `rx`, `ry`, `rz` | Rotation of this copy, in degrees |
| `sx`, `sy`, `sz` | Scale of this copy |
| `m_tx`, `m_ty`, `m_tz` | Translation of the whole set |
| `m_rx`, `m_ry`, `m_rz` | Rotation of the whole set |
| `m_sx`, `m_sy`, `m_sz` | Scale of the whole set |
| `AnimationTime` | Animation time, shared by all copies |
| `AnimationDuration` | Length of the animation, as in [drawScene](#drawscene). Also in `drawSceneMatrixInstanced`; not in the folder sections, whose models may differ |

Example:

<!-- example: drawSceneMatrix -->
```spo
:::drawSceneMatrix
id 201
start 0
end 8
enabled 1
layer 1

fClearDepthBuffer 0
fDisableDepthTest 0
fWireframe 0
fUpdateFormulas 1
fEnableAnimation 1
fAnimationNumber 0
sReferenceModel /pool/models/cube.gltf
sModel /pool/models/fox.glb

[shader]
path /pool/shaders/model.glsl
uniform vec3 tint v1:=1; v2:=1; v3:=1;

[expression:run]
m_ry:=t*20; m_sx:=0.8; m_sy:=0.8; m_sz:=0.8;
ry:=n*45 + t*60;
sx:=0.004; sy:=0.004; sz:=0.004;
AnimationTime:=t;
```

## drawSceneMatrixFolder

Draws a number of copies of **every model in a folder**. All copies start at the origin, so place them with the expression, using `n`.

| Parameter | Meaning |
|---|---|
| `fCopies` | Copies of each model, at least 1 |
| `fClearDepthBuffer` | Clear the depth buffer before drawing |
| `fDisableDepthTest` | Draw without depth test |
| `fWireframe` | Draw as wireframe |
| `fUpdateFormulas` | Move the copies every frame |
| `fEnableAnimation` | Play the animations |
| `fAnimationNumber` | Animation to play |
| `sFolder` | Folder with the models |
| `sExtension` | File extension of the models, without the dot |

The expression variables are those of [drawSceneMatrix](#drawscenematrix), plus `copies` (the value of `fCopies`; `instances` also works).

Example:

<!-- example: drawSceneMatrixFolder -->
```spo
:::drawSceneMatrixFolder
id 202
start 0
end 8
enabled 1
layer 1

fCopies 3
fClearDepthBuffer 0
fDisableDepthTest 0
fWireframe 0
fUpdateFormulas 1
fEnableAnimation 1
fAnimationNumber 0
sFolder /pool/models/collection
sExtension glb

[shader]
path /pool/shaders/model.glsl
uniform vec3 tint v1:=1; v2:=1; v3:=1;

[expression:run]
tx:=(n - n_total/2)*0.4; ty:=-0.4;
ry:=90;
sx:=0.005; sy:=0.005; sz:=0.005;
AnimationTime:=t;
```

## drawSceneMatrixInstanced

Like [drawSceneMatrix](#drawscenematrix), but all copies are drawn with instancing. **Experimental**: the engine logs a warning when it loads. The shader must read `aInstanceMatrix`, and there is no per-copy `n` uniform.

| Parameter | Meaning |
|---|---|
| `fClearDepthBuffer` | Clear the depth buffer before drawing |
| `fDisableDepthTest` | Draw without depth test |
| `fWireframe` | Draw as wireframe |
| `fUpdateFormulas` | Move the copies every frame |
| `fEnableAnimation` | Play the model animation |
| `fAnimationNumber` | Animation to play |
| `sReferenceModel` | Model whose vertices give the positions |
| `sModel` | Model to draw |

Expression variables: those of [drawSceneMatrix](#drawscenematrix).

Example:

<!-- example: drawSceneMatrixInstanced -->
```spo
:::drawSceneMatrixInstanced
id 203
start 0
end 8
enabled 1
layer 1

fClearDepthBuffer 0
fDisableDepthTest 0
fWireframe 0
fUpdateFormulas 1
fEnableAnimation 0
fAnimationNumber 0
sReferenceModel /pool/models/cube.gltf
sModel /pool/models/fox.glb

[shader]
path /pool/shaders/model_instanced.glsl

[expression:run]
m_ry:=t*20;
sx:=0.004; sy:=0.004; sz:=0.004;
```

## drawSceneMatrixInstancedFolder

Instanced version of [drawSceneMatrixFolder](#drawscenematrixfolder). **Experimental**: the engine logs a warning when it loads.

| Parameter | Meaning |
|---|---|
| `fCopies` | Copies of each model, at least 1 |
| `fClearDepthBuffer` | Clear the depth buffer before drawing |
| `fDisableDepthTest` | Draw without depth test |
| `fWireframe` | Draw as wireframe |
| `fUpdateFormulas` | Move the copies every frame |
| `fEnableAnimation` | Play the animations |
| `fAnimationNumber` | Animation to play |
| `sFolder` | Folder with the models |
| `sExtension` | File extension, without the dot |

Expression variables: those of [drawSceneMatrix](#drawscenematrix), plus `instances` (the value of `fCopies`; `copies` also works).

Example:

<!-- example: drawSceneMatrixInstancedFolder -->
```spo
:::drawSceneMatrixInstancedFolder
id 204
start 0
end 8
enabled 1
layer 1

fCopies 3
fClearDepthBuffer 0
fDisableDepthTest 0
fWireframe 0
fUpdateFormulas 1
fEnableAnimation 0
fAnimationNumber 0
sFolder /pool/models/collection
sExtension glb

[shader]
path /pool/shaders/model_instanced.glsl

[expression:run]
tx:=(n - n_total/2)*0.4; ty:=-0.4;
ry:=90;
sx:=0.005; sy:=0.005; sz:=0.005;
```
