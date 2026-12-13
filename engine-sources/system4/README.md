# System 4 Libretro 1.0

A Libretro port of xsystem4 for compatible System 4 games. Game files are supplied by the user.

## English

### Install

Choose Linux x86_64 (built on Debian 13), Linux ARM64 (Bookworm-compatible, tested on RGB30 with plumOS-RK3566), Android ARM64, or Windows x86_64.

- Copy the core from `cores/` and its `.info` file from `info/` to the corresponding RetroArch directories. On Android, select the extracted `.so` using RetroArch's **Install or Restore a Core** action where available.
- Copy the bundled `system/xsystem4/fonts/` to `xsystem4/fonts/` inside the System/BIOS directory configured in RetroArch. System 4's shaders are embedded in the core.
- On the tested RGB30, the core directory is `/storage/plumos-rk3566/frontend/cores` and the info directory is `/storage/plumos-rk3566/frontend/info`. Use the System/BIOS directory shown in RetroArch. The RGB30 build uses GPU rendering with a compatible OpenGL ES 3 frontend.
- Android and Linux builds require OpenGL ES 3 support. Windows requires OpenGL 3.2 or later. On Debian 13 x86_64, the core uses the system packages `libegl1`, `libgles2`, `libglx0`, `libfreetype6`, `libsndfile1`, `zlib1g`, `libffi8`, `libturbojpeg0`, `libwebp7` and `libpng16-16t64`.

### Launch, controls, and saves

Keep each game's files together. Create an empty `.sy4` file next to the game's `System40.ini` or `AliceStart.ini`. Open it through **Load Content**. Name it after the game, for example `rancequest.sy4`, to identify it in History. You can also open the INI or AIN directly.

RetroPad A sends left click/confirm and B sends right click/cancel. The left stick moves the cursor. The D-pad also moves it in compatible games, and works as directional input in Rance VI. Mouse input and Android touch interaction are supported.

Use the game's own save and load features. Saves are stored under `xsystem4/<game folder>/` in RetroArch's configured save directory. RetroArch save states are unsupported.

The corresponding source and relink materials are in `system4-libretro-1.0-source.tar.gz`. See `licenses/NOTICE.md` for credits and license information.

## 日本語

### 導入

Linux x86_64（Debian 13でビルド）、Linux ARM64（Bookworm互換、plumOS-RK3566搭載RGB30で確認）、Android ARM64、Windows x86_64のいずれかを選びます。ゲームデータは各自で用意してください。

- `cores/` のコア本体と `info/` の `.info` を、RetroArchの各フォルダにコピーします。Androidでは、利用できる場合はRetroArchの **コアをインストールまたは復元** から展開した `.so` を指定します。
- 同梱の `system/xsystem4/fonts/` を、RetroArchで設定したシステム／BIOSディレクトリ内の `xsystem4/fonts/` に配置します。System 4のシェーダーはコアに内包しています。
- 検証したRGB30ではコアの配置先が `/storage/plumos-rk3566/frontend/cores`、コア情報が `/storage/plumos-rk3566/frontend/info` です。フォントはRetroArchに表示されるシステム／BIOSディレクトリに置きます。RGB30版は対応するOpenGL ES 3環境でGPU描画を使います。
- AndroidとLinuxにはOpenGL ES 3、WindowsにはOpenGL 3.2以上が必要です。Debian 13 x86_64で使用するシステムライブラリのパッケージ名は英語版の導入欄に記載しています。

### 起動・操作・セーブ

ゲームごとにファイルを同じフォルダにまとめ、`System40.ini` または `AliceStart.ini` と同じ場所に空の `.sy4` ファイルを作ります。RetroArchの **コンテンツをロード** から開いてください。たとえば `ランス・クエスト.sy4` と名付けると履歴からゲーム名で選べます。INIやAINを直接開くこともできます。

RetroPadのAは左クリック／決定、Bは右クリック／キャンセルです。左スティックでカーソルを動かせます。十字キーも対応ゲームでカーソル移動に使え、ランスVIでは方向入力に使います。マウスとAndroidのタッチ操作にも対応しています。

セーブとロードはゲーム内の機能を使います。保存先はRetroArchのセーブディレクトリ内の `xsystem4/<ゲームフォルダ名>/` です。RetroArchのステートセーブは未対応です。

対応ソースと再リンク用ファイルは `system4-libretro-1.0-source.tar.gz` にあります。クレジットとライセンス情報は `licenses/NOTICE.md` をご覧ください。
