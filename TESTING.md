# テスト

## 実行可能な検証
`BUILD_MACOS.md`のDebug/Release手順で`ctest --output-on-failure`を実行する。

| CTest | 内容 |
|---|---|
| libisdb-upstream | 本家7ケース/85 assertions: ARIB文字列、日時、CRC、MD5、ソート、メモリ整列、整数読み込み |
| tvtest-portability | TS形式/PID/payload/連続性/不正sync/不正adaptation長、Darwin POSIXファイル、4GiB超seek/size/read/write、EOF/失敗seek/存在しないパス |
| tvtest-tsinspect | 合成null TS、空/端数/破損/欠落ファイル、引数なし、空白と日本語のファイル名、終了値 |

全データはプログラム生成。放送データを保存・コミットしない。
TSパーサーへ短いバッファを直接渡さず、CLIが長さを検証して完全な188バイトのみを渡す。
ファイルテストは疎ファイルを使い、4GiBのデータを実書き込みしない。ランダム名をmkstempで作成し終了時に削除する。

## Sanitizerと静的解析

```sh
cmake -S . -B build/sanitize -DCMAKE_BUILD_TYPE=Debug -DCMAKE_OSX_ARCHITECTURES=arm64 -DTVTEST_SANITIZERS=ON
cmake --build build/sanitize --parallel 4
ctest --test-dir build/sanitize --output-on-failure
xcrun clang++ --analyze -std=c++20 -DLIBISDB_CHAR_IS_UTF8 -Ibuild/debug/vendor/LibISDB tools/tsinspect.cpp -o build/tsinspect.plist
```

SanitizerはASan+UBSan。ThreadSanitizer/ファジング/リーク専用測定はまだ実施していない。
本家のdeprecated literal operator、非標準char_traits、enum switchの警告は無条件に抑制しない。残る理由はSTATUS参照。

## Windowsの変更前基準と回帰
`.github/workflows/windows.yml`は固定本家コミットと現在コミットを別ジョブでVS2022/x64 Releaseビルドする。
手動ではDeveloper PowerShellで次を実行する:

```powershell
msbuild src/LibISDB/Projects/LibISDB.sln /m /p:Configuration=Release /p:Platform=x64
msbuild src/TVTest.sln /t:TVTest /m /p:Configuration=Release /p:Platform=x64
./src/LibISDB/Projects/x64/Release/libisdbtest.exe
```

本家側でも失敗する場合は既存問題として記録し、移植側のみの失敗と分ける。失敗をcontinue-on-errorで隠さない。
現在ローカルにはWindows環境がなく、CIも未実行なので両者の結果は未確定。

## 今後の統合・実機検証
- TS/EPG: 自動生成PAT/PMT/EIT/TOT、CRC不正・境界長・不正descriptorをフィルタグラフへ流す。
- Mirakurun: 公式APIを確認し、localhostモックで一覧/サービス/TS、遅延、切断、JSON不正、TLS、取消、再接続上限、切替時の残留を検証する。実サーバー設定はコミットしない。
- 再生: 許諾TSでMPEG-2/AVC/HEVC/AAC、音声切替、インターレース順序、bwdif倍速、アスペクト/色を比較する。
- 同期/性能: 入力条件・機種・OS・解像度・HW利用状況を記録し、59.94p、ドロップ、CPU/メモリ、A/V差を測定する。
- 安定性: 長時間視聴/録画、低ディスク容量、入力障害、終了/切替連打、バッファ上限を確認する。
- GUI: `GUI_COMPATIBILITY.md`の同条件比較。視聴・EPG・字幕・録画・全画面・複数画面を実機確認する。
これらは未実装機能に対する今後の手順であり、実行済みテストではない。
