# 学生成绩管理系统

面向班级成绩管理的 C99 控制台程序。数据由用户选择的文本文件加载，核心数据结构为动态分配的手写单链表。程序提供学生查询、增加、删除、修改、排序、统计、学业预警、学分积排名和文件保存。

## 运行环境

- Windows 10/11，Code::Blocks 及其 MinGW GCC
- C99 标准库，无第三方依赖
- 建议在项目根目录运行，以便相对路径 `data/class2301.txt` 可用

仓库根目录提供 `score-manage.cbp`，可用 Code::Blocks 打开并构建。也可在项目根目录运行：

```bat
"C:\Program Files\CodeBlocks\MinGW\bin\gcc.exe" -Wall -Wextra -Wpedantic -std=c99 -O2 -o score.exe src\main.c src\list.c src\file.c src\stat.c
score.exe
```

Linux/macOS 若安装 GCC，可执行 `make` 后运行 `./score`。

## 第一次运行

1. 启动程序，选择菜单 `1`。
2. 输入数据文件路径，例如 `data/class2301.txt`。每次加载一个班级文件。
3. 选择菜单 `2` 浏览记录，或使用其他功能。
4. 选择菜单 `11` 并输入保存路径。直接回车时写入 `data/out.txt`。

数据文件为 UTF-8 文本，每行字段依次为学号、姓名、班级、高数、英语、程序设计，字段以空白字符分隔。成绩范围为 0 至 100，可输入小数。总分、平均分和学分积由成绩计算，不写入文件。

## 目录结构

```text
src/       C 源码和共享结构定义
data/      三个班级的样例数据
docs/      设计、测试、开发过程和分工材料
tests/     菜单回归测试和链表结点测试
score-manage.cbp  Code::Blocks 工程
```

## 测试

按上面的命令编译程序后，在项目根目录用 Python 3.8 或更高版本运行以下测试。脚本在临时目录中使用虚构名单，不改动样例文件。

~~~bat
py tests/test_statistics.py ./score.exe -v
py tests/test_bugfixes.py ./score.exe -v
py tests/test_sort.py ./score.exe -v
~~~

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
- 菜单 7 用稳定归并排序调整单链表。所选字段相等时保持当前相对次序，保存时按调整后的顺序写入。排序的最坏时间复杂度为 O(n log n)，递归栈空间为 O(log n)。
- 姓名排序采用 C 字符串 `strcmp` 的字节序，中文结果不等同于拼音排序。
- 菜单 8 同时显示均分及格率和全科及格率。均分达到 60 分的学生仍可能有单科不及格，菜单 9 会列出这些学生。
- 菜单 10 按显示到两位小数的学分积排名。并列时按学号排列，前两名并列后下一名为第 3 名。查看排名不改变名单的保存顺序。
- 学分积由高数 4、英语 3、程序设计 4 学分加权计算。

## AI 使用说明

本项目当前版本由 Codex AI 协助编写和修改代码，包括单链表操作、排序、交互输入、文件读写及测试。学生需要自行阅读、理解、验证项目代码，并在最终报告的 AI 使用说明中准确列出工具用途与修改情况。开发日志和测试结果只记录实际发生的工作。

## 小组信息

成员学号、班级、GitHub 用户名、工作分工及贡献比例尚待小组确认，填写前不要把空白模板当作最终提交版本。
