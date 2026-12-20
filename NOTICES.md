# Third-party notices

## RaySynapse

[RaySynapse at 059f0b5](https://github.com/creditunionfruitfly/raysynapse/tree/059f0b58718fab3a8ef3ac75c763f11164610bba) supplies the renderer, engine shaders, animation runtime and pack reader. The player hosts follow its example integration.

```text
MIT License

Copyright (c) 2026 georgevibing and contributors

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
```

## Player dependencies

The [engine inventory](https://github.com/creditunionfruitfly/raysynapse/blob/059f0b58718fab3a8ef3ac75c763f11164610bba/NOTICES.md#stock-engine-cmake-and-runtime-components) identifies these components. The web and Windows distributions include the notices for their respective runtimes in `licenses/`.

- [GLM 1.0.3](https://github.com/g-truc/glm/blob/1.0.3/copying.txt) supplies the math headers. The build uses the MIT option.
- [Emscripten 7.0.5](https://github.com/emscripten-core/emscripten/blob/7.0.5/LICENSE) generates WebAssembly and JavaScript. The web build uses the Emdawnwebgpu port, LLVM compiler runtimes, libc++ and musl.
- [Slang 2026.24](https://github.com/shader-slang/slang/blob/v2026.24/LICENSE) compiles the shaders as WGSL for WebGPU or DXIL for Direct3D 12. Slang and the DirectX Shader Compiler run at build time.
- The Windows player links the Windows SDK libraries d3d12, dxgi, dxguid, windowscodecs, ole32 and user32 and uses the Microsoft Visual C++ runtime supplied by the host. The SDK and compiler are external prerequisites.

## Character source data

The two original character rigs use generic MakeHuman hm08 topology, morph data and binding weights from [MPFB data](https://github.com/makehumancommunity/mpfb2/tree/232321450cb8f1090efb30dd70465c6749dc94d6/src/mpfb/data). The [MakeHuman asset licence](https://static.makehumancommunity.org/about/license.html) is [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/). The hm08 mesh credits Data Collection AB, Joel Palmius and Jonas Hauquier, 2020. The game uses no MPFB plug-in code.

## Development tools

The offline actor exporter uses [glTF Transform Core and Extensions](https://github.com/donmccurdy/glTF-Transform/tree/v4.5.1) (MIT) to align split mesh normals. [Basis Universal 1.60](https://github.com/BinomialLLC/basis_universal/blob/323239a6a5ffa57d6570cfc403be99156e33a8b0/LICENSE) (Apache-2.0) encodes and transcodes the texture mip chains offline. Players receive the BC7 data.

[Playwright](https://github.com/microsoft/playwright/blob/main/LICENSE) (Apache-2.0) drives Chromium for testing. [pngjs](https://github.com/pngjs/pngjs/blob/main/LICENSE) (MIT) reads screenshots. [YAML](https://github.com/eemeli/yaml/blob/main/LICENSE) (ISC) reads repository metadata. RaySynapse's glTF compilers and their dependencies are offline tools. The players include none of these packages or any example game artwork.

## Paris surfaces and daylight

The optional Paris environment uses material and lighting assets published by [Poly Haven](https://polyhaven.com/license) under the [CC0 1.0 dedication](https://creativecommons.org/publicdomain/zero/1.0/). [Credits](CREDITS.md) lists the contributors and original asset pages. The architecture, street furniture, hazard models and stage layout are original.
