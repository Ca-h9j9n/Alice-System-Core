# Alice System Core v1.21

## 日本語

- 闘神都市ヒントディスクで、闘神MA.ALD使用時も文章と音楽をFMシーケンスのループ位置で再開始するよう修正しました。ALDとFMの実機動作を確認しました。

- System3を独自拡張してUnsupportedのヒントディスクの一部を動作できるようにしました。
- RANCE 2 HINT DISC、[闘神都市] ヒントDISK、ランス3 ヒントディスク、ランス4 option diskに対応しました。System3KAIのランス4向け Y 6、Y 16、Y 20,0 の修正を取り込みました。Y 20 の非ゼロ指定と全イベントは未検証です。
- 同タイトル本編のSystem3.5用の音楽データ（例 闘神MA.ALD、ﾗﾝｽ4WB.ald）を同じフォルダに置くと、対応曲をFM音源と置き換えて再生できます。ランス4にはWAとWBの両巻が必要です。
- System3KAIの差分とLibretro移植差分を分離し、今後のsystem3-sdl2更新に備えました。System 3.5とSystem 4のエンジンはv1.1から変更していません。

- RANCE 2 HINT DISCのメニュークリック位置処理をSystem3KAIに合わせて修正しました。SFランスではシステムディレクトリのPC-98 BIOSを利用できます。

- RANCE 2 HINT DISCのメニューでZキー（RetroPad B）を押すと開発物語へ進む問題を修正しました。全4環境のSystem3KAIを再ビルドしました。

- 4環境のコアとinfoのファイル名を alice_system_libretro に統一し、RetroArchでのコア識別を改善しました。

## English

- Fixed the Toushin Toshi Hint Disk intro when using `闘神MA.ALD`. The text and MIDI restart at the FM sequence loop boundary. Both ALD and FM were verified on device.

- Extended System 3 to run some previously unsupported hint disks.
- Added RANCE 2 HINT DISC, Toushin Toshi Hint Disk, Rance 3 Hint Disk and Rance 4 Option Disk. Included System3KAI fixes for Rance 4 Y 6, Y 16 and Y 20,0. Nonzero Y 20 values and full event coverage remain unverified.
- Place matching System 3.5 music archives beside the game data to replace FM for supported tracks, for example `闘神MA.ALD` or `ﾗﾝｽ4WB.ald`. Rance 4 requires both WA and WB volumes.
- Separated the System3KAI and Libretro patches for future upstream updates. The System 3.5 and System 4 engines remain unchanged from v1.1.

See README for installation, audio requirements and limitations.

RANCE 2 HINT DISC menu clicks now resolve against the clicked row. SF Rance can use the PC-98 BIOS in the system directory.

RANCE 2 HINT DISC no longer falls through to the development story when the menu is cancelled with RetroPad B (Z on the default keyboard mapping). System 3 KAI was rebuilt for all four targets.

All four platforms now use the alice_system_libretro core and info filename to improve core identification in RetroArch.
