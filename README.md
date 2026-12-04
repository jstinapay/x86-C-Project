Justin Miguel Custodio
Hadjj Garcia
# DAXPY in C and x86-64

The two kernels compute `Z[i] = A * X[i] + Y[i]` over double-precision vectors. The C driver calls both kernels with the same inputs and prints the first ten results and a full-vector correctness check for each.

## Build and run

Install Visual Studio with **Desktop development with C++**, the Windows 10 or 11 SDK, and the MSVC **v145** x64 build tools. Install **NASM** and put `nasm.exe` on the PATH visible to Visual Studio. You can also pass `/p:NasmExe="C:\path\to\nasm.exe"` to MSBuild.

Open [DAXPY.sln](DAXPY.sln), select **x64** and either **Debug** or **Release**, then choose **Build Solution** and run with **Ctrl+F5**. From a Visual Studio Developer PowerShell in the repository root, the equivalent commands are

```powershell
msbuild DAXPY.sln /t:Rebuild /p:Configuration=Debug /p:Platform=x64
.\bin\x64\Debug\DAXPY.exe 28
msbuild DAXPY.sln /t:Rebuild /p:Configuration=Release /p:Platform=x64
.\bin\x64\Release\DAXPY.exe 28
```

Every run includes 2²⁰ and 2²⁴ elements. The optional argument selects the largest power of two and defaults to `28`. Use `29` for a 12 GiB vector allocation or `30` for a 24 GiB allocation if the machine has sufficient memory. The submitted run uses 2²⁸ (6 GiB). The test PC had 15.9 GiB usable RAM and approximately 15.6 GiB of available commit before the run, below the 24 GiB needed for 2³⁰. The 2²⁸ fallback kept the three vectors to 6 GiB on that machine.

## Implementation and correctness

- [C kernel](src/daxpy.c) uses a scalar loop with MSVC's loop vectorization disabled. Disassembly showed scalar `mulsd` and `addsd` in both builds.
- [NASM kernel](asm/daxpy.asm) takes the scalar in `xmm0` and uses `movsd`, `mulsd`, and `addsd` with `xmm1`. It receives the three pointers in `rdx`, `r8`, and `r9` and reads the fifth argument, `n`, from `[rsp + 40]` under the Windows x64 calling convention.
- [C driver](src/main.c) uses `A = 1.25` and bounded integer inputs stored as doubles. It checks C against the exact integer expression `(5*X[i] + 4*Y[i])/4.0`, then checks x86-64 against C. Both checks cover every element. Each checked call starts with NaNs in the output buffer so skipped stores fail verification.

## Results

Intel Core i5-12400F, Windows x64, MSVC 14.52, and NASM 3.02. The numbers below are arithmetic means in milliseconds over 30 timed calls per kernel and size. The driver warms up both kernels and alternates their measurement order. `QueryPerformanceCounter` brackets each call. Initialization, warm-up, correctness checks, and printing sit outside the timed interval.

| Vector length | Debug C (ms) | Debug x86-64 (ms) | Release C (ms) | Release x86-64 (ms) |
| ---: | ---: | ---: | ---: | ---: |
| 2²⁰ | 1.372 | 2.277 | 1.021 | 2.254 |
| 2²⁴ | 21.607 | 36.522 | 16.219 | 36.231 |
| 2²⁸ | 362.083 | 585.656 | 282.297 | 585.767 |

C took less time in all six comparisons. Going from Debug to Release reduced C's mean by 22–26%. Release MSVC unrolled four elements per iteration while retaining scalar operations, reducing loop-control overhead. The assembly body is identical in both builds and processes one element per iteration. Its register-to-register `movsd` preserves the destination's upper half, which can carry a register dependency between iterations. These code differences help explain the results, although this benchmark does not isolate their individual costs.

Both kernels passed all checks in both build configurations. The run logs show the first ten outputs and the full-vector check for both kernels at all three lengths.

- Debug [run log](evidence/debug.txt) and [build log](evidence/build-debug.txt)
- Release [run log](evidence/release.txt) and [build log](evidence/build-release.txt)

## Screenshots

The screenshots below are from a separate representative run; the results table comes from the linked run logs.

### Debug

![Debug build](evidence/debug-build.png)
![Debug output](evidence/debug-output.png)

### Release

![Release build](evidence/release-build.png)
![Release output](evidence/release-output.png)

## Video

[DAXPY demo video](https://drive.google.com/file/d/1jIbpIc1WHmuV6Ycmbymh_GgeMZwD00aM/view?usp=sharing)
