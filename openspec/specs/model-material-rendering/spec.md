# model-material-rendering Specification

## Purpose
Define the material values, textures and transparency that model sections provide to shaders, matching the Phoenix Shader Editor.
## Requirements
### Requirement: Material values per mesh
Phoenix SHALL set for every mesh `Mat_Ka`, `Mat_Kd`, `Mat_Ks`, `Mat_KsStrenght`, `metallicFactor`, `roughnessFactor`, `transmissionFactor`, `materialOpacity`, `emissiveFactor` and the flags `hasDiffuseTexture`, `hasNormalMap`, `hasEmissiveTexture`, `hasSpecularMap`, `hasHeightMap`, `hasPbrTextures` and `hasPbrWorkflow`. Each value the file does not declare SHALL take its own default: diffuse white, ambient and specular black, specular strength 0.

#### Scenario: glTF material without ambient color
- **WHEN** a glTF material declares no ambient or specular color
- **THEN** `Mat_Ka` and `Mat_Ks` are black, not the diffuse color

### Requirement: Material textures
Phoenix SHALL bind material maps to `texture_<type>N` samplers with `N` starting at 1. A base color map SHALL be bound as diffuse when there is no diffuse map, and the packed glTF metallic-roughness map as both metalness and roughness. A map slot the mesh lacks SHALL read as black unless the script assigns a texture to that name.

#### Scenario: Mesh without a normal map after one with it
- **WHEN** two meshes are drawn and only the first has a normal map
- **THEN** the second does not sample the first mesh's normal map

### Requirement: Translucent materials
Meshes whose opacity or `1 - transmission` is below 1 SHALL be drawn after the opaque meshes of the same model without writing depth, blended with source alpha unless the section defines its own blend. An opacity of 0 or less SHALL be read as opaque.

#### Scenario: Car windshield
- **WHEN** a model with a transmissive windshield is drawn with a shader that outputs alpha
- **THEN** the interior is visible through the windshield

### Requirement: Anisotropic texture filtering
Mipmapped textures with linear filtering SHALL use anisotropic filtering of up to 8x.

#### Scenario: Floor seen at a grazing angle
- **WHEN** a textured floor is seen almost edge on
- **THEN** it is filtered with anisotropy

