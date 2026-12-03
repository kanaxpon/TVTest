# テスト

## 実行可能な検証
`BUILD_MACOS.md`のDebug/Release手順で`ctest --output-on-failure`を実行する。

| CTest | 内容 |
|---|---|
| libisdb-upstream | 本家7ケース/85 assertions: ARIB文字列、日時、CRC、MD5、ソート、メモリ整列、整数読み込み |
| tvtest-portability | TS形式/PID/payload/連続性/不正sync/不正adaptation長、Darwin POSIXファイル、4GiB超seek/size/read/write、EOF/失敗seek/存在しないパス |
| tvtest-file-io | 閉じたFD/不正引数/巨大サイズ/読み書き権限、Create/New/Append/Truncate、作成権限、成功時エラー解除、非ブロッキングpipeでshort read/EAGAIN/EOF/seek/fsync失敗 |
| tvtest-stream-analysis | 本家フィルタ接続でPAT/PMT/SDT/EIT/TOT、ARIBサービス名/番組名、番組長/TOT時刻、20通りの入力/PSI分割、PAT/PMT/SDT/EIT/TOT CRC不正と復帰、ResetGraphで残留排除 |
| tvtest-tsinspect | 合成null TS、空/端数/破損/欠落ファイル、引数なし、空白と日本語のファイル名、ディレクトリ読込エラー、終了値 |
| tvtest-theme-drawing (macOSのみ) | CoreGraphicsの1x/2x描画、4方向、鏡像の奇数幅、1論理ピクセルfallback、単色Alphaの旧挙動、clip/CTM/塗り色の保存、不正矩形/未対応スタイルの拒否、元の回転処理 |
| tvtest-style-scaling | 本家のstatus-bar寸法を使う96/144/192 DPIのgolden値、pt/dp/px、正負の半整数丸め、int限界・オーバーフロー・無効DPI/単位 |
| tvtest-color-scheme-file | 3文字型の名前補完/上限/空白/ドット/NUL、Windows PathRemoveExtensionW 5,471件との照合 |
| tvtest-color-scheme-load | SetDefault/Loadのライフサイクル、全段階/Getter順、前色保持、最終スタイル・Solid色/枠幅保持、無効出力 |
| tvtest-color-scheme-settings | 3文字型の既定値/欠落/空/不正/継承/再読込、Base、キー順と元バッファ内ASCII名 |
| tvtest-color-scheme-data | 本家234/56/55件、キー/色参照/既定値/日本語名/packed順序、Windows RGB照合 |
| tvtest-color-scheme-fallback | 欠落色2とNormal、明示先優先・連鎖コピー・混色・LoadedFlags・再適用、欠落源の無変更 |
| tvtest-theme-parsing | 3文字型で塗り/Gradient/4方向/枠線の全列挙値、非trim・不正トークン・比較関数注入 |
| tvtest-theme-input (macOSのみ) | 本家21テーマのStatusBack、最初の節/キー・引用符・7文字・部分hex・不正/欠落・読込失敗時無通知、Classic色から1x/2xの物理ピクセル描画 |
| tvtest-settings-parsing | 3文字型のSettings bool・色、最初の節/キー・引用符・非trim・重複・部分hex/NUL |
| tvtest-style-layout | 3文字型のサイズ部分成功、共通余白→各辺の上書き・欠落時既定値・単位保持・DPI接続 |
| tvtest-ini-input (macOSのみ) | UTF-16LE/CP932/明示UTF-8、日本語パス・拡張文字・サロゲート、共有INI/Style/DPI接続、本家CP932ファイル、サイズ境界・短いファイル・欠落/特殊ファイル/不正文字列、失敗時出力不変 |
| tvtest-ini-parsing | char/wchar_t/char16_tの改行/終端NUL、セクション認識、コメント/空白/引用符/重複順序、本家Styleの有効項目0件と数値例301件、Unicode保持 |
| tvtest-style-entries | char/wchar_t/char16_tの型振分け、値の空白・引用符、重複と型変更、不正値のスキップ、最初のStyles節、キーの大小文字、既存bool判定、欠落節・NUL |
| tvtest-style-parsing | ASCII/wideの符号・単位なし/px/pt/dp・大文字小文字、int上下限/範囲外、不正単位/空白/NUL、本家Styleの数値例301件、DPI変換への接続 |
| tvtest-theme-values | CoreGraphicsを使わずGetSolidColor/MixStyle、None/合成端点、背景型の既定値を検証。WindowsのみCOLORREF変換も確認する |

描画テストはDrawThemePixelsで1x/2xの同じ物理矩形を画素比較し、1物理画素の幅、奇数幅鏡像、Style変換後の倍率二重適用、CTM復元、不正なpixel contextの拒否も確認する。
枠線テストはNone/Solid/Sunken/Raised、1pxと辺ごとの幅、DPI変換、四隅、内側矩形、過大な幅、状態保存、無効入力時の出力不変を同じCTest項目内で確認する。
背景テストは1x/2xで枠と単色/通常/光沢/縞グラデーションを合成し、枠の保持、内側への配置、枠のみ/塗りのみ/None、clip/CTM/塗り色復元、空内部、不正スタイルの事前拒否を確認する。
Glossyは4方向×1/2/3/7/8物理ピクセル幅の1x/2x比較、元の比率から独立に算出した赤/青の色fixtureと通常描画による分割照合、狭い矩形の固定期待値、負の原点、Alpha無視、枠付き背景・状態復元を検証する。Windows画像を取得したgoldenではない。未知種別は引き続き描画前に拒否される。
Interlacedは4方向・1/2/4/5物理ピクセルの固定RGB fixture、1x/2x、交差軸の1px fallback、Alpha無視、負の原点と途中クリップ時の縞位相、背景との合成・状態復元を検証する。int上限幅を小さいビットマップへクリップし、可視行/列だけ反復して巨大バッファ不要で完了することも同じ20秒のCTest内で確認する。不正座標/端数/範囲外では画素と背景矩形を変更しない。
半透明Normalは4方向・1/2/4/5幅の固定Alpha列、1x/2xの画素一致、RGBとAlphaの独立補間、Alpha 0の無描画、1px平均/鏡像、途中クリップでの補間位置、背景・状態復元・int上限幅・不正矩形拒否を確認する。RGBの合成丸めはCoreGraphics単体の比較で±1階調、Alphaは固定期待値で照合する。GDIの実画像goldenではない。
期待する1px枠の角はsrc/Theme.cppと[LineToの終点を含まない仕様](https://learn.microsoft.com/en-us/windows/win32/api/wingdi/nf-wingdi-lineto)から導いた。Windowsの実描画結果を取得したgoldenではなく、極小矩形も含めたGDI比較は未検証。
単位定義はsrc/Style.cppとdata/TVTest.style.iniに従う。整数丸めは[MicrosoftのMulDiv仕様](https://learn.microsoft.com/en-us/windows/win32/api/winbase/nf-winbase-muldiv)に従う。Mac上のgoldenテストとWindowsの実API比較は区別する。

Style数値のコーパスは本家data/TVTest.style.iniのコメント付き数値例を読み、元ファイルのCP932バイト列は変更しない。これはASCII数値トークンの検証で、INIや文字コードを読み込む製品機能ではない。Windows既存ParseValueのラッパーは全体ビルドで確認し、共有ロジック自体は独立テストする。

INIのテストは本家のセクション条件（長さ>3、行頭[）、名前だけの空白/TAB除去、値の未加工保持、セミコロンと等号、重複・空行・NUL・混在改行を確認する。入力viewの寿命とコピーは呼出し側の責務。Windowsのファイル読込・保存・文字コードはこのテストの対象ではない。

INI入力は一時ディレクトリへCP932/UTF-8/UTF-16LEの合成ファイルを作る。日本語/空白のパス、CP932の波ダッシュ・丸数字・IBM拡張・バックスラッシュ、サロゲートペア、本家CP932 Styleファイルのセクション保持とコメント無効化を確認する。1MiBちょうど/超過、2バイト以下、regular-file symlink、欠落/ディレクトリ/FIFO、NULパス、不正符号化・奇数UTF-16・孤立サロゲート、出力不変と古いエラー解除を15秒のCTest内で検証する。読込中の切詰め/同時書込・EINTR注入・close失敗は未検証。

TSテストデータはプログラム生成。放送データを保存・コミットしない。
TSパーサーへ短いバッファを直接渡さず、CLIが長さを検証して完全な188バイトのみを渡す。
ファイルテストは疎ファイルを使い、4GiBのデータを実書き込みしない。ランダム名をmkstempで作成し終了時に削除する。

## Sanitizerと静的解析

```sh
cmake -S . -B build/sanitize -DCMAKE_BUILD_TYPE=Debug -DCMAKE_OSX_ARCHITECTURES=arm64 -DTVTEST_SANITIZERS=ON
cmake --build build/sanitize --parallel 4
ctest --test-dir build/sanitize --output-on-failure
xcrun clang++ --analyze -std=c++20 -DLIBISDB_CHAR_IS_UTF8 -Ibuild/debug/vendor/LibISDB tools/tsinspect.cpp -o build/tsinspect.plist
xcrun clang++ --analyze -std=c++20 -DLIBISDB_CHAR_IS_UTF8 -Ibuild/debug/vendor/LibISDB build/debug/vendor/LibISDB/LibISDB/Base/FileStreamPOSIX.cpp -o build/file-stream-posix.plist
xcrun clang++ --analyze -std=c++20 -Isrc src/Platform/macOS/ThemeDraw.cpp -o build/theme-draw.plist
xcrun clang++ --analyze -std=c++20 -Isrc tests/style_scaling.cpp -o build/style-scaling.plist
xcrun clang++ --analyze -std=c++20 -Isrc src/Platform/macOS/IniInput.cpp -o build/ini-input.plist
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
ローカルにはWindows環境がない。53ed30a3のGitHub CIでは本家基準/移植双方のLibISDB・TVTestビルドと本家7ケース/85 assertionsに成功。結果と実行コミットはPORTING_STATUS.mdに記録する。
移植側ジョブでは事前にtests/style-scalingをCMake/VS2022で独立ビルドし、単位テストから実際のMulDivとの480,024通りの比較と、共有テーマ値/WindowsのCOLORREF変換とStyle数値解釈テストを実行する。e03bf034のWindows CIでINI解析を含む4/4成功した。

```powershell
cmake -S tests/style-scaling -B build-style -A x64
cmake --build build-style --config Release
ctest --test-dir build-style -C Release --output-on-failure
```

独立構成はMacでも-Aを省いてビルドできる。Style項目テスト追加後はMacで5/5成功。35758427のWindows CIでも5/5と全体ビルドが成功した。

## 今後の統合・実機検証
- TS/EPG: 基本PAT/PMT/SDT/EIT/TOTとCRC拒否/復帰の同期フィルタ接続は検証済み。今後は複数サービス/複数セクション、descriptor境界長、PMT更新、EIT schedule/EPGDatabaseを拡張する。
- Mirakurun: 公式APIを確認し、localhostモックで一覧/サービス/TS、遅延、切断、JSON不正、TLS、取消、再接続上限、切替時の残留を検証する。実サーバー設定はコミットしない。
- 再生: 許諾TSでMPEG-2/AVC/HEVC/AAC、音声切替、インターレース順序、bwdif倍速、アスペクト/色を比較する。
- 同期/性能: 入力条件・機種・OS・解像度・HW利用状況を記録し、59.94p、ドロップ、CPU/メモリ、A/V差を測定する。
- 安定性: 長時間視聴/録画、低ディスク容量、入力障害、終了/切替連打、バッファ上限を確認する。
- GUI: `GUI_COMPATIBILITY.md`の同条件比較。視聴・EPG・字幕・録画・全画面・複数画面を実機確認する。
これらは未実装機能に対する今後の手順であり、実行済みテストではない。
テーマ描画のビットマップ単体検証は実行済みだが、Windowsとの比較、CoreTextの文字、AppKitの窓/入力、実ディスプレイのRetina表示は未検証。

## 今回の不具合再現
POSIX I/Oパッチ追加前にtvtest-file-ioを実行し、閉じたFDのエラー喪失、Truncateによる意図しない作成、Createの無視で失敗することを確認した。
パッチ追加後は同じテストが成功。短いreadは書き込み側を開いたままのpipeで作り、EAGAINはO_NONBLOCKで再現するため、時間待ちや外部ネットワークを使わない。
ファイルI/Oと解析統合テストにはCTestタイムアウトを設定する。EINTRの信号注入、ENOSPC、部分write、close失敗はまだ未検証。


## 継続作業14回目の検証
Debug/Release/ASan+UBSanの全体CTest各14/14、独立構成7/7成功。Settings boolをchar/wchar_t/char16_tで検証し、最初の空・不正キーと重複、引用符、空白、Settings先行のDPI適用を確認。StyleLayoutはサイズの部分成功・検索順、共通余白と各辺の優先順、型不一致、負数と単位を確認する。macOS統合ではファイル→設定→型付きStyle→サイズ/余白→物理ピクセルを検証した。追加した3対象のClang静的解析は0件。WindowsとGitHub Actionsの今回の結果はPORTING_STATUS.mdを参照。


継続作業15回目: Debug/Release/ASan+UBSanのCTest各15/15成功。独立7/7も成功し、Settings色の3文字型・大小文字・短い値・終端NUL・末尾切捨て・部分hex変換を検証した。追加解析対象settings-parsing/theme-inputは各diagnostics 0。本家テーマファイルは変更せず再利用する。CIの実行結果とランナー障害はPORTING_STATUS.mdに区別して記録する。


継続作業16回目: Debug/Release/ASan+UBSanの全体CTest各16/16、独立8/8成功。theme-parsing/theme-inputの静的解析は各diagnostics 0。型付き設定入力は最初の節/キー・不正な先頭重複・引用符・非trim・Style/Type非別名化・Style/Styles分離・欠落/読込失敗時の値保持を検証。色と読み込んだ塗り/Gradient/方向/枠線から背景を描き、1x/2xの同じ物理矩形・内側矩形と枠/内部色を検証する。Windowsの本家補完分岐はソースレビューし、全体ビルド/本家テストはCI結果をSTATUSへ記録する。


継続作業17回目: ローカルDebug/Release/ASan+UBSanビルドとCTest各18/18成功。独立10/10成功。Windowsの独立メタデータ2ターゲットはMSVC /utf-8指定とし、本家アプリの既存/source-charset:utf-8は維持する。日本語表示名はUnicodeエスケープの期待値と照合する。メタデータ/補完/ファイル統合の静的解析3対象はdiagnostics 0。初回の混色テストは単純平均の期待値で失敗し、本家128:127の切捨て結果へ修正して成功。全体の補完順とGDI/GUI実画像は未検証。


継続作業18回目: Debug/Release/ASan+UBSan全体ビルドとCTest各19/19、独立11/11成功。後半継承・Base全色、存在不正/欠落の差、元のキー、21本家テーマ、名前/UTF-16上限/空値/失敗時保持を検証。静的解析color-scheme-settings/color-scheme-fallback/theme-inputは各0件。テストのキー名誤記とテスト確認関数の誤編集による失敗を修正し、最終全体成功を確認した。実行途中や待機CIは成功扱いせずSTATUSへ記録する。


継続作業19回目: Debug/Release/ASan+UBSan全体ビルドとCTest各20/20、独立12/12成功。全読込/ファイル・描画統合の静的解析は2対象各0件。全21テーマの値読込、全出力の失敗時保持、前色を残す再読込、Classicの一回入力→最終背景・既知枠色#3384ff・1x/2xの物理4x4画素を検証した。最初の枠線テストは色源が未入力のfixtureだったため補い、型と色の独立性を確認した。Windows全体ビルド/本家テストとmacOS CIの結果はSTATUS参照。


継続作業20回目: Debug/Release/ASan+UBSan各21/21、独立13/13成功。ファイル名/パス統合の静的解析は各0件。日本語、複数拡張子、長名の切捨て順、非空/空白/明示空名、./を含む指定パス保持と全出力の失敗時保持を検証。Windowsのネイティブ比較は5471件の通常/生成名で実行し、全体ビルドと分けてSTATUSへ記録する。[PathFindExtensionWの空白制限](https://learn.microsoft.com/en-us/windows/win32/api/shlwapi/nf-shlwapi-pathfindextensionw)も参照し、細部の根拠は実API比較とする。


macOSランナー追加対応: ユーザー記事と[GitHub公式のランナー表](https://docs.github.com/en/actions/reference/runners/github-hosted-runners)を照合した。macos-15も有効なarm64だが、継続待機を受けmacos-26へ切替。ローカルのlipo -archsとCMakeキャッシュはarm64/13.3を確認し、新しいYAMLの構文と差分も成功。新CIでホスト/生成物のarm64確認を追加し、待機と実行成功を区別する。

継続作業21回目: macOS CIの共通手順をtools/ci-macos.shへ移し、単一arm64ホストでDebug/Releaseを順次実行する。新スクリプトそのものによるローカル両構成ビルドとCTest各21/21成功、各19対象のClang解析diagnosticsはすべて0件。bash構文/YAML構文/差分確認も成功。CIの割当失敗はテスト失敗と区別し、check-runのannotationsも確認する。ASan+UBSanはアプリ変更なしのため今回は再実行せず、前回21/21の証跡を維持する。

Runner未確保の切分け: `gh run view <run-id> --repo kanaxpon/TVTest --json status,conclusion,jobs` でstepsが空なら、`--log-failed`が空でも成功と判断しない。`gh api repos/kanaxpon/TVTest/check-runs/<job-id>/annotations` で実行前の割当エラーを確認する。UIでは該当run/jobのAnnotationsを見る。`The job was not acquired by Runner of type hosted even after multiple attempts` はコンパイラ/テストの失敗ではなくホスト未確保であり、アプリの修正対象を推測しない。再実行は新しい割当要求で、成功を保証しない。標準の無料arm64以外へ無断で切替えず、待機を成功扱いせずSTATUSにrun URLと状態を記録する。

継続作業22回目: tvtest-theme-textを追加。UTF-16の日本語・結合文字/補助文字・文字どおりの&・NUL終端・前景色/128:127混色・入力Alpha無視、同じ物理矩形/フォントの1x/2x一致、縦/水平中央、末尾省略/clipと既存clip、CTM/文字行列/文字位置の保持、None/空/不正入力を検証する。実際の21テーマのReadColorSchemeFile→StatusText→CoreText文字描画を接続し、Classicの既知RGBと全テーマの不透明画素/倍率一致を確認する。フォントはテストだけでHelveticaを明示する。Windowsの同一フォント/実画像、GDIの単語境界省略との完全一致は未検証であり、このテストをGUI互換性の完了証拠とはしない。

継続作業23回目: Windows独立構成にwindows-text-reference（Windowsのみ）を追加し、Arial/-18要求と実フォント/DPI、TEXTMETRIC、文字幅、末尾省略の変更文字列を36ケース記録する。成果物windows-text-reference.tsvはフォント非同梱の診断値であり、同一フォント/ラスタ画像の互換性を保証しない。Mac側は共有fixtureの同じ4文字列でArial/18要求と実PostScript名、未省略幅/上昇/下降/leadingをmac-text-reference.tsvに記録する。MeasureThemeTextPixelsは単一文字のネイティブglyph advance、NUL、空値、失敗時出力保持と既存描画22テストで検証する。Windows TEXTMETRICのinternal leadingやStyle余白とCoreTextのleadingを同一視しない。

23回目の省略修正検証: Windows実測36ケースに基づき、3periodと狭幅の先頭保持を追加。Macでは英字/結合文字/補助文字の最低表示と、既知のABC...に一致する切詰め画素を検証。最終3構成各22/22成功、変更2対象のClang解析0件。GDIとCoreTextの文字幅の相違はテスト失敗を隠して補正せず、フォント/ヒンティング/fallbackの未解決事項として記録する。

24回目: font-metricsは159,681通りとint境界/オーバーフロー、font-settingsは3文字型・元の分割実装との58,824ケースを検証する。INI入力では最初の節/キー・引用符・日本語/末尾空白・空項目・失敗時無通知・63コード単位切捨て順を追加し、UTF-16ペアを切る元のバッファ境界も勝手に正規化しない。raw項目はLOGFONT faceの31文字制限や有効なCoreTextフォント名とは区別する。ローカルDebug/Release/ASan+UBSan最終各24/24、独立15/15、変更3対象の解析0件。WindowsはCI結果をSTATUSへ記録する。

25回目: font-sizeで0/負の明示サイズ・INT_MIN・無効DPI/overflowと16,008組の丸めを検証し、Windowsでは実MulDivと照合。settings-integerは3文字型の固定ケース、Windowsでは全65,536 UTF-16先頭文字とStrToIntWの比較、overflow/15文字切捨てを確認する。Mac INIは.PointSizeの0/不正非空/負の部分変換/空/欠落・重複キー・失敗時両出力保持・明示値でのDPI非依存を検証する。native診断の+12とタブ先頭は0という観測を優先し、StrToIntExやCRTの空白/符号規則へ置換しない。最終CI結果はSTATUSへ記録する。

## Phase 2: AppKitウィンドウ境界と標準ウィンドウ管理

管理者の明示例外として、macOSのタイトルバーとウィンドウ管理は標準NSWindowへ委譲する。赤・黄・緑はstandardWindowButtonの実体を使用し、閉じる/最小化/zoom/fullscreenは標準actionへ送る。Managed/FullScreenPrimaryでSpaces/Mission Controlへの参加を維持する。Windows風ボタンは描画しない。Windows側のウィンドウ管理は変更しない。TVTest固有のステータス/サイドバー/操作パネル/メニュー/番組表/設定/OSD/テーマの再現方針は維持する。

tvtest-macos-windowはARC/Objective-C++20とOS標準AppKitのライブラリ境界であり、主窓controllerや完成TVTest.appではない。メインスレッドで作成/操作/破棄し、描画callbackとdataは借用する。再利用sRGB bitmapは16384 pixels/辺、64M pixelsまでとし、共有描画の物理pixel契約を維持する。ThemeFontはfamily完全一致と0(default)/400/700・italicの初期範囲のみで、未対応family/weightは成功扱いしない。

tvtest-native-windowは実WindowServer上で標準3ボタン、作成/リサイズ/閉じる、2x backingの寸法と描画上下のRGB/Alpha完全一致を検証する。WindowServerがなければ77でSKIPし、検証成功と区別する。fullscreen/zoom/最小化と復帰は実機の明示実行で成功（fullscreenは完了通知まで待つ）。Mission Control/Spacesの実操作は未検証。CTestは29項目、Clang解析は29対象。tests/reference/windowsの実画面候補は786x436/96DPI。Windowsタイトルバーは保持した原本のままとし、Macとの比較では標準chromeを除いたTVTest固有領域を比較する。GUI一致の合格証拠ではない。

標準操作の明示検証は `build/debug/tvtest-native-window-tests build/debug/native-window-actions.png --window-actions`。テスト用窓を最小化/復帰・zoom/復帰・fullscreen/解除し、各遷移を5秒で打切る。テスト専用event pumpを使い、productionのGUIスレッドに待機処理を追加しない。通常CTestではデスクトップを切替えない。2026-12-02の実WindowServer/2xで全6操作成功。Mission ControlとSpaces間の実移動・最低macOS版・複数ディスプレイの比較は残る。

Phase 2フォント設定全体: StyleFont.hで元のStyle::Fontを共有する。WindowsはネイティブLOGFONT/既存比較のまま。Mac ReadFontSettingsは同じface初期化と既存INI/整数/サイズ解析を使い、一回の入力でprimary/旧形式/pointサイズを解決する。FontDescriptionはOS選択前のデータであり、GDIの完全互換を提供しない。装飾/幅/weight/charset等の実フォントへの対応付け、既定fontとGUI適用/比較は別の未完項目。同期ファイル入力をGUIスレッドへ追加しない。

Phase 2続行: 共有Style::FontからCoreText選択へ接続。元の高さ符号/0/ScaleFont無効・ToPhysicalPixelsを使い、physical DPIを一度だけ適用する。負のEM高さ・既定属性と既存weight範囲のみ対応し、正のcell高さ/幅/回転/下線/打消線等は未対応として拒否する。INI→共有設定→192DPI/32px bold+italicを結合検証する。GDIの完全なfont matching/装飾/既定フォントやGUI比較の完了ではない。
WindowCommands.hは既存CM_MINIMIZE（復帰toggle）/CM_MAXIMIZE/CM_FULLSCREENを標準NSWindow actionへ接続する。CM_CLOSEの待機/復帰とCM_EXITの終了処理はアプリcontrollerへ残す。checked state/メニュー/入力/主窓全体は未接続。明示--window-actionsテストは通常のNSApplication lifecycle上で動かし、active/keyになれない場合は77/SKIP（出力.resultもSKIP）で実操作未検証と区別する。2026-12-02の追加実測時は画面ロックでこの前提を満たせなかった。ロック解除や認証操作は行わない。通常のnative-window CTestは描画/ライフサイクルを別に検証する。

NativeWindowのEventHandlerは標準NSWindowDelegateのresize/backing/fullscreen完了/mini復帰/WillCloseを借用通知する。GUIスレッドで問い合わせだけ可能、同期の破棄/変更/再入は禁止。Implがweak delegateの寿命を所有し、Destroyで通知/描画callbackを先に解除する。resizeとcloseは通常テストで実検証、fullscreen/複数画面backingの実通知は検証待ち。通知は主窓controllerやcommand checked stateへの接続全体の完成を意味しない。

メニュー資産: Windows CIのwindows-menu-referenceはビルド済みTVTest.exeのIDM_MENUをdata-onlyで読み、raw文字列/ID/階層/type/stateをUTF-8 JSONに保存する。depth32/total4096/label1024コード単位まで。必須コマンド存在を検証するが、runtimeの動的メニューや画面/操作の同一性は別途未検証。Macメニューはこの元資産と既存command managerの状態を接続し、独自の階層やIDを作らない。

メニュー: tvtest-menu-defaultsは元の35項目/14 popup位置、論理ID往復、区切りfirst-matchと未知/plugin ID通過を確認する。Windowsのwindows-menu-referenceはビルド済みIDM_MENUの35 root項目を共有表と比較し、区切り位置・popup位置・leaf commandを独立に検証する。実GUIの動的メニュー比較ではない。

実機の標準操作は、ビルド後に `bash tools/test-native-window-actions.sh build/debug` で明示実行する。Launch Servicesから検証専用bundleを起動し、全画面/解除・最小化/復帰・zoom/復帰とdelegate通知時の状態を検証する。2026-12-03の2x実機でPASS。直接CLI起動ではactive/keyが維持されず全画面通知が来ない場合があったため、再現にはこの手順を使う。成果物はbuild内の毎回新しいディレクトリへ保存し、古いPASSを再利用しない。終了値0はPASS、77はSKIP、他は失敗。通常CTestや製品アプリの生成ではない。検証中は前面アプリやSpacesを切り替えない。
