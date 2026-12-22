"""用临时名单验证菜单 7 的排序以及菜单 11 保存的完整行序。"""
import random
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path


EXE = Path("score.exe").resolve()


def grade_tenths(score):
    # 用整数表示十分之一绩点，避免参考结果受单精度浮点累加顺序影响。
    for minimum, grade in [(90, 40), (85, 37), (82, 33), (78, 30), (75, 27),
                           (72, 23), (68, 20), (64, 15), (60, 10), (0, 0)]:
        if score >= minimum:
            return grade
    raise ValueError(score)


def sort_keys(row):
    student_id, name, _, *scores = row.split()
    math, english, coding = map(float, scores)
    a, b, c = map(grade_tenths, (math, english, coding))
    return (student_id, name, math + english + coding, math, english, coding,
            4 * a + 3 * b + 4 * c)


class SortTests(unittest.TestCase):
    def check_order(self, rows, field, descending):
        expected = sorted(rows, key=lambda row: sort_keys(row)[field], reverse=descending)
        with tempfile.TemporaryDirectory() as tmp:
            folder = Path(tmp)
            (folder / "input.txt").write_text("\n".join(rows) + "\n", encoding="utf-8")
            result = subprocess.run(
                [str(EXE)], cwd=folder, encoding="utf-8", capture_output=True,
                input=f"1\ninput.txt\n7\n{field}\n{int(descending)}\n11\nsaved.txt\n0\n",
                timeout=15, check=True,
            )
            self.assertIn("排序完成", result.stdout)
            actual = (folder / "saved.txt").read_text(encoding="utf-8").splitlines()
        self.assertEqual(len(actual), len(expected))
        for index, (got, want) in enumerate(zip(actual, expected), 1):
            self.assertEqual(got, want, f"第 {index} 条记录不符")

    def test_all_seven_fields(self):
        rng = random.Random(2612)
        rows = [f"{i:04} S{rng.randrange(10)} C {rng.randrange(101)} "
                f"{rng.randrange(101)} {rng.randrange(101)}" for i in range(800)]
        rng.shuffle(rows)
        for field in range(7):
            for descending in (False, True):
                with self.subTest(field=field, descending=descending):
                    self.check_order(rows, field, descending)

    def test_ties_across_halves(self):
        # 两个半段都有总分为 240 的记录。学号顺序刻意打乱，检测是否误用学号打破平局。
        rows = ["004 A T 75.5 84.5 80", "001 B T 100 100 100", "003 C T 70 80 90",
                "005 D T 60 60 60", "002 E T 90 90 60"]
        for descending in (False, True):
            with self.subTest(descending=descending):
                self.check_order(rows, 2, descending)

    def test_two_records(self):
        self.check_order(["002 A T 80 80 80", "001 B T 60 70 80"], 0, False)

    def test_single_record(self):
        self.check_order(["001 A T 60 70 80"], 2, True)


if __name__ == "__main__":
    if len(sys.argv) > 1 and not sys.argv[1].startswith("-"):
        EXE = Path(sys.argv.pop(1)).resolve()
    unittest.main()
