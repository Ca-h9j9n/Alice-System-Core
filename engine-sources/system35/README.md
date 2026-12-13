# System 3.5 Libretro — 2.20.0-libretro-rc1

## English

Choose the archive for your platform. Copy the core binary to RetroArch's cores directory and the matching `.info` to the core info directory. On Android, import the core using RetroArch's **Load Core → Install or Restore a Core**. Copy `system/xsystem35/` into the RetroArch System directory.

Open the scenario ALD directly, or create an empty `Game Name.s35` next to it and open the marker to keep the game name in history. Use the game's save function. The archives contain no game data.

The left stick moves the mouse pointer, X clicks left and Y clicks right. Press Select to toggle D-pad Mouse. When enabled, the D-pad moves the pointer, A clicks left and B clicks right. Android also offers **Touchscreen Mouse** in Core Options for direct tapping.

Linux x86_64 requires glibc 2.38 or later. Linux ARM64 was built in Debian 12 Bookworm. Android targets arm64-v8a with API 23 or later. Runtime libraries are provided by the host OS. Dependency libraries and codecs are built into the core.

Use `system35-libretro-rc1-source.tar.gz` from the same release for the corresponding sources and build instructions. See `LICENSES/THIRD-PARTY.md` and `LICENSES/FONTS.md`.

## 日本語

環境に合うZIPを展開し、コアをRetroArchのコアフォルダへ、同名の `.info` をコア情報フォルダへ置きます。Androidでは **コアをロード → コアのインストールまたは復元** から導入します。`system/xsystem35/` はRetroArchのシステムフォルダへコピーします。

シナリオALDを直接開けます。履歴にゲーム名を残すには、同じフォルダに空の `ゲーム名.s35` を作って開きます。セーブはゲーム内の機能を使用します。ゲームデータは付属しません。

左スティックでカーソル移動、Xで左クリック、Yで右クリックです。Selectで **D-pad Mouse** を切り替えます。オンにすると十字キーで移動、Aで左クリック、Bで右クリックもできます。Androidではコアオプションの **Touchscreen Mouse** で画面を直接タップできます。

Linux x86_64はglibc 2.38以上、Linux ARM64はDebian 12 Bookworm互換、Androidはarm64-v8a・API 23以上です。依存ライブラリとデコーダーはコアに組み込んでいます。

対応ソースとビルド手順は、同じリリースの `system35-libretro-rc1-source.tar.gz` に収録します。ライセンスは `LICENSES/THIRD-PARTY.md`、フォントの条件は `LICENSES/FONTS.md` を参照してください。
