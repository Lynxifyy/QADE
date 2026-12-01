# Jade Bedrock — Native `.so` Mod (`1.26.60.4`)

C++20 Android shared-library (`libjade_bedrock.so`) project for Minecraft Bedrock `1.26.60.4` (`arm64-v8a`).

## Included Files
- `include/jade_offsets_1_26_60_4.hpp`: Verified `1.26.60.4` vtables (`HudScreenController`, `MinecraftUIRenderContext`, `GameMode`, `Player`, `LocalPlayer`, `BlockSource`, `ItemRenderer`) and ABI candidate slots.
- `include/jade_hud.hpp` & `src/jade_hud.cpp`: Jade HUD state, real vanilla block texture path resolver (`textures/blocks/...`), and tooltip formatter.
- `src/hooks.cpp`: Hooks `GameMode::tick` (slot 9), `GameMode::useItemOn` (slot 14), and `HudScreenController` / `MinecraftUIRenderContext` ABI-safe probes, logging to `jade_probe.txt`.

## Building to `.so` (requires Android NDK)
```bash
cmake -B build \
  -DCMAKE_TOOLCHAIN_FILE=$ANDROID_NDK_HOME/build/cmake/android.toolchain.cmake \
  -DANDROID_ABI=arm64-v8a \
  -DANDROID_PLATFORM=android-28
cmake --build build -j
```
