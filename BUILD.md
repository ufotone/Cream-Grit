# Build / ビルド

Requires Docker and the [KORG logue-sdk](https://github.com/korginc/logue-sdk).
DockerとKORG logue-sdkを使用します。

SDK revision: `e78b16c6068b1c30fc072f2aebb8da5eef6c005c`

Copy both `src/cream-grit/` and `src/cream-grit-master/` into the SDK's `platform/drumlogue/` directory. The MASTER project shares the DELAY project's DSP and interface.
`src/cream-grit/`と`src/cream-grit-master/`を両方ともSDKの`platform/drumlogue/`へコピーします。MASTER版はDELAY版のDSPとインターフェースを共用します。

```powershell
docker run --rm --user 0 --entrypoint /bin/bash -v 'C:/path/to/logue-sdk/platform:/workspace' xiashj/logue-sdk:latest /workspace/drumlogue/cream-grit/build-sdk.sh
docker run --rm --user 0 --entrypoint /bin/bash -v 'C:/path/to/logue-sdk/platform:/workspace' xiashj/logue-sdk:latest /workspace/drumlogue/cream-grit-master/build-sdk.sh
```

Outputs / 生成物：

- `platform/drumlogue/cream-grit/cream_grit.drmlgunit`
- `platform/drumlogue/cream-grit-master/cream_grit_master.drmlgunit`

DSP checks can be run from a Visual Studio developer command prompt.
DSPの確認はVisual Studio開発者コマンドプロンプトから実行できます。

```bat
cl /nologo /std:c++14 /O2 /EHsc /W4 /I src\cream-grit tests\cream_test.cpp /Fe:cream_test.exe
cream_test.exe
```

MASTER spatial effects / MASTER空間系の確認：

```bat
cl /nologo /std:c++14 /O2 /EHsc /W4 /DCREAM_GRIT_MASTER=1 /I src\cream-grit tests\space_test.cpp /Fe:space_test.exe
space_test.exe
```


## Backport checks / 逆移植の追加確認

Run these in a Visual Studio developer command prompt from the repository root.
Replace `SDK_COMMON` with the logue-sdk `platform/drumlogue/common` directory.
The original `cream_test.cpp` and `space_test.cpp` checks above remain applicable.

```bat
cl /nologo /std:c++14 /O2 /EHsc /fp:strict tests\backport_test.cpp /Fe:backport_delay.exe
backport_delay.exe
cl /nologo /std:c++14 /O2 /EHsc /fp:strict /DCREAM_GRIT_MASTER=1 tests\backport_test.cpp /Fe:backport_master.exe
backport_master.exe
cl /nologo /std:c++14 /O2 /EHsc /fp:strict /I SDK_COMMON tests\backport_unit_test.cpp /Fe:backport_unit_delay.exe
backport_unit_delay.exe
cl /nologo /std:c++14 /O2 /EHsc /fp:strict /DCREAM_GRIT_MASTER=1 /I SDK_COMMON tests\backport_unit_test.cpp /Fe:backport_unit_master.exe
backport_unit_master.exe
```

`tests/reference` is a frozen copy of the pre-backport DSP used by the backport and
VST null checks. Keep it with the source bundle. See `BACKPORT.md` for the chosen
fixed parameters, CPU approximations and the limits of desktop verification.


## VINYL checks

Run in a Visual Studio developer command prompt. Replace `SDK_COMMON` with the
logue-sdk `platform/drumlogue/common` directory.

```bat
cl /nologo /std:c++14 /O2 /EHsc /fp:strict /I SDK_COMMON tests\vinyl_test.cpp /Fe:vinyl_delay.exe
vinyl_delay.exe
cl /nologo /std:c++14 /O2 /EHsc /fp:strict /DCREAM_GRIT_MASTER=1 /I SDK_COMMON tests\vinyl_test.cpp /Fe:vinyl_master.exe
vinyl_master.exe vinyl-noise-preview.wav
```

The optional WAV is isolated noise at VINYL 25 / 50 / 100, four seconds each with
half-second gaps, at actual output level (not normalized). VINYL is independent
of the VST build; see `VINYL.md` for the bilingual hardware guide.


DELAY RING validation (with `CREAM_GRIT_MASTER`, the test checks MASTER omission instead):

```bat
cl /nologo /std:c++14 /O2 /EHsc /fp:strict /DCREAM_GRIT_MASTER=1 /I SDK_COMMON tests\slow_ring_test.cpp /Fe:slow_ring_test.exe
slow_ring_test.exe
```

The VINYL suite also checks sparse-event counts, tempo scaling, fractional BPM,
continuous phase across live tempo changes and Q16.16 host-tempo forwarding.


## v0.9: three hardware units and NEON

Copy all three directories (`src/cream-grit`, `src/cream-grit-master`,
`src/cream-space`) into `platform/drumlogue/`. Shared headers are required even
when building only Cream Space: it requires cream-grit for the shared chorus/echo headers, but no longer depends on cream-grit-master.

```powershell
docker run --rm --user 0 --entrypoint /bin/bash -v 'C:/path/to/logue-sdk/platform:/workspace' xiashj/logue-sdk:latest /workspace/drumlogue/cream-space/build-sdk.sh
```

This produces `cream_space.drmlgunit` for `Units/ReverbFXs/`. MASTER and DELAY
retain their existing build scripts. See `DRUMLOGUE.md` for current routing and
parameter changes; the v0.7 guide describes the older integrated architecture.

The SDK's Cortex-A7 / NEON-VFPv4 flags select the `cream_simd.h` NEON path.
Desktop compilers use a scalar fallback. Define `CREAM_FORCE_SCALAR` for a
comparison build. SIMD arithmetic, separate-space DSP, tape transport and the
new REVERB ABI have dedicated checks:

```bat
cl /nologo /std:c++14 /O2 /EHsc /fp:strict tests\simd_test.cpp /Fe:simd_test.exe
simd_test.exe
cl /nologo /std:c++14 /O2 /EHsc /fp:strict /DCREAM_GRIT_MASTER=1 /I SDK_COMMON tests\cream_space_test.cpp /Fe:cream_space_test.exe
cream_space_test.exe
cl /nologo /std:c++14 /O2 /EHsc /fp:strict /DCREAM_GRIT_MASTER=1 /I SDK_COMMON tests\tape_test.cpp /Fe:tape_test.exe
tape_test.exe
```

ARM checks were run with `-march=armv7-a -mfloat-abi=hard -mfpu=neon-vfpv4
-O2 -static -ffp-contract=off` under QEMU's Cortex-A7 emulation. This verifies
instruction execution and numeric behavior; it does not measure real hardware
speed or guarantee combined-unit headroom.
