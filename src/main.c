#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <limits.h>
#ifdef _WIN32
#include <windows.h>
#endif
#include "student.h"

/* ================== 全局常量定义 ================== */
const char  *COURSE_NAME[COURSE_NUM]   = { "高等数学", "大学英语", "程序设计" };
const float  COURSE_CREDIT[COURSE_NUM] = { 4.0f, 3.0f, 4.0f };   /* 学分 */

/* ================== 输入辅助函数 ================== */
/* 统一用 fgets 读一行，避免 scanf 留下换行符导致后续输入被跳过 */
static int inputEnded = 0;
static int dirty = 0;  /* 当前名单有尚未写入文件的修改。 */

static int readLine(const char *prompt, char *buf, int size)
{
    size_t len;
    int ch;
    printf("%s", prompt);
    if (fgets(buf, size, stdin) == NULL) {
        buf[0] = '\0';
        inputEnded = 1;
        return 0;
    }
    len = strlen(buf);
    /* 输入超过缓冲区时，丢弃当前行剩余字符，防止它们干扰下一次输入。 */
    if (len > 0 && buf[len - 1] != '\n' && !feof(stdin)) {
        /* 恰好填满数组时，换行符还留在输入流中。 */
        ch = getchar();
        if (ch == '\r') ch = getchar();
        if (ch == '\n' || ch == EOF) return 1;
        while ((ch = getchar()) != '\n' && ch != EOF) { }
        buf[0] = '\0';
        printf("\n  [输入错误] 内容过长，请重新输入\n");
        return 0;
    }
    while (len > 0 && (buf[len - 1] == '\n' || buf[len - 1] == '\r')) {
        buf[--len] = '\0';
    }
    return 1;
}

static int readInt(const char *prompt, int *valid)
{
    char buf[32];
    char *end;
    long value;
    *valid = 0;
    if (!readLine(prompt, buf, sizeof(buf))) return 0;
    errno = 0;
    /* strtol 同时提供转换结果与结束位置，用于拒绝溢出和多余字符。 */
    value = strtol(buf, &end, 10);
    if (end == buf) return 0;
    while (*end == ' ' || *end == '\t') end++;
    if (buf[0] == '\0' || *end != '\0' || errno == ERANGE ||
        value < INT_MIN || value > INT_MAX) return 0;
    *valid = 1;
    return (int)value;
}

static int readScore(const char *prompt, float *value)
{
    char buf[64];
    char *end;
    float parsed;
    if (!readLine(prompt, buf, sizeof(buf))) return 0;
    errno = 0;
    parsed = strtof(buf, &end);
    if (end == buf) {
        printf("  [输入错误] 成绩须为 0~100 范围内的数字，请重新输入\n");
        return 0;
    }
    while (*end == ' ' || *end == '\t') end++;
    /* parsed != parsed 可识别 NaN，成绩必须是 0 到 100 的有效数字。 */
    if (buf[0] == '\0' || *end != '\0' || errno == ERANGE ||
        parsed != parsed || parsed < 0.0f || parsed > 100.0f) {
        printf("  [输入错误] 成绩须为 0~100 范围内的数字，请重新输入\n");
        return 0;
    }
    *value = parsed;
    return 1;
}

/* 确认操作默认取消，输错或直接回车均不会丢弃数据。 */
static int confirm(const char *prompt)
{
    char answer[16];
    if (readLine(prompt, answer, sizeof answer) &&
        (!strcmp(answer, "y") || !strcmp(answer, "Y"))) return 1;
    puts("  [取消] 已保留当前数据");
    return 0;
}

static int readRequiredToken(const char *prompt, char *buf, int size)
{
    while (!inputEnded) {
        int i, hasSpace = 0;
        if (!readLine(prompt, buf, size)) continue;
        if (buf[0] == '\0') {
            printf("  [输入错误] 内容不能为空，请重新输入\n");
            continue;
        }
        for (i = 0; buf[i] != '\0'; i++)
            if (buf[i] == ' ' || buf[i] == '\t') hasSpace = 1;
        if (hasSpace) {
            printf("  [输入错误] 此字段不能包含空格，请重新输入\n");
            continue;
        }
        return 1;
    }
    return 0;
}

/* ================== 菜单显示 ================== */
static void printMainMenu(void)
{
    printf("\n");
    printf("==============================================\n");
    printf("            学生成绩管理系统  v1.0\n");
    printf("==============================================\n");
    if (dirty) puts("   * 有未保存的更改，按 11 保存");
    printf("   1. 选择数据文件并加载\n");
    printf("   2. 浏览全部学生\n");
    printf("   3. 查询学生        (学号/姓名/分数段/不及格)\n");
    printf("   4. 添加学生\n");
    printf("   5. 删除学生\n");
    printf("   6. 修改学生信息\n");
    printf("   7. 排序            (总分/单科/学号/学分积)\n");
    printf("   8. 统计与成绩分布\n");
    printf("   9. 学业预警        【特色功能】\n");
    printf("  10. 学分积排名      【特色功能】\n");
    printf("  11. 保存到文件\n");
    printf("   0. 退出系统\n");
    printf("==============================================\n");
}

/* ================== 各功能模块 ================== */

/* 1. 选择数据文件并加载 */
static void doLoadFile(Student **phead)
{
    char path[PATH_LEN];

    printf("\n  可用的数据文件（位于 data 目录）：\n");
    printf("    data/class2301.txt   data/class2302.txt   data/class2303.txt\n");
    if (!readLine("  请输入要加载的文件路径（直接回车 = data/class2301.txt）：", path, sizeof(path))) return;

    if (path[0] == '\0') {
        strcpy(path, "data/class2301.txt");
    }

    {
        int count = 0, success = 0;
        /* 先加载到新链表，成功后才释放旧链表，失败时保留原数据。 */
        Student *loaded = loadFromFile(path, &count, &success);
        if (!success) return;
        if ((dirty || (!count && *phead)) &&
            !confirm("  替换当前名单将丢弃原有内容，继续吗？[y/N] ")) {
            freeList(loaded);
            return;
        }
        dirty = 0;
        freeList(*phead);
        *phead = loaded;
        printf("  [完成] 当前共 %d 名学生\n", count);
    }
}

/* 3. 查询 */
static void doQuery(Student *head)
{
    if (head == NULL) {
        printf("\n  [提示] 请先加载数据文件\n");
        return;
    }

    printf("\n  ---- 查询方式 ----\n");
    printf("   1. 按学号精确查询\n");
    printf("   2. 按姓名模糊查询\n");
    printf("   3. 按平均分区间查询\n");
    printf("   4. 列出至少一门课不及格的学生\n");
    printf("   5. 按课程查询不及格的学生\n");
    printf("   0. 返回主菜单\n");

    int valid;
    int sel = readInt("  请选择：", &valid);
    char key[NAME_LEN];

    if (!valid) { printf("\n  [输入错误] 请输入有效的菜单编号\n\n"); return; }
    switch (sel) {
    case 1: {
        if (!readLine("  请输入学号：", key, sizeof(key))) return;
        Student *p = findById(head, key);
        if (p != NULL) {
            printTableHeader();
            printOne(p);
            printf("\n");
        } else {
            printf("\n  [未找到] 学号为 %s 的学生不存在\n\n", key);
        }
        break;
    }
    case 2: {
        if (!readLine("  请输入姓名关键字：", key, sizeof(key))) return;
        if (key[strspn(key, " \t\r\n\v\f")] == '\0') {
            puts("  [输入错误] 姓名关键字不能为空");
            return;
        }
        int found = 0;
        Student *p = head;
        /* findByName 每次返回一个匹配节点，从下一个节点继续查找其余结果。 */
        while ((p = findByName(p, key)) != NULL) {
            if (found == 0) printTableHeader();
            printOne(p);
            found++;
            p = p->next;
        }
        if (found == 0) printf("\n  [未找到] 姓名包含“%s”的学生不存在\n\n", key);
        else            printf("\n  共找到 %d 条记录\n\n", found);
        break;
    }
    case 3: {
        float lo, hi;
        if (!readScore("  请输入平均分下限：", &lo) ||
            !readScore("  请输入平均分上限：", &hi)) return;
        if (lo > hi) { printf("\n  [输入错误] 下限不能大于上限\n\n"); return; }
        int found = 0;
        Student *p = head;
        for (; p != NULL; p = p->next) {
            if (p->average >= lo && p->average <= hi) {
                if (found == 0) printTableHeader();
                printOne(p);
                found++;
            }
        }
        if (found == 0) printf("\n  [未找到] 平均分在 %.2f~%.2f 之间的学生不存在\n\n", lo, hi);
        else            printf("\n  共找到 %d 条记录\n\n", found);
        break;
    }
    case 4:
    case 5: {
        /* 课程编号从 1 开始。0 仅在选项 4 中表示检查全部课程。 */
        int course = 0;
        if (sel == 5) {
            course = readInt("  请选择课程（1-高等数学 2-大学英语 3-程序设计）：", &valid);
            if (!valid) { printf("\n  [输入错误] 课程编号无效\n\n"); break; }
            if (course < 1 || course > COURSE_NUM) {
                printf("\n  [输入错误] 课程编号只能是 1~3\n\n");
                break;
            }
        }
        const char *scope = course ? COURSE_NAME[course - 1] : "全班";
        int found = 0;
        for (Student *p = head; p != NULL; p = p->next) {
            /* 每个结点只输出一次，即使同一名学生有多门不及格。 */
            int failed = course ? p->score[course - 1] < 60.0f : countFailedCourses(p) > 0;
            if (failed) {
                if (found == 0) printTableHeader();
                printOne(p);
                found++;
            }
        }
        if (found == 0) printf("\n  [未找到] %s 没有不及格的学生\n\n", scope);
        else            printf("\n  %s 共有 %d 人不及格\n\n", scope, found);
        break;
    }
    case 0:
        break;
    default:
        printf("\n  [输入错误] 没有 %d 这个选项\n\n", sel);
        break;
    }
}

/* 4. 添加 */
static void doAdd(Student **phead)
{
    char id[ID_LEN], name[NAME_LEN], cls[CLASS_LEN];
    float sc[COURSE_NUM];
    int i;

    if (!readRequiredToken("\n  请输入学号：", id, sizeof(id))) return;
    if (findById(*phead, id) != NULL) {
        printf("  [失败] 学号 %s 已存在，不能重复添加\n\n", id);
        return;
    }

    if (!readRequiredToken("  请输入姓名：", name, sizeof(name)) ||
        !readRequiredToken("  请输入班级：", cls, sizeof(cls))) return;

    for (i = 0; i < COURSE_NUM; i++) {
        char prompt[64];
        snprintf(prompt, sizeof(prompt), "  请输入%s成绩(0~100)：", COURSE_NAME[i]);
        while (!readScore(prompt, &sc[i])) {
            if (inputEnded) return;
        }
    }

    /* 输入和学号检查通过后再创建节点，追加时可能改变头指针。 */
    Student *node = createNode(id, name, cls, sc);
    if (node == NULL) {
        printf("  [失败] 内存不足\n\n");
        return;
    }
    *phead = appendNode(*phead, node);
    dirty = 1;
    printf("  [成功] 已添加学生 %s %s\n\n", id, name);
}

/* 5. 删除 */
static void doDelete(Student **phead)
{
    char id[ID_LEN];
    if (!readLine("\n  请输入要删除的学号：", id, sizeof(id))) return;

    /* 删除首节点时头指针会改变，所以传入头指针的地址。 */
    if (deleteById(phead, id)) {
        dirty = 1;
        printf("  [成功] 学号 %s 的记录已删除\n\n", id);
    } else {
        printf("  [未找到] 学号 %s 的学生不存在\n\n", id);
    }
}

/* 6. 修改 */
static void doUpdate(Student *head)
{
    char id[ID_LEN];
    char name[NAME_LEN], cls[CLASS_LEN];
    float score[COURSE_NUM];
    int i;
    if (!readLine("\n  请输入要修改的学号：", id, sizeof(id))) return;
    if (findById(head, id) == NULL) {
        printf("  [未找到] 学号 %s 的学生不存在\n\n", id);
        return;
    }
    if (!readRequiredToken("  请输入新姓名：", name, sizeof(name)) ||
        !readRequiredToken("  请输入新班级：", cls, sizeof(cls))) return;
    for (i = 0; i < COURSE_NUM; i++) {
        char prompt[64];
        snprintf(prompt, sizeof(prompt), "  请输入新的%s成绩(0~100)：", COURSE_NAME[i]);
        while (!readScore(prompt, &score[i])) if (inputEnded) return;
    }
    /* 输入在菜单层完成，链表函数负责更新节点和重新计算成绩。 */
    if (updateById(head, id, name, cls, score)) {
        dirty = 1;
        printf("  [成功] 修改完成\n\n");
    }
}

/* 7. 排序 */
static void doSort(Student **phead)
{
    if (*phead == NULL) {
        printf("\n  [提示] 请先加载数据文件\n");
        return;
    }

    printf("\n  ---- 排序字段 ----\n");
    printf("   0. 学号      1. 姓名      2. 总分\n");
    printf("   3. 高等数学  4. 大学英语  5. 程序设计  6. 学分积\n");

    int valid;
    int field = readInt("  请选择排序字段：", &valid);
    if (!valid) { printf("\n  [输入错误] 字段输入无效\n\n"); return; }
    if (field < 0 || field > 6) {
        printf("\n  [输入错误] 字段只能是 0~6\n\n");
        return;
    }

    int desc = readInt("  排序方式（1-降序 0-升序）：", &valid);
    if (!valid || (desc != 0 && desc != 1)) { printf("\n  [输入错误] 排序方式只能是 0 或 1\n\n"); return; }
    /* 排序会改变保存行序。若名单已经有序，不产生新的保存提示。 */
    if (!dirty && needsSort(*phead, field, desc)) dirty = 1;
    sortList(phead, field, desc);
    printAll(*phead);
}

/* 11. 保存 */
static void doSave(Student *head)
{
    char path[PATH_LEN];

    if (!head && !confirm("  名单为空，将保存为零字节文件，继续吗？[y/N] ")) return;
    if (!readLine("\n  请输入保存路径（直接回车 = data/out.txt）：", path, sizeof(path))) return;
    if (path[0] == '\0') {
        strcpy(path, "data/out.txt");
    }
    if (fileExists(path) && !confirm("  目标已存在，确认覆盖吗？[y/N] ")) return;
    if (saveToFile(path, head)) dirty = 0;
    printf("\n");
}

/* ================== 主函数 ================== */
#ifndef SCORE_MANAGEMENT_TEST
int main(void)
{
    /* head 指向首个学生节点，NULL 表示当前链表为空。 */
    Student *head = NULL;
    int choice;

#ifdef _WIN32
    /* 源文件为 UTF-8，设置控制台编码以正确显示和读取中文。 */
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif

    printf("\n  欢迎使用学生成绩管理系统。\n");
    printf("  提示：首次使用请先选择菜单 1 加载数据文件。\n");

    while (1) {
        printMainMenu();
        {
            int valid;
            choice = readInt("  请选择操作：", &valid);
            if (inputEnded) {
                if (dirty) puts("  [提示] 输入结束，未保存的更改未写入磁盘");
                freeList(head);
                printf("\n  输入结束，数据已释放。\n");
                return 0;
            }
            if (!valid) {
                printf("\n  [输入错误] 输入无效，请重新选择\n\n");
                continue;
            }
        }

        /* 根据菜单编号分派功能，退出或输入结束时释放整个链表。 */
        switch (choice) {
        case 1:  doLoadFile(&head);      break;
        case 2:  printAll(head);         break;
        case 3:  doQuery(head);          break;
        case 4:  doAdd(&head);           break;
        case 5:  doDelete(&head);        break;
        case 6:  doUpdate(head);         break;
        case 7:  doSort(&head);          break;
        case 8:  statClass(head);
                 printHistogram(head);   break;
        case 9:  printWarning(head);     break;
        case 10: printRankByGPA(head);   break;
        case 11: doSave(head);           break;
        case 0:
            if (dirty && !confirm("  仍有未保存的更改，放弃并退出吗？[y/N] ")) break;
            freeList(head);
            printf("\n  数据已释放，感谢使用，再见！\n\n");
            return 0;
        default:
            printf("\n  [输入错误] 没有 %d 这个选项，请重新选择\n\n", choice);
            break;
        }
    }
}
#endif
