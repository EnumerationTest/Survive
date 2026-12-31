# Survivor: feasibility and core-combat prototype (Blood 0.0.28)

Stage 1 and most of Stage 2 of the plan. **It has not yet run on an Android phone or emulator.**

## Build

    blood check && blood test      # 16 tests
    blood run                      # plays wave 1 headlessly

Android APK: push this folder to a GitHub repository. The `android` workflow tests,
builds with the runner's Android NDK and uploads `survivor-debug-apk`.
Locally, with the NDK (`ANDROID_NDK_HOME` set):

    blood build game.app.main --target android-arm64 --emit cdylib -o libsurvivor.so
    ANDROID_JAR=/path/to/android.jar tools/package-apk.sh libsurvivor.so survivor.apk

## Status

| Item | State |
|---|---|
| Combat rules: one wave, two monster types, auto-attack, death restart | Tested on Linux |
| One damage upgrade, coins, XP | Tested on Linux |
| Save with checksum, backup and recovery | Tested on an in-memory file system |
| Portrait screen and touch buttons | Tested headlessly at 360x640 and 411x891 |
| Sound synthesis | Samples tested; never heard |
| Blood code for android-arm64 | Compiled to 76 arm64 object files |
| C bridge (saves, audio, Java VM) | Syntax-checked against stand-in Android headers |
| APK packaging script | Run with a stand-in library and an API 23 manifest copy |
| Linking the real library, installing, running | **Not done** |
| Frame rate and memory on a device | **Not measured** |

## Architecture

- `defs.blood` monster and weapon data. `sim.blood` rules: fixed 60 Hz, integer, fixed pool of 32.
- `art.blood` state to triangles. `view.blood` screen and input. Rules never depend on either.
- `save.blood` versioned text save. `sound.blood` effects synthesised in code.
- `android.blood` exported entry points; game state lives behind a `std.hot` handle.
- `native/` Blood's Android host (copied from v0.0.28, MIT, see `native/BLOOD-LICENSE`) plus our bridge.

## Limitations found in Blood 0.0.28

- The Android host passes the app no file directory: our entry point changes into it.
- The Android host has no audio output: `survivor_android.c` uses AAudio.
- Nothing registers the Java VM for text rendering in a pure NativeActivity app: we do.
- The host omits `blood_ui_gpu_fence`, `blood_ui_set_ime_cursor` and `blood_ui_set_overlay_hits`: stubbed.
- No `android` section in `package.blood`; C sources go in `common`, guarded by `__ANDROID__`.
- Blood is pre-alpha. Stay on 0.0.28; newer releases may break the code.

## Known gaps

- Phones must be 64-bit ARM, Android 9 or newer, with Vulkan 1.1.
- The screen is a fixed 328 dp wide layout.
- CI makes a new debug key per run, so a newer APK will not install over an older one
  (uninstalling deletes the save). Set `KEYSTORE` to a kept key before playing for real.
- The save checksum catches corruption and casual edits, not deliberate tampering.

## Not started

Bosses, more weapons and monsters, classes, equipment, inventory, upgrade tree, regions,
rebirth, offline earnings, crafting, quests, collections, menus, settings, music, tutorial.
