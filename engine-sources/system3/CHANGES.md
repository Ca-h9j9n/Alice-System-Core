# Libretro port changes / Libretro移植での変更

- **2026-12-07 — Linux x86_64 controls.** Aligned the A/B mapping with the ARM64, Android and Windows branches. / Linux x86_64のA/B割り当てを他3版と統一しました。
- **2026-12-07 — Windows x86_64.** Added a MinGW-w64 build, Windows fiber coroutines, and Unicode paths for game files, saves, resources and music. / MinGW-w64ビルド、Windows Fiber、各種ファイルの日本語パスに対応しました。
- **2026-12-06 — Android ARM64.** Added an NDK Libretro build, frontend-owned SDL startup, and filesystem resource loading. / Android NDKによるコアのビルドと、RetroArchに合わせた初期化・ファイルアクセスを追加しました。
- **2026-11 to 2026-12 — Core port.** Added the Libretro frontend, game-local saves, DAT/SY3 launch, FM/MP3 audio, software video output, RetroPad and mouse input, and Linux x86_64/ARM64 build configurations. / Libretroへの移植、ゲームフォルダへのセーブ、DAT/SY3起動、FM/MP3音声、ソフトウェア描画、入力処理とLinux 2版のビルド設定を追加しました。
