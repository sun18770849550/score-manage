#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "student.h"

/* =====================================================================
 * list.c  —— 单链表操作
 * 说明：本文件集中实现单链表的创建、插入、查找、删除、修改和释放。
 * ===================================================================== */

/* 创建结点时在堆上分配内存。调用者使用完链表后应通过 freeList 释放。 */
Student *createNode(const char *id, const char *name, const char *cls,
                    const float score[COURSE_NUM])
{
    Student *p = (Student *)malloc(sizeof(Student));
    if (p == NULL) {
        printf("内存分配失败！\n");
        return NULL;
    }
    /* strncpy 最多复制容量减一的字节，再手动补结束符，避免字符串越界。 */
    strncpy(p->id, id, ID_LEN - 1);        p->id[ID_LEN - 1] = '\0';
    strncpy(p->name, name, NAME_LEN - 1);  p->name[NAME_LEN - 1] = '\0';
    strncpy(p->className, cls, CLASS_LEN - 1); p->className[CLASS_LEN - 1] = '\0';

    int i;
    for (i = 0; i < COURSE_NUM; i++) {
        p->score[i] = score[i];
    }
    p->total = 0.0f;
    p->average = 0.0f;
    p->gpa = 0.0f;
    p->next = NULL;
    refreshDerived(p);          /* 顺手算好总分/均分/学分积 */
    return p;
}

/* 尾插：空表时返回新结点，非空时遍历到尾结点后接入 node。 */
Student *appendNode(Student *head, Student *node)
{
    Student *p;
    if (node == NULL) return head;
    /* node 将成为尾结点，尾结点的 next 应当为空。 */
    node->next = NULL;
    /* 空链表插入后头结点改变，所以调用方必须接收返回值。 */
    if (head == NULL) return node;
    p = head;
    /* 从头依次沿 next 寻找尾结点，然后把新结点接到尾部。 */
    while (p->next != NULL) p = p->next;
    p->next = node;
    return head;
}

/* 按学号精确查找，找到返回结点指针，找不到或查询参数为空时返回 NULL。 */
Student *findById(Student *head, const char *id)
{
    Student *p;
    if (id == NULL) return NULL;
    /* strcmp 返回 0 表示学号字符串完全相同。 */
    for (p = head; p != NULL; p = p->next)
        if (strcmp(p->id, id) == 0) return p;
    return NULL;
}

/* 按姓名子串查找，返回遍历序列中的第一个匹配结点。 */
Student *findByName(Student *head, const char *key)
{
    Student *p;
    /* strstr 会把空串视为匹配，先排除空关键字。 */
    if (key == NULL || *key == '\0') return NULL;
    for (p = head; p != NULL; p = p->next)
        if (strstr(p->name, key) != NULL) return p;
    return NULL;
}

/* 按学号删除结点。分别处理头结点与其他结点，返回是否删除成功。 */
int deleteById(Student **phead, const char *id)
{
    /* prev 指向当前结点的前一个结点，cur 用于遍历。
     * 使用二级指针 phead，以便删除首结点时修改调用方的头指针。 */
    Student *prev = NULL;
    Student *cur;
    if (phead == NULL || id == NULL) return 0;
    cur = *phead;
    while (cur != NULL && strcmp(cur->id, id) != 0) {
        prev = cur;
        cur = cur->next;
    }
    if (cur == NULL) return 0;
    /* 先让前驱或头指针绕过目标结点，再释放目标结点内存。 */
    if (prev == NULL) *phead = cur->next;
    else prev->next = cur->next;
    free(cur);
    return 1;
}

/* 按学号修改数据并刷新派生字段；返回 1 表示找到并修改。 */
int updateById(Student *head, const char *id, const char *name,
               const char *cls, const float score[COURSE_NUM])
{
    Student *p = findById(head, id);
    int i;
    if (p == NULL || name == NULL || cls == NULL || score == NULL) return 0;
    if (name[0] == '\0' || cls[0] == '\0') return 0;
    /* 先检查全部成绩再修改结点，避免遇到非法成绩时只更新了一部分。
     * 浮点数与自身不相等用于排除 NaN（非数字）。 */
    for (i = 0; i < COURSE_NUM; i++)
        if (score[i] != score[i] || score[i] < 0.0f || score[i] > 100.0f) return 0;
    strncpy(p->name, name, NAME_LEN - 1); p->name[NAME_LEN - 1] = '\0';
    strncpy(p->className, cls, CLASS_LEN - 1); p->className[CLASS_LEN - 1] = '\0';
    for (i = 0; i < COURSE_NUM; i++) p->score[i] = score[i];
    /* 成绩改变后，重新计算总分、均分和学分积，保持数据一致。 */
    refreshDerived(p);
    return 1;
}

/* 从头结点遍历到 NULL，每经过一个结点计数加一。 */
int countList(Student *head)
{
    int n = 0;
    Student *p = head;
    while (p != NULL) {
        n++;
        p = p->next;
    }
    return n;
}

/* 逐个释放堆上的结点，避免退出或重新加载数据时发生内存泄漏。 */
void freeList(Student *head)
{
    Student *p = head;
    while (p != NULL) {
        Student *q = p->next;   /* 先存下一个，再释放当前 */
        free(p);
        p = q;
    }
}
