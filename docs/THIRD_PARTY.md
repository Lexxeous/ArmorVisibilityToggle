# Third-party acknowledgements

## CommonLibSSE-NG / CommonLibVR

The pinned modding-vcpkg-ports registry selects the CommonLib fork at
commit `8593e41c1f780b5b16b227f4f62e574d01e0ac3d`.
Original repository URL: https://github.com/alandtse/CommonLibVR
Canonical renamed upstream: https://github.com/alandtse/CommonLibSSE-NG
A project-local overlay corrects the original port archive URL and SHA-512.
The overlay recipe is adapted from Monitor221hz/modding-vcpkg-ports at
commit aa6db1d21b631042af707a8ff7a5ac2c8e42abd6.
Follow the license terms distributed with the resolved dependency.

## Fitting Room

Repository: https://github.com/maartenharms/fitting-room
Inspected revision: `8717ae7a8fe6185a65721564bac7237ddd411f65`
License: GPL-3.0.

BipedHooks.cpp, BipedPost.cpp, REAugments.cpp and VersionCheck.cpp were consulted for engine
visitor layout, head/hair call-site offsets, relocation IDs and the distinction
between rendered skin and the actual biped item pointers used for gameplay.
This project uses a smaller worn-render-visitor vtable interception rather than
Fitting Room's outfit styling service, UI, rule engine or post-pass injection.
Those implementation details inform this GPL-3.0-or-later source release.

## Skyrim Transmog System (historical v0.1.0 acknowledgement)

Project: https://github.com/okan1100/Skyrim-Transmog-System
Author: okan1100. License: MIT.

The superseded v0.1.0 proxy approach was based on its Make Invisible technique.
The proxy duplication code is removed in v0.2.0; no PrismaUI code is included.

## MCM Helper

https://github.com/Exit-9B/MCM-Helper
Inspected revision: a30334864ea46ab6ee9e74bca06187630b67c039. MIT licensed.

The MCM uses the installed MCM_ConfigBase framework script and its documented
JSON/ModSetting interfaces. No framework scripts or compiler binaries are
redistributed. A generated, start-game-enabled registration quest attaches that
existing script. Menu JSON was checked against the upstream schema.

## Immersive Equipment Displays

https://github.com/SlavicPotato/ied-dev
Inspected revision: d8e9d33002141244bcb1d377b0563f89511c8d94. MIT licensed.

INode.cpp, StringHolder.h and IObjectManager.cpp were consulted for precise
attachment node names and how object roots are attached. This plugin uses
those public source conventions; it does not link against IED or copy its
internal controller structures. Other providers require their own adapters.

## TES5Edit

https://github.com/TES5Edit/TES5Edit, Core/wbDefinitionsTES5.pas
The QUST, DNAM, VMAD and fragment definitions were consulted as file-format
references for the reproducible registration-quest generator. No xEdit program
code is included.

## MIT notices for the consulted framework implementations

### MCM Helper

MIT License

Copyright (c) 2021-2022 Parapets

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

### Immersive Equipment Displays

MIT License

Copyright (c) 2022 SlavicPotato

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

## RaceMenu / SKEE

https://github.com/expired6978/SKSE64Plugins
Inspected revision: 9ebcb733e17be695f994cd2e9cc383043446bc02.
Only public NiTransform v3 ABI declarations are included (SKEEInterface.h).
Runtime calls target the installed RaceMenu interface. No SKEE implementation
or binaries are redistributed. SkeletonExtender's SDTA/HH_OFFSET and internal
transform-key conventions inform the scoped equipment-transform adapter.

## Frozen Electrocuted Combustion

https://github.com/powerof3/FEC
Inspected revision: 02627352cdec4c88d96a13805222384ef7be84eb.
The source was inspected to identify replacement corpse ARMO/ARMA from FEC.esp
and its intentional hiding of the living FaceGen mesh. No FEC code is bundled.

OBody API header copied unmodified from Aietos/OBody-NG tag 4.4.3, commit e33bbc151c38fbe6feae9f5b04558cd6c7528384. Full upstream license is embedded in src/OBodyAPI.h. The adapter uses only per-actor outfit-layer operations.
