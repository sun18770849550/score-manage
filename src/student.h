#ifndef STUDENT_H
#define STUDENT_H

/* ================== 全局常量 ================== */
#define COURSE_NUM     3        /* 课程门数：高数、英语、程序设计 */
#define ID_LEN         20
#define NAME_LEN       32
#define CLASS_LEN      32
#define PATH_LEN       128

/* 课程名称与学分，定义在 main.c 中 */
extern const char  *COURSE_NAME[COURSE_NUM];
extern const float  COURSE_CREDIT[COURSE_NUM];
#define TOTAL_CREDIT   11.0f    /* 4 + 3 + 4 */

/* ================== 链表结点 ================== */
typedef struct Student {
    char  id[ID_LEN];              /* 学号，唯一，作为主键 */
    char  name[NAME_LEN];          /* 姓名 */
    char  className[CLASS_LEN];    /* 班级 */
    float score[COURSE_NUM];       /* 三门课成绩 */
    float total;                   /* 总分（派生，加载/修改后刷新） */
    float average;                 /* 平均分（派生） */
    float gpa;                     /* 学分积（派生） */
    struct Student *next;          /* 指针域 */
} Student;

/* ================== 链表操作 list.c ================== */
Student *createNode(const char *id, const char *name, const char *cls,
                    const float score[COURSE_NUM]);
Student *appendNode(Student *head, Student *node);   /* 尾插，返回新头 */
Student *findById(Student *head, const char *id);
Student *findByName(Student *head, const char *key); /* 模糊匹配，返回第一个 */
int      deleteById(Student **phead, const char *id);/* 1成功 0未找到 */
int      updateById(Student *head, const char *id);  /* 1成功 0未找到 */
int      countList(Student *head);
void     freeList(Student *head);

/* ================== 文件操作 file.c ================== */
Student *loadFromFile(const char *path, int *pCount);
int      saveToFile(const char *path, Student *head);

/* ================== 统计与特色 stat.c ================== */
float scoreToPoint(float score);           /* 百分制 -> 绩点 */
void  refreshDerived(Student *s);          /* 刷新总分/均分/学分积 */
void  refreshAll(Student *head);
void  printTableHeader(void);
void  printOne(const Student *s);
void  printAll(Student *head);
void  statClass(Student *head);            /* 平均/最高/最低/及格率 */
void  printHistogram(Student *head);       /* 分数段直方图 */
void  printWarning(Student *head);         /* 特色：学业预警 */
void  printRankByGPA(Student *head);       /* 特色：学分积排名 */
void  sortList(Student **phead, int field, int desc);

#endif
