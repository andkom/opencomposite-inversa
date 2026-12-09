# OpenComposite for Inversa

This branch builds `vrclient.so` (Linux ARM64) for [Inversa](https://github.com/112cxyz/inversa), the Linux runtime MoltenVR uses for Half-Life: Alyx. It fixes throwing objects and gravity glove pulls, and stops A and X from turning the player.

What it is:

1. `7982d292` from [armax9/OpenOVR](https://gitlab.com/armax9/OpenOVR) `wine-crossover-alyx`, the commit Inversa 0.1.6 pins.
2. Inversa's `patches/opencomposite.patch` (inversa `254386e`), unchanged.
3. armax9's controller-motion commits of 2026-12-01 (pose and velocity history, angular velocity at controller offsets, measured motion kept for throws, timed pose queries, per-hand release timing), cherry-picked without changes.
4. A blank legacy controller state (`IVRSystem::GetControllerState`) for applications that loaded an action manifest, from [andkom/opencomposite](https://github.com/andkom/opencomposite) (`a416ceb`). Alyx polls the legacy state too, so without this A turned the player right and X turned them left on top of their normal actions. `legacyInputWithActionManifest=true` in `opencomposite.ini` restores the old behaviour.

Tested by hand in Half-Life: Alyx on Inversa 0.1.6 with a Quest 3 over ALVR: throwing and gravity glove pulls work, the rest of the controls are unchanged.

Builds: `.github/workflows/inversa.yml` on GitHub's ARM64 runners, in Debian trixie with clang and lld, like Inversa's `make opencomposite`. A `v*` tag publishes `vrclient.so` with its SHA-256 and the install command.
