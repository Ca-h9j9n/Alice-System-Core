# フォントの出所と原版への切り替え / Font notices and original-font replacement

同梱フォントと各ライセンスは、[Release v1.0](https://github.com/Ca-h9j9n/Alice-System-Core/releases/tag/v1.0) のOS別ZIPに収録しています。`mincho.ttf` は IPA明朝 Ver.003.03 のサブセットを `xsystem35 Mincho` に改名した派生版です。[IPAフォントライセンス](https://moji.or.jp/ipafont/license/)

1. RetroArchを終了します。
2. Releaseに添付の `alice-system-1.0-source.tar.gz` を展開し、`Alice_System-1/engine-sources/system35/third-party/ipam00303.zip` から `ipam00303/ipam.ttf` を取り出します。[公式ZIP](https://moji.or.jp/wp-content/ipafont/IPAfont/ipam00303.zip) からも入手できます。
3. RetroArchのシステム／BIOSディレクトリにある `alice/fonts/mincho.ttf` を別名で保管します。
4. `ipam.ttf` を同じフォルダにコピーし、利用者側でコピーの名前を `mincho.ttf` にします。フォントデータ自体は変更しません。

The platform ZIPs in [Release v1.0](https://github.com/Ca-h9j9n/Alice-System-Core/releases/tag/v1.0) include the fonts and their license notices. The bundled `mincho.ttf` is a renamed subset of IPA Mincho v003.03.

1. Exit RetroArch.
2. Extract `ipam00303/ipam.ttf` from `Alice_System-1/engine-sources/system35/third-party/ipam00303.zip` in the complete source attachment `alice-system-1.0-source.tar.gz`. The [original ZIP](https://moji.or.jp/wp-content/ipafont/IPAfont/ipam00303.zip) is also available.
3. Move the existing `alice/fonts/mincho.ttf` in the configured System/BIOS directory aside.
4. Copy `ipam.ttf` into the same folder and name the local copy `mincho.ttf`. Leave the font data intact.
