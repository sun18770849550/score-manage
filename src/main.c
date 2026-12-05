#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "student.h"

/* ================== 全局常量定义 ================== */
const char  *COURSE_NAME[COURSE_NUM]   = { "高等数学", "大学英语", "程序设计" };
const float  COURSE_CREDIT[COURSE_NUM] = { 4.0f, 3.0f, 4.0f };   /* 学分 */

/* ================== 输入辅助函数 ================== */
/* 统一用 fgets 读一行，避免 scanf 留下换行符导致后续输入被跳过 */
static void readLine(const char *prompt, char *buf, int size)
{
    printf("%s", prompt);
    if (fgets(buf, size, stdin) == NULL) {
        buf[0] = '\0';
        return;
    }
    size_t len = strlen(buf);
    while (len > 0 && (buf[len - 1] == '\n' || buf[len - 1] == '\r')) {
        buf[--len] = '\0';
    }
}

/* 读一个整数，读不到返回 0 */
static int readInt(const char *prompt)
{
    char buf[32];
    readLine(prompt, buf, sizeof(buf));
    return atoi(buf);
}

/* ================== 菜单显示 ================== */
static void printMainMenu(void)
{
    printf("\n");
    printf("==============================================\n");
    printf("            学生成绩管理系统  v1.0\n");
    printf("==============================================\n");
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
    readLine("  请输入要加载的文件路径（直接回车 = data/class2301.txt）：", path, sizeof(path));

    if (path[0] == '\0') {
        strcpy(path, "data/class2301.txt");
    }

    /* 加载新文件前，先释放旧链表，避免内存泄漏 */
    if (*phead != NULL) {
        freeList(*phead);
        *phead = NULL;
        printf("  已释放原有数据\n");
    }

    int count = 0;
    *phead = loadFromFile(path, &count);
    if (count > 0) {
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
    printf("   4. 列出某门课不及格的学生\n");
    printf("   0. 返回主菜单\n");

    int sel = readInt("  请选择：");
    char key[NAME_LEN];

    switch (sel) {
    case 1: {
        readLine("  请输入学号：", key, sizeof(key));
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
        readLine("  请输入姓名关键字：", key, sizeof(key));
        int found = 0;
        Student *p = head;
        while (p != NULL) {
            if (strstr(p->name, key) != NULL) {
                if (found == 0) printTableHeader();
                printOne(p);
                found++;
            }
            p = p->next;
        }
        if (found == 0) printf("\n  [未找到] 姓名包含“%s”的学生不存在\n\n", key);
        else            printf("\n  共找到 %d 条记录\n\n", found);
        break;
    }
    case 3: {
        float lo = (float)readInt("  请输入平均分下限：");
        float hi = (float)readInt("  请输入平均分上限：");
        int found = 0;
        Student *p = head;
        for (; p != NULL; p = p->next) {
            if (p->average >= lo && p->average <= hi) {
                if (found == 0) printTableHeader();
                printOne(p);
                found++;
            }
        }
        if (found == 0) printf("\n  [未找到] 平均分在 %.0f~%.0f 之间的学生不存在\n\n", lo, hi);
        else            printf("\n  共找到 %d 条记录\n\n", found);
        break;
    }
    case 4: {
        int idx = readInt("  请选择课程（1-高等数学 2-大学英语 3-程序设计）：") - 1;
        if (idx < 0 || idx >= COURSE_NUM) {
            printf("\n  [输入错误] 课程编号只能是 1~3\n\n");
            break;
        }
        int found = 0;
        Student *p = head;
        for (; p != NULL; p = p->next) {
            if (p->score[idx] < 60.0f) {
                if (found == 0) printTableHeader();
                printOne(p);
                found++;
            }
        }
        if (found == 0) printf("\n  [未找到] %s 没有不及格的学生\n\n", COURSE_NAME[idx]);
        else            printf("\n  %s 共有 %d 人不及格\n\n", COURSE_NAME[idx], found);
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

    readLine("\n  请输入学号：", id, sizeof(id));
    if (id[0] == '\0') {
        printf("  [失败] 学号不能为空\n\n");
        return;
    }
    if (findById(*phead, id) != NULL) {
        printf("  [失败] 学号 %s 已存在，不能重复添加\n\n", id);
        return;
    }

    readLine("  请输入姓名：", name, sizeof(name));
    readLine("  请输入班级：", cls, sizeof(cls));

    for (i = 0; i < COURSE_NUM; i++) {
        char prompt[64];
        snprintf(prompt, sizeof(prompt), "  请输入%s成绩(0~100)：", COURSE_NAME[i]);
        sc[i] = (float)readInt(prompt);
        if (sc[i] < 0.0f || sc[i] > 100.0f) {
            printf("  [失败] 成绩必须在 0~100 之间，本次添加已取消\n\n");
            return;
        }
    }

    Student *node = createNode(id, name, cls, sc);
    if (node == NULL) {
        printf("  [失败] 内存不足\n\n");
        return;
    }
    *phead = appendNode(*phead, node);
    printf("  [成功] 已添加学生 %s %s\n\n", id, name);
}

/* 5. 删除 */
static void doDelete(Student **phead)
{
    char id[ID_LEN];
    readLine("\n  请输入要删除的学号：", id, sizeof(id));

    if (deleteById(phead, id)) {
        printf("  [成功] 学号 %s 的记录已删除\n\n", id);
    } else {
        printf("  [未找到] 学号 %s 的学生不存在\n\n", id);
    }
}

/* 6. 修改 */
static void doUpdate(Student *head)
{
    char id[ID_LEN];
    readLine("\n  请输入要修改的学号：", id, sizeof(id));

    if (updateById(head, id)) {
        printf("  [成功] 修改完成\n\n");
    } else {
        printf("  [未找到] 学号 %s 的学生不存在\n\n", id);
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

    int field = readInt("  请选择排序字段：");
    if (field < 0 || field > 6) {
        printf("\n  [输入错误] 字段只能是 0~6\n\n");
        return;
    }

    int desc = readInt("  排序方式（1-降序 0-升序）：");
    sortList(phead, field, desc);
    printAll(*phead);
}

/* 11. 保存 */
static void doSave(Student *head)
{
    char path[PATH_LEN];

    if (head == NULL) {
        printf("\n  [提示] 没有数据可保存\n\n");
        return;
    }

    readLine("\n  请输入保存路径（直接回车 = data/out.txt）：", path, sizeof(path));
    if (path[0] == '\0') {
        strcpy(path, "data/out.txt");
    }
    saveToFile(path, head);
    printf("\n");
}

/* ================== 主函数 ================== */
int main(void)
{
    Student *head = NULL;
    int choice;

    printf("\n  欢迎使用学生成绩管理系统。\n");
    printf("  提示：首次使用请先选择菜单 1 加载数据文件。\n");

    while (1) {
        printMainMenu();
        choice = readInt("  请选择操作：");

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
            freeList(head);
            printf("\n  数据已释放，感谢使用，再见！\n\n");
            return 0;
        default:
            printf("\n  [输入错误] 没有 %d 这个选项，请重新选择\n\n", choice);
            break;
        }
    }
}
