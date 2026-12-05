#include <stdio.h>
#include <string.h>
#include "student.h"

/* =====================================================================
 * stat.c —— 派生数据计算、显示、统计、特色功能
 * ===================================================================== */

/* 百分制成绩换算为绩点（关键算法，报告中要写清楚这张对照表） */
float scoreToPoint(float score)
{
    if (score >= 90.0f) return 4.0f;
    if (score >= 85.0f) return 3.7f;
    if (score >= 82.0f) return 3.3f;
    if (score >= 78.0f) return 3.0f;
    if (score >= 75.0f) return 2.7f;
    if (score >= 72.0f) return 2.3f;
    if (score >= 68.0f) return 2.0f;
    if (score >= 64.0f) return 1.5f;
    if (score >= 60.0f) return 1.0f;
    return 0.0f;                 /* 不及格，绩点为 0 */
}

/* 刷新一个学生的派生字段：总分、平均分、学分积 */
void refreshDerived(Student *s)
{
    if (s == NULL) return;

    int i;
    float sum = 0.0f;
    float weighted = 0.0f;

    for (i = 0; i < COURSE_NUM; i++) {
        sum += s->score[i];
        weighted += scoreToPoint(s->score[i]) * COURSE_CREDIT[i];
    }
    s->total   = sum;
    s->average = sum / COURSE_NUM;
    s->gpa     = weighted / TOTAL_CREDIT;
}

/* 刷新整条链表 */
void refreshAll(Student *head)
{
    Student *p = head;
    while (p != NULL) {
        refreshDerived(p);
        p = p->next;
    }
}

/* ============ 中文对齐辅助 ============
 * UTF-8 里一个汉字占 3 个字节，但屏幕上占 2 个字符宽，
 * 直接用 %-10s 补空格会错位，所以这里按“显示宽度”补空格。 */
static int dispWidth(const char *s)
{
    int w = 0;
    const unsigned char *p = (const unsigned char *)s;
    while (*p) {
        if (*p < 0x80)       { w += 1; p += 1; }
        else if (*p < 0xE0)  { w += 2; p += 2; }
        else if (*p < 0xF0)  { w += 2; p += 3; }
        else                 { w += 2; p += 4; }
    }
    return w;
}

/* 右对齐打印：左侧补空格到 width 显示宽度 */
static void printPad(const char *s, int width)
{
    int i, w = dispWidth(s);
    for (i = 0; i < width - w; i++) putchar(' ');
    printf("%s", s);
}

/* 左对齐打印：右侧补空格到 width 显示宽度 */
static void printPadL(const char *s, int width)
{
    int i, w = dispWidth(s);
    printf("%s", s);
    for (i = 0; i < width - w; i++) putchar(' ');
}

/* 表头 */
void printTableHeader(void)
{
    const char *h[9] = { "学号", "姓名", "班级", "高数", "英语", "程序", "总分", "均分", "学分积" };
    const int   w[9] = { 11, 9, 11, 6, 6, 6, 7, 7, 7 };
    int i;
    printf("\n  ");
    for (i = 0; i < 9; i++) {
        if (i < 3) printPadL(h[i], w[i]);   /* 文字列左对齐 */
        else       printPad (h[i], w[i]);   /* 数字列右对齐 */
        putchar(' ');
    }
    printf("\n  -----------------------------------------------------------------------\n");
}

/* 打印一行 */
void printOne(const Student *s)
{
    if (s == NULL) return;
    char buf[32];
    printf("  ");
    printPadL(s->id, 11);             putchar(' ');
    printPadL(s->name, 9);            putchar(' ');
    printPadL(s->className, 11);      putchar(' ');
    snprintf(buf, sizeof(buf), "%.0f", s->score[0]); printPad(buf, 6); putchar(' ');
    snprintf(buf, sizeof(buf), "%.0f", s->score[1]); printPad(buf, 6); putchar(' ');
    snprintf(buf, sizeof(buf), "%.0f", s->score[2]); printPad(buf, 6); putchar(' ');
    snprintf(buf, sizeof(buf), "%.1f", s->total);    printPad(buf, 7); putchar(' ');
    snprintf(buf, sizeof(buf), "%.1f", s->average);  printPad(buf, 7); putchar(' ');
    snprintf(buf, sizeof(buf), "%.2f", s->gpa);      printPad(buf, 7);
    putchar('\n');
}

/* 打印全部；空链表要给出“未找到”类提示（评分点） */
void printAll(Student *head)
{
    if (head == NULL) {
        printf("\n  [提示] 当前没有任何学生记录，请先加载数据文件\n");
        return;
    }
    printTableHeader();
    Student *p = head;
    while (p != NULL) {
        printOne(p);
        p = p->next;
    }
    printf("  -----------------------------------------------------------------------\n");
    printf("  共 %d 条记录\n\n", countList(head));
}

/* 班级统计：平均分、最高、最低、及格率、各科不及格人数 */
void statClass(Student *head)
{
    if (head == NULL) {
        printf("\n  [提示] 当前没有数据，无法统计\n");
        return;
    }

    int n = 0;
    int passCnt = 0;
    int failEach[COURSE_NUM] = { 0, 0, 0 };
    float sumAvg = 0.0f;
    Student *maxS = head;
    Student *minS = head;
    Student *p;

    for (p = head; p != NULL; p = p->next) {
        n++;
        sumAvg += p->average;
        if (p->average >= 60.0f) passCnt++;
        if (p->average > maxS->average) maxS = p;
        if (p->average < minS->average) minS = p;

        int i;
        for (i = 0; i < COURSE_NUM; i++) {
            if (p->score[i] < 60.0f) failEach[i]++;
        }
    }

    printf("\n  ==================== 班级统计 ====================\n");
    printf("    学生人数      : %d\n", n);
    printf("    班级平均分    : %.2f\n", sumAvg / n);
    printf("    最高分        : %.2f  （%s  %s）\n", maxS->average, maxS->id, maxS->name);
    printf("    最低分        : %.2f  （%s  %s）\n", minS->average, minS->id, minS->name);
    printf("    及格率        : %.1f%%  （%d/%d）\n",
           100.0f * passCnt / n, passCnt, n);
    printf("    ----------------------------------------------\n");
    printf("    各科不及格人数：\n");
    int i;
    for (i = 0; i < COURSE_NUM; i++) {
        printf("      "); printPad(COURSE_NAME[i], 12);
        printf(" : %d 人\n", failEach[i]);
    }
    printf("  ==================================================\n\n");
}

/* 分数段直方图（按平均分分档，用 # 画柱状） */
void printHistogram(Student *head)
{
    if (head == NULL) {
        printf("\n  [提示] 当前没有数据，无法绘制直方图\n");
        return;
    }

    /* 分数段划分：<60, 60-69, 70-79, 80-89, 90-100 */
    const char *label[5] = { "  0-59", " 60-69", " 70-79", " 80-89", "90-100" };
    int cnt[5] = { 0, 0, 0, 0, 0 };
    int total = 0;

    Student *p;
    for (p = head; p != NULL; p = p->next) {
        float a = p->average;
        if (a < 60.0f)       cnt[0]++;
        else if (a < 70.0f)  cnt[1]++;
        else if (a < 80.0f)  cnt[2]++;
        else if (a < 90.0f)  cnt[3]++;
        else                 cnt[4]++;
        total++;
    }

    printf("\n  ================== 成绩分布直方图 ==================\n");
    int i, j;
    for (i = 0; i < 5; i++) {
        printf("   %s |", label[i]);
        for (j = 0; j < cnt[i]; j++) printf("#");
        printf(" %d人 (%.0f%%)\n", cnt[i], 100.0 * cnt[i] / total);
    }
    printf("  ====================================================\n\n");
}

/* 特色功能 1：学业预警
 *   规则：挂科 2 门及以上 → 红色预警；挂科 1 门 → 黄色预警 */
void printWarning(Student *head)
{
    if (head == NULL) {
        printf("\n  [提示] 当前没有数据\n");
        return;
    }

    int found = 0;
    Student *p;
    printf("\n  ==================== 学业预警名单 ====================\n");
    for (p = head; p != NULL; p = p->next) {
        int failCnt = 0;
        int i;
        for (i = 0; i < COURSE_NUM; i++) {
            if (p->score[i] < 60.0f) failCnt++;
        }
        if (failCnt > 0) {
            found++;
            printf("   %s ", p->id);
            printPadL(p->name, 10);
            printf(" 挂科 %d 门  ->  %s\n", failCnt,
                   (failCnt >= 2) ? "【红色预警】需重点帮扶" : "【黄色预警】需关注");
        }
    }
    if (found == 0) {
        printf("   本班无学生挂科，未发现需要预警的学生\n");
    }
    printf("  ======================================================\n");
    printf("  共 %d 人触发预警\n\n", found);
}

/* 特色功能 2：按学分积排名（只读展示，不改变链表原有顺序） */
void printRankByGPA(Student *head)
{
    if (head == NULL) {
        printf("\n  [提示] 当前没有数据\n");
        return;
    }

    /* 用一个指针数组暂存，排序后输出；不动链表本身 */
    Student *arr[512];
    int n = 0;
    Student *p;
    for (p = head; p != NULL && n < 512; p = p->next) {
        arr[n++] = p;
    }

    /* 简单选择排序：按学分积从高到低 */
    int i, j;
    for (i = 0; i < n - 1; i++) {
        int k = i;
        for (j = i + 1; j < n; j++) {
            if (arr[j]->gpa > arr[k]->gpa) k = j;
        }
        if (k != i) {
            Student *t = arr[i];
            arr[i] = arr[k];
            arr[k] = t;
        }
    }

    printf("\n  ==================== 学分积排名 ====================\n");
    printf("  "); printPad("名次", 6); putchar(' ');
    printPadL("学号", 11); putchar(' '); printPadL("姓名", 9); putchar(' ');
    printPad("学分积", 8); printf("\n");
    printf("  --------------------------------------------------\n");
    for (i = 0; i < n; i++) {
        char buf[32];
        snprintf(buf, sizeof(buf), "%d", i + 1);
        printf("  "); printPad(buf, 6); putchar(' ');
        printPadL(arr[i]->id, 11); putchar(' ');
        printPadL(arr[i]->name, 9); putchar(' ');
        snprintf(buf, sizeof(buf), "%.2f", arr[i]->gpa); printPad(buf, 8); printf("\n");
    }
    printf("  ==================================================\n\n");
}

/* 链表排序：field 选择排序字段，desc=1 降序、0 升序
 * ---------------------------------------------------------------
 * TODO 6（核心手写部分）：
 *   推荐做法：冒泡排序，交换结点里的“数据域”而不是指针，实现最简单。
 *   外层循环控制趟数，内层用 p 从头走到尾，比较 p 和 p->next 的字段；
 *   如果顺序不对，就把两个结点的数据整体交换。
 *   注意：交换完必须把各自的 next 恢复回去，否则链表会断。
 *   field 取值：0 学号  1 姓名  2 总分  3 高数  4 英语  5 程序设计  6 学分积
 * --------------------------------------------------------------- */
void sortList(Student **phead, int field, int desc)
{
    /* TODO 6: 在这里实现链表排序 */
    (void)phead; (void)field; (void)desc;
    printf("\n  [提示] 排序功能尚未实现（见 stat.c 中的 TODO 6）\n\n");
}
