# System 3 Libretro

A Libretro core for running AliceSoft System 1–3 games in RetroArch.

[English](#english) · [日本語](#日本語)

## English

### 1. Downloads

Use the archive for your platform from the repository's **Releases** page.

| Platform | Download | Core |
| --- | --- | --- |
| Linux x86_64 | `system3-libretro-linux-x86_64.zip` | `system3_libretro.so` |
| Linux ARM64 (aarch64) | `system3-libretro-linux-arm64-bookworm.zip` | `system3_libretro.so` |
| Android ARM64 (arm64-v8a) | `system3-libretro-android-arm64.zip` | `system3_libretro.so` |
| Windows x86_64 | `system3-libretro-windows-x86_64.zip` | `system3_libretro.dll` |

The x86_64 Linux build targets Debian 13 and requires glibc 2.38 or later plus the system FreeType and HarfBuzz libraries. The Linux ARM64 build was made in a Debian 12 Bookworm environment and tested on an RGB30 running plumOS. It requires glibc 2.35 or later. The Android build targets ARM64 and API 21. Use 64-bit RetroArch on Android and Windows.

### 2. Installation

1. Extract the ZIP. In RetroArch, open **Settings → Directory** and find the **Cores**, **Core Info**, and **System/BIOS** directories.
2. On Linux or Windows, copy the core binary to **Cores**. On Android, put the `.so` in a folder accessible to RetroArch, then choose **Load Core → Install or Restore a Core**.
3. Copy `system3_libretro.info` into **Core Info**. Set a writable Core Info directory in RetroArch if necessary.
4. Copy the archive's entire `system3` folder into **System/BIOS**. The default font should be at `<System/BIOS>/system3/fonts/MTLc3m.ttf`.
5. In RetroArch, load the System 3 Libretro core and open a compatible game.

On the tested RGB30 running plumOS-RK3566, the core directory is `/storage/plumos-rk3566/frontend/cores` and the core info directory is `/storage/plumos-rk3566/frontend/info`. Check the settings on your device before copying files. After installation, you can start a game from RetroArch's **Load Content** menu.

### 3. Games, audio and saves

Create a writable folder for each game, such as `RetroArch/roms/system3/otome`, and keep its DAT files together there. Open the main DAT file (for example, `ADISK.DAT`), or create an empty `.sy3` file in the same folder (for example, `otomesenki.sy3`) and open it. Launching from `otomesenki.sy3` gives the game its own name in RetroArch history instead of listing it as `ADISK.DAT`.

FM music and MP3 playback are supported. For games that support MP3 tracks, place them in a `bgm` folder inside the game folder. Name them `track02.mp3`, `track03.mp3`, and so on, using the game's CD track numbers. Many games prioritize CD audio when the `bgm` folder is present. Use the game's own controls to switch to FM music.

Use the game's own save and load commands. The core writes saves in the game folder, such as `RetroArch/roms/system3/otome/`. RetroArch save states are unavailable.

### 4. Controls and testing

- RetroPad **A** confirms and **B** cancels on all four builds. With RetroArch configured for **X → A** and **Z → B**, X confirms and Z cancels.
- The core supports mouse input, including left click to confirm and right click to cancel where the game uses those actions. On Android, RetroArch's touchpad mouse mode was also tested.
- Tested on Debian 13 x86_64, RGB30 running plumOS, iPlay60 mini Turbo (Android 14), and Windows x86_64. Testing used Rance 4.1 and Otome Senki. Test coverage and compatibility vary by title. Otome Senki also uses the Y button.

### 5. Source and licenses

Download `system3-libretro-source.tar.gz` from the same Release for the corresponding source and build inputs. See [BUILD.md](BUILD.md) and [LICENSES](LICENSES/THIRD_PARTY.md).

Based on [system3-sdl2](https://github.com/kichikuou/system3-sdl2), an SDL port of Takeda Toshiya's System3 for Win32. System3 is distributed under the included GNU GPL v2 license. The release includes the Motoya font and its license. Game files, private saves, MP3 tracks and MDA files are excluded.

## 日本語

### 1. ダウンロード

RetroArchでアリスソフトのSystem 1〜3作品を遊ぶためのLibretroコアです。リポジトリの **Releases** から、使用する環境に合ったZIPを選んでください。

| 対象 | ダウンロード | コア |
| --- | --- | --- |
| Linux x86_64 | `system3-libretro-linux-x86_64.zip` | `system3_libretro.so` |
| Linux ARM64（aarch64） | `system3-libretro-linux-arm64-bookworm.zip` | `system3_libretro.so` |
| Android ARM64（arm64-v8a） | `system3-libretro-android-arm64.zip` | `system3_libretro.so` |
| Windows x86_64 | `system3-libretro-windows-x86_64.zip` | `system3_libretro.dll` |

Linux x86_64版はDebian 13向けで、glibc 2.38以上とシステムのFreeType・HarfBuzzが必要です。Linux ARM64版はDebian 12 Bookworm環境で作成し、plumOS搭載のRGB30で確認しました。glibc 2.35以上が必要です。Android版のビルド対象はARM64・API 21です。AndroidとWindowsでは64ビット版RetroArchを使ってください。

### 2. インストール

1. ZIPを展開します。RetroArchの **設定 → ディレクトリ** で **コア**、**コア情報**、**システム/BIOS** の場所を確認します。
2. Linux・Windowsでは、コアファイルを **コア** ディレクトリに置きます。Androidでは、RetroArchから読める場所に `.so` を置き、**コアをロード → コアをインストールまたは復元** から選びます。
3. `system3_libretro.info` を **コア情報** ディレクトリに置きます。必要に応じてRetroArchの設定で書き込み可能なディレクトリを指定してください。
4. 同梱の `system3` フォルダを **システム/BIOS** ディレクトリにコピーします。フォントの配置先は `<システム/BIOS>/system3/fonts/MTLc3m.ttf` です。
5. RetroArchでSystem 3 Libretroコアをロードし、対応するゲームを開きます。

検証したRGB30のplumOS-RK3566では、コアが `/storage/plumos-rk3566/frontend/cores`、コア情報が `/storage/plumos-rk3566/frontend/info` にあります。コピー前にお使いの機器の設定を確認してください。導入後はRetroArchの **コンテンツをロード** から起動できます。

### 3. ゲームの起動、音源、セーブ

ゲームごとに書き込み可能なフォルダ（例 RetroArch/roms/system3/otome）を用意し、ゲームのDATファイルをまとめて置きます。主DAT（例 `ADISK.DAT`）を直接開くか、同じフォルダに空の `.sy3` ファイル（例 乙女戦記.sy3）を作って開いてください。SY3から起動すると履歴にゲーム名が残ります。（ADISK.DATから起動すると履歴も同名になります）

FM音源とMP3再生に対応しています。MP3対応タイトルは、ゲームフォルダ内の `bgm` にCDの曲番号に合わせて `track02.mp3`、`track03.mp3` などを配置します。 `bgm` フォルダを置いた場合はCD演奏が優先になるゲームが多いです。FM音源への切替はゲーム内で行います。

セーブとロードはゲーム内の機能を使います。セーブデータの保存先はゲームフォルダ（例 RetroArch/roms/system3/otome/）です。RetroArchのステートセーブは未対応です。

### 4. 操作と検証環境

- 全4版でRetroPadの **Aが決定、Bがキャンセル** です。RetroArchで **X → A、Z → B** を割り当てていれば、Xで決定、Zでキャンセルできます。
- マウス操作に対応しています。ゲーム側の操作に応じて左クリックが決定、右クリックがキャンセルになります。AndroidではRetroArchのタッチパッド式マウス操作も確認済みです。
- Debian 13 x86_64、plumOS搭載RGB30、iPlay60 mini Turbo（Android 14）、Windows x86_64で実機確認しました。使用したタイトルはRance 4.1と乙女戦記で、検証内容と互換性はタイトルによって異なります。（乙女戦記はYボタンも使用します）

### 5. ソースとライセンス

同じReleaseの `system3-libretro-source.tar.gz` に、配布バイナリの対応ソースとビルド入力があります。[ビルド手順](BUILD.md)と[ライセンス一覧](LICENSES/THIRD_PARTY.md)もご覧ください。

武田俊也氏のSystem3 for Win32をSDLに移植した [system3-sdl2](https://github.com/kichikuou/system3-sdl2) をベースにしています。System3は同梱のGNU GPL v2で配布し、モトヤフォントには付属ライセンスが適用されます。ゲームデータ、私的セーブ、MP3、MDAは同梱していません。
