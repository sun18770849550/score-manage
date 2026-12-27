# 学生成绩管理系统

面向班级成绩管理的 C99 控制台程序。数据由用户选择的文本文件加载，核心数据结构为动态分配结点的单链表。程序提供学生查询、增加、删除、修改、排序、统计、学业预警、学分积排名和文件保存。

## 课程设计材料

[报告、答辩演示与逐页讲稿](https://github.com/sun18770849550/score-manage/tree/main/docs/deliverables) 对应 [3a7ea22 的程序源码](https://github.com/sun18770849550/score-manage/tree/3a7ea2207eb1714753d5eac7c978db5773539766/src)。报告第 5 章列出 36 条用例的操作和结果，第 6 章记录问题复现与修复。答辩第 12 页演示一次成绩修改，第 13、14 页说明测试结果及两处差异。

## 运行环境

- Windows 10/11，可选 Visual Studio 或 Code::Blocks 与 MinGW GCC
- C99，文件操作使用 Windows 或 POSIX 接口，无第三方依赖
- 建议在项目根目录运行，以便相对路径 `data/class2301.txt` 可用

### Visual Studio

安装“使用 C++ 的桌面开发”及 Windows SDK。打开 `学生成绩管理系统.sln`，选择 `Release` 和 `x64`，按 Ctrl+F5 构建并运行。项目使用当前 Visual Studio 的默认工具集，按 C11 和 UTF-8 编译。输出文件为 `bin/VisualStudio/x64/Release/StudentScoreManager.exe`。调试时程序使用工程根目录作为工作目录。若单独复制程序，请同时复制 `data` 文件夹。

### Code::Blocks 与 GCC

仓库根目录提供 `score-manage.cbp`，可用 Code::Blocks 打开并构建。也可在项目根目录运行：

```bat
"C:\Program Files\CodeBlocks\MinGW\bin\gcc.exe" -Wall -Wextra -Wpedantic -std=c99 -O2 -o score.exe src\main.c src\list.c src\file.c src\stat.c
score.exe
```

Linux/macOS 若安装 GCC，可执行 `make` 后运行 `./score`。

## 第一次运行

1. 启动程序，选择菜单 `1`。
2. 直接回车加载默认的计科 2301 班，或输入数据文件路径，例如 `data/class2301.txt`。每次加载一个班级文件。
3. 选择菜单 `2` 浏览记录，或使用其他功能。
4. 选择菜单 `11` 并输入保存路径。路径留空时使用 `data/out.txt`。路径可包含中文和空格。

保存空名单、覆盖已有文件，或用空文件替换当前非空名单时，程序会要求确认。有未保存的修改时，换表和退出也会询问。输入 `y` 或 `Y` 确认，直接回车取消。保存空名单并覆盖旧文件需要分别确认两次。

程序先在目标目录创建同名加 `.tmp` 后缀的临时文件，写完并成功关闭后再替换目标。如果临时文件已存在，程序会保留它并提示保存失败，此时可以另选路径重试。请在退出前主动保存，程序不会在输入中断时自动保存，也不支持多人同时编辑同一文件。

数据文件为 UTF-8 文本，每行字段依次为学号、姓名、班级、高数、英语、程序设计，字段以空白字符分隔。成绩范围为 0 至 100，可输入小数。总分、平均分和学分积由成绩计算，不写入文件。

## 目录结构

```text
src/       C 源码和共享结构定义
data/      三个班级的样例数据
docs/      设计、测试、开发过程和分工材料
tests/     菜单回归测试和链表结点测试
score-manage.cbp             Code::Blocks 工程
学生成绩管理系统.sln          Visual Studio 解决方案
StudentScoreManager.vcxproj  Visual Studio 项目
```

## 操作示例

以 `data/class2301.txt` 的 10 条演示记录为例。每次输入都按回车确认。

| 操作 | 核对结果 |
|---|---|
| 输入 `1`，路径留空，再按 `8` 查看统计 | 班均分 74.13，均分及格率 80%，全科及格率 60% |
| `3 → 4` 查看不及格名单 | 共 4 人，多科不及格的学生也只显示一次 |
| `3 → 5 → 2` 按英语查询 | 陈杰和赵磊，共 2 人 |
| `6` 后依次输入 `20230105`、`陈杰`、`计科2301`、`67`、`60`、`72` | 英语从 59 分改为 60 分 |
| `8` 查看统计，`9` 查看预警 | 班均分 74.17，均分及格率仍为 80%，全科及格率 70%，预警 3 人 |
| `11` 另存至 `data/out.txt`，再用 `1` 重新加载该文件 | `3 → 1 → 20230105` 查询显示英语 60 分、总分 199.0、均分 66.3、学分积 1.65 |

## 测试

[36 条用例实测表](docs/测试用例表.md) 记录了 14 条正常、10 条边界和 12 条异常用例。2026-12-27 修复后使用 GCC 和 MSVC 分别复测，两个版本均通过全部 36 条。表中第五节保留了 M3 首测的两处差异和复测过程。

编译后在项目根目录使用 Python 3.8 或更高版本。第一条命令自动检查全部 36 条，第二条重放 N-06 并打印输入和输出，省略编号可重放全部用例。脚本使用样例的临时副本，E-12 用不存在的子目录模拟路径不可用。

~~~bat
py tests/test_cases.py ./score.exe -v
py tests/replay_cases.py ./score.exe N-06
~~~

以下专项测试使用临时目录和虚构数据，独立计数。

~~~bat
py tests/test_statistics.py ./score.exe -v
py tests/test_bugfixes.py ./score.exe -v
py tests/test_sort.py ./score.exe -v
py tests/test_save.py ./score.exe -v
~~~

若使用 Visual Studio 的 Release 构建，将上述命令中的 `./score.exe` 改为 `./bin/VisualStudio/x64/Release/StudentScoreManager.exe`。Code::Blocks 的 Release 路径为 `./bin/Release/score.exe`。

在 Linux/macOS 上将 py 换为 python3，将 ./score.exe 换为 ./score。排序测试用 800 条记录覆盖 7 个字段的升序和降序，逐行核对保存结果。

以下命令另行检查排序前后学号与结点地址的对应关系。编译时用 SCORE_MANAGEMENT_TEST 排除菜单程序的 main 函数。

~~~sh
gcc -std=c99 -DSCORE_MANAGEMENT_TEST -o test_nodes.exe src/main.c src/list.c src/file.c src/stat.c tests/test_sort_nodes.c
./test_nodes.exe
~~~

## 功能与约束说明

- 学号按字符串处理，保留前导零。
- 添加、修改时校验姓名、班级非空及成绩范围。
- 加载时跳过格式错误、重复学号或越界成绩的记录。文件无法打开时保留当前链表数据。
- 菜单 `3 → 4` 直接列出至少一门课低于 60 分的学生。每人只显示一次，按原名单顺序排列。按单科查询请用 `3 → 5`，再选择 1 高数、2 英语或 3 程序设计。
- 菜单 7 用稳定归并排序调整单链表。所选字段相等时保持当前相对次序，保存时按调整后的顺序写入。排序的最坏时间复杂度为 O(n log n)，递归栈空间为 O(log n)。
- 姓名排序采用 C 字符串 `strcmp` 的字节序，中文结果不等同于拼音排序。
- 菜单 8 同时显示均分及格率和全科及格率。均分达到 60 分的学生仍可能有单科不及格，菜单 9 会列出这些学生。
- 菜单 10 按显示到两位小数的学分积排名。并列时按学号排列，前两名并列后下一名为第 3 名。查看排名不改变名单的保存顺序。
- 学分积由高数 4、英语 3、程序设计 4 学分加权计算。

## AI 使用说明

我们借助 Codex 编写和修改部分链表、文件读写、排序和输入校验代码，运行测试并整理文档。具体范围见报告附件 2。[开发日志](docs/开发日志.md) 记录了问题复现、修复和验证过程。

## 小组信息

第 12 组按实际工作量估算贡献。孙铨（组长，约 80%）牵头设计、开发与集成、测试、文档和仓库管理。程子阳（组员，约 20%）协助完成部分项目工作。详见[小组分工与提交记录](docs/分工贡献表.md)。
