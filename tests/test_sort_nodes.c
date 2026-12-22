#include <assert.h>
#include <stdio.h>
#include "../src/student.h"

/* 名单输出看不出程序是否交换了结点内容，因此同时检查指针和学号。 */
int main(void)
{
    Student *head = NULL;
    const float low[] = {70, 80, 90};
    const float high[] = {90, 90, 90};
    Student *a = createNode("03", "A", "T", low);
    Student *b = createNode("02", "B", "T", high);
    Student *c = createNode("01", "C", "T", low);
    assert(a && b && c);

    sortList(&head, 2, 1);
    assert(head == NULL);
    head = appendNode(appendNode(a, b), c);

    /* 总分降序后表头改变，同分的 A、C 仍按原次序排列。 */
    sortList(&head, 2, 1);
    assert(head == b && b->next == a && a->next == c && !c->next);
    assert(findById(head, "03") == a && findById(head, "02") == b);
    assert(findById(head, "01") == c);

    /* 在同一条链上再次排序，再删除中间结点并释放剩余结点。 */
    sortList(&head, 0, 0);
    assert(head == c && c->next == b && b->next == a && !a->next);
    int removed = deleteById(&head, "02");
    assert(removed && head == c && c->next == a && !a->next);
    freeList(head);
    puts("Node identity and links verified.");
    return 0;
}
