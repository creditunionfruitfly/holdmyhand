# Third-party notices

## Desktop distribution

The standalone desktop editions include [Electron 45.8.2](https://github.com/electron/electron/releases/tag/v45.8.2). Each bundle includes Electron's MIT license and the Chromium third-party notices in `LICENSES.chromium.html`. The application is assembled with [Electron Packager](https://github.com/electron/packager) under the BSD-2-Clause license. The packager and the FFmpeg and LAME audio build tools run at build time only.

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

## Player lettering

The proportional ASCII atlas is derived from [Inter](https://rsms.me/inter/) as distributed with Blender 5.3.1.

Copyright 2020 The Inter Project Authors (https://github.com/rsms/inter)

SIL Open Font License 1.1
=========================

PREAMBLE

The goals of the Open Font License (OFL) are to stimulate worldwide development of collaborative font projects, to support the font creation efforts of academic and linguistic communities, and to provide a free and open framework in which fonts may be shared and improved in partnership
with others.

The OFL allows the licensed fonts to be used, studied, modified and redistributed freely as long as they are not sold by themselves. The fonts, including any derivative works, can be bundled, embedded, redistributed and/or sold with any software provided that any reserved
names are not used by derivative works. The fonts and derivatives, however, cannot be released under any other type of license. The requirement for fonts to remain under this license does not apply to any document created using the fonts or their derivatives.

DEFINITIONS
“Font Software” refers to the set of files released by the Copyright Holder(s) under this license and clearly marked as such. This may include source files, build scripts and documentation.

“Reserved Font Name” refers to any names specified as such after the copyright statement(s).

“Original Version” refers to the collection of Font Software components as distributed by the Copyright Holder(s).

“Modified Version” refers to any derivative made by adding to, deleting, or substituting – in part or in whole – any of the components of the Original Version, by changing formats or by porting the Font Software to a new environment.

“Author” refers to any designer, engineer, programmer, technical writer or other person who contributed to the Font Software.


PERMISSION & CONDITIONS
Permission is hereby granted, free of charge, to any person obtaining a copy of the Font Software, to use, study, copy, merge, embed, modify, redistribute, and sell modified and unmodified copies of the Font Software, subject to the following conditions:

1) Neither the Font Software nor any of its individual components, in Original or Modified Versions, may be sold by itself.

2) Original or Modified Versions of the Font Software may be bundled, redistributed and/or sold with any software, provided that each copy contains the above copyright notice and this license. These can be included either as stand-alone text files, human-readable headers or in the appropriate machine-readable metadata fields within text or binary files as long as those fields can be easily viewed by the user.

3) No Modified Version of the Font Software may use the Reserved Font Name(s) unless explicit written permission is granted by the corresponding Copyright Holder. This restriction only applies to the primary font name as presented to the users.

4) The name(s) of the Copyright Holder(s) or the Author(s) of the Font Software shall not be used to promote, endorse or advertise any Modified Version, except to acknowledge the contribution(s) of the Copyright Holder(s) and the Author(s) or with their explicit written permission.

5) The Font Software, modified or unmodified, in part or in whole, must be distributed entirely under this license, and must not be distributed under any other license. The requirement for fonts to remain under this license does not apply to any document created using the Font Software.

TERMINATION

This license becomes null and void if any of the above conditions are
not met.

DISCLAIMER

THE FONT SOFTWARE IS PROVIDED “AS IS”, WITHOUT WARRANTY OF ANY KIND,
EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO ANY WARRANTIES OF
MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT
OF COPYRIGHT, PATENT, TRADEMARK, OR OTHER RIGHT. IN NO EVENT SHALL THE
COPYRIGHT HOLDER BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY,
INCLUDING ANY GENERAL, SPECIAL, INDIRECT, INCIDENTAL, OR CONSEQUENTIAL
DAMAGES, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
FROM, OUT OF THE USE OR INABILITY TO USE THE FONT SOFTWARE OR FROM
OTHER DEALINGS IN THE FONT SOFTWARE.


© 2003-2009 SIL International, all rights reserved, unless otherwise noted elsewhere on this page.
Provided by SIL’s Non-Roman Script Initiative. Contact us at nrsi@sil.org.

## WebGPU texture decoding

The touch player uses [bcdec 0.985](https://github.com/iOrange/bcdec/blob/main/bcdec.h) by Sergii Kudlai to read the BC7 blocks on devices without GPU support for that format. The vendored source in `src/platform/web/vendor/bcdec.h` comes from upstream Git blob `553c3ec5a8b99082956f6b2118d508ae384feb23`, with trailing spaces removed. Used under the MIT option.

ALTERNATIVE A - MIT License

Copyright (c) 2022 Sergii Kudlai

Permission is hereby granted, free of charge, to any person obtaining a copy of
this software and associated documentation files (the "Software"), to deal in
the Software without restriction, including without limitation the rights to
use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies
of the Software, and to permit persons to whom the Software is furnished to do
so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
