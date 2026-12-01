# Contributing / 開発への参加

非公式TVTest macOS移植。現在は初期基盤段階。`PORTING_STATUS.md`と`AGENTS.md`を最初に読む。
本家との関連と履歴を維持し、macos-portから作業ブランチを作成する。
可読性と責務の分離を重視し、無関係な整形・命名変更・全面的な書き換えを避ける。
サブモジュールは直接改変せず、再現可能なパッチまたは公開された参照コミットとして管理する。
PRには問題、変更後の挙動、設計理由、ビルド/テスト結果、既知の制約を記載する。
GUI変更ではWindows基準との比較と操作手順を添え、独自デザインへの置換や機能省略をしない。
Debug/ReleaseのCTestを実施し、Windows影響、所有権、境界条件、エラー処理をレビューする。
未実施のCI/実機確認は未検証と書く。機能追加と広範なリファクタリングは分離する。
GPL-2.0-or-laterと既存クレジットを維持する。依存ライブラリ、画像、フォント、テスト素材の再配布許可を確認する。
認証情報・実接続先・放送データを含めない。リリース/マージ/本家へのPRは管理者の明示承認が必要。

Read the status and agent instructions first. Keep upstream history and GUI behavior, submit focused changes,
include actual validation results, and preserve GPL-2.0-or-later notices. Do not commit credentials or broadcast recordings.
The project fork/public PR destination has not been created yet; do not send macOS work directly to upstream.
