# Half-Life: Alyx fixes for Wine/CrossOver

This experimental OpenComposite fork contains fixes tested with Half-Life: Alyx on macOS using CrossOver, MoltenVR and Quest 3. It translates OpenVR to OpenXR; it is not an official OpenComposite or MoltenVR release.

## Fixes

- **Teleport hand:** the teleport beam follows the hand actually bound to teleport, rather than appearing from the opposite hand.
- **Weapon selection:** the right thumbstick correctly opens the weapon selection menu. Input transition history is kept separately for each hand.
- **Controller pitch:** removes the fixed -20.6 degree pitch correction in the Oculus Touch profile, while preserving the existing translation, to correct downward-pointing weapons and menu pointers in the tested setup.
- **Input origins:** returns canonical hand device paths and supplies origins for pose and skeleton actions, supporting the hand-binding fixes above.

The pitch adjustment applies to the Oculus Touch interaction profile throughout this build. Compatibility with other runtimes and games has not been established.

All custom diagnostic logging, pose-history buffers, additional diagnostic OpenXR queries and throwing experiments have been removed. Ordinary upstream logging remains. Throwing still feels inconsistent and is **not fixed** by this branch. No performance improvement is claimed.

## Source and patch

Branch: `wine-crossover-alyx`.

Pinned upstream revision: `a27e7e6a64bdcd1eff6b7fba1ea2ea34bcf1273d` from [znixian/OpenOVR](https://gitlab.com/znixian/OpenOVR), branch `openxr`.

The standalone patch is [`patches/alyx/clean-fixes.patch`](patches/alyx/clean-fixes.patch). Apply it only to that pristine upstream revision, not over earlier test patches. The branch already includes the patch; do not apply it again.

## Build on Windows

Use Visual Studio with Desktop development with C++, a Windows SDK, CMake and Git. Build **x64**, including when Windows itself runs on ARM in Parallels.

```powershell
git clone --branch wine-crossover-alyx --single-branch https://gitlab.com/armax9/OpenOVR.git OpenComposite-Alyx
cd OpenComposite-Alyx
git submodule update --init --recursive --depth 1 --jobs 4
```

The pinned source also expects the Vulkan SDK headers and x64 library at `libs/vulkan/Include/vulkan/vulkan.h` and `libs/vulkan/Lib/vulkan-1.lib`. Use the upstream build instructions and inspect `CMakeLists.txt` for the SDK layout.

In a Visual Studio developer shell with CMake available:

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release --target OCOVR --parallel 4
```

## Install in Alyx

1. Close Alyx and stop the VR session.
2. Back up the existing `game/bin/win64/openvr_api.dll` in the Alyx installation.
3. Copy `build/bin/Release/vrclient_x64.dll` there and rename it to `openvr_api.dll`.
4. Launch using your existing working MoltenVR/OpenXR and CrossOver setup. This DLL does not install or configure the runtime.

Restore the backed-up DLL to revert. Preserve the upstream GPL-3.0-or-later license when redistributing source or builds.

## Validation

The three visible fixes were confirmed in user testing on Quest 3. The consolidated standalone patch was checked against the pinned upstream source. The cleanup patch and standalone patch were verified to produce identical final modified source files. The final clean Windows DLL still requires a fresh build and runtime verification; no binary is included here.
