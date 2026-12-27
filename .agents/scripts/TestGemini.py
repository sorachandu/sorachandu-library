"""実際の agy やネットワークを使わずに連携を検証する。"""

import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

SCRIPT = Path(__file__).with_name("Gemini.py").resolve()
HEADER = """#pragma once
namespace sora {
inline bool contains(int l, int r, int x) { return l <= x && x <= r; }
}
"""
EXAMPLE = """#include "Range.hpp"
int main() { return sora::contains(1, 3, 3); }"""
COMMENT = "// x が [l, r) に含まれるかを返す。l <= r を仮定する。O(1)。"
DOCS = f"""---
title: 区間判定
documentation_of: ./Range.hpp
---
## 概要
整数の半開区間を扱う。
## API・計算量
sora::contains(l,r,x) は l <= r のとき所属を判定する。時間・空間 O(1)。
## 使用例
```cpp
{EXAMPLE}
```
## 検証
ローカルで右端と空区間を確認。"""


class GeminiTest(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name)

    def invoke(self, task, model, data, out, err="", code=0, delay=0):
        # PATH の先頭にテスト専用の実行ファイルを置く。
        fake = self.root / "agy"
        fake.write_text(f"""#!{sys.executable}
import sys, os, json, time
from pathlib import Path
args = sys.argv
assert not os.listdir()
assert 'GOOGLE_API_KEY' not in os.environ
assert '--dangerously-skip-permissions' not in args
assert '--sandbox' in args and '--disable-slash-commands' in args
assert args[args.index('--mode')+1] == 'plan'
deny = json.loads(args[args.index('--settings')+1])['permissions']['deny']
assert {{'command(*)', 'read_file(*)', 'write_file(*)', 'mcp(*)'}} <= set(deny)
assert args[args.index('--model')+1] == 'gemini-4-neon-{model}'
assert args[args.index('--output-format')+1] == 'json'
assert args[args.index('-p')+1].endswith({data!r})
Path('scratch').touch()
time.sleep({delay})
sys.stdout.write({out!r})
sys.stderr.write({err!r})
sys.exit({code})
""")
        fake.chmod(0o700)
        env = dict(os.environ, PATH=str(self.root), GOOGLE_API_KEY="dummy")
        return subprocess.run([sys.executable, SCRIPT, task, "--timeout", "1" if delay else "10"],
                              input=data, cwd=self.root, env=env, text=True, capture_output=True, timeout=15)

    def success(self, task, model, data, answer):
        result = self.invoke(task, model, data, json.dumps(dict(status="SUCCESS", response=answer)))
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertFalse((self.root / "scratch").exists())
        self.assertEqual(result.stdout.strip(), answer)
        return result.stdout

    def test_failures(self):
        ok = '{"status":"SUCCESS","response":"OK"}'
        for reason, args in [
            ("空出力", ("",)), ("不正 JSON", ("{",)), ("権限拒否", (ok, "tool permission denied")),
            ("タイムアウト", ("", "", 0, 5)), ("認証", ("", "authentication required", 1)),
            ("モデル", ("", "invalid model", 1)), ("利用枠", ("", "quota exceeded", 1)),
            ("終了コード", (ok, "", 2)), ("回答なし", ('{"status":"SUCCESS","response":" "}',)),
            ("正常完了", ('{"status":"ERROR","response":"OK"}',)),
        ]:
            with self.subTest(reason=reason):
                result = self.invoke("probe", "medium", "", *args)
                self.assertNotEqual(result.returncode, 0)
                self.assertEqual(result.stdout, "")
                self.assertIn(reason, result.stderr)
        for task, model in [("review", "high"), ("docs", "medium"), ("comments", "low")]:
            result = self.invoke(task, model, "仕様", ok)
            self.assertIn("成果物不足", result.stderr)
            self.assertNotEqual(result.returncode, 0)

    def build_and_run(self, source):
        exe = self.root / "test"
        subprocess.run(["g++", "-std=gnu++23", "-Wall", "-Wextra", "-Werror",
                        "-x", "c++", "-", "-o", exe], cwd=self.root, input=source, text=True, check=True)
        return subprocess.run([exe], cwd=self.root).returncode

    def test_workflow(self):
        self.success("probe", "medium", "", "OK")
        spec = "Range.hpp に整数 x が [l,r) 内か判定する関数を実装する。l <= r。"
        self.success("consult", "medium", spec, "## 比較\n直接比較と差分はいずれも O(1)。\n## 推奨\n減算のあふれを避ける直接比較。")
        header = self.root / "Range.hpp"
        header.write_text(HEADER)
        initial = EXAMPLE.replace("return sora::contains(1, 3, 3)", "return !sora::contains(1, 3, 1)")
        self.assertEqual(self.build_and_run(initial), 0)
        self.success("review", "high", spec + HEADER + initial,
                     "## 確認範囲\n境界、時間・空間 O(1)\n## 指摘\n重大 Range.hpp:3 右端も含む。"
                     "contains(1,3,3) が真。x < r に直す。\n## 未確認事項\n実行")
        self.assertEqual(self.build_and_run(EXAMPLE), 1)
        fixed = HEADER.replace("x <= r", "x < r")
        header.write_text(fixed)
        regression = EXAMPLE.replace("return ", "return sora::contains(2, 2, 2) || ")
        self.assertEqual(self.build_and_run(regression), 0)
        self.success("comments", "low", spec + fixed,
                     "## コメント差分\n--- a/Range.hpp\n+++ b/Range.hpp\n@@ -2,0 +3 @@\n+" + COMMENT)
        header.write_text(fixed.replace("inline", COMMENT + "\ninline"))
        self.assertEqual(header.read_text().replace(COMMENT + "\n", ""), fixed)
        docs = self.success("docs", "medium", spec + header.read_text() + regression, DOCS)
        example = docs.split("```cpp\n")[1].split("```")[0].strip()
        self.assertEqual(example, EXAMPLE)
        self.assertEqual(self.build_and_run(example), 0)
        self.assertEqual(self.build_and_run(initial), 0)
        self.assertEqual(self.build_and_run(regression), 0)


if __name__ == "__main__":
    unittest.main()
