"""针对输入、文件加载和同分排序的回归测试。用法同 test_statistics.py。"""
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path


EXE = Path("score.exe").resolve()


class BugfixTests(unittest.TestCase):
    def run_case(self, commands, **files):
        with tempfile.TemporaryDirectory() as tmp:
            folder = Path(tmp)
            for name, text in files.items():
                (folder / name).write_bytes(text.encode("utf-8"))
            result = subprocess.run(
                [str(EXE)], cwd=folder, input=commands + "\n0\n",
                encoding="utf-8", capture_output=True, timeout=10, check=True,
            )
            saved = folder / "saved.txt"
            rows = saved.read_text(encoding="utf-8").splitlines() if saved.exists() else []
            return result.stdout, rows

    def test_id_at_capacity_after_oversized_input(self):
        valid = "1234567890123456789"
        output, rows = self.run_case(f"4\n{valid}0\n{valid}\nA\nT\n65\n75\n85\n11\nsaved.txt")
        self.assertEqual(output.count("内容过长"), 1)
        self.assertEqual(rows, [f"{valid} A T 65 75 85"])

    def test_blank_name_does_not_list_everyone(self):
        output, _ = self.run_case("1\nroster\n3\n2\n\n3\n2\n \t\n3\n2\nLi",
                                  roster="001 Li T 60 70 80\n002 Yu T 90 90 90\n")
        self.assertNotIn("共找到 2 条记录", output)
        self.assertEqual(output.count("姓名关键字不能为空"), 2)
        self.assertIn("共找到 1 条记录", output)

    def test_bom_not_part_of_id(self):
        output, rows = self.run_case("1\nroster\n3\n1\n001\n11\nsaved.txt",
                                     roster="\ufeff001 A T 70 80 90\r\n001 B T 60 60 60\n")
        self.assertNotIn("[未找到]", output)
        self.assertEqual(rows, ["001 A T 70 80 90"])

    def test_all_invalid_records_preserve_previous_list(self):
        for invalid in ["oops\n\n", "001 A T 200 90 90\n", "x" * 600 + "\n"]:
            with self.subTest(invalid=invalid[:12]):
                output, rows = self.run_case("1\ngood\n1\nbad\n11\nsaved.txt",
                                             good="002 B T 60 80 70\n", bad=invalid)
                self.assertIn("原有数据保持不变", output)
                self.assertEqual(rows, ["002 B T 60 80 70"])

    def test_empty_file_is_still_valid(self):
        output, _ = self.run_case("1\ngood\n1\nempty\ny\n2", good="002 B T 60 80 70\n", empty="")
        self.assertIn("已加载 0 条记录", output)
        self.assertIn("当前没有任何学生记录", output)

    def test_scores_require_separators(self):
        _, rows = self.run_case("1\nmixed\n11\nsaved.txt", mixed=(
            "001 A T 80+90+85\n002 B T 80 90+85\n003 C T 80\t90  85\n"
        ))
        self.assertEqual(rows, ["003 C T 80 90 85"])

    def test_equal_credit_points_keep_input_order(self):
        # 前后两条记录的加权和均为 18.9，即使各科绩点不同也应保持相对次序。
        a, b, c = "002 B T 77 75 21", "003 C T 90 90 90", "001 A T 11 72 80"
        for direction, expected in [(0, [a, c, b]), (1, [b, a, c])]:
            with self.subTest(direction=direction):
                _, rows = self.run_case(f"1\nroster\n7\n6\n{direction}\n11\nsaved.txt",
                                        roster=f"{a}\n{b}\n{c}\n")
                self.assertEqual(rows, expected)


if __name__ == "__main__":
    if len(sys.argv) > 1 and not sys.argv[1].startswith("-"):
        EXE = Path(sys.argv.pop(1)).resolve()
    unittest.main()
