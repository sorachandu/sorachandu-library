---
name: gemini-docs
description: 競プロ用 C++ ライブラリのレビュー反映後や文書変更時に、Gemini に日本語のヘッダコメントと Pages 用 Markdown・使用例を別々に依頼する。
---

1. [共通手順](../../scripts/Gemini.md)を読み、レビュー反映後の最新ヘッダ、相対パス、仕様、検証コードと実施結果、必要な既存文書の抜粋を用意する。文書だけの依頼なら必要な工程に絞る。
2. ルートで `python3 .agents/scripts/Gemini.py comments` に資料を標準入力で渡す（Low）。クラス・構造体直上の概要、公開関数の前提・戻り値・計算量を確認し、Codex がコメントだけを反映する。
3. 最新版の資料を `python3 .agents/scripts/Gemini.py docs` に渡す（Medium）。実装と照合し、API、sora::、添字・区間、境界、最悪・償却・期待計算量、公式問題とローカルの検証範囲を確認する。ヘッダと同じ場所の同名 Markdown に反映し、title と documentation_of の対応、新規時は Pages の用途別索引も確認する。
4. AGENTS.md に従って日本語を推敲し、差分で実装が変わっていないことを確認する。使用例を精査後、ルートから `g++ -std=gnu++23 -I. -Wall -Wextra` で一時ファイルにコンパイルして実行する。対象の verify を再実行し、可能なら `oj-verify docs` で生成ページとリンクを確認する。
5. 片方が失敗しても成功した提案は個別に検査し、不足分を Codex が作成して同じ検証を行う。
