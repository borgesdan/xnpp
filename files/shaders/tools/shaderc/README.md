# Building the shaderc Tool

- Clone the bgfx.cmake repository

`git clone https://github.com/bkaradzic/bgfx.cmake.git`

`cd bgfx.cmake`

- Initialize and update the submodules (bgfx, bx, bimg)

`git submodule update --init --recursive`

- Create and enter the build directory

`mkdir build`

`cd build`

- Configure with CMake (use your preferred generator)

`cmake -GNinja -DCMAKE_BUILD_TYPE=Release ..`

For Visual Studio 2022:

`cmake -G"Visual Studio 17 2022" -A x64 ..`

- Build

`cmake --build . --config Release`

# Usage Examples

### Windows (Direct3D 11 / Shader Model 5.0)
`shaderc -f vs_basic_effect.sc -o vs_basic_effect_dx11.bin --type v --platform windows -p s_5_0 --varyingdef varying.def.sc`

`shaderc -f fs_basic_effect.sc -o fs_basic_effect_dx11.bin --type f --platform windows -p s_5_0 --varyingdef varying.def.sc`

### Linux (Vulkan SPIR-V)
`shaderc -f vs_basic_effect.sc -o vs_basic_effect_vk.bin --type v --platform linux -p spirv --varyingdef varying.def.sc`

`shaderc -f fs_basic_effect.sc -o fs_basic_effect_vk.bin --type f --platform linux -p spirv --varyingdef varying.def.sc`

### Linux (OpenGL GLSL 450)
`shaderc -f vs_basic_effect.sc -o vs_basic_effect_gl.bin --type v --platform linux -p 450 --varyingdef varying.def.sc`

`shaderc -f fs_basic_effect.sc -o fs_basic_effect_gl.bin --type f --platform linux -p 450 --varyingdef varying.def.sc`

### Powershell
`.\shaderc.exe -f ..\..\src\sprite\vs_sprite.sc -o ..\..\..\engine\shaders\vs_sprite_vk.bin --type v --platform linux -p spirv --varyingdef ..\..\src\sprite\varying.def.sc`

### .h files
`shaderc -f vs_basic_effect.sc -o vs_basic_effect_gl.h --type v --platform linux -p 450 --varyingdef varying.def.sc --bin2c vs_basic_effect_bytes`

Linux Profiles

`--profile spirv (vulkan)`

`--profile 150 (opengl) ... 120, 130, 140, 150, 330, 400, 430, 450`


# References

https://bkaradzic.github.io/bgfx/tools.html#shader-compiler-shaderc

### Platforms

| Define symbol | Description | Option |
|---|---|---|
| `BX_PLATFORM_ANDROID` | Android platform | `--platform android` |
| `BX_PLATFORM_EMSCRIPTEN` | Emscripten platform | `--platform asm.js` |
| `BX_PLATFORM_IOS` | iOS platform | `--platform ios` |
| `BX_PLATFORM_LINUX` | Linux platform | `--platform linux` |
| `BX_PLATFORM_OSX` | macOS platform | `--platform osx` |
| `BX_PLATFORM_PS4` | PlayStation 4 platform | `--platform orbis` |
| `BX_PLATFORM_WINDOWS` | Windows platform | `--platform windows` |
| `BX_PLATFORM_XBOXONE` | Not implemented | |
| `BGFX_SHADER_LANGUAGE_GLSL` | GLSL profile | `-p NNN` and `-p NNN_es` |
| `BGFX_SHADER_LANGUAGE_HLSL` | HLSL profile | `-p s_N_N` |
| `BGFX_SHADER_LANGUAGE_METAL` | Metal profile | `-p metal` |
| `BGFX_SHADER_LANGUAGE_PSSL` | PSSL profile | `-p pssl` |
| `BGFX_SHADER_LANGUAGE_SPIRV` | SPIR-V profile | `-p spirv` and `-p spirvNN-NN` |
| `BGFX_SHADER_TYPE_COMPUTE` | Compute shader | `--type compute` or `--type c` |
| `BGFX_SHADER_TYPE_FRAGMENT` | Fragment shader | `--type fragment` or `--type f` |
| `BGFX_SHADER_TYPE_VERTEX` | Vertex shader | `--type vertex` or `--type v` |

### Uniformes

| Type | Name | Description |
|---|---|---|
| `vec4` | `u_viewRect` | View rectangle.<br>`u_viewRect.xy` — xy offset in screen space.<br>`u_viewRect.zw` — width/height size in screen space. |
| `vec4` | `u_viewTexel` | Screen-to-texel space conversion.<br>`u_viewTexel.xy = 1.0/u_viewRect.zw;` |
| `mat4` | `u_view` | Transform world-to-view space. |
| `mat4` | `u_invView` | Transform view-to-world space. |
| `mat4` | `u_proj` | Transform view-to-clip space. |
| `mat4` | `u_invProj` | Transform clip-to-view space. |
| `mat4` | `u_viewProj` | Transform world-to-clip space. |
| `mat4` | `u_invViewProj` | Transform clip-to-world space. |
| `mat4[N]` | `u_model` | Transform local-to-world space array. |
| `mat4` | `u_modelView` | Transform local-to-view space. |
| `mat4` | `u_invModelView` | Transform view-to-local space. |
| `mat4` | `u_modelViewProj` | Transform local-to-clip space. |
| `float` | `u_alphaRef` | The reference value to which incoming alpha values are compared. |