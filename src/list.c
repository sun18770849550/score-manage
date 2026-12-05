#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "student.h"

/* =====================================================================
 * list.c  —— 单链表操作
 * 说明：本文件中的链表插入/查找/删除是课程规定的“核心手写部分”，
 *       已给出函数框架和步骤提示，请自己补全，不要直接复制网上的代码。
 * ===================================================================== */

/* 创建一个结点：申请内存 + 拷贝数据 + next 置空
 * 这个函数给了完整实现，你可以照着它的写法去写下面几个函数。 */
Student *createNode(const char *id, const char *name, const char *cls,
                    const float score[COURSE_NUM])
{
    Student *p = (Student *)malloc(sizeof(Student));
    if (p == NULL) {
        printf("内存分配失败！\n");
        return NULL;
    }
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

/* 尾插：把 node 接到链表末尾，返回（可能变化的）头指针
 * ---------------------------------------------------------------
 * TODO 1（你自己写）：
 *   情况 A：head == NULL  →  说明链表是空的，head = node; node->next = NULL;
 *   情况 B：head != NULL  →  定义 Student *p = head;
 *                             while (p->next != NULL) p = p->next;  // 走到最后一个
 *                             p->next = node;  node->next = NULL;
 *   最后 return head;
 *   常见错误：忘了给 node->next 置 NULL，导致遍历时访问野指针 → 程序崩溃。
 * --------------------------------------------------------------- */
Student *appendNode(Student *head, Student *node)
{
    /* TODO 1: 在这里实现尾插 */
    (void)node;
    return head;
}

/* 按学号精确查找，找到返回结点指针，找不到返回 NULL
 * TODO 2：从 head 开始遍历，用 strcmp(p->id, id) == 0 判断相等 */
Student *findById(Student *head, const char *id)
{
    /* TODO 2: 在这里实现按学号查找 */
    (void)head; (void)id;
    return NULL;
}

/* 按姓名模糊查找（姓名中包含 key 即算命中），返回第一个匹配结点
 * TODO 3：用 strstr(p->name, key) != NULL 判断包含关系 */
Student *findByName(Student *head, const char *key)
{
    /* TODO 3: 在这里实现按姓名模糊查找 */
    (void)head; (void)key;
    return NULL;
}

/* 按学号删除结点。返回 1 表示删除成功，0 表示没找到
 * ---------------------------------------------------------------
 * TODO 4（这里最容易出错，报告中可作为“调试问题”记录）：
 *   1) 先判断要删的是不是头结点：strcmp(head->id, id) == 0
 *      是 → 先保存 head 到临时变量 q，head = head->next，再 free(q)
 *   2) 否则用两个指针：prev 在前，cur 在后，一边走一边比较
 *      找到后：prev->next = cur->next;  free(cur);
 *   3) 因为可能要改头指针，所以形参是 Student **phead
 *   常见错误：free 之后又去访问 cur->next（释放后使用），
 *             正确顺序是先把 next 存下来再 free。
 * --------------------------------------------------------------- */
int deleteById(Student **phead, const char *id)
{
    /* TODO 4: 在这里实现按学号删除 */
    (void)phead; (void)id;
    return 0;
}

/* 按学号修改：交互式让用户重新输入姓名、班级、三门成绩
 * 返回 1 成功，0 未找到
 * TODO 5：先 findById 找到结点，再逐项修改，改完调用 refreshDerived(p) 刷新派生数据 */
int updateById(Student *head, const char *id)
{
    /* TODO 5: 在这里实现按学号修改 */
    (void)head; (void)id;
    return 0;
}

/* 统计结点个数（这个给了完整实现，正好看看“遍历链表”的标准写法） */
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

/* 释放整条链表（重要：养成习惯，退出前释放，否则内存泄漏） */
void freeList(Student *head)
{
    Student *p = head;
    while (p != NULL) {
        Student *q = p->next;   /* 先存下一个，再释放当前 */
        free(p);
        p = q;
    }
}
