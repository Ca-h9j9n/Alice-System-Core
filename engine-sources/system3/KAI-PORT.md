# System3KAI integration / System3KAI移植管理

Base / 基点: system3-sdl2 `461673bec729e7e0ec905921fc3e03aecf977a70`.
System3KAI の `engine/src` を基に、Libretroの描画・入力・ファイル・音声処理を統合しています。
上流のライセンスとKAI由来の著作権表示を保持してください。

The source patches are applied in order to the upstream `src/` tree.
`01-system3kai.patch` records the KAI changes against the pinned upstream base.
`02-alice-libretro.patch` records the Libretro integration and portable MIDI fallback against KAI.
The checked-in `engine/src` is the build input. Platform CMake files and build inputs are maintained separately.

上流更新時はローカルのsystem3-sdl2 Gitリポジトリ、更新コミット、新規出力先を指定します。

```sh
./prepare-kai-update.sh /path/to/system3-sdl2 UPSTREAM_COMMIT /path/to/new-review-checkout
```

競合があれば出力先に残ります。競合を解決し、残りのパッチを順番に適用してから差分をレビューしてください。
新しいチェックアウトの `src/` を検証用に取り込み、4環境のビルド、既存タイトルとヒントディスクの回帰試験を行います。
更新時には基点と両パッチを再作成し、既存の完成版を直接変更しないでください。

Review conflicts and apply any remaining patches manually after resolving them. Rebase both patches on the new base after testing.
The Linux ARM64 build pins newer host glibc calls to Bookworm symbols in `linux-arm64/bookworm_compat.c`.
Check the final ELF symbol versions when changing toolchains or dependencies.

The optional `tests/midi-probe.cpp` checks ALD MIDI extraction and the portable
synthesizer with a user-supplied game directory. No game data is included.
The Libretro target in `linux-x86_64/engine/CMakeLists.txt` references the
shared `engine/src` tree. Its nested historical source snapshot is unused by
that target.
