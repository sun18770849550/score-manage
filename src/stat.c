#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "student.h"

/* =====================================================================
 * stat.c —— 派生数据计算、显示、统计、特色功能
 * ===================================================================== */

/* 百分制成绩按从高到低的分段换算为绩点；恰好达到边界时归入该档。 */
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
    float weightedTenths = 0.0f;

    /* 先将一位小数的绩点换成整数，再按学分 4、3、4 加权。
     * 这样相同加权和不会因浮点累加误差被排出先后次序。 */
    for (i = 0; i < COURSE_NUM; i++) {
        sum += s->score[i];
        int pointTenths = (int)(scoreToPoint(s->score[i]) * 10.0f + 0.5f);
        weightedTenths += pointTenths * COURSE_CREDIT[i];
    }
    s->total   = sum;
    s->average = sum / COURSE_NUM;
    s->gpa     = weightedTenths / (10.0f * TOTAL_CREDIT);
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
    snprintf(buf, sizeof(buf), "%.2f", s->score[0]); printPad(buf, 6); putchar(' ');
    snprintf(buf, sizeof(buf), "%.2f", s->score[1]); printPad(buf, 6); putchar(' ');
    snprintf(buf, sizeof(buf), "%.2f", s->score[2]); printPad(buf, 6); putchar(' ');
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

    /* 均分达标仍可能有单科不及格，因此分别累计两种及格人数。 */
    int n = 0;
    int passCnt = 0, passAll = 0;
    int failEach[COURSE_NUM] = { 0, 0, 0 };
    float sumAvg = 0.0f;
    Student *maxS = head;
    Student *minS = head;
    Student *p;

    /* 从首节点开始遍历一次，同时累加平均分并寻找最高、最低记录。
     * 上方已排除空链表，因此 n 至少为 1，后面除以 n 是安全的。 */
    for (p = head; p != NULL; p = p->next) {
        int allPassed = 1;
        n++;
        sumAvg += p->average;
        if (p->average >= 60.0f) passCnt++;
        if (p->average > maxS->average) maxS = p;
        if (p->average < minS->average) minS = p;

        int i;
        for (i = 0; i < COURSE_NUM; i++) {
            if (p->score[i] < 60.0f) {
                failEach[i]++;
                allPassed = 0;
            }
        }
        passAll += allPassed;
    }

    printf("\n  ==================== 班级统计 ====================\n");
    printf("    学生人数      : %d\n", n);
    printf("    班级平均分    : %.2f\n", sumAvg / n);
    printf("    最高均分      : %.2f  （%s  %s）\n", maxS->average, maxS->id, maxS->name);
    printf("    最低均分      : %.2f  （%s  %s）\n", minS->average, minS->id, minS->name);
    printf("    均分及格率    : %.1f%%  （%d/%d）\n",
           100.0f * passCnt / n, passCnt, n);
    printf("    全科及格率    : %.1f%%  （%d/%d）\n", 100.0 * passAll / n, passAll, n);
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

    /* 均分可能含小数。前四档不含右端点，最后一档包含 100 分。 */
    const char *label[5] = { "  [0,60)", " [60,70)", " [70,80)", " [80,90)", "[90,100]" };
    int cnt[5] = { 0, 0, 0, 0, 0 };
    int total = 0;

    /* 每名学生只进入一个分数段；空链表已提前返回，total 不会为 0。 */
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
    /* 分数段共用同一比例，每一行最多输出 40 个 #。 */
    int step = (total - 1) / 40 + 1;
    if (step > 1) printf("  每个 # 代表至多 %d 人，人数以右侧为准\n", step);
    int i, j;
    for (i = 0; i < 5; i++) {
        printf("   %s |", label[i]);
        for (j = 0; j < cnt[i]; j += step) printf("#");
        printf(" %d人 (%.0f%%)\n", cnt[i], 100.0 * cnt[i] / total);
    }
    printf("  ====================================================\n\n");
}

/* 跨课程查询和学业预警共用同一判定，恰好 60 分算及格。 */
int countFailedCourses(const Student *s)
{
    int count = 0;
    for (int i = 0; i < COURSE_NUM; i++) {
        if (s->score[i] < 60.0f) count++;
    }
    return count;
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
        int failCnt = countFailedCourses(p);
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

/* 按学分积的显示精度判定并列，学号只决定同名次内的显示次序。 */
static int rankKey(const Student *s)
{
    return (int)(s->gpa * 100.0f + 0.5f);
}

static int compareRank(const void *a, const void *b)
{
    const Student *left = *(Student *const *)a;
    const Student *right = *(Student *const *)b;
    int diff = rankKey(right) - rankKey(left);
    return diff ? diff : strcmp(left->id, right->id);
}

/* 特色功能 2：按学分积排名（只读展示，不改变链表原有顺序） */
void printRankByGPA(Student *head)
{
    if (head == NULL) {
        printf("\n  [提示] 当前没有数据\n");
        return;
    }

    /* 先统计节点数，再为指针数组分配恰好足够的空间。
     * 数组只保存学生节点的地址，调整数组顺序不会改变链表的 next。 */
    int capacity = countList(head);
    Student **arr = (Student **)malloc((size_t)capacity * sizeof(Student *));
    int n = 0;
    Student *p;
    if (arr == NULL) {
        printf("\n  [失败] 内存不足，无法生成排名\n\n");
        return;
    }
    for (p = head; p != NULL; p = p->next) {
        arr[n++] = p;
    }

    int i, rank = 1;
    qsort(arr, (size_t)n, sizeof *arr, compareRank);
    printf("\n  ==================== 学分积排名 ====================\n");
    printf("  "); printPad("名次", 6); putchar(' ');
    printPadL("学号", 11); putchar(' '); printPadL("姓名", 9); putchar(' ');
    printPad("学分积", 8); printf("\n");
    printf("  --------------------------------------------------\n");
    for (i = 0; i < n; i++) {
        char buf[32];
        if (i && rankKey(arr[i]) != rankKey(arr[i - 1])) rank = i + 1;
        snprintf(buf, sizeof(buf), "%d", rank);
        printf("  "); printPad(buf, 6); putchar(' ');
        printPadL(arr[i]->id, 11); putchar(' ');
        printPadL(arr[i]->name, 9); putchar(' ');
        snprintf(buf, sizeof(buf), "%.2f", arr[i]->gpa); printPad(buf, 8); printf("\n");
    }
    printf("  ==================================================\n\n");
    /* 只释放临时指针数组；学生节点仍由原链表持有。 */
    free(arr);
}

/* 按 field 指定的字段比较两名学生。返回负数、0、正数分别表示
 * a 小于、等于、大于 b。字符字段使用 strcmp 的字节顺序比较。
 * field 依次表示学号、姓名、总分、三门单科成绩、学分积（0～6）。 */
static int compareStudent(const Student *a, const Student *b, int field)
{
    if (field == 0) return strcmp(a->id, b->id);
    if (field == 1) return strcmp(a->name, b->name);
    if (field == 2) return (a->total > b->total) - (a->total < b->total);
    if (field >= 3 && field <= 5)
        return (a->score[field - 3] > b->score[field - 3]) -
               (a->score[field - 3] < b->score[field - 3]);
    return (a->gpa > b->gpa) - (a->gpa < b->gpa);
}

/* 与菜单相同的比较规则，顺序未变时不产生保存提示。 */
int needsSort(const Student *head, int field, int desc)
{
    for (; head && head->next; head = head->next) {
        int cmp = compareStudent(head, head->next, field);
        if (desc ? cmp < 0 : cmp > 0) return 1;
    }
    return 0;
}

/* 快慢指针将链表分成两段。递归排好两段，再逐个接到结果末尾。 */
static Student *mergeSort(Student *head, int field, int desc)
{
    Student *slow = head, *fast, *left, *right;
    if (!head || !head->next) return head;
    Student dummy = {0};
    Student *tail = &dummy;
    fast = head->next;
    while (fast && fast->next) {
        slow = slow->next;
        fast = fast->next->next;
    }
    right = slow->next;
    slow->next = NULL; /* 断开后，两段都比原表短 */
    left = mergeSort(head, field, desc);
    right = mergeSort(right, field, desc);
    while (left && right) {
        int cmp = compareStudent(left, right, field);
        /* 相等时先取左段，保证同分记录维持输入次序。 */
        if (desc ? cmp >= 0 : cmp <= 0) {
            tail->next = left;
            left = left->next;
        } else {
            tail->next = right;
            right = right->next;
        }
        tail = tail->next;
    }
    tail->next = left ? left : right;
    return dummy.next;
}

void sortList(Student **phead, int field, int desc)
{
    if (phead == NULL || *phead == NULL) {
        printf("\n  [提示] 当前没有数据可排序\n\n");
        return;
    }
    if (field < 0 || field > 6 || (desc != 0 && desc != 1)) {
        printf("\n  [输入错误] 排序参数无效\n\n");
        return;
    }
    *phead = mergeSort(*phead, field, desc);
    printf("\n  [成功] 排序完成\n\n");
}
