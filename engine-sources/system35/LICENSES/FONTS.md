# フォントの出所と原版への切り替え

- `MTLc3m.ttf` は Motoya L Cedar です。Debian `fonts-motoya-l-cedar 1.01-7` のフォントとバイト単位で一致しました。Apache License 2.0と Motoya の著作権表示を添付します。AOSPの初出コミットのフォントとは内容が異なります。[Debianソース](https://sources.debian.org/src/fonts-motoya-l-cedar/1.01-7/)
- `mincho.ttf` は IPA明朝 Ver.003.03 の文字をサブセット化し、フォント名を `xsystem35 Mincho` に変更した派生版です。その作成手順はソースの `fonts/CMakeLists.txt` と `fonts/rename_font.py` にあります。IPAフォントライセンス全文、作成時の中間ファイルのうち再加工に使えるものがあればそのファイル、原版への切り替え方法を提供します。[IPAフォントライセンス第3条](https://moji.or.jp/ipafont/license/)

## LinuxでIPA明朝の原版に切り替える方法

対応ソースアーカイブの `third-party/ipam00303.zip` または公式配布から `ipam.ttf` を取り出します。RetroArchのシステムディレクトリにある `xsystem35/fonts/` に原版を `ipam.ttf` のまま置きます。コアの読込名は `mincho.ttf` なので、RetroArchを終了した状態で、既存の `mincho.ttf` を別名で保管し、同じフォルダに `mincho.ttf` という名前のシンボリックリンクを作成して `ipam.ttf` を指すようにします。これにより原版ファイル自体は変更せずに使えます。

```sh
mv mincho.ttf mincho-subset.ttf
ln -s ipam.ttf mincho.ttf
```

公式ZIPの `ipam.ttf` は、提供元が掲載するチェックサムと一致しました。[原版の仕様](https://moji.or.jp/ipafont/fontspec00303/) · [公式ZIP](https://moji.or.jp/wp-content/ipafont/IPAfont/ipam00303.zip)
