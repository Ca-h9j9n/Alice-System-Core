# Alice System Core

Engine source / エンジンのソース [System 1–3](engine-sources/system3/engine) · [System 3.5–3.9](engine-sources/system35/engine) · [System 4](engine-sources/system4/engine)

[日本語](#日本語) · [English](#english)

## 日本語

Alice System Coreは、アリスソフト様のSystem 1〜3、System 3.5〜3.9、System 4の対応ゲームをRetroArchで動かす統合コアです。ゲームデータは各自で用意してください。

### 導入

旧ファイル名のコアとinfoを導入済みの場合は、旧ファイルを削除してから新しいファイルを配置してください。コア表示名は Alice_System のままです。

1. お使いのOS向けの `alice_system_libretro.so` または `alice_system_libretro.dll` と `alice_system_libretro.info` を、RetroArchのコアとコア情報の各ディレクトリに配置します。Androidでは `RetroArch/downloads/` に `alice_system_libretro.so` を置き、RetroArchの **コアをインストールまたは復元** からそのファイルを選びます。ダウンロード先を変更している場合は、設定したディレクトリに置いてください。
2. ZIPの `system/alice` フォルダを、RetroArchで設定したシステム／BIOSディレクトリにコピーします。フォントの配置先は `alice/fonts/` です（例 `RetroArch/system/alice/fonts`）。共通フォルダに必要なフォントがなければ、従来の `system3/fonts`、`xsystem35/fonts`、`xsystem4/fonts` から個別に探します。RGB30のplumos-RK3566ではBookworm互換のLinux ARM64コアを選びます。 同梱フォントのライセンスとIPA明朝の原版への切替手順は [フォントの案内](LICENSES/system35/FONTS.md) を参照してください。
3. オリジナルのゲームフォルダを、フォルダごとRetroArchの `roms/` に配置します（例 `RetroArch/roms/alice/Rance6/`）。既存のセーブデータの互換性は保証されません。

### 起動ファイルの作り方

ゲームごとにデータを同じフォルダへまとめ、テキストエディターで**中身が空のファイル**を作り、下表の拡張子で保存します。Windowsでは保存形式を **すべてのファイル** にし、末尾に `.txt` が付いていないことを確認してください。

| 拡張子 | 空ファイルの例 | 置く場所 |
| --- | --- | --- |
| `.sy3` | `乙女戦記.sy3` | `ADISK.DAT` など、その版のゲームデータがあるフォルダ |
| `.s35` | `ランス5D.s35` | シナリオALD（例 `*SA.ALD`）と関連データがあるフォルダ |
| `.sy4` | `ランス・クエスト.sy4` | `System40.ini` または `AliceStart.ini` があるフォルダ |

Linuxでは、ゲームフォルダ内で `touch '乙女戦記.sy3'` を実行すると空ファイルを作成できます。既存のファイルの内容は変更しません。RetroArchの **コンテンツをロード** から空ファイルを開き、**Alice_System** を選びます。ファイル名で履歴からゲームを探せます。拡張子は大文字の `.SY3`・`.S35`・`.SY4` でも起動できます。

### 同じタイトルに複数の版があるとき

**拡張子は手元のゲームデータの版に合わせてください。** Alice_Systemは拡張子でエンジンを選びます。起動ファイルの拡張子を変えてもゲームデータの形式は変わりません。

| タイトル | `.sy3` | `.s35` |
| --- | --- | --- |
| ランス4.1／4.2 | Ver. 1.05より前の版 | Ver. 1.05 |
| AmbivalenZ | 旧CD版・FD版 | Windows 95版 |
| 学園KING | System 3版 | 『アリスCD』収録のSystem 3.x版 |
| Dr. STOP! | System 3版 | 『ALICEの館４・５・６』収録版 |

購入元や同梱READMEの版情報を確認し、フォルダ内のDAT・ALDは元のファイル名で置いてください。

### 音源とセーブ

ゲームごとに書き込み可能なフォルダ（例 `RetroArch/roms/alice/otome/`）を使います。統合コアでSystem 3を開くときは、主DAT（例 `ADISK.DAT`）と同じ場所に `乙女戦記.sy3` を作ります。単体のSystem 3 Libretroで主DATを直接開くと履歴は `ADISK.DAT` になりますが、`.sy3` で開けばゲーム名を残せます。

- **System 3** はFM音源とMP3再生に対応しています。CD音源に対応するゲームでは、ゲームフォルダ内の `bgm/` に、CDの曲番号どおりに `track02.mp3`、`track03.mp3` などを置きます。MP3が揃うとCD演奏が優先されるタイトルがあります。選択項目があるゲームでは、ゲーム内でFM音源へ切り替えられます。
- **System 3.5／3.9** はゲームのALDに収録された音源に対応しています。『鬼畜王ランス』などCD演奏を使うゲームでは、同様に `bgm/track02.mp3` などを配置できます。
- **System 4** の音声・BGMは、各ゲームが使用するデータファイルをゲームフォルダにまとめておきます。

セーブとロードは各ゲーム内の機能を使います。System 3のセーブ先はゲームフォルダです。System 3.5／3.9も既定ではゲームフォルダを使います。System 4は、RetroArchから渡されたセーブディレクトリの `xsystem4/<ゲームフォルダ名>/` に保存します。RetroArchでコア名別にセーブを振り分けていると、単体版と統合版でSystem 4の参照先が異なることがあります。RetroArchのステートセーブには対応していません。

### 操作と検証環境

- RetroPadは **Aが決定、Bがキャンセル** です。RetroArchでキーボードの **XをA、ZをB** に割り当てていれば、Xで決定、Zでキャンセルできます。『乙女戦記』はYボタンも使います。
- マウス対応ゲームでは、ゲーム内の操作に応じて左クリックで決定、右クリックでキャンセルできます。System 3.5では、カーソル操作の左クリック／右クリックにもRetroPadの **X／Y** を使えます。AndroidのSystem 3単体版では、RetroArchのタッチパッド式マウス操作も確認しています。Android版のSystem 3.5では、必要に応じてコアオプションの **Touchscreen Mouse** を有効にできます。
- **System 3.5／3.9の十字キーマウス**は、スティックのない機種でも使えます。**SELECT** を押すと、十字キーでカーソルを移動し、**A** で左クリック、**B** で右クリックできます。もう一度 **SELECT** を押すと通常の操作に戻ります。
- System 4では左スティックでカーソルを動かせます。十字キーも対応ゲームでカーソル移動に使え、ランスVIでは方向入力に使います。
- System 3単体版は、Debian 13 x86_64、plumos-RK3566搭載RGB30、iPlay60 mini Turbo（Android 14）、Windows x86_64で『Rance 4.1』や『乙女戦記』を実機確認しました。確認内容と互換性はタイトルや環境によって異なります。統合コア独自の確認結果はリリース情報に記載します。

### System3KAI ヒントディスク（v1.21）

System 3を独自拡張し、従来Unsupportedだったヒントディスクの一部に対応しました。以下はSystem 3側の `.sy3` で起動します。

- RANCE 2 HINT DISC
- [闘神都市] ヒントDISK
- ランス3 ヒントディスク
- ランス4 option disk

展開したディスクのDATを元の名前で配置し、必要な本編のディスクも同じフォルダに置いてください。RANCE 2は本編のCGが必要です。闘神都市のFM音色には元のディスクの `MAKO.COM` が必要です。
同タイトル本編のSystem 3.5用音楽データ（例 `闘神MA.ALD`、`ﾗﾝｽ4WB.ald`）を同じフォルダに置くと、対応する曲をFM音源に代えて再生できます。ランス4は `*WA.ALD` と `*WB.ALD` の組が必要です。MIDIはFluidSynthとGM SoundFontが利用可能ならそれを使い、利用できない場合は簡易音源で再生します。音色は原曲と異なる場合があります。音楽データがない場合はFMに戻ります。
ランス4 option diskの `Y 6`、`Y 16`、`Y 20,0` はSystem3KAIの修正を取り込みました。 `Y 20` の非ゼロ指定は未検証のため警告を残しています。全イベントは未検証です。セーブ前後や進行上の問題は再現手順とともにお知らせください。

### SFランスのPC-98乱数

ランス4 option diskのSFランスでは、RetroArchのシステム／BIOSディレクトリに `np2kai/bios.rom` がある場合、そのPC-98 BIOSワードと仮想PITカウンタを使ってADV.COMの乱数式を近似します（例 `RetroArch/system/np2kai/bios.rom`）。BIOSは同梱しません。96 KiB（E8000hから）または64 KiB（F0000hから）のファイルに対応します。

環境変数 `SYSTEM3KAI_PC98_BIOS` に絶対パスを指定すると自動探索より優先します。空の値、未配置、読み込み失敗時は従来の乱数生成器を使います。PITは標準2457600 Hzです。必要なら `SYSTEM3KAI_PC98_PIT_HZ=1996800` を指定できます。DOSのロード位置や起動前のタイマー値、実機の命令タイミングは近似です。

### 対応ゲーム

以下は、各エンジンの公式GitHub互換表から、対応と確認できるタイトル・版を抜粋した一覧です。`Unsupported`、`Unknown`、動作しないと注記された行は掲載していません。記載は上流エンジンの互換性情報に基づきます。Alice_Systemで確認済みの範囲はコアのリリース情報をご覧ください。翻訳版、収録版、パッチやフォントの条件は各表と公式資料をご確認ください。

<a id="games-sy3"></a>

#### `.sy3` — System 1–3

[公式互換表 / Upstream compatibility table](https://github.com/kichikuou/system3-sdl2/blob/master/game_compatibility.md)

| ゲーム / Game | 公式ID / Upstream ID |
| --- | --- |
| AmbivalenZ −二律背反− (CD) | `ambivalenz_cd` |
| AmbivalenZ −二律背反− (FD) | `ambivalenz_fd` |
| あゆみちゃん物語 (CD) | `ayumi_cd` |
| あゆみちゃん物語 | `ayumi_fd` |
| あゆみちゃん物語 ヒントディスク | `ayumi_hint` |
| あゆみちゃん物語 実写版 | `ayumi_live_256` |
| あゆみちゃん物語 PROTO | `ayumi_proto` |
| あぶない文化祭前夜 | `bunkasai` |
| クレセントムーンがぁる | `crescent` |
| D.P.S - Dream Program System | `dps` |
| D.P.S SG - Fahren Fliegen | `dps_sg_fahren` |
| D.P.S SG - 家庭教師はステキなお仕事 | `dps_sg_katei` |
| D.P.S SG - 信長の淫謀 | `dps_sg_nobunaga` |
| D.P.S SG set2 - 朱い夜 | `dps_sg2_akai` |
| D.P.S SG set2 - ANTIQUE HOUSE | `dps_sg2_antique` |
| D.P.S SG set2 - いけない内科検診再び | `dps_sg2_ikenai` |
| D.P.S SG set3 - Rabbit P4P | `dps_sg3_rabbit` |
| D.P.S SG set3 - しんこんさんものがたり | `dps_sg3_shinkon` |
| D.P.S SG set3 - 卒業 | `dps_sg3_sotsugyou` |
| D.P.S. 全部 | `dps_all` |
| Dr. STOP! | `drstop` |
| 婦警さんＶＸ | `fukei` |
| 宇宙快盗ファニーBee (CD) | `funnybee_cd` |
| 宇宙快盗ファニーBee (FD) | `funnybee_fd` |
| 学園KING -日出彦 学校をつくる- | `gakuen_king` |
| 走り女2 | `hashirionna2` |
| Intruder -桜屋敷の探索- | `intruder` |
| Little Vampire | `little_vampire` |
| 夢幻泡影 | `mugen` |
| 人魚 -蘿子- | `ningyo` |
| Only You −世紀末のジュリエット達− | `onlyyou` |
| Only You −世紀末のジュリエット達− デモ版 | `onlyyou_demo` |
| 乙女戦記 | `otome` |
| Prostudent G (CD) | `prog_cd` |
| Prostudent G (FD) | `prog_fd` |
| Prostudent G おまけ | `prog_omake` |
| RANCE 2 HINT DISC | `rance2_hint` |
| [闘神都市] ヒントDISK | `toushin_hint` |
| ランス3 ヒントディスク | `rance3_hint` |
| ランス4 option disk | `rance4_opt` |
| ランス 4.1 〜お薬工場を救え！〜 | `rance41` |
| ランス 4.2 〜エンジェル組〜 | `rance42` |
| Super D.P.S - うれしたのし海賊稼業 | `sdps_kaizoku` |
| Super D.P.S - マリアとカンパン | `sdps_maria` |
| Super D.P.S - 遠野の森 | `sdps_tono` |
| あぶないてんぐ伝説 | `tengu` |
| 闘神都市2 グラフィックディスク | `toushin2_gd` |
| 闘神都市2 そして、それから… | `toushin2_sp` |
| ALICEの館 | `yakata` |

<a id="games-s35"></a>

#### `.s35` — System 3.5／3.6／3.8／3.9（73件）

[公式互換表 / Upstream compatibility table](https://github.com/kichikuou/xsystem35-sdl2/blob/master/game_compatibility.md)

| ゲーム / Game | 版・条件 / Edition and notes |
| --- | --- |
| 鬼畜王ランス | — |
| Kichikuou Rance (EN) | ファン翻訳 / Fan translation |
| RanceIV －教団の遺産－ | Windows 95版・Ver. 2.05 |
| Rance4 -Legacy of the Sect- (EN) | ファン翻訳 / Fan translation |
| 兰斯IV －教团的遗产－ (CN) | ファン翻訳 / Fan translation |
| ランス4.1 | Ver. 1.05 |
| ランス4.2 | Ver. 1.05 |
| いけないかつみ先生 | 絵文字未対応 / Emoji unavailable |
| 闘神都市II | Windows 95版 / Windows 95 edition |
| かえるにょ・ぱにょ～ん | 通常版・廉価版 / Standard and budget editions |
| 戦巫女 | 通常版・廉価版 / Standard and budget editions |
| 零式 | 収録 / Included in ALICEの館４・５・６ / Low-priced edition |
| アトラク＝ナクア | 収録 / Included in ALICEの館４・５・６ / Low-priced edition |
| Rance －光を求めて－ | 収録 / Included in ALICEの館４・５・６ |
| Rance II －反逆の少女達－ | 収録 / Included in ALICEの館４・５・６ |
| Rance III －リーザス陥落－ | 収録 / Included in ALICEの館４・５・６ |
| DALK | 収録 / Included in ALICEの館４・５・６ |
| 闘神都市 | 収録 / Included in ALICEの館４・５・６ |
| Dr.STOP | 収録 / Included in ALICEの館４・５・６ |
| 人間狩り | 収録 / Included in ALICEの館４・５・６ / アリスCD |
| 王道勇者 | — |
| AmbivalenZ | Windows 95版 / Windows 95 edition |
| DiaboLiQuE | 通常版・廉価版 / Standard and budget editions |
| ぱすてるチャイム | 公式資料のパッチ手順を参照 / See the upstream patch instructions |
| ぷろすちゅーでんとGood | — |
| 守り神様 | — |
| ママトト | — |
| HUSHABY BABY | — |
| DARCROWS | — |
| 隠れ月 | — |
| PERSIOM | 3D音声未対応 / 3D audio unavailable |
| SeeIn青 | — |
| かえるにょ国にょアリス | 収録 / Included in 20世紀アリス |
| これD・P・S？ | 収録 / Included in 20世紀アリス |
| Only you ～リ・クルス～ | — |
| 大悪司 | — |
| 王子さまＬｖ１ | — |
| 王子さま１ヵ月後 | 収録 / Included in 王子さまLV1.5 |
| 白鳳の子分叩き | 収録 / Included in 王子さまLV1.5 |
| チェシャのお部屋1.5 | 収録 / Included in 王子さまLV1.5 |
| 王子さま１／１６ | 収録 / Included in 王子さまLV1.5 |
| スパイ伊藤の「クイズ！俺にさぼらせろ」 | 収録 / Included in 王子さまLV1.5 |
| 妻みぐい | オープニングデモ未対応 / Opening demo unavailable |
| 超昂天使エスカレイヤー | オープニングデモ未対応 / Opening demo unavailable |
| ランス５Ｄ | — |
| Rance 5D - The Lonely Girl (EN) | MangaGamer版 / MangaGamer edition |
| 俺の下であがけ | — |
| 楽園行 | — |
| 妻みぐい２ | — |
| シェル・クレイル | — |
| ナイトデーモン | — |
| 学園KING | 収録 / Included in アリスCD |
| 学園KING 番外編 | 収録 / Included in アリスCD |
| 蒼海に堕ちて… | 収録 / Included in アリスCD |
| ぶろぶろ | 収録 / Included in アリスCD |
| 裸ぶろぶろ狂 | 収録 / Included in アリスCD |
| メイドのススメ | 収録 / Included in アリスCD |
| 学園漂流戦記 | 収録 / Included in アリスCD |
| 学園漂流戦記２ | 収録 / Included in アリスCD |
| 当たって!!KUDAKERO 予告編 | 収録 / Included in アリスCD |
| 妖精 | 収録 / Included in アリスCD |
| ［扉］ | 収録 / Included in アリスCD |
| 叩き殺し太郎 | 収録 / Included in アリスCD |
| バルーンぽっぷ | 収録 / Included in アリスCD |
| 高速ひよこ２ | 収録 / Included in アリスCD |
| おせろっと | 収録 / Included in アリスCD |
| マスカレイド | 収録 / Included in アリスCD |
| キャロル ～聖なる鐘が響く夜～ | 収録 / Included in アリスCD, オンライン対戦未対応 / Online play unavailable |
| できるかなー？ | 収録 / Included in アリスCD |
| Klavier | 収録 / Included in アリスCD |
| 弱肉狂食 | 収録 / Included in アリスCD |
| 眼鏡大戦２ | 収録 / Included in アリスCD |
| 妄想くん | 収録 / Included in アリスCD |

<a id="games-sy4"></a>

#### `.sy4` — System 4（56件）

[公式互換表 / Upstream compatibility table](https://github.com/nunuhara/xsystem4/blob/master/game_compatibility.md)

| ゲーム / Game | 版・条件 / Edition and notes |
| --- | --- |
| DALK外伝 | — |
| ままにょにょ | — |
| 大番長 -Big Bang Age- | — |
| Daibanchou -Big Bang Age- (EN) | — |
| Rance VI -ゼス崩壊- | — |
| Rance VI -Collapse of Zeth- (EN) | — |
| ウルトラ魔法少女まなな Vol.1～Vol.5 | — |
| 鈴宮刑務娼館 | 収録 / Included in ALICEの館7 |
| しまいま | 収録 / Included in ALICEの館7 |
| DUNGEONS & DOLLS | 収録 / Included in ALICEの館7 |
| こすぷれれもん | 収録 / Included in ALICEの館7 |
| エルメイフラワー | 収録 / Included in ALICEの館7 |
| CGは17年ゼミ | 収録 / Included in ALICEの館7 |
| でーぴーえすVer_N | 収録 / Included in ALICEの館7 |
| 大番長外伝 | 収録 / Included in ALICEの館7 |
| ぷろGRX | 収録 / Included in ALICEの館7 |
| Girls | 収録 / Included in ALICEの館7 |
| 神武 -カムナガラ- | 収録 / Included in ALICEの館7 |
| オニむス | 収録 / Included in ALICEの館7 |
| 透色 | 収録 / Included in ALICEの館7 |
| DEBUT | 収録 / Included in ALICEの館7 |
| ランス6その後 | 収録 / Included in ALICEの館7 |
| ほいっぷハニー | 収録 / Included in ALICEの館7 |
| Text Jam Session | 収録 / Included in ALICEの館7 |
| 没ロゴの哀しみ | 収録 / Included in ALICEの館7 |
| スタッフコーナー | 収録 / Included in ALICEの館7 |
| ぱすてるチャイムContinue | — |
| GALZOOアイランド | — |
| ぱすちゃC＋＋ | — |
| よくばりサボテン | — |
| 戦国ランス | — |
| Sengoku Rance (EN FanTL) | — |
| Sengoku Rance (MangaGamer) | — |
| 战国兰斯 (Steam) | GBK版。フォントと文字コード設定は公式資料を参照 / See upstream for encoding and font setup |
| お嬢様をいいなりにするゲーム | — |
| 戦国ランス～三匹が斬ったり突いたり燃やしたり | — |
| Sengoku Rance -Three for the Slash! Thrust! Burn!- (EN) | — |
| エドランゼ ～Come on!水戸姫様～ | — |
| 闘神都市III | — |
| 僕だけの保健室 | — |
| はるうられ -校内赤線区域- | 収録 / Included in Alice 2010 |
| わいどにょ | 収録 / Included in Alice 2010 |
| ランス02 -反逆の少女たち- | 収録 / Included in Alice 2010 |
| Rance 02 -The Rebellious Maidens- (Fan TL) | — |
| Rance 02 -The Rebellious Maidens- (MangaGamer) | — |
| 大帝国 | — |
| ランス・クエスト | — |
| ランス・クエスト マグナム | — |
| パステルチャイム3 バインドシーカー | — |
| パスチャ3 プラスコンテンツ | — |
| ランス01 光をもとめて | — |
| Rance 01 - Quest for Hikari (EN) | — |
| ランスIX－ヘルマン革命－ | — |
| Rance IX - The Helmanian Revolution (EN) | 上流互換表で対応 / Supported upstream |
| 武想少女隊ぶれいど☆ブライダーズ | — |
| イブニクル | 上流互換表で対応 / Supported upstream |

### 謝辞

System3 for Win32を開発した武田俊也さん、system3-sdl2とxsystem35-sdl2の開発・保守に加え、xsystem4本体へのコード貢献やxsystem4のAndroid移植も手がけたkichikuouさん、オリジナルのxsystem35を開発したMasaki Chikama（Wren）さん、xsystem4とlibsys4を開発したNunuhara Cabbageさんに、心より感謝します。これらのプロジェクトに携わったすべての方とLibretro・RetroArchの開発者の皆さんにも感謝します。公開された成果のおかげで、これらのゲームをさまざまな環境で楽しめます。

[system3-sdl2](https://github.com/kichikuou/system3-sdl2) · [xsystem35-sdl2](https://github.com/kichikuou/xsystem35-sdl2) · [xsystem4](https://github.com/nunuhara/xsystem4) · [libsys4](https://github.com/nunuhara/libsys4) · [xsystem4-android](https://github.com/kichikuou/xsystem4-android)

## English

Alice System Core is a unified RetroArch core for compatible AliceSoft games built for System 1–3, System 3.5–3.9, and System 4. Supply your own game files.

### Installation

If upgrading from the previous filenames, remove the old core and info files before installing the new ones. The displayed core name remains Alice_System.

1. Copy your platform’s `alice_system_libretro.so` or `alice_system_libretro.dll` and `alice_system_libretro.info` to RetroArch’s core and core info directories. On Android, place `alice_system_libretro.so` in `RetroArch/downloads/`, then select it using **Install or Restore a Core** in RetroArch. If you changed the Downloads directory, use the configured location.
2. Copy the ZIP’s `system/alice` folder into RetroArch’s configured System/BIOS directory (for example, `RetroArch/system/alice/fonts` is the resulting font directory). The core looks for each font under `alice/fonts/` first and falls back to the corresponding legacy directory (`system3/fonts`, `xsystem35/fonts`, or `xsystem4/fonts`) if the font is missing. For RGB30 with plumos-RK3566, use the Bookworm-compatible Linux ARM64 build. See the [font notices](LICENSES/system35/FONTS.md) for font licensing and instructions for switching to the original IPA Mincho.
3. Copy the original game folder into RetroArch’s `roms/` directory (for example, `RetroArch/roms/alice/Rance6/`). Compatibility with existing save data is not guaranteed.

### Creating launch files

Keep each game’s files together. Create a **zero-byte file** in the game’s folder and save it with the appropriate extension below. On Windows, select **All files** when saving and check that the filename does not end in `.txt`.

| Extension | Example | Place beside |
| --- | --- | --- |
| `.sy3` | `otomesenki.sy3` | The game’s DAT files, such as `ADISK.DAT` |
| `.s35` | `rance5d.s35` | The scenario ALD, such as `*SA.ALD`, and the rest of the game data |
| `.sy4` | `rancequest.sy4` | `System40.ini` or `AliceStart.ini` |

On Linux, `touch 'otomesenki.sy3'` creates an empty file in the game’s folder if it does not exist. It leaves existing file contents unchanged. Use RetroArch’s **Load Content** to open the empty file with **Alice_System**. Its filename identifies the game in History. Uppercase extensions `.SY3`, `.S35`, and `.SY4` also work.

### Choosing the right edition

**Use the extension that matches the edition of your game data.** Alice_System selects an engine by extension. Changing a launch file’s extension does not convert the game data.

| Title | `.sy3` | `.s35` |
| --- | --- | --- |
| Rance 4.1 / 4.2 | Versions before 1.05 | Version 1.05 |
| AmbivalenZ | Earlier CD and floppy editions | Windows 95 edition |
| Gakuen KING | System 3 edition | System 3.x edition included in Alice CD |
| Dr. STOP! | System 3 edition | Edition included in ALICE no Yakata 4・5・6 |

Check the edition information supplied with your copy and keep the original names of the DAT and ALD files.

### Audio and saving

Use a writable folder for each game, for example `RetroArch/roms/alice/otome/`. For System 3 on Alice_System, place `otomesenki.sy3` beside the main DAT (for example, `ADISK.DAT`). Opening the DAT directly in the standalone System 3 Libretro core produces an `ADISK.DAT` history entry. Launching via `.sy3` lets you keep the game name in History.

- **System 3** supports FM synthesis and MP3 playback. For games that support CD audio, place files such as `track02.mp3` and `track03.mp3` inside the game’s `bgm/` folder, matching the CD track numbers. Some titles prefer CD audio when those tracks are available. Games with an in-game sound option let you switch to FM there.
- **System 3.5/3.9** supports audio stored in the game’s ALD archives. For games that use CD music, such as Kichikuou Rance, the same `bgm/track02.mp3` layout can be used.
- **System 4** uses the audio and music files supplied with each game. Keep them with the rest of the game data.

Use each game’s own save and load functions. System 3 saves in the game folder. System 3.5/3.9 also uses the game folder by default. System 4 saves under `xsystem4/<game folder name>/` in the save directory provided by RetroArch. If RetroArch sorts saves by core name, the standalone and unified cores may use different System 4 save paths. RetroArch save states are unsupported.

### Controls and test coverage

- On the RetroPad, **A confirms and B cancels**. If RetroArch maps keyboard **X to A and Z to B**, use X to confirm and Z to cancel. Otome Senki also uses the Y button.
- In games that use the mouse, left click and right click act as confirm and cancel where the game supports them. System 3.5 also maps RetroPad **X and Y** to left and right click for cursor-based play. RetroArch’s touchpad-style mouse was verified with the standalone Android System 3 core. On Android, System 3.5 also offers the **Touchscreen Mouse** core option.
- **D-pad Mouse in System 3.5/3.9** also works on devices without an analog stick. Press **SELECT** to move the cursor with the D-pad, left-click with **A**, and right-click with **B**. Press **SELECT** again to return to normal controls.
- In System 4, the left stick moves the cursor. The D-pad can also move it in compatible games and serves as directional input in Rance VI.
- The standalone System 3 core was tested with Rance 4.1 and Otome Senki across Debian 13 x86_64, RGB30 with plumos-RK3566, iPlay60 mini Turbo (Android 14), and Windows x86_64. Coverage and compatibility vary by title and platform. See the release notes for testing specific to the unified core.

### System3KAI hint disks (v1.21)

System 3 has been extended to support some previously unsupported hint disks. Use `.sy3` for RANCE 2 HINT DISC, [闘神都市] ヒントDISK, ランス3 ヒントディスク, and ランス4 option disk. Keep the original filenames and required base-game volumes together. RANCE 2 requires the base-game CG volumes. Toushin requires the original `MAKO.COM` for its FM instruments.

Place the matching System 3.5 music archives in the same folder (for example `闘神MA.ALD` or `ﾗﾝｽ4WB.ald`) to replace FM for supported tracks. Rance 4 requires both `*WA.ALD` and `*WB.ALD`. MIDI uses FluidSynth and a GM SoundFont when available, otherwise a simple built-in synthesizer. Its timbre may differ. Missing music falls back to FM. The System3KAI fixes for Rance 4 Option Disk Y 6, Y 16 and Y 20,0 are included. Nonzero Y 20 values remain unverified and emit a warning. Full event coverage remains unverified.

### SF Rance PC-98 random numbers

For Rance 4 Option Disk's SF Rance, the core uses the PC-98 BIOS words and a virtual PIT counter to approximate ADV.COM's random formula when `np2kai/bios.rom` exists under RetroArch's system/BIOS directory (for example `RetroArch/system/np2kai/bios.rom`). BIOS files are not included. 96 KiB (from E8000h) and 64 KiB (from F0000h) files are supported.

Set `SYSTEM3KAI_PC98_BIOS` to an absolute path to override the automatic location. An empty value, missing file or read failure uses the original random generator. The default PIT rate is 2457600 Hz. Set `SYSTEM3KAI_PC98_PIT_HZ=1996800` if needed. DOS load addresses, pre-start timer values and instruction timing are approximated.

### Compatible games

The [System 1–3](#games-sy3), [System 3.5–3.9](#games-s35), and [System 4](#games-sy4) tables above are shared by both language sections. They use the official upstream GitHub compatibility tables. Entries marked unsupported or unknown, and rows that identify content that does not work, are omitted. Refer to the release notes for Alice_System’s own test coverage and to upstream for edition, patch, and font requirements.

### Acknowledgments

Our sincere thanks go to Toshiya Takeda for System3 for Win32, kichikuou for developing and maintaining system3-sdl2 and xsystem35-sdl2, contributing code to xsystem4, and porting xsystem4 to Android, Masaki Chikama (Wren) for the original xsystem35, and Nunuhara Cabbage for xsystem4 and libsys4. We also thank all contributors to those projects and to Libretro and RetroArch. Your work makes it possible to enjoy these games across platforms.

[system3-sdl2](https://github.com/kichikuou/system3-sdl2) · [xsystem35-sdl2](https://github.com/kichikuou/xsystem35-sdl2) · [xsystem4](https://github.com/nunuhara/xsystem4) · [libsys4](https://github.com/nunuhara/libsys4) · [xsystem4-android](https://github.com/kichikuou/xsystem4-android)
