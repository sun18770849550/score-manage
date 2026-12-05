#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "student.h"

/* =====================================================================
 * file.c —— 文件读写
 * 数据文件为纯文本，每行一条记录，字段之间用空格分隔：
 *   学号  姓名  班级  高数  英语  程序设计
 * 例如：
 *   20230101 张伟 计科2301 88 92 85
 * ===================================================================== */

/* 从文件加载全部记录，返回链表头；*pCount 带回实际结点数 */
Student *loadFromFile(const char *path, int *pCount)
{
    FILE *fp = fopen(path, "r");
    if (fp == NULL) {
        printf("  [失败] 无法打开文件：%s（请检查路径是否正确）\n", path);
        *pCount = 0;
        return NULL;
    }

    Student *head = NULL;
    char line[256];
    int lineNo = 0;     /* 文件行号，用于报错定位 */
    int parsed = 0;     /* 成功解析的记录数 */

    /* 用 fgets 逐行读，再用 sscanf 拆字段：
       比直接用 fscanf 更稳，某一行格式错不会让后面全乱。 */
    while (fgets(line, sizeof(line), fp) != NULL) {
        lineNo++;

        /* 跳过空行和只含空白字符的行 */
        char *p = line;
        while (*p == ' ' || *p == '\t') p++;
        if (*p == '\n' || *p == '\0') continue;

        char  id[ID_LEN], name[NAME_LEN], cls[CLASS_LEN];
        float s1, s2, s3;

        if (sscanf(p, "%19s %31s %31s %f %f %f",
                   id, name, cls, &s1, &s2, &s3) != 6) {
            printf("  [警告] 第 %d 行格式不正确，已跳过\n", lineNo);
            continue;
        }

        float sc[COURSE_NUM] = { s1, s2, s3 };
        Student *node = createNode(id, name, cls, sc);
        if (node != NULL) {
            head = appendNode(head, node);
            parsed++;
        }
    }
    fclose(fp);

    *pCount = countList(head);
    printf("  [成功] 已解析 %d 条记录，链表中现有 %d 个结点\n", parsed, *pCount);

    /* 贴心提示：解析到了数据但链表为空，通常说明 appendNode 还没实现 */
    if (parsed > 0 && *pCount == 0) {
        printf("  [提示] 读到数据但链表为空，请检查 list.c 中的 appendNode 是否已实现\n");
    }
    return head;
}

/* 把整条链表写回文件，返回 1 成功，0 失败 */
int saveToFile(const char *path, Student *head)
{
    FILE *fp = fopen(path, "w");
    if (fp == NULL) {
        printf("  [失败] 无法写入文件：%s\n", path);
        return 0;
    }

    int n = 0;
    Student *p = head;
    while (p != NULL) {
        fprintf(fp, "%s %s %s %.0f %.0f %.0f\n",
                p->id, p->name, p->className,
                p->score[0], p->score[1], p->score[2]);
        n++;
        p = p->next;
    }
    fclose(fp);

    printf("  [成功] 已保存 %d 条记录到 %s\n", n, path);
    return 1;
}
