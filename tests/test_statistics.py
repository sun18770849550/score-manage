"""编译后运行 python tests/test_statistics.py ./score.exe。只使用临时目录中的虚构记录。"""
from pathlib import Path
import re
import subprocess
import sys
import tempfile
import unittest


EXE = Path("score.exe").resolve()


class StatisticsTests(unittest.TestCase):
    def run_menu(self, rows):
        with tempfile.TemporaryDirectory() as tmp:
            folder = Path(tmp)
            (folder / "input.txt").write_text(rows, encoding="utf-8")
            result = subprocess.run(
                [str(EXE)], cwd=folder, input="1\ninput.txt\n8\n9\n10\n11\nsaved.txt\n0\n",
                capture_output=True, encoding="utf-8", timeout=10, check=True,
            )
            saved = (folder / "saved.txt").read_text(encoding="utf-8")
            self.assertEqual(saved.splitlines(), rows.splitlines())
            return result.stdout

    def test_warning_despite_passing_average(self):
        output = self.run_menu("001 A T 67 59 72\n002 B T 60 60 60\n003 C T 90 90 90\n")
        self.assertRegex(output, r"均分及格率\s*:\s*100\.0%\s*（3/3）")
        self.assertRegex(output, r"全科及格率\s*:\s*66\.7%\s*（2/3）")
        self.assertIn("共 1 人触发预警", output)
        self.assertIn("黄色预警", output)

    def test_tied_ranks_preserve_file_order(self):
        output = self.run_menu("002 B T 82 82 82\n003 C T 60 60 60\n001 A T 82 82 82\n")
        ranks = re.findall(r"^\s*(\d+)\s+(\d{3})\s+\w+\s+(\d+\.\d{2})\s*$", output, re.M)
        self.assertEqual(ranks, [("1", "001", "3.30"), ("1", "002", "3.30"),
                                 ("3", "003", "1.00")])

    def test_histogram_boundaries_and_scaling(self):
        rows = "".join(f"{i:03} A T 100 100 100\n" for i in range(80))
        output = self.run_menu(rows + "080 B T 59 60 60\n")
        self.assertRegex(output, r"\[0,60\)\s*\|# 1人")
        self.assertRegex(output, r"\[90,100\]\s*\|#{1,40} 80人")


if __name__ == "__main__":
    if len(sys.argv) > 1 and not sys.argv[1].startswith("-"):
        EXE = Path(sys.argv.pop(1)).resolve()
    unittest.main()
