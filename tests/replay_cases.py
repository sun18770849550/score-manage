"""从测试用例表重放菜单输入，打印原始输出，供逐项核对。不会改写仓库样例。"""
import argparse
from pathlib import Path
import subprocess
import tempfile


SAMPLE = Path(__file__).resolve().parents[1] / "data/class2301.txt"
LOAD = "1|data/class2301.txt|"
ADD = "4|20230199|测试生|计科2301|80|85|90|"
ADD_30 = "".join(f"4|{20231000+i}|测试{i:02d}|计科2301|{60+i}|85|90|"
                 for i in range(1, 31))

# 竖线代表一次回车。N-06 的 4 应直接列出全班挂科名单，0 用于退出主菜单。
CASES = {
    "N-01": LOAD + "0",
    "N-02": LOAD + "2|0",
    "N-03": LOAD + "3|1|20230101|0",
    "N-04": LOAD + "3|2|张|0",
    "N-05": LOAD + "3|3|60|70|0",
    "N-06": LOAD + "3|4|0",
    "N-07": LOAD + ADD + "2|0|y",
    "N-08": LOAD + "3|1|20230105|5|20230105|2|0|y",
    "N-09": LOAD + "3|1|20230102|6|20230102|王芳|计科2301|90|81|90|3|1|20230102|0|y",
    "N-10": LOAD + "7|2|1|0|y",
    "N-11": LOAD + "8|0",
    "N-12": LOAD + "9|0",
    "N-13": LOAD + "10|0",
    "N-14": LOAD + ADD + "11|data/out.txt|y|1|data/out.txt|2|0",
    "B-01": LOAD + "5|20230101|2|0|y",
    "B-02": LOAD + "5|20230110|2|0|y",
    "B-03": "1|one.txt|5|20230101|2|0|y",
    "B-04": "2|0",
    "B-05": "7|0",
    "B-06": "8|0",
    "B-07": "4|20239001|零分|计科2301|0|0|0|2|9|0|y",
    "B-08": "4|20239002|满分|计科2301|100|100|100|2|0|y",
    "B-09": "1|one.txt|7|2|1|0",
    "B-10": ADD_30 + "2|0|y",
    "E-01": LOAD + "1|data/不存在的文件.txt|2|0",
    "E-02": LOAD + "1|empty.txt|n|2|1|empty.txt|y|2|0",
    "E-03": "1|mixed.txt|2|0",
    "E-04": "4|20239003|测试|计科2301|150|80|85|90|2|0|y",
    "E-05": "4|20239004|测试|计科2301|-10|80|85|90|2|0|y",
    "E-06": LOAD + "4|20230101|2|0",
    "E-07": LOAD + "3|1|abc|2|0",
    "E-08": LOAD + "3|1|99999999|2|0",
    "E-09": LOAD + "5|99999999|2|0",
    "E-10": "x|abc|2|0",
    "E-11": "99|2|0",
    # 重放时使用临时目录下的缺失路径，避免访问其他电脑上真实存在的 Z 盘。
    "E-12": LOAD + "11|missing/test.txt|2|11|data/retry.txt|0",
}


def run_case(exe, label, keys, sample):
    """重放与自动检查共用同一组输入和临时文件。"""
    with tempfile.TemporaryDirectory() as folder:
        root = Path(folder)
        data = root / "data"
        data.mkdir()
        (data / "class2301.txt").write_bytes(sample)
        if label in ("B-03", "B-09"):
            (root / "one.txt").write_bytes(sample.splitlines()[0] + b"\n")
        if label == "E-02":
            (root / "empty.txt").write_bytes(b"")
        if label == "E-03":
            rows = sample.splitlines()
            bad_row = "999 错行 班级".encode("utf-8")
            (root / "mixed.txt").write_bytes(b"\n".join([rows[0], bad_row, rows[1], b""]))
        if label == "N-14":
            (data / "out.txt").write_bytes(b"old\n")
        result = subprocess.run(
            [str(exe)], input=keys.replace("|", "\n") + "\n", cwd=root,
            encoding="utf-8", capture_output=True, timeout=10, check=True,
        )
        files = {p.name: p.read_text(encoding="utf-8")
                 for p in (data / "out.txt", data / "retry.txt") if p.is_file()}
        return result, files


def replay(exe, label, keys, sample):
    print(f"\n=== {label} ===\n输入（竖线表示回车）\n{keys}")
    result, files = run_case(exe, label, keys, sample)
    print(result.stdout, end="")
    if result.stderr:
        print(result.stderr)
    for name, content in files.items():
        print(f"\n磁盘内容 {name}\n{content}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("exe", type=Path, help="已编译的成绩管理程序")
    parser.add_argument("case", nargs="?", choices=list(CASES), help="省略时运行全部 36 条")
    args = parser.parse_args()
    exe = args.exe.resolve(strict=True)
    sample = SAMPLE.read_bytes()
    for label, keys in CASES.items():
        if args.case and label != args.case:
            continue
        replay(exe, label, keys, sample)
        if label == "N-06":
            replay(exe, "N-06 补测逐科查询及预警", LOAD + "3|5|1|3|5|2|3|5|3|9|0", sample)
        if label == "N-08":
            other = sample.replace("20230105 陈杰".encode(), "20230105 陈晨".encode(), 1)
            if other != sample:
                replay(exe, "N-08 补测陈晨", keys, other)


if __name__ == "__main__":
    main()
