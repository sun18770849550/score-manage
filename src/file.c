#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "student.h"

/* 每行格式：学号 姓名 班级 高数 英语 程序设计。 */
Student *loadFromFile(const char *path, int *pCount, int *pSuccess)
{
    FILE *fp;
    Student *head = NULL;
    char line[512];
    int lineNo = 0, hasRecords = 0;

    /* 先初始化输出参数。pSuccess 用于区分读取失败和成功读取空文件。 */
    if (pCount != NULL) *pCount = 0;
    if (pSuccess != NULL) *pSuccess = 0;
    if (path == NULL || pCount == NULL || pSuccess == NULL) return NULL;
    fp = fopen(path, "r");
    if (fp == NULL) {
        printf("  [失败] 无法打开文件：%s（原有数据保持不变）\n", path);
        return NULL;
    }

    /* 每次读取一行，只有通过所有检查的记录才加入新链表。 */
    while (fgets(line, sizeof(line), fp) != NULL) {
        char rawId[512], rawName[512], rawClass[512], extra;
        float score[COURSE_NUM];
        int fields;
        Student *node;
        lineNo++;
        /* 一行超出缓冲区时丢弃剩余字符，防止将半行当作下一条记录。 */
        if (strchr(line, '\n') == NULL && !feof(fp)) {
            int ch;
            hasRecords = 1;
            while ((ch = fgetc(fp)) != '\n' && ch != EOF) { }
            printf("  [警告] 第 %d 行过长，已跳过\n", lineNo);
            continue;
        }
        /* 跳过文件起始的 UTF-8 BOM，防止它混入学号并绕过查重。 */
        const char *record = line;
        if (lineNo == 1 && strncmp(record, "\xEF\xBB\xBF", 3) == 0)
            record += 3;
        if (record[strspn(record, " \t\r\n\v\f")] == '\0') continue;
        hasRecords = 1;

        /* 格式串中的普通空格允许零个分隔符。显式要求相邻成绩之间
         * 至少有一个空白字符，避免把 80+90+85 解析成三门成绩。 */
        fields = sscanf(record, "%511s %511s %511s %f%*1[ \t\v\f\r]%f%*1[ \t\v\f\r]%f %c",
                        rawId, rawName, rawClass,
                        &score[0], &score[1], &score[2], &extra);
        if (fields != 6) {
            printf("  [警告] 第 %d 行字段数量或格式不正确，已跳过\n", lineNo);
            continue;
        }
        /* 长度必须小于数组容量，给字符串结尾的 \0 留出空间。 */
        if (strlen(rawId) >= ID_LEN || strlen(rawName) >= NAME_LEN ||
            strlen(rawClass) >= CLASS_LEN) {
            printf("  [警告] 第 %d 行的学号、姓名或班级长度超出限制，已跳过\n", lineNo);
            continue;
        }
        /* NaN 不等于自身；还要拒绝 0 到 100 以外的成绩。 */
        if (score[0] != score[0] || score[1] != score[1] || score[2] != score[2] ||
            score[0] < 0 || score[0] > 100 || score[1] < 0 || score[1] > 100 ||
            score[2] < 0 || score[2] > 100) {
            printf("  [警告] 第 %d 行成绩不在 0~100 范围，已跳过\n", lineNo);
            continue;
        }
        /* 学号作为唯一标识，重复记录不会进入链表。 */
        if (findById(head, rawId) != NULL) {
            printf("  [警告] 第 %d 行学号 %s 重复，已跳过\n", lineNo, rawId);
            continue;
        }
        /* 创建失败时释放本次已读取的链表，避免内存泄漏。 */
        node = createNode(rawId, rawName, rawClass, score);
        if (node == NULL) {
            printf("  [失败] 内存不足，停止读取文件\n");
            freeList(head);
            fclose(fp);
            return NULL;
        }
        head = appendNode(head, node);
    }

    /* 逐行读取结束后检查文件错误；失败时不返回部分读取的数据。 */
    if (ferror(fp)) {
        printf("  [失败] 读取文件时发生错误，原有数据保持不变\n");
        freeList(head);
        fclose(fp);
        return NULL;
    }
    fclose(fp);
    /* 空文件可以表示空名单，但全部记录无效时不能替换旧表。 */
    if (hasRecords && head == NULL) {
        puts("  [失败] 所有记录均无效，原有数据保持不变");
        return NULL;
    }
    *pCount = countList(head);
    *pSuccess = 1;
    printf("  [成功] 已加载 %d 条记录\n", *pCount);
    if (*pCount == 0) printf("  [提示] 文件中没有有效数据\n");
    return head;
}

/* 返回 1 成功，0 失败。使用足够精度写 float，可无损保存 float 值。 */
int saveToFile(const char *path, Student *head)
{
    FILE *fp;
    Student *p;
    int n = 0;
    if (path == NULL) return 0;
    /* w 模式会创建文件，若文件已存在则先清空，保存前应确认路径。 */
    fp = fopen(path, "w");
    if (fp == NULL) {
        printf("  [失败] 无法写入文件：%s\n", path);
        return 0;
    }
    /* 遍历链表并按加载时使用的字段顺序逐行写出。 */
    for (p = head; p != NULL; p = p->next) {
        if (fprintf(fp, "%s %s %s %.9g %.9g %.9g\n", p->id, p->name,
                    p->className, (double)p->score[0], (double)p->score[1],
                    (double)p->score[2]) < 0) {
            printf("  [失败] 写入文件时发生错误\n");
            fclose(fp);
            return 0;
        }
        n++;
    }
    /* 关闭时也可能发生缓冲区写入错误，因此要检查返回值。 */
    if (fclose(fp) != 0) {
        printf("  [失败] 关闭文件时发生错误\n");
        return 0;
    }
    printf("  [成功] 已保存 %d 条记录到 %s\n", n, path);
    return 1;
}
