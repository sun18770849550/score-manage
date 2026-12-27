"""自动核对测试用例表中的 36 项。输入与 replay_cases.py 共用。"""
from pathlib import Path
import re
import sys
import unicodedata
import unittest

from replay_cases import CASES, LOAD, SAMPLE, run_case


EXE = Path("score.exe").resolve()
SOURCE = SAMPLE.read_bytes()
LINES = SOURCE.decode("utf-8").splitlines()
ADDED = "20230199 测试生 计科2301 80 85 90"


def expected_row(line):
    """根据样例的原始分数独立计算浏览表的九列。"""
    fields = line.split()
    scores = [float(x) for x in fields[3:]]
    levels = [(90, 4.0), (85, 3.7), (82, 3.3), (78, 3.0), (75, 2.7),
              (72, 2.3), (68, 2.0), (64, 1.5), (60, 1.0), (0, 0.0)]
    points = [next(p for low, p in levels if s >= low) for s in scores]
    gpa = sum(p * c for p, c in zip(points, (4, 3, 4))) / 11
    total = sum(scores)
    return (fields[:3] + [f"{x:.2f}" for x in scores]
            + [f"{total:.1f}", f"{total/3:.1f}", f"{gpa:.2f}"])


ROSTER = [expected_row(line) for line in LINES]


def rows(text):
    return [line.split() for line in text.splitlines()
            if re.match(r"^  \d{8}\s+", line)]


class MenuCases(unittest.TestCase):
    def menu(self, label, *messages, keys=None, sample=SOURCE):
        result, self.saved = run_case(EXE, label, keys or CASES[label], sample)
        self.assertEqual(result.stderr, "")
        self.assertIn("感谢使用，再见", result.stdout)
        for message in messages:
            self.assertIn(message, result.stdout)
        return result.stdout

    def test_N_01(self):
        self.menu("N-01", "已加载 10 条记录", "当前共 10 名学生")

    def test_N_02(self):
        text = self.menu("N-02", "共 10 条记录")
        self.assertEqual(rows(text), ROSTER)
        table = [s.rstrip() for s in text.splitlines() if re.match(r"^  (学号 +姓名|\d{8} )", s)]
        self.assertEqual(len(table), 11)
        widths = {sum(2 if unicodedata.east_asian_width(c) in "WF" else 1 for c in s)
                  for s in table}
        self.assertEqual(len(widths), 1)

    def test_N_03(self):
        self.assertEqual(rows(self.menu("N-03")), ROSTER[:1])

    def test_N_04(self):
        self.assertEqual(rows(self.menu("N-04")), [r for r in ROSTER if "张" in r[1]])

    def test_N_05(self):
        self.assertEqual(rows(self.menu("N-05")), [r for r in ROSTER if 60 <= float(r[7]) <= 70])

    def test_N_06(self):
        text = self.menu("N-06", "共有 4 人不及格")
        self.assertNotIn("请选择课程", text)
        self.assertNotIn("未保存", text)
        failed = [r for r in ROSTER if min(map(float, r[3:6])) < 60]
        self.assertEqual(rows(text), failed)
        for course in (1, 2, 3):
            with self.subTest(course=course):
                text = self.menu("N-06", keys=LOAD + f"3|5|{course}|0")
                self.assertEqual(rows(text), [r for r in ROSTER if float(r[course + 2]) < 60])
        passing = b"11111111 A T 60 60 60\n"
        text = self.menu("N-06", "没有不及格的学生", sample=passing)
        self.assertEqual(rows(text), [])
        low = "22222222 B T 60 59.99 0"
        text = self.menu("N-06", "共有 1 人不及格", sample=passing + low.encode())
        self.assertEqual(rows(text), [expected_row(low)])

    def test_N_07(self):
        text = self.menu("N-07", "已添加学生 20230199", "共 11 条记录")
        self.assertEqual(rows(text), ROSTER + [expected_row(ADDED)])

    def test_N_08(self):
        target = "20230105"
        for sample in (SOURCE, SOURCE.replace("陈杰".encode(), "陈晨".encode())):
            roster = [expected_row(line) for line in sample.decode().splitlines()]
            victim = [r for r in roster if r[0] == target]
            self.assertEqual(len(victim), 1)
            with self.subTest(name=victim[0][1]):
                msg = f"学号 {target} 的记录已删除"
                text = self.menu("N-08", msg, "共 9 条记录", sample=sample)
                before, after = text.split(msg)
                self.assertEqual(rows(before), victim)
                self.assertEqual(rows(after), [r for r in roster if r[0] != target])

    def test_N_09(self):
        updated = expected_row("20230102 王芳 计科2301 90 81 90")
        self.assertEqual(rows(self.menu("N-09", "修改完成")), [ROSTER[1], updated])

    def test_N_10(self):
        ordered = sorted(ROSTER, key=lambda r: float(r[6]), reverse=True)
        self.assertEqual(rows(self.menu("N-10")), ordered)

    def test_N_11(self):
        text = self.menu("N-11", "74.13", "92.33", "44.67", "80.0%", "60.0%",
                         "高等数学 : 2 人", "大学英语 : 2 人", "程序设计 : 3 人")
        self.assertEqual(re.findall(r"\|#* (\d+)人", text), ["2", "2", "0", "5", "1"])

    def test_N_12(self):
        text = self.menu("N-12", "共 4 人触发预警")
        warnings = re.findall(r"(\d{8}) \S+\s+挂科 (\d) 门  ->  【(红|黄)色预警】", text)
        self.assertEqual(warnings, [("20230103", "2", "红"), ("20230105", "1", "黄"),
                                    ("20230107", "3", "红"), ("20230110", "1", "黄")])

    def test_N_13(self):
        ranked = sorted(ROSTER, key=lambda r: -float(r[-1]))
        entries = re.findall(r"^\s*(\d+) (\d{8})\s+(\S+)\s+(\d+\.\d+)$", self.menu("N-13"), re.M)
        self.assertEqual(entries, [(str(i), r[0], r[1], r[-1]) for i, r in enumerate(ranked, 1)])

    def test_N_14(self):
        text = self.menu("N-14", "确认覆盖吗", "已保存 11 条记录", "已加载 11 条记录")
        self.assertEqual(self.saved["out.txt"].splitlines(), LINES + [ADDED])
        self.assertEqual(rows(text), ROSTER + [expected_row(ADDED)])

    def test_B_01(self):
        self.assertEqual(rows(self.menu("B-01", "20230101 的记录已删除")), ROSTER[1:])

    def test_B_02(self):
        self.assertEqual(rows(self.menu("B-02", "20230110 的记录已删除")), ROSTER[:-1])

    def test_B_03(self):
        text = self.menu("B-03", "20230101 的记录已删除", "当前没有任何学生记录")
        self.assertEqual(rows(text), [])

    def test_B_04(self):
        self.menu("B-04", "当前没有任何学生记录，请先加载数据文件")

    def test_B_05(self):
        self.assertNotIn("请选择排序字段", self.menu("B-05", "[提示] 请先加载数据文件"))

    def test_B_06(self):
        text = self.menu("B-06", "无法统计", "无法绘制直方图")
        self.assertNotRegex(text.lower(), r"nan|inf")

    def test_B_07(self):
        text = self.menu("B-07", "挂科 3 门", "红色预警")
        self.assertEqual(rows(text), [expected_row("20239001 零分 计科2301 0 0 0")])

    def test_B_08(self):
        self.assertEqual(rows(self.menu("B-08")), [expected_row("20239002 满分 计科2301 100 100 100")])

    def test_B_09(self):
        self.assertEqual(rows(self.menu("B-09", "排序完成")), ROSTER[:1])

    def test_B_10(self):
        expected = [expected_row(f"{20231000+i} 测试{i:02d} 计科2301 {60+i} 85 90")
                    for i in range(1, 31)]
        self.assertEqual(rows(self.menu("B-10", "共 30 条记录")), expected)

    def test_E_01(self):
        self.assertEqual(rows(self.menu("E-01", "无法打开文件", "原有数据保持不变")), ROSTER)

    def test_E_02(self):
        text = self.menu("E-02", "已保留当前数据", "当前没有任何学生记录")
        self.assertEqual(text.count("已加载 0 条记录"), 2)
        kept, empty = text.split("当前共 0 名学生")
        self.assertEqual(rows(kept), ROSTER)
        self.assertEqual(rows(empty), [])

    def test_E_03(self):
        self.assertEqual(rows(self.menu("E-03", "第 2 行字段数量或格式不正确，已跳过")), ROSTER[:2])

    def check_retry(self, label, student_id):
        text = self.menu(label, "成绩须为 0~100 范围内的数字，请重新输入")
        self.assertEqual(text.count("请输入高等数学成绩"), 2)
        self.assertEqual(rows(text), [expected_row(f"{student_id} 测试 计科2301 80 85 90")])

    def test_E_04(self):
        self.check_retry("E-04", "20239003")

    def test_E_05(self):
        self.check_retry("E-05", "20239004")

    def test_E_06(self):
        self.assertEqual(rows(self.menu("E-06", "学号 20230101 已存在，不能重复添加")), ROSTER)

    def test_E_07(self):
        self.assertEqual(rows(self.menu("E-07", "学号为 abc 的学生不存在")), ROSTER)

    def test_E_08(self):
        self.assertEqual(rows(self.menu("E-08", "学号为 99999999 的学生不存在")), ROSTER)

    def test_E_09(self):
        self.assertEqual(rows(self.menu("E-09", "学号 99999999 的学生不存在")), ROSTER)

    def test_E_10(self):
        text = self.menu("E-10", "当前没有任何学生记录")
        self.assertEqual(text.count("输入无效，请重新选择"), 2)

    def test_E_11(self):
        self.menu("E-11", "没有 99 这个选项，请重新选择", "当前没有任何学生记录")

    def test_E_12(self):
        text = self.menu("E-12", "无法创建临时文件", "已保存 10 条记录")
        self.assertEqual(rows(text), ROSTER)
        self.assertEqual(self.saved["retry.txt"].splitlines(), LINES)


if __name__ == "__main__":
    if len(sys.argv) > 1 and not sys.argv[1].startswith("-"):
        EXE = Path(sys.argv.pop(1)).resolve()
    unittest.main()
