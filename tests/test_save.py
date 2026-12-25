"""保存保护测试。仅在临时目录读写虚构名单。"""
import os
import stat
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path


EXE = Path("score.exe").resolve()
ROWS = "002 B T 80 90 70\n001 A T 90 90 90\n"
ONE = "001 A T 90 90 90\n"


class SaveTests(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.folder = Path(tmp.name)
        (self.folder / "roster").write_bytes(ROWS.encode())
        self.target = self.folder / "old.txt"
        self.target.write_bytes(ONE.encode())
        self.temp = self.folder / "old.txt.tmp"

    def run_menu(self, commands):
        result = subprocess.run(
            [str(EXE)], input=commands + "\n", cwd=self.folder,
            capture_output=True, encoding="utf-8", check=True, timeout=10,
        )
        return result.stdout

    def test_default_cancel_preserves_file(self):
        text = self.run_menu("1\nroster\n11\nold.txt\n\n0")
        self.assertIn("[取消]", text)
        self.assertEqual(self.target.read_bytes(), ONE.encode())
        self.assertFalse(self.temp.exists())

    def test_confirm_replace(self):
        text = self.run_menu("1\nroster\n11\nold.txt\nY\n0")
        self.assertIn("目标已存在", text)
        self.assertIn("已保存 2 条", text)
        self.assertEqual(self.target.read_text(encoding="utf-8"), ROWS)
        self.assertFalse(self.temp.exists())

    def test_temp_collision_and_retry(self):
        self.temp.write_bytes(b"occupied")
        text = self.run_menu("1\nroster\n5\n001\n11\nold.txt\ny\n0\nn\n11\nretry.txt\n0")
        self.assertIn("无法创建临时文件", text)
        self.assertEqual(text.count("放弃并退出"), 1)
        self.assertEqual(self.target.read_bytes(), ONE.encode())
        self.assertEqual(self.temp.read_bytes(), b"occupied")
        self.assertEqual((self.folder / "retry.txt").read_text(encoding="utf-8"),
                         ROWS.splitlines()[0] + "\n")

    @unittest.skipUnless(os.name == "nt", "Windows 只读文件属性")
    def test_read_only_target(self):
        self.target.chmod(stat.S_IREAD)
        try:
            text = self.run_menu("1\nroster\n11\nold.txt\ny\n0")
            self.assertIn("写入或替换失败", text)
            self.assertEqual(self.target.read_bytes(), ONE.encode())
            self.assertFalse(self.temp.exists())
        finally:
            self.target.chmod(stat.S_IWRITE)

    def test_empty_list_requires_confirmation(self):
        text = self.run_menu("1\nold.txt\n5\n001\n11\nn\n11\ny\nold.txt\ny\n0")
        self.assertEqual(text.count("名单为空"), 2)
        self.assertIn("已保存 0 条记录", text)
        self.assertEqual(self.target.read_bytes(), b"")

    def test_chinese_path_roundtrip(self):
        text = self.run_menu("1\nroster\n11\n新 成绩.txt\n1\n新 成绩.txt\n0")
        self.assertEqual(text.count("已加载 2 条记录"), 2)
        self.assertEqual((self.folder / "新 成绩.txt").read_text(encoding="utf-8"), ROWS)

    def test_cancel_reload_and_exit(self):
        text = self.run_menu("1\nroster\n6\n002\nB\nT\n75.5\n90\n70\n1\nold.txt\nn\n0\n\n11\nout.txt\n0")
        self.assertEqual(text.count("[取消]"), 2)
        self.assertEqual(text.count("放弃并退出"), 1)
        self.assertEqual((self.folder / "out.txt").read_text(encoding="utf-8"),
                         ROWS.replace("80", "75.5"))

    def test_keep_list_when_loading_empty_file(self):
        (self.folder / "empty").write_bytes(b"")
        text = self.run_menu("1\nroster\n1\nempty\nn\n11\nout.txt\n0")
        self.assertIn("[取消]", text)
        self.assertEqual((self.folder / "out.txt").read_text(encoding="utf-8"), ROWS)

    def test_only_changed_sort_order_needs_saving(self):
        for direction, changed in [(0, True), (1, False)]:
            with self.subTest(direction=direction):
                text = self.run_menu(f"1\nroster\n7\n0\n{direction}\n0\ny")
                self.assertEqual("放弃并退出" in text, changed)

    def test_input_ends_with_unsaved_addition(self):
        text = self.run_menu("4\n009\nTest\nT\n60\n60\n60")
        self.assertIn("未保存的更改未写入磁盘", text)
        self.assertFalse((self.folder / "out.txt").exists())


if __name__ == "__main__":
    if len(sys.argv) > 1 and not sys.argv[1].startswith("-"):
        EXE = Path(sys.argv.pop(1)).resolve()
    unittest.main()
