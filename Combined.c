// gcc -std=c11 -O2 -fexec-charset=GBK Combined.c -o Combined.exe -mwindows -lcomdlg32 -lgdi32 -lmsimg32 -lshell32 -lm
#include <windows.h>
#include <math.h>
#include <commdlg.h>
#include <shellapi.h>
#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <string.h>
#include <limits.h>

/* 文件与站点常量 */
#define DATA    "samples.csv"
#define IMPORT  "import.csv"
#define REPORT  "daily.csv"
#define WARN    "alerts.csv"

#define SITES   4
#define FIRST   101
#define N       6
#define CAP     10000

/* 污染物下标：SO2, NO2, CO, O3, PM10, PM2.5 */
#define SO2  0
#define NO2  1
#define CO   2
#define O3   3
#define PM10 4
#define PM25 5

#define NA   -1

/* 操作结果枚举 */
typedef enum {
    OK = 0,
    BAD,
    DUP,
    FULL,
    MISS,
    IOERR
} Result;

/* 单条小时采样记录 */
typedef struct {
    int date;
    int site;
    int hour;
    int v[N];
} Sample;

/* 采样表 */
typedef struct {
    Sample row[CAP];
    int n;
} Book;

/* 日报汇总 */
typedef struct {
    int date;
    int site;
    int rows;
    int c[N];
    int iaqi[N];
    int count[N];
    int aqi;
    int grade;
    int alarm;
    int primary;
    int peakEnd;
} Daily;

/* 只在第一次启动时创建示例表。已有文件即使格式错误也不会被覆盖。 */
static int createSampleFile(const char *path, const char *const rows[])
{
    FILE *f = fopen(path, "rb");
    if (f) return fclose(f) == 0;
    if (errno != ENOENT) return 0;
    f = fopen(path, "wb");
    if (!f) return 0;
    int ok = 1;
    for (int i = 0; rows[i]; i++) {
        if (fputs(rows[i], f) == EOF) {
            ok = 0;
            break;
        }
    }
    if (fclose(f) != 0) ok = 0;
    if (!ok) remove(path);
    return ok;
}

static int prepareFiles(void)
{
    static const char *const samples[] = {
        "date,site,hour,SO2,NO2,CO,O3,PM10,PM2.5\n",
        "20261220,101,1,9,19,0.8,42,35,18\n",
        "20261220,101,2,11,21,0.8,44,37,20\n",
        "20261220,101,3,13,23,0.8,46,39,22\n",
        "20261220,101,4,15,25,0.8,48,41,24\n",
        "20261220,101,5,9,19,0.8,42,35,18\n",
        "20261220,101,6,11,21,0.8,44,37,20\n",
        "20261220,101,7,13,23,0.8,46,39,22\n",
        "20261220,101,8,15,25,0.8,48,41,24\n",
        "20261220,101,9,9,19,0.8,42,35,18\n",
        "20261220,101,10,11,21,0.8,44,37,20\n",
        "20261220,101,11,13,23,0.8,46,39,22\n",
        "20261220,101,12,15,25,0.8,48,41,24\n",
        "20261220,101,13,9,19,0.8,42,35,18\n",
        "20261220,101,14,11,21,0.8,44,37,20\n",
        "20261220,101,15,13,23,0.8,46,39,22\n",
        "20261220,101,16,15,25,0.8,48,41,24\n",
        "20261220,101,17,9,19,0.8,42,35,18\n",
        "20261220,101,18,11,21,0.8,44,37,20\n",
        "20261220,101,19,13,23,0.8,46,39,22\n",
        "20261220,101,20,15,25,0.8,48,41,24\n",
        "20261220,101,21,9,19,0.8,42,35,18\n",
        "20261220,101,22,11,21,0.8,44,37,20\n",
        "20261220,101,23,13,23,0.8,46,39,22\n",
        "20261220,101,24,15,25,0.8,48,41,24\n",
        "20261220,102,1,18,36,1.2,100,117,57\n",
        "20261220,102,2,18,36,1.2,100,119,59\n",
        "20261220,102,3,18,36,1.2,100,121,61\n",
        "20261220,102,4,18,36,1.2,100,123,63\n",
        "20261220,102,5,18,36,1.2,100,117,57\n",
        "20261220,102,6,18,36,1.2,100,119,59\n",
        "20261220,102,7,18,36,1.2,100,121,61\n",
        "20261220,102,8,18,36,1.2,100,123,63\n",
        "20261220,102,9,18,36,1.2,100,117,57\n",
        "20261220,102,10,18,36,1.2,100,119,59\n",
        "20261220,102,11,18,36,1.2,100,121,61\n",
        "20261220,102,12,18,36,1.2,100,123,63\n",
        "20261220,102,13,18,36,1.2,100,117,57\n",
        "20261220,102,14,18,36,1.2,100,119,59\n",
        "20261220,102,15,18,36,1.2,100,121,61\n",
        "20261220,102,16,18,36,1.2,100,123,63\n",
        "20261220,102,17,18,36,1.2,100,117,57\n",
        "20261220,102,18,18,36,1.2,100,119,59\n",
        "20261220,102,19,18,36,1.2,100,121,61\n",
        "20261220,102,20,18,36,1.2,100,123,63\n",
        "20261220,102,21,18,36,1.2,100,117,57\n",
        "20261220,102,22,18,36,1.2,100,119,59\n",
        "20261220,102,23,18,36,1.2,100,121,61\n",
        "20261220,102,24,18,36,1.2,100,123,63\n",
        "20261220,103,1,20,40,1.1,60,132,58\n",
        "20261220,103,2,20,40,1.1,60,134,60\n",
        "20261220,103,3,20,40,1.1,60,136,62\n",
        "20261220,103,4,20,40,1.1,60,138,64\n",
        "20261220,103,5,20,40,1.1,60,132,58\n",
        "20261220,103,6,20,40,1.1,60,134,60\n",
        "20261220,103,7,20,40,1.1,60,136,62\n",
        "20261220,103,8,20,40,1.1,60,138,64\n",
        "20261220,103,9,20,40,1.1,60,132,58\n",
        "20261220,103,10,20,40,1.1,180,134,60\n",
        "20261220,103,11,20,40,1.1,180,136,62\n",
        "20261220,103,12,20,40,1.1,180,138,64\n",
        "20261220,103,13,20,40,1.1,180,132,58\n",
        "20261220,103,14,20,40,1.1,180,134,60\n",
        "20261220,103,15,20,40,1.1,180,136,62\n",
        "20261220,103,16,20,40,1.1,180,138,64\n",
        "20261220,103,17,20,40,1.1,180,132,58\n",
        "20261220,103,18,20,40,1.1,60,134,60\n",
        "20261220,103,19,20,40,1.1,60,136,62\n",
        "20261220,103,20,20,40,1.1,60,138,64\n",
        "20261220,103,21,20,40,1.1,60,132,58\n",
        "20261220,103,22,20,40,1.1,60,134,60\n",
        "20261220,103,23,20,40,1.1,60,136,62\n",
        "20261220,103,24,20,40,1.1,60,138,64\n",
        "20261220,104,1,50,80,4.0,160,247,112\n",
        "20261220,104,2,50,80,4.0,160,249,114\n",
        "20261220,104,3,50,80,4.0,160,251,116\n",
        "20261220,104,4,50,80,4.0,160,253,118\n",
        "20261220,104,5,50,80,4.0,160,247,112\n",
        "20261220,104,6,50,80,4.0,160,249,114\n",
        "20261220,104,7,50,80,4.0,160,251,116\n",
        "20261220,104,8,50,80,4.0,160,253,118\n",
        "20261220,104,9,50,80,4.0,160,247,112\n",
        "20261220,104,10,50,80,4.0,160,249,114\n",
        "20261220,104,11,50,80,4.0,160,251,116\n",
        "20261220,104,12,50,80,4.0,160,253,118\n",
        "20261220,104,13,50,80,4.0,160,247,112\n",
        "20261220,104,14,50,80,4.0,160,249,114\n",
        "20261220,104,15,50,80,4.0,160,251,116\n",
        "20261220,104,16,50,80,4.0,160,253,118\n",
        "20261220,104,17,50,80,4.0,160,247,112\n",
        "20261220,104,18,50,80,4.0,160,249,114\n",
        "20261220,104,19,50,80,4.0,160,251,116\n",
        "20261220,104,20,50,80,4.0,160,253,118\n",
        "20261220,104,21,50,80,4.0,160,247,112\n",
        "20261220,104,22,50,80,4.0,160,249,114\n",
        "20261220,104,23,50,80,4.0,160,251,116\n",
        "20261220,104,24,50,80,4.0,160,253,118\n",
        "20261221,101,1,18,32,1.0,80,105,60\n",
        "20261221,101,2,18,32,1.0,80,105,60\n",
        "20261221,101,3,18,32,1.0,80,105,60\n",
        "20261221,101,4,18,32,1.0,80,105,60\n",
        "20261221,101,5,18,32,1.0,80,105,60\n",
        "20261221,101,6,18,32,1.0,80,105,60\n",
        "20261221,101,7,18,32,1.0,80,105,60\n",
        "20261221,101,8,18,32,1.0,80,105,60\n",
        "20261221,101,9,18,32,1.0,80,105,60\n",
        "20261221,101,10,18,32,1.0,80,105,60\n",
        "20261221,101,11,18,32,1.0,80,105,60\n",
        "20261221,101,12,18,32,1.0,80,105,60\n",
        "20261221,101,13,18,32,1.0,80,105,60\n",
        "20261221,101,14,18,32,1.0,80,105,60\n",
        "20261221,101,15,18,32,1.0,80,105,60\n",
        "20261221,101,16,18,32,1.0,80,105,60\n",
        "20261221,101,17,18,32,1.0,80,105,60\n",
        "20261221,101,18,18,32,1.0,80,105,60\n",
        "20261221,101,19,18,32,1.0,80,105,60\n",
        "20261221,101,20,18,32,1.0,80,105,NA\n",
        "20261221,101,21,18,32,1.0,80,105,NA\n",
        "20261221,101,22,18,32,1.0,80,105,NA\n",
        "20261221,101,23,18,32,1.0,80,105,NA\n",
        "20261221,102,1,16,26,NA,80,90,61\n",
        "20261221,102,2,16,26,NA,80,90,61\n",
        "20261221,102,3,16,26,NA,80,90,61\n",
        "20261221,102,4,16,26,NA,80,90,61\n",
        "20261221,102,5,16,26,NA,80,90,61\n",
        "20261221,102,6,16,26,0.9,80,90,61\n",
        "20261221,102,7,16,26,0.9,80,90,61\n",
        "20261221,102,8,16,26,0.9,80,90,61\n",
        "20261221,102,9,16,26,0.9,80,90,61\n",
        "20261221,102,10,16,26,0.9,80,90,61\n",
        "20261221,102,11,16,26,0.9,80,90,61\n",
        "20261221,102,12,16,26,0.9,80,90,61\n",
        "20261221,102,13,16,26,0.9,80,90,61\n",
        "20261221,102,14,16,26,0.9,80,90,61\n",
        "20261221,102,15,16,26,0.9,80,90,61\n",
        "20261221,102,16,16,26,0.9,80,90,61\n",
        "20261221,102,17,16,26,0.9,80,90,61\n",
        "20261221,102,18,16,26,0.9,80,90,61\n",
        "20261221,102,19,16,26,0.9,80,90,61\n",
        "20261221,102,20,16,26,0.9,80,90,61\n",
        "20261221,102,21,16,26,0.9,80,90,61\n",
        "20261221,102,22,16,26,0.9,80,90,61\n",
        "20261221,102,23,16,26,0.9,80,90,61\n",
        "20261221,102,24,16,26,0.9,80,90,61\n",
        "20261221,103,1,20,40,1.2,165,55,32\n",
        "20261221,103,2,20,40,1.2,165,55,32\n",
        "20261221,103,3,20,40,1.2,165,55,32\n",
        "20261221,103,4,20,40,1.2,165,55,32\n",
        "20261221,103,5,20,40,1.2,165,55,32\n",
        "20261221,103,6,20,40,1.2,165,55,32\n",
        "20261221,103,7,20,40,1.2,165,55,32\n",
        "20261221,103,8,20,40,1.2,165,55,32\n",
        "20261221,103,9,20,40,1.2,NA,55,32\n",
        "20261221,103,10,20,40,1.2,NA,55,32\n",
        "20261221,103,11,20,40,1.2,NA,55,32\n",
        "20261221,103,12,20,40,1.2,NA,55,32\n",
        "20261221,103,13,20,40,1.2,NA,55,32\n",
        "20261221,103,14,20,40,1.2,NA,55,32\n",
        "20261221,103,15,20,40,1.2,NA,55,32\n",
        "20261221,103,16,20,40,1.2,NA,55,32\n",
        "20261221,103,17,20,40,1.2,NA,55,32\n",
        "20261221,103,18,20,40,1.2,NA,55,32\n",
        "20261221,103,19,20,40,1.2,NA,55,32\n",
        "20261221,103,20,20,40,1.2,NA,55,32\n",
        "20261221,103,21,20,40,1.2,NA,55,32\n",
        "20261221,103,22,20,40,1.2,NA,55,32\n",
        "20261221,103,23,20,40,1.2,NA,55,32\n",
        "20261221,103,24,20,40,1.2,NA,55,32\n",
        "20261221,104,1,35,80,2.1,160,60,28\n",
        "20261221,104,2,35,80,2.1,160,60,28\n",
        "20261221,104,3,35,80,2.1,160,60,28\n",
        "20261221,104,4,35,80,2.1,160,60,28\n",
        "20261221,104,5,35,80,2.1,160,60,28\n",
        "20261221,104,6,35,80,2.1,160,60,28\n",
        "20261221,104,7,35,80,2.1,160,60,28\n",
        "20261221,104,8,35,80,2.1,160,60,28\n",
        "20261221,104,9,35,80,2.1,NA,60,28\n",
        "20261221,104,10,35,80,2.1,NA,60,28\n",
        "20261221,104,11,35,80,2.1,NA,60,28\n",
        "20261221,104,12,35,80,2.1,NA,60,28\n",
        "20261221,104,13,35,80,2.1,NA,60,28\n",
        "20261221,104,14,35,80,2.1,NA,60,28\n",
        "20261221,104,15,35,80,2.1,NA,60,28\n",
        "20261221,104,16,35,80,2.1,NA,60,28\n",
        "20261221,104,17,35,80,2.1,NA,60,28\n",
        "20261221,104,18,35,80,2.1,NA,60,28\n",
        "20261221,104,19,35,80,2.1,NA,60,28\n",
        "20261221,104,20,35,80,2.1,NA,60,28\n",
        "20261221,104,21,35,80,2.1,NA,60,28\n",
        "20261221,104,22,35,80,2.1,NA,60,28\n",
        "20261221,104,23,35,80,2.1,NA,60,28\n",
        "20261221,104,24,35,80,2.1,NA,60,28\n",
        NULL
    };
    static const char *const batch[] = {
        "date,site,hour,SO2,NO2,CO,O3,PM10,PM2.5\n",
        "20261222,101,1,20,35,1.0,120,90,55\n",
        "20261222,101,2,20,35,1.0,120,90,55\n",
        "20261222,101,3,20,35,1.0,120,90,55\n",
        "20261222,101,4,20,35,1.0,120,90,55\n",
        "20261222,101,5,20,35,1.0,120,90,55\n",
        "20261222,101,6,20,35,1.0,120,90,55\n",
        "20261222,101,7,20,35,1.0,120,90,55\n",
        "20261222,101,8,20,35,1.0,120,90,55\n",
        "20261222,101,9,20,35,1.0,120,90,55\n",
        "20261222,101,10,20,35,1.0,120,90,55\n",
        "20261222,101,11,20,35,1.0,120,90,55\n",
        "20261222,101,12,20,35,1.0,120,90,55\n",
        "20261222,101,13,20,35,1.0,120,90,55\n",
        "20261222,101,14,20,35,1.0,120,90,55\n",
        "20261222,101,15,20,35,1.0,120,90,55\n",
        "20261222,101,16,20,35,1.0,120,90,55\n",
        "20261222,101,17,20,35,1.0,120,90,55\n",
        "20261222,101,18,20,35,1.0,120,90,55\n",
        "20261222,101,19,20,35,1.0,120,90,55\n",
        "20261222,101,20,20,35,1.0,120,90,55\n",
        "20261222,101,21,20,35,1.0,120,90,55\n",
        "20261222,101,22,20,35,1.0,120,90,55\n",
        "20261222,101,23,20,35,1.0,120,90,55\n",
        "20261222,101,24,20,35,1.0,120,90,55\n",
        NULL
    };
    if (!createSampleFile(DATA, samples)) return 0;
    if (!createSampleFile(IMPORT, batch))
        fputs("Cannot create import.csv\n", stderr);
    return 1;
}

/* C7  裴兴潞 20250617207  责任模块：采样管理、控制台与组装
   AI 生成菜单、校验、增删改查和提交逻辑。人工独立编写及改写未登记。 */

const char *const siteName[SITES] = {"北门","图书馆","操场","宿舍区"};


int validDate(int date)
{
    static const int last[] = {0,31,28,31,30,31,30,31,31,30,31,30,31};
    if (date < 20260301 || date > 20301231) return 0;
    int year = date/10000, month = date/100%100, day = date%100;
    if (month < 1 || month > 12 || day < 1) return 0;
    int days = last[month];
    if (month == 2 && year%4 == 0 && (year%100 != 0 || year%400 == 0))
        days++;
    return day <= days;
}

int locate(const Book *b, int date, int site, int hour)
{
    for (int i=0; i<b->n; i++) {
        const Sample *p = &b->row[i];
        if (p->date==date && p->site==site && p->hour==hour) return i;
    }
    return -1;
}

Result change(Book *b, Sample x, int op)
{
    if (!validDate(x.date) || x.site<FIRST || x.site>=FIRST+SITES ||
        x.hour<1 || x.hour>24 || op<1 || op>3) return BAD;
    int k = locate(b,x.date,x.site,x.hour);
    if (op==1) {
        if (k>=0) return DUP;
        if (b->n==CAP) return FULL;
        b->row[b->n++] = x;
    } else {
        if (k<0) return MISS;
        if (op==2) b->row[k] = x;
        else b->row[k] = b->row[--b->n];
    }
    return OK;
}

/* 读到超长行时把余下字符一并丢弃，避免它们变成下一条命令。 */
/* C7  关智文 20250617231  责任模块：统计与分级
   AI 生成分段表、统计函数及边界判断。人工独立编写及改写未登记。 */

const char *const item[N] = {"SO2","NO2","CO","O3","PM10","PM2.5"};
const char *const level[] = {"NA","一级 优","二级 良","三级 轻度污染",
                              "四级 中度污染","五级 重度污染","六级 严重污染"};
const char *const color[] = {"NA","绿色","黄色","橙色","红色","紫色","褐红色"};
/* GB 3095-2026 表1，过渡阶段二级日限值。CO 统一放大十倍。 */
const int limit[N] = {150,80,40,160,120,60};

/* 最后一步才修约。余数等于一半时，保留偶数。 */
static int rounded(int sum, int n)
{
    int q = sum/n, r = sum%n;
    return q + (2*r > n || (2*r == n && q%2));
}

/* HJ 633-2026 表3，使用日报列。浓度修约和分指数进位是两件事。 */
int subIndex(int p, int c)
{
    static const int score[] = {0,50,100,150,200,300,400,500};
    static const int bp[N][8] = {
        {0,50,150,475,800,1600,2100,2620},
        {0,40,80,180,280,565,750,940},
        {0,20,40,140,240,360,480,600},
        {0,100,160,215,265,800},
        {0,50,120,250,350,420,500,600},
        {0,35,60,115,150,250,350,500}
    };
    if (p < 0 || p >= N || c < 0) return NA;
    int end = p == O3 ? 5 : 7;
    for (int i = 1; i <= end; i++) {
        if (c <= bp[p][i]) {
            int span = bp[p][i] - bp[p][i-1];
            int rise = (c-bp[p][i-1]) * (score[i]-score[i-1]);
            return score[i-1] + (rise+span-1)/span;
        }
    }
    return score[end];
}

/* 依时标而非文件顺序建窗。用交叉相乘比较两个未修约的均值。 */
static void ozone(const int hours[], int len, Daily *d)
{
    int best = 0, size = 0;
    for (int end = 8; end <= len; end++) {
        int sum = 0, n = 0;
        for (int h = end-8; h < end; h++) {
            if (hours[h] == NA) continue;
            sum += hours[h];
            n++;
        }
        if (n < 6) continue;
        d->count[O3]++;
        if (size == 0 || sum*size > best*n) {
            best = sum;
            size = n;
            d->peakEnd = end;
        }
    }
    d->c[O3] = size ? rounded(best,size) : NA;
    /* HJ 663-2026 6.1.2：不足14窗但日最大值超限时仍有效。 */
    if (d->count[O3] < 14 && d->c[O3] <= limit[O3])
        d->c[O3] = NA;
}

void summarize(const Book *b, int date, int site, Daily *d)
{
    int sum[N] = {0}, hours[24];
    *d = (Daily){.date=date, .site=site, .aqi=NA};
    for (int i=0; i<24; i++) hours[i] = NA;
    for (int i=0; i<b->n; i++) {
        const Sample *x = &b->row[i];
        if (x->date != date || x->site != site) continue;
        d->rows++;
        hours[x->hour-1] = x->v[O3];
        for (int p=0; p<N; p++) {
            if (p == O3 || x->v[p] == NA) continue;
            sum[p] += x->v[p];
            d->count[p]++;
        }
    }
    ozone(hours,24,d);
    int missing = 0, top = 0;
    for (int p=0; p<N; p++) {
        if (p != O3)
            d->c[p] = d->count[p] >= 20 ? rounded(sum[p],d->count[p]) : NA;
        d->iaqi[p] = subIndex(p,d->c[p]);
        if (d->c[p] == NA) missing++;
        if (d->c[p] > limit[p]) d->alarm |= 1<<p;
        if (d->iaqi[p] > top) top = d->iaqi[p];
    }
    if (missing && top <= 100) return;    /* HJ 633 5.3.1 */
    d->aqi = top;
    if (top == 0) return;                 /* 全零数据留待核查 */
    d->grade = 1 + (top>50) + (top>100) + (top>150) + (top>200) + (top>300);
    for (int p=0; p<N; p++)
        if (top > 50 && d->iaqi[p] == top) d->primary |= 1<<p;
}

/* C7  刘浩龙 20250617232  责任模块：CSV、预警明细与报表
   AI 生成解析、持久化、输出逻辑。人工独立编写及改写未登记。 */

#define HEAD "date,site,hour,SO2,NO2,CO,O3,PM10,PM2.5"

static int digits(const char *s, int max)
{
    if (!*s || strspn(s,"0123456789")!=strlen(s)) return -2;
    errno = 0;
    long x = strtol(s,NULL,10);
    return errno || x>max ? -2 : (int)x;
}

/* 只接收固定九列，不吞掉空单元格。CO 的小数位直接转成整数。 */
Result parseRow(char *line, Sample *x)
{
    char *s[9] = {line};
    for (int i=1; i<9; i++) {
        char *cut = strchr(s[i-1],',');
        if (!cut) return BAD;
        *cut = 0;
        s[i] = cut+1;
    }
    if (strchr(s[8],',') || strlen(s[0])!=8 || strlen(s[1])!=3 || strlen(s[2])>2) return BAD;
    x->date = digits(s[0],20301231);
    x->site = digits(s[1],FIRST+SITES-1);
    x->hour = digits(s[2],24);
    if (!validDate(x->date) || x->site<FIRST || x->hour<1) return BAD;
    int seen=0;
    for (int p=0; p<N; p++) {
        char *v=s[p+3];
        if (!strcmp(v,"NA")) { x->v[p]=NA; continue; }
        if (p==CO) {
            char *pt=strchr(v,'.');
            if (!pt || strlen(pt+1)!=1 || digits(pt+1,9)<0) return BAD;
            *pt=0;
            int whole=digits(v,999);
            if (whole<0) return BAD;
            x->v[p]=whole*10+(pt[1]-'0');
        } else {
            x->v[p]=digits(v,9999);
            if (x->v[p]<0) return BAD;
        }
        seen++;
    }
    return seen ? OK : BAD;
}

/* 两种入口共用同一套行校验。调用后不再使用传入的文件流。 */
Result readCsv(FILE *f, Book *b, int batch, int *badLine)
{
    if (badLine) *badLine=0;
    if (!f) return IOERR;
    int before=b->n, line=0, len=0, ch;
    char buf[192];
    Result r=OK;
    /* 逐字节识别 NUL 和长行。文件结束前最后一行也可没有换行符。 */
    do {
        ch=fgetc(f);
        if (ch==EOF && !len) break;
        if (ch=='\n' || ch==EOF) {
            line++;
            if (len && buf[len-1]=='\r') len--;
            buf[len]=0;
            if (line==1) {
                char *s=buf;
                if (!strncmp(s,"\xef\xbb\xbf",3)) s+=3;
                if (strcmp(s,HEAD)) r=BAD;
            } else {
                Sample x;
                r=parseRow(buf,&x);
                if (r==OK) r=change(b,x,1);
            }
            len=0;
        } else if (ch==0 || len>=(int)sizeof buf-1) {
            line++;
            r=BAD;
        } else buf[len++]=(char)ch;
    } while (ch!=EOF && r==OK);
    if (ferror(f)) r=IOERR;
    if (fclose(f)) r=IOERR;
    if (!line || (r==OK && batch && before==b->n)) r=BAD;
    if (r!=OK) {
        if (badLine) *badLine=line ? line : 1;
        b->n=before;
        printf("第 %d 行附近读入失败，整批撤销\n",line ? line : 1);
    }
    return r;
}

Result loadRows(const char *file, Book *b)
{
    return readCsv(fopen(file,"rb"),b,!strcmp(file,IMPORT),NULL);
}

static void value(FILE *f, int p, int c)
{
    if (c==NA) fputs("NA",f);
    else if (p==CO) fprintf(f,"%d.%d",c/10,c%10);
    else fprintf(f,"%d",c);
}

static void writeRow(FILE *f, const Sample *x)
{
    fprintf(f,"%d,%d,%d",x->date,x->site,x->hour);
    for (int p=0; p<N; p++) {
        fputc(',',f);
        value(f,p,x->v[p]);
    }
    fputc('\n',f);
}

void showRow(const Sample *x) { writeRow(stdout,x); }

static int finish(FILE *f)
{
    int bad=ferror(f);
    return fclose(f)!=0 || bad;
}

static int replace(const char *tmp, const char *path)
{
    /* 不依赖系统能否覆盖同名文件。备份未处理时拒绝继续写。 */
    char bak[256];
    int n=snprintf(bak,sizeof bak,"%s.bak",path);
    if (n<0 || n>=(int)sizeof bak) return 0;
    FILE *f=fopen(bak,"rb");
    if (f) {
        fclose(f);
        printf("存在备份 %s ，请先核对主表与备份\n",bak);
        return 0;
    }
    f=fopen(path,"rb");
    if (!f) return rename(tmp,path)==0;
    if (fclose(f)!=0 || rename(path,bak)!=0) return 0;
    if (rename(tmp,path)!=0) {
        if (rename(bak,path)!=0) printf("请从 %s 恢复原文件\n",bak);
        return 0;
    }
    if (remove(bak)!=0) printf("新文件已写入，请检查备份 %s\n",bak);
    return 1;
}

Result saveRows(const Book *b)
{
    FILE *f=fopen(DATA ".tmp","w");
    if (!f) return IOERR;
    fprintf(f,HEAD "\n");
    for (int i=0; i<b->n; i++) writeRow(f,&b->row[i]);
    if (finish(f) || !replace(DATA ".tmp",DATA)) {
        remove(DATA ".tmp");
        return IOERR;
    }
    return OK;
}

static void names(FILE *f, int mask)
{
    int first=1;
    for (int p=0; p<N; p++) {
        if (!(mask & (1<<p))) continue;
        if (!first) fputc('+',f);
        fputs(item[p],f);
        first=0;
    }
    if (first) fputs("无",f);
}

static const char *status(const Daily *d)
{
    if (d->alarm) return "超标";
    if (!d->grade) return d->aqi==0 ? "全零待核" : "数据不足";
    return "未超标";
}

void showDaily(const Daily *d, int detail)
{
    printf("%d %-6s %2d行  AQI ",d->site,siteName[d->site-FIRST],d->rows);
    value(stdout,-1,d->aqi);
    if (d->grade) {
        printf("  %s  首要 ",level[d->grade]);
        names(stdout,d->primary);
    }
    int missing=0;
    for (int p=0; p<N; p++) if (d->c[p]==NA) missing |= 1<<p;
    if (missing) { printf("  缺测 "); names(stdout,missing); }
    printf("  %s",status(d));
    if (d->alarm) { printf(" "); names(stdout,d->alarm); }
    puts("");
    if (!detail) return;
    printf("日期 %d  颜色 %s  O3 按有效窗口计数，其他按小时计数\n",d->date,color[d->grade]);
    for (int p=0; p<N; p++) {
        printf("%-6s 有效%2d  浓度 ",item[p],d->count[p]);
        value(stdout,p,d->c[p]);
        printf("  分指数 ");
        value(stdout,-1,d->iaqi[p]);
        printf("  限值 ");
        value(stdout,p,limit[p]);
        printf(" %s",p==CO ? "mg/m3" : "ug/m3");
        if (d->alarm & (1<<p)) {
            printf("  超出 ");
            value(stdout,p,d->c[p]-limit[p]);
        }
        puts("");
    }
    if (d->c[O3]!=NA) printf("O3 最大窗口结束时刻 %d 时\n",d->peakEnd);
}

/* 预警表和图形界面共用排序，显示两位小数时按半值取偶。 */
int nextWarning(const Daily *d, int left, int *hundredths)
{
    int k=-1;
    for (int p=0; p<N; p++) {
        if (!(left & (1<<p))) continue;
        if (k<0 || d->c[p]*limit[k]>d->c[k]*limit[p]) k=p;
    }
    if (k<0) return -1;
    int amount=(d->c[k]-limit[k])*100;
    int q=amount/limit[k], r=amount%limit[k];
    if (2*r>limit[k] || (2*r==limit[k] && q%2)) q++;
    *hundredths=q;
    return k;
}

static void warnings(FILE *f, const Daily *d)
{
    int left=d->alarm;
    while (left) {
        int q=0, k=nextWarning(d,left,&q);
        if (k<0) break;
        fprintf(f,"%d,%d,%s,%s,",d->date,d->site,siteName[d->site-FIRST],item[k]);
        value(f,k,d->c[k]); fputc(',',f);
        value(f,k,limit[k]); fputc(',',f);
        int delta=d->c[k]-limit[k];
        value(f,k,delta);
        fprintf(f,",%s,%d.%02d,%d\n",k==CO?"mg/m3":"ug/m3",q/100,q%100,d->iaqi[k]);
        left &= ~(1<<k);
    }
}

Result exportDay(const Daily days[], int n)
{
    FILE *f=fopen(REPORT ".tmp","w");
    if (!f) return IOERR;
    FILE *w=fopen(WARN ".tmp","w");
    if (!w) { fclose(f); remove(REPORT ".tmp"); return IOERR; }
    fprintf(f,"日期,站号,点位,小时行数");
    for (int p=0; p<N; p++)
        fprintf(f,",%s(%s),%s分指数,%s有效%s",item[p],p==CO?"mg/m3":"ug/m3",
                item[p],item[p],p==O3?"窗":"小时");
    fprintf(f,",O3峰窗结束时,AQI,级别与类别,颜色,首要污染物,评价,超标项\n");
    fprintf(w,"日期,站号,点位,指标,浓度,过渡二级限值,超出量,单位,超标倍数,分指数\n");
    for (int i=0; i<n; i++) {
        const Daily *d=days+i;
        fprintf(f,"%d,%d,%s,%d",d->date,d->site,siteName[d->site-FIRST],d->rows);
        for (int p=0; p<N; p++) {
            fputc(',',f); value(f,p,d->c[p]);
            fputc(',',f); value(f,-1,d->iaqi[p]);
            fprintf(f,",%d",d->count[p]);
        }
        fputc(',',f); value(f,-1,d->c[O3]==NA ? NA : d->peakEnd);
        fputc(',',f); value(f,-1,d->aqi);
        fprintf(f,",%s,%s,",level[d->grade],color[d->grade]);
        if (d->grade) names(f,d->primary); else fputs("NA",f);
        fprintf(f,",%s,",status(d));
        if (d->grade) names(f,d->alarm); else fputs("NA",f);
        fputc('\n',f);
        warnings(w,d);
    }
    int bad=finish(f);
    if (finish(w) || bad || !replace(REPORT ".tmp",REPORT) || !replace(WARN ".tmp",WARN)) {
        remove(REPORT ".tmp");
        remove(WARN ".tmp");
        puts("请关闭报表后重新导出两表，勿混用不同批次");
        return IOERR;
    }
    puts("已导出站点日报和超标明细，编码 GBK");
    return OK;
}

static Book current, draft;
static int readLine(const char *prompt, char *s, int len)
{
    int ch;
    printf("%s",prompt);
    fflush(stdout);
    if (!fgets(s,len,stdin)) return 0;
    if (!strchr(s,'\n') && !feof(stdin)) {
        while ((ch=getchar())!='\n' && ch!=EOF) {}
        s[0]=0;
    }
    s[strcspn(s,"\r\n")]=0;
    return 1;
}

static int number(const char *prompt, size_t width)
{
    char s[64], *end;
    if (!readLine(prompt,s,sizeof s) || !*s || strspn(s,"0123456789")!=strlen(s))
        return -1;
    /* 先数位数。转成整数后就分不清 0101 和 101 了。 */
    if (strlen(s) > width) return -1;
    errno = 0;
    long v = strtol(s,&end,10);
    return errno || *end || v>99999999 ? -1 : (int)v;
}

static Result edit(int op)
{
    char s[192];
    Sample x = {0};
    Result r;
    draft = current;
    if (op==5) {
        r = loadRows(IMPORT,&draft);
        if (r==OK) printf("待提交 %d 行\n",draft.n-current.n);
    } else {
        if (op==3) {
            x.date = number("日期 YYYYMMDD > ", 8);
            x.site = number("站号 > ", 3);
            x.hour = number("小时 > ", 2);
            if (!validDate(x.date) || x.site<FIRST || x.site>=FIRST+SITES || x.hour<1 || x.hour>24)
                return BAD;
            int i = locate(&current,x.date,x.site,x.hour);
            if (i<0) return MISS;
            showRow(&current.row[i]);
            if (number("确认删除输入 1 > ", 1)!=1) {puts("已取消"); return OK;}
        } else {
            puts("日期,站号,小时,SO2,NO2,CO,O3,PM10,PM2.5  缺测填 NA");
            if (!readLine("采样 > ",s,sizeof s) || parseRow(s,&x)!=OK) return BAD;
        }
        r = change(&draft,x,op);
    }
    if (r!=OK) return r;
    if (saveRows(&draft)!=OK) return IOERR;
    current = draft;
    printf("已保存，共 %d 行\n",current.n);
    return OK;
}

static Result query(int op)
{
    Daily days[SITES];
    int date = number("日期 YYYYMMDD > ", 8);
    if (!validDate(date)) return BAD;
    if (op==4 || op==7) {
        int site = number("站号 101~104 > ", 3);
        if (site<FIRST || site>=FIRST+SITES) return BAD;
        if (op==4) {
            int n=0;
            puts("日期,站号,小时,SO2,NO2,CO,O3,PM10,PM2.5");
            for (int h=1; h<=24; h++) {
                int i = locate(&current,date,site,h);
                if (i>=0) { showRow(&current.row[i]); n++; }
            }
            printf("共 %d 行\n",n);
        } else {
            summarize(&current,date,site,&days[0]);
            showDaily(&days[0],1);
        }
        return OK;
    }
    int warned=0, unknown=0;
    printf("%d  点位日报  GB 3095-2026 过渡阶段二级\n",date);
    for (int i=0; i<SITES; i++) {
        summarize(&current,date,FIRST+i,&days[i]);
        showDaily(&days[i],0);
        warned += days[i].alarm!=0;
        unknown += days[i].grade==0;
    }
    printf("超标 %d 站，未定级 %d 站\n",warned,unknown);
    if (op==8) return exportDay(days,SITES);
    return OK;
}

int runProgram(void)
{
    current.n=0;
    const char *msg[] = {"","格式、日期或数值不合法","同站同日同小时重复",
                         "采样表已满","找不到原记录","读写失败，请检查路径或文件占用"};
    puts("C7 空气质量日报与超标预警    第11组    教学模拟");
    puts("101 北门   102 图书馆   103 操场   104 宿舍区");
    puts("20260301~20301231  时标 1~24  CO 用 mg/m3 一位小数，其余用 ug/m3 整数");
    Result r = loadRows(DATA,&current);
    if (r!=OK) {
        printf("%s。停止写入，请检查工作目录中的 " DATA "\n",msg[r]);
    } else {
        printf("载入 %d 行。演示日期 20261220、20261221\n",current.n);
        puts("1 新增   2 修改   3 删除   4 查原始值   5 导入待导入表");
        puts("6 日报   7 明细   8 导出   9 帮助       0 退出");
        for (;;) {
            int op = number("选择 > ", 1);
            if (!op || (op<0 && (feof(stdin) || ferror(stdin)))) break;
            if (op>=1 && op<=5 && op!=4) r = edit(op);
            else if (op==4 || (op>=6 && op<=8)) r = query(op);
            else if (op==9) {
                puts("1 新增 / 2 按原键整行修改 / 3 确认删除 / 4 按站查小时 / 5 整批导入");
                puts("6 全站日报 / 7 单站明细 / 8 覆盖导出日报和预警 / 0 退出");
                puts("例 20261222,101,1,18,28,0.7,80,54,30");
                continue;
            } else { puts("请输入 0 到 9 的菜单编号"); continue; }
            if (r!=OK) printf("%s。操作未完成\n",msg[r]);
        }
        puts("已退出");
        r=OK;
    }
    return r==OK ? 0 : 1;
}


#include <windowsx.h>
enum {WIDTH=1360,HEIGHT=840,LEFT=244,BODY=1082,ALIGN_C=1,ALIGN_R=2};
enum {HOME,DETAIL,WARNINGS,SAMPLES,GUIDE};
enum {IC_HOME,IC_DOC,IC_WARN,IC_GRID,IC_HELP,IC_DATE,IC_PIN,IC_SAVE,IC_UPLOAD,IC_FOLD,IC_LEFT,IC_RIGHT,IC_ADD,IC_X,IC_REFRESH,IC_CHECK,IC_AIR,IC_DOWN,IC_LINE,IC_TRASH};
enum {OFF,CALENDAR,CREATE_ROW,EDIT_ROW,DELETE_ROW,ERROR_BOX,CONFIRM_IMPORT,CONFIRM_EXPORT,EXPORT_OK};
enum {PASTE=1,CANCEL,SAVE,DEMO1,DEMO2,SHOW_FIRST,OPEN_DIR,FOLDER,RELOAD,PREV,PICKDAY,NEXT,EXPORT,GO_DETAIL,GO_RAW,LOAD,MISSING,MORE,BACK,ADD,NAV=30,STATION=40,SERIES=50,FILTER=60,WARNING_INFO=70,ROW_EDIT=100,ROW_REMOVE=130,ROW_ADD=160};
enum {GRAY=0x607583,PAPER=0xffffff,GREEN=0x08775e,INK=0x173341,RED=0xbc3838,MINT=0xdaf6ed,EDGE=0xdce6ea,DARK=0x103440,BG=0xf2f6f8,PALE=0xf1f7f8,DIM=0x748792};

const wchar_t *strf(const wchar_t *fmt,...);
const wchar_t *valueText(int p,int v);
const wchar_t *itemList(int mask);
const wchar_t *dayText(int ymd);
static COLORREF ink(int c);
static HFONT font(int size,int bold);
void text(int x,int y,int w,int h,int size,int bold,int color,int align,const wchar_t *s);
void box(int x,int y,int w,int h,int radius,int fill,int outline);
void dot(int x,int y,int r,int fill);
void line(int x,int y,int u,int v,int thick,int color);
void polygon(const int vertices[][2],int n,int color);
void fade(int x,int y,int w,int h,int a,int b);
static void ring(int x,int y,int r,int color);
void icon(int id,int x,int y,int color);
void hit(int id,int x,int y,int w,int h);
static int target(int x,int y);
void button(int id,int x,int y,int w,int h,int sym,const wchar_t *s,int kind);
void panel(int x,int y,int w,int h);
void tag(int x,int y,int w,int fg,int bg,const wchar_t *s);
static void update(void);
static void showNotice(const wchar_t *s);
static void layout(void);
static void dialog(int state,const wchar_t *s);
static void overlay(void);
void drawMain(void);
static int changed(void);
static void commit(int ymd,int s,int h);
static void pasteRow(void);
static void saveForm(void);
static void loadBatch(void);
static void action(int id);
static LRESULT CALLBACK proc(HWND hw,UINT msg,WPARAM wp,LPARAM lp);
static int runWindow(HINSTANCE instance,HINSTANCE last,LPWSTR args,int show);
void drawSites(void);
static void tree(int x,int y,int r,int c);
static void building(int x,int y,int cols,int rows,int light,int shadow);
static void campus(int x,int y);
static void feature(void);
static void measures(void);
static void curve(void);
void drawOverview(void);
void drawDaily(void);
static void pager(int count,int per);
int sampleHours(int *a);
void drawSamples(void);
void drawWarnings(void);
void drawHelp(void);
int main(void);

/* C7 图形版  20250617207 裴兴潞，主窗口、表单及菜单操作。
   AI 生成图形交互与数据连接代码。人工独立编写和改写未登记。 */

HWND window;
HDC canvas;
Book book;
static Book saved;
Daily day[SITES];
int page, station=2, date=20261220, series=O3, modal, pageNo, filterSite=-1;
int mouseX=-1, mouseY=-1, hover, onlyMissing, totalPages, totalWarnings, warnedSites;
int warningSite[8];
static int markedHour, pressed, width, height, ox, oy;
static HWND field[9];
static HFONT editFont;
static wchar_t notice[220], issue[200], prompt[240], folder[MAX_PATH];
static wchar_t inputPath[MAX_PATH];
static HBITMAP buffer;
static HFONT fonts[104][2];
static RECT areas[260];
static int order[260], used;

const wchar_t *const sites[]={L"北门",L"图书馆",L"操场",L"宿舍区"};
const wchar_t *const pollutants[]={L"SO₂",L"NO₂",L"CO",L"O₃",L"PM₁₀",L"PM₂.₅"};
const wchar_t *const units[]={L"μg/m³",L"μg/m³",L"mg/m³",L"μg/m³",L"μg/m³",L"μg/m³"};
const wchar_t *const grades[]={L"未定级",L"优",L"良",L"轻度污染",L"中度污染",L"重度污染",L"严重污染"};
const int gradeDot[]={0x90a1ac,0x24ad78,0xeab427,0xf08839,0xdf5352,0x9752ab,0x842443};
const int gradeInk[]={GRAY,0x08754e,0x926509,0xbc4a0b,0xb02f2f,0x7d348e,0x841d3c};
const int gradeFill[]={0xe9eff2,0xdaf6e8,0xfff3c9,0xffe6ce,0xffe1e3,0xf3def9,0xffdbe5};

const wchar_t *strf(const wchar_t *fmt,...)
{
    /* 一次绘制里有几处需要同时格式化站号、日期和数值。 */
    static wchar_t s[24][256];
    static int i;
    i=(i+1)%24;
    va_list ap;
    va_start(ap,fmt);
    vswprintf(s[i],256,fmt,ap);
    va_end(ap);
    s[i][255]=0;
    return s[i];
}
const wchar_t *valueText(int p,int v)
{
    if (v<0) return L"NA";
    return p==CO ? strf(L"%d.%d",v/10,v%10) : strf(L"%d",v);
}
const wchar_t *itemList(int mask)
{
    wchar_t s[80]=L"";
    for (int p=0;p<N;p++) {
        if (mask & (1<<p)) {
            if (*s) wcscat(s,L"、");
            wcscat(s,pollutants[p]);
        }
    }
    return *s ? strf(L"%ls",s) : L"无";
}
const wchar_t *dayText(int ymd)
{
    return strf(L"%04d-%02d-%02d",ymd/10000,ymd/100%100,ymd%100);
}
static COLORREF ink(int c)
{
    return RGB((c>>16)&255,(c>>8)&255,c&255);
}
static HFONT font(int size,int bold)
{
    return CreateFontW(-size,0,0,0,bold?650:400,FALSE,FALSE,FALSE,DEFAULT_CHARSET,
        OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,ANTIALIASED_QUALITY,DEFAULT_PITCH,L"Microsoft YaHei UI");
}
void text(int x,int y,int w,int h,int size,int bold,int color,int align,const wchar_t *s)
{
    if (!fonts[size][bold]) fonts[size][bold]=font(2*size,bold);
    HFONT prev=SelectObject(canvas,fonts[size][bold]);
    SetTextColor(canvas,ink(color));
    RECT r={x*2,y*2,2*(x+w),2*(y+h)};
    DrawTextW(canvas,s,-1,&r,DT_SINGLELINE|DT_VCENTER|DT_NOPREFIX|DT_END_ELLIPSIS|
        (align==ALIGN_C ? DT_CENTER : align==ALIGN_R ? DT_RIGHT : DT_LEFT));
    SelectObject(canvas,prev);
}
void box(int x,int y,int w,int h,int radius,int fill,int outline)
{
    if (w<=0 || h<=0) return;
    HPEN pen=CreatePen(PS_SOLID,2,ink(outline<0?fill:outline));
    HBRUSH b=CreateSolidBrush(ink(fill));
    HGDIOBJ oldP=SelectObject(canvas,pen),oldB=SelectObject(canvas,b);
    RoundRect(canvas,x*2+1,y*2+1,2*(x+w),2*(y+h),radius*4,radius*4);
    SelectObject(canvas,oldP);SelectObject(canvas,oldB);
    DeleteObject(pen); DeleteObject(b);
}
void dot(int x,int y,int r,int fill)
{
    HBRUSH b=CreateSolidBrush(ink(fill));
    HGDIOBJ oldB=SelectObject(canvas,b),oldP=SelectObject(canvas,GetStockObject(NULL_PEN));
    Ellipse(canvas,(x-r)*2,(y-r)*2,2*(x+r),2*(y+r));
    SelectObject(canvas,oldP);SelectObject(canvas,oldB); DeleteObject(b);
}
void line(int x,int y,int u,int v,int thick,int color)
{
    HPEN pen=CreatePen(PS_SOLID,thick*2,ink(color));
    HGDIOBJ old=SelectObject(canvas,pen);
    MoveToEx(canvas,x*2,y*2,NULL);LineTo(canvas,u*2,v*2);
    SelectObject(canvas,old);DeleteObject(pen);
}
void polygon(const int vertices[][2],int n,int color)
{
    POINT pt[110];
    for (int i=0;i<n;i++) pt[i]=(POINT){2*vertices[i][0],2*vertices[i][1]};
    HBRUSH b=CreateSolidBrush(ink(color));
    HGDIOBJ oldB=SelectObject(canvas,b),oldP=SelectObject(canvas,GetStockObject(NULL_PEN));
    Polygon(canvas,pt,n);
    SelectObject(canvas,oldP);SelectObject(canvas,oldB); DeleteObject(b);
}
void fade(int x,int y,int w,int h,int a,int b)
{
    TRIVERTEX v[2]={{2*x,2*y,((a>>16)&255)<<8,((a>>8)&255)<<8,(a&255)<<8,0},
        {2*(x+w),2*(y+h),((b>>16)&255)<<8,((b>>8)&255)<<8,(b&255)<<8,0}};
    GRADIENT_RECT g={0,1};
    GradientFill(canvas,v,2,&g,1,GRADIENT_FILL_RECT_V);
}
static void ring(int x,int y,int r,int color)
{
    HPEN pen=CreatePen(PS_SOLID,4,ink(color));
    HGDIOBJ old=SelectObject(canvas,pen),br=SelectObject(canvas,GetStockObject(NULL_BRUSH));
    Ellipse(canvas,2*(x-r),2*(y-r),2*(x+r),2*(y+r));
    SelectObject(canvas,br);SelectObject(canvas,old);DeleteObject(pen);
}
/* 24 像素的导航符号，坐标以中心为原点。 */
void icon(int id,int x,int y,int color)
{
#define L1(a,b,c,d) line(x+(a),y+(b),x+(c),y+(d),2,color)
    switch (id) {
    case IC_HOME:
        for (int i=-1;i<=1;i+=2) for (int j=-1;j<=1;j+=2)
            box(x+i*5-4,y+j*5-4,8,8,2,color,-1);
        break;
    case IC_DATE:case IC_GRID:case IC_DOC:
        L1(-9,-7,9,-7);L1(-9,-7,-9,9);L1(9,-7,9,9);L1(-9,9,9,9);
        if (id==IC_DATE) {
            L1(-5,-10,-5,-5);L1(5,-10,5,-5);L1(-9,-2,9,-2);
            dot(x-4,y+3,1,color);dot(x+1,y+3,1,color);
        } else if (id==IC_GRID) {
            L1(-9,-2,9,-2);L1(-9,4,9,4);L1(-3,-2,-3,9);
        } else {L1(-5,-2,5,-2);L1(-5,3,2,3);}
        break;
    case IC_WARN:
        L1(0,-10,-10,8);L1(-10,8,10,8);L1(10,8,0,-10);
        L1(0,-3,0,1);dot(x,y+5,1,color);break;
    case IC_HELP:
        ring(x,y,9,color);dot(x,y-4,1,color);L1(0,0,0,5);break;
    case IC_PIN:
        ring(x,y-3,6,color);dot(x,y-3,2,color);L1(-5,1,0,9);L1(5,1,0,9);break;
    case IC_SAVE:case IC_UPLOAD:
        L1(-8,4,-8,8);L1(-8,8,8,8);L1(8,8,8,4);L1(0,-9,0,3);
        if(id==IC_SAVE){L1(-5,-2,0,3);L1(5,-2,0,3);}
        else {L1(-5,-4,0,-9);L1(5,-4,0,-9);}break;
    case IC_FOLD:
        L1(-9,-7,-3,-7);L1(-3,-7,0,-4);L1(0,-4,9,-4);L1(9,-4,9,8);
        L1(9,8,-9,8);L1(-9,8,-9,-7);L1(-9,0,9,0);break;
    case IC_LEFT:case IC_RIGHT:{
        int d=id==IC_RIGHT ? 1 : -1;
        L1(-3*d,-6,3*d,0);L1(3*d,0,-3*d,6);break;}
    case IC_ADD:L1(-7,0,7,0);L1(0,-7,0,7);break;
    case IC_X:L1(-5,-5,5,5);L1(-5,5,5,-5);break;
    case IC_REFRESH:
        L1(-8,0,-3,-6);L1(-3,-6,3,-6);L1(3,-6,8,-1);L1(8,-6,8,-1);L1(8,-1,3,-1);
        L1(8,2,3,7);L1(3,7,-4,7);L1(-4,7,-8,3);L1(-8,3,-8,8);L1(-8,3,-3,3);break;
    case IC_CHECK:L1(-7,0,-2,5);L1(-2,5,8,-6);break;
    case IC_AIR:
        for(int i=0;i<3;i++){
            int y0=y+7*i-7;
            for (int j=-12;j<12;j++){
                double a=(j+i*3)*0.20;
                line(x+j,y0+(int)round(2*sin(a)),x+j+1,y0+(int)round(2*sin(a+0.20)),2,color);
            }
        }
        break;
    case IC_DOWN:L1(-5,-2,0,3);L1(0,3,5,-2);break;
    case IC_LINE:L1(-9,5,-4,-1);L1(-4,-1,1,3);L1(1,3,9,-6);break;
    case IC_TRASH:L1(-8,-5,8,-5);L1(-3,-8,3,-8);L1(-6,-4,-5,8);L1(-5,8,5,8);L1(5,8,6,-4);break;
    default:break;
    }
#undef L1
}
void hit(int id,int x,int y,int w,int h)
{
    areas[id]=(RECT){x,y,x+w,y+h};
    order[used++]=id;
}
static int target(int x,int y)
{
    POINT pt={x,y};
    for (int i=used-1;i>=0;i--)
        if (PtInRect(areas+order[i],pt)) return order[i];
    return 0;
}
void button(int id,int x,int y,int w,int h,int sym,const wchar_t *s,int kind)
{
    int hot=hover==id, c=kind==1 || kind==3 ? PAPER:kind==2 ? GREEN:INK;
    if (kind==1) box(x,y,w,h,9,hot?0x006159:GREEN,-1);
    else if (kind==3) box(x,y,w,h,9,hot?0xa3302a:RED,-1);
    else if (kind==0) box(x,y,w,h,9,hot?MINT:PAPER,hot?GREEN:EDGE);
    else if (hot) box(x,y,w,h,8,MINT,-1);
    if(sym>=0) icon(sym,x+(*s?21:w/2),y+h/2,c);
    int dx=sym>=0?24:0;
    if (*s) text(x+dx,y,w-dx,h,15,1,c,ALIGN_C,s);
    hit(id,x,y,w,h);
}
void panel(int x,int y,int w,int h)
{
    box(x,y+2,w,h,15,0xe8eff0,-1);
    box(x,y,w,h,15,PAPER,EDGE);
}
void tag(int x,int y,int w,int fg,int bg,const wchar_t *s)
{
    box(x,y,w,28,8,bg,-1);text(x,y,w,28,14,1,fg,ALIGN_C,s);
}

static void update(void)
{
    totalWarnings=warnedSites=0;
    for(int i=0;i<4;i++){
        summarize(&book,date,FIRST+i,day+i);
        if(day[i].alarm)warnedSites++;
        for(int p=0;p<N;p++)if(day[i].alarm&(1<<p))totalWarnings++;
    }
    InvalidateRect(window,NULL,FALSE);
}
static void showNotice(const wchar_t *s)
{
    swprintf(notice,220,L"%ls",s);
    SetTimer(window,1,4500,NULL);
}
static void layout(void)
{
    RECT r;GetClientRect(window,&r);
    width=r.right;height=r.bottom;
    if(width<1||height<1)return;
    if(width>height*19/10)width=height*19/10;
    if(height>width*3/4)height=width*3/4;
    ox=(r.right-width)/2;oy=(r.bottom-height)/2;
    HFONT prev=editFont;
    editFont=font(19*height/HEIGHT,0);
    for(int i=0;i<9;i++){
        int x=modal==CALENDAR?477:372+i%3*216;
        int y=modal==CALENDAR?390:290+i/3*95;
        MoveWindow(field[i],ox+x*width/WIDTH,oy+y*height/HEIGHT,
            (modal==CALENDAR?406:185)*width/WIDTH,38*height/HEIGHT,TRUE);
        SendMessageW(field[i],WM_SETFONT,(WPARAM)editFont,TRUE);
    }
    if(prev)DeleteObject(prev);
}
static void dialog(int state,const wchar_t *s)
{
    modal=state;hover=pressed=0;issue[0]=0;
    swprintf(prompt,240,L"%ls",s);
    int count=state==CALENDAR?1:state==CREATE_ROW||state==EDIT_ROW?9:0;
    for(int i=0;i<9;i++){
        ShowWindow(field[i],SW_HIDE);
        SendMessageW(field[i],EM_SETREADONLY,state==EDIT_ROW&&i<3,0);
    }
    if(count){
        layout();
        int k=locate(&book,date,FIRST+station,markedHour);
        for(int i=0;i<count;i++){
            const wchar_t *v=i==0?strf(L"%d",date):i==1?strf(L"%d",FIRST+station):
                i==2?strf(L"%d",markedHour):state==EDIT_ROW&&k>=0?valueText(i-3,book.row[k].v[i-3]):L"";
            SetWindowTextW(field[i],v);ShowWindow(field[i],SW_SHOW);
        }
        int focus=count==1?0:3;
        SetFocus(field[focus]);SendMessageW(field[focus],EM_SETSEL,0,-1);
    }else SetFocus(window);
    InvalidateRect(window,NULL,FALSE);
}
static void overlay(void)
{
    used=0;
    HDC tmp=CreateCompatibleDC(canvas);
    HBITMAP image=CreateCompatibleBitmap(canvas,1,1);
    HGDIOBJ old=SelectObject(tmp,image);
    SetPixel(tmp,0,0,ink(DARK));
    AlphaBlend(canvas,0,0,WIDTH*2,HEIGHT*2,tmp,0,0,1,1,(BLENDFUNCTION){AC_SRC_OVER,0,100,0});
    SelectObject(tmp,old);DeleteObject(image);DeleteDC(tmp);
    if(modal==CREATE_ROW||modal==EDIT_ROW){
        box(334,165,692,528,19,PAPER,-1);
        text(372,184,520,42,24,1,INK,0,modal==EDIT_ROW?L"修改小时采样":L"新增小时采样");
        const wchar_t *labels[]={L"日期   YYYYMMDD",L"站号   101–104",L"时刻   1–24",L"SO₂   μg/m³",L"NO₂   μg/m³",L"CO   mg/m³",L"O₃   μg/m³",L"PM₁₀   μg/m³",L"PM₂.₅   μg/m³"};
        for(int i=0;i<9;i++)text(372+i%3*216,252+i/3*95,200,32,16,1,GRAY,0,labels[i]);
        text(372,538,619,36,15,0,GRAY,0,L"CO 保留一位小数，其余浓度填非负整数。缺测填 NA，至少填写一项。");
        text(372,576,622,33,15,1,RED,0,issue);
        button(PASTE,372,624,151,43,-1,L"粘贴整行 CSV",0);
        button(CANCEL,735,624,108,43,-1,L"取消",0);
        button(SAVE,856,624,133,43,IC_CHECK,L"保存",1);
    }else if(modal==CALENDAR){
        box(430,240,500,370,19,PAPER,-1);
        text(476,265,388,44,23,1,INK,0,L"切换监测日期");
        text(476,327,420,39,16,0,GRAY,0,L"输入八位日期，范围 20260301 至 20301231");
        button(DEMO1,476,449,120,38,-1,L"12 月 20 日",0);
        button(DEMO2,603,449,120,38,-1,L"12 月 21 日",0);
        button(SHOW_FIRST,733,449,149,38,-1,L"最近采样日",0);
        text(476,501,423,28,15,0,RED,0,issue);
        button(CANCEL,644,541,109,42,-1,L"取消",0);
        button(SAVE,766,541,118,42,-1,L"查看",1);
    }else{
        box(361,286,638,279,18,PAPER,-1);
        text(397,312,560,39,23,1,modal==DELETE_ROW||modal==ERROR_BOX?RED:INK,0,
             modal==DELETE_ROW?L"确认删除采样？":modal==CONFIRM_IMPORT?L"确认导入":modal==CONFIRM_EXPORT?L"导出两张报表":modal==EXPORT_OK?L"已导出到数据目录":L"操作未完成");
        text(397,371,575,35,17,0,INK,0,prompt);
        text(397,414,575,35,15,0,GRAY,0,modal==DELETE_ROW?L"删除后会重新计算本站日报，操作无法撤销。":modal==CONFIRM_IMPORT?L"数据已完成校验。确认后写入小时采样表。":modal==CONFIRM_EXPORT?L"同名报表将被替换。请先关闭已打开的 CSV 文件。":modal==EXPORT_OK?L"daily.csv 和 alerts.csv 均使用 GBK 编码。":L"请核对文件、数据和目录写入权限。");
        button(CANCEL,713,486,104,43,-1,modal==ERROR_BOX||modal==EXPORT_OK?L"关闭":L"取消",0);
        if(modal!=ERROR_BOX)button(modal==EXPORT_OK?OPEN_DIR:SAVE,829,486,132,43,-1,modal==DELETE_ROW?L"确认删除":modal==EXPORT_OK?L"打开目录":L"确认",modal==DELETE_ROW?3:1);
    }
}
void drawMain(void)
{
    used=0;
    box(0,0,WIDTH,HEIGHT,0,BG,-1);fade(0,0,210,HEIGHT,DARK,0x072633);
    box(23,26,44,44,13,0x78e4c4,-1);icon(IC_AIR,45,48,DARK);
    text(79,20,128,34,22,1,PAPER,0,L"清风校园");
    text(80,53,124,20,12,1,0x8bc4c1,0,L"CAMPUS AIR");
    const wchar_t *titles[]={L"监测总览",L"站点日报",L"超标预警",L"采样管理",L"使用说明"};
    text(29,110,150,29,13,1,0x80a8b0,0,L"工作台");
    for(int i=0;i<5;i++){
        int y=i==4?648:152+i*61,c=page==i?DARK:0xd9ecec;
        if(page==i||hover==NAV+i)box(15,y,180,49,10,page==i?0x83e4c6:0x194856,-1);
        icon(i,42,y+24,c);text(68,y,109,49,17,1,c,0,titles[i]);
        if(i==WARNINGS&&totalWarnings){
            box(156,y+12,29,25,11,0xfbc88c,-1);
            text(156,y+12,29,25,14,1,DARK,1,strf(L"%d",totalWarnings));
        }
        hit(NAV+i,15,y,180,49);
    }
    icon(IC_FOLD,42,729,0xb6d9d4);text(68,706,116,46,16,0,hover==FOLDER?PAPER:0xb6d9d4,0,L"数据目录");
    hit(FOLDER,20,706,169,46);
    line(24,771,186,771,1,0x31535c);
    dot(34,811,5,0x78e4c4);text(49,792,150,38,15,0,0xbcdbdd,0,L"教学模拟  ·  11 组");
    box(210,0,1150,80,0,PAPER,-1);line(210,80,1360,80,1,EDGE);
    text(LEFT,13,157,54,26,1,INK,0,titles[page]);
    text(387,19,378,46,16,0,GRAY,0,L"空气质量日报与超标预警");
    button(RELOAD,820,19,43,42,IC_REFRESH,L"",0);
    button(PREV,880,19,42,42,IC_LEFT,L"",0);
    button(PICKDAY,927,19,182,42,IC_DATE,dayText(date),0);
    button(NEXT,1114,19,42,42,IC_RIGHT,L"",0);
    button(EXPORT,1173,19,159,42,IC_SAVE,L"导出报表",1);
    switch(page){
    case HOME:drawOverview();break;
    case DETAIL:drawDaily();break;
    case WARNINGS:drawWarnings();break;
    case SAMPLES:drawSamples();break;
    default:drawHelp();
    }
    text(LEFT,815,728,34,15,1,notice[0]?GREEN:GRAY,0,*notice?notice:strf(L"本地采样  %d 条      /      当日超标  %d 站      /      预警  %d 项",book.n,warnedSites,totalWarnings));
    text(990,815,342,34,14,0,GRAY,2,L"GB 3095—2026   ·   过渡阶段二级");
    if(modal)overlay();
}
static void fail(const wchar_t *s){dialog(ERROR_BOX,s);}
static int changed(void)
{
    saved.n=0;
    if(loadRows(DATA,&saved)!=OK||saved.n!=book.n||
       memcmp(saved.row,book.row,book.n*sizeof(Sample))){
        fail(L"主表已变化或不可读。请先点击日期左侧的刷新按钮。");
        return 1;
    }
    return 0;
}
static void commit(int ymd,int s,int h)
{
    if(changed())return;
    if(saveRows(&draft)!=OK){fail(L"保存失败。请检查文件占用以及是否存在未处理的 .bak 备份。");return;}
    book=draft;date=ymd;station=s;onlyMissing=0;pageNo=(h-1)/10;
    dialog(OFF,L"");showNotice(strf(L"已保存，共 %d 条采样",book.n));update();
}
static void pasteRow(void)
{
    if(!OpenClipboard(window))return;
    HANDLE h=GetClipboardData(CF_UNICODETEXT);
    const wchar_t *clip=h?GlobalLock(h):NULL;
    wchar_t s[200]=L"";
    if(clip&&wcslen(clip)<199)wcscpy(s,clip);
    if(clip)GlobalUnlock(h);
    CloseClipboard();
    size_t n=wcslen(s);
    while(n&&(s[n-1]=='\r'||s[n-1]=='\n'))s[--n]=0;
    wchar_t *v[9]={s};
    for(int i=1;i<9;i++){
        wchar_t *comma=wcschr(v[i-1],L',');
        if(!comma)goto bad;
        *comma=0;v[i]=comma+1;
    }
    if(wcschr(v[8],L','))goto bad;
    for(int i=0;i<9;i++){
        wchar_t key[32];GetWindowTextW(field[i],key,32);
        if(wcslen(v[i])>18||(modal==EDIT_ROW&&i<3&&wcscmp(v[i],key)))goto bad;
    }
    for(int i=0;i<9;i++)SetWindowTextW(field[i],v[i]);
    issue[0]=0;return;
bad:wcscpy(issue,L"需要九列英文逗号分隔的数据，修改时前三列应与原记录一致。");
}
static void saveForm(void)
{
    if(modal==CONFIRM_IMPORT){
        Sample x=draft.row[book.n];commit(x.date,x.site-FIRST,x.hour);return;
    }
    if(modal==CONFIRM_EXPORT){
        if(changed())return;
        if(exportDay(day,SITES)!=OK)fail(L"导出失败。请关闭文件并重新导出两表，避免混用不同批次。");
        else dialog(EXPORT_OK,strf(L"%ls    站点日报 4 行，超标明细 %d 行",dayText(date),totalWarnings));
        return;
    }
    if(modal==DELETE_ROW){
        Sample x={date,FIRST+station,markedHour,{0}};
        draft=book;
        if(change(&draft,x,3)==OK)commit(date,station,markedHour);
        return;
    }
    wchar_t w[32];char row[210]={0};
    for(int i=0;i<9;i++){
        GetWindowTextW(field[i],w,32);
        if(modal==CALENDAR){
            int d=(int)wcstol(w,NULL,10);
            if(wcslen(w)!=8||wcsspn(w,L"0123456789")!=8||!validDate(d)){
                wcscpy(issue,L"请输入范围内的八位有效日期");return;
            }
            date=d;pageNo=0;dialog(OFF,L"");update();return;
        }
        if(!*w||wcsspn(w,L"0123456789.NA")!=wcslen(w)){
            wcscpy(issue,L"请填写全部字段，缺测填大写 NA。");SetFocus(field[i]);return;
        }
        if(i)strcat(row,",");
        for(size_t j=0;w[j];j++)row[strlen(row)]=(char)w[j];
    }
    Sample x;
    if(parseRow(row,&x)!=OK){
        wcscpy(issue,L"请核对日期、站号、时刻与浓度格式，CO 必须保留一位小数。");return;
    }
    draft=book;
    Result r=change(&draft,x,modal==EDIT_ROW?2:1);
    if(r!=OK){wcscpy(issue,r==DUP?L"同站同日同小时已有记录，请改用修改。":L"采样表已满或记录无效。");return;}
    commit(x.date,x.site-FIRST,x.hour);
}
static void loadBatch(void)
{
    OPENFILENAMEW of={0};
    of.lStructSize=sizeof of;of.hwndOwner=window;of.lpstrFilter=L"小时采样表 (*.csv)\0*.csv\0";
    of.lpstrFile=inputPath;of.nMaxFile=MAX_PATH;of.lpstrInitialDir=folder;
    inputPath[0]=0;of.Flags=OFN_NOCHANGEDIR|OFN_FILEMUSTEXIST;
    if(!GetOpenFileNameW(&of))return;
    int bad=0;draft=book;
    Result r=readCsv(_wfopen(inputPath,L"rb"),&draft,1,&bad);
    if(r!=OK){fail(strf(L"第 %d 行附近%ls，整批未写入。",bad,r==DUP?L"记录重复":r==FULL?L"超出容量":L"格式有误或文件不可读"));return;}
    dialog(CONFIRM_IMPORT,strf(L"即将新增 %d 条记录。保存后共 %d 条。",draft.n-book.n,draft.n));
}


static void action(int id)
{
    notice[0]=0;
    if(id==CANCEL)dialog(0,L"");
    else if(id==SAVE)saveForm();
    else if(id==PASTE)pasteRow();
    else if(id==FOLDER||id==OPEN_DIR){
        dialog(0,L"");ShellExecuteW(window,L"open",folder,NULL,NULL,SW_SHOWNORMAL);
    }else if(id>=NAV&&id<=NAV+GUIDE){page=id-NAV;pageNo=0;onlyMissing=0;filterSite=-1;}
    else if(id>=STATION&&id<STATION+4){station=id-STATION;pageNo=0;}
    else if(id>=SERIES&&id<SERIES+6)series=id-SERIES;
    else if(id>=FILTER&&id<FILTER+5){filterSite=id-FILTER-1;pageNo=0;}
    else if(id>=WARNING_INFO&&id<WARNING_INFO+8){station=warningSite[id-WARNING_INFO];page=DETAIL;}
    else if(id==GO_DETAIL)page=DETAIL;
    else if(id==GO_RAW){page=SAMPLES;pageNo=0;onlyMissing=0;}
    else if(id==PREV||id==NEXT){
        int d=date;
        do{d+=id==NEXT?1:-1;}while(!validDate(d)&&d>=20260301&&d<=20301231);
        if(validDate(d))date=d;else showNotice(L"已到适用日期边界");
        pageNo=0;
    }else if(id==PICKDAY)dialog(CALENDAR,L"");
    else if(id==DEMO1||id==DEMO2||id==SHOW_FIRST){
        date=id==DEMO2?20261221:20261220;
        if(id==SHOW_FIRST&&book.n){
            date=book.row[0].date;
            for(int i=1;i<book.n;i++)if(book.row[i].date>date)date=book.row[i].date;
        }
        pageNo=0;dialog(0,L"");
    }else if(id==EXPORT)dialog(CONFIRM_EXPORT,strf(L"将导出 %ls 的四站日报及 %d 条预警。",dayText(date),totalWarnings));
    else if(id==RELOAD){
        draft.n=0;
        if(loadRows(DATA,&draft)==OK){book=draft;showNotice(L"已重新读取小时采样表");}
        else fail(L"读取失败，已保留原有显示数据。");
    }else if(id==LOAD)loadBatch();
    else if(id==MISSING){onlyMissing=!onlyMissing;pageNo=0;}
    else if(id==MORE&&pageNo+1<totalPages)pageNo++;
    else if(id==BACK&&pageNo>0)pageNo--;
    else if(id==ADD||id>ROW_ADD){
        markedHour=id==ADD?1:id-ROW_ADD;
        if(id==ADD)while(markedHour<24&&locate(&book,date,FIRST+station,markedHour)>=0)markedHour++;
        dialog(CREATE_ROW,L"");
    }else if(id>ROW_REMOVE){
        markedHour=id-ROW_REMOVE;
        dialog(DELETE_ROW,strf(L"%ls    %ls    第 %d 小时的六项采样将一起删除。",dayText(date),sites[station],markedHour));
    }else if(id>ROW_EDIT){
        markedHour=id-ROW_EDIT;dialog(EDIT_ROW,L"");
    }
    update();
}
static LRESULT CALLBACK proc(HWND hw,UINT msg,WPARAM wp,LPARAM lp)
{
    switch(msg){
    case WM_CREATE:{
        window=hw;
        HDC dc=GetDC(hw);canvas=CreateCompatibleDC(dc);
        buffer=CreateCompatibleBitmap(dc,2*WIDTH,2*HEIGHT);ReleaseDC(hw,dc);
        SelectObject(canvas,buffer);SetBkMode(canvas,TRANSPARENT);
        for(int i=0;i<9;i++){
            field[i]=CreateWindowExW(WS_EX_CLIENTEDGE,L"EDIT",L"",WS_CHILD|WS_TABSTOP|ES_CENTER|ES_AUTOHSCROLL,
                0,0,10,10,hw,(HMENU)(INT_PTR)(400+i),GetModuleHandleW(NULL),NULL);
            SendMessageW(field[i],EM_SETLIMITTEXT,18,0);
        }
        layout();update();return 0;}
    case WM_SIZE:if(wp!=SIZE_MINIMIZED){layout();InvalidateRect(hw,NULL,FALSE);}return 0;
    case WM_GETMINMAXINFO:
        ((MINMAXINFO*)lp)->ptMinTrackSize=(POINT){930,605};return 0;
    case WM_ERASEBKGND:return 1;
    case WM_PAINT:{
        PAINTSTRUCT ps;
        HDC dc=BeginPaint(hw,&ps);
        drawMain();
        if(ox||oy)FillRect(dc,&ps.rcPaint,(HBRUSH)GetStockObject(WHITE_BRUSH));
        SetStretchBltMode(dc,HALFTONE);SetBrushOrgEx(dc,0,0,NULL);
        StretchBlt(dc,ox,oy,width,height,canvas,0,0,2*WIDTH,2*HEIGHT,SRCCOPY);
        EndPaint(hw,&ps);return 0;}
    case WM_LBUTTONDOWN:case WM_LBUTTONUP:case WM_MOUSEMOVE:{
        if(!width||!height)return 0;
        int y=mouseY;
        mouseX=(GET_X_LPARAM(lp)-ox)*WIDTH/width;mouseY=(GET_Y_LPARAM(lp)-oy)*HEIGHT/height;
        int id=target(mouseX,mouseY);
        if(msg==WM_MOUSEMOVE){
            TRACKMOUSEEVENT tr={sizeof tr,TME_LEAVE,hw,0};TrackMouseEvent(&tr);
            SetCursor(LoadCursor(NULL,id?IDC_HAND:IDC_ARROW));
            if(id!=hover||(page==HOME&&(mouseY>555||y>555)))InvalidateRect(hw,NULL,FALSE);
            hover=id;
        }else if(msg==WM_LBUTTONDOWN){pressed=id;SetCapture(hw);}
        else{ReleaseCapture();if(id&&pressed==id)action(id);pressed=0;}
        return 0;}
    case WM_MOUSELEAVE:hover=0;mouseX=mouseY=-1;InvalidateRect(hw,NULL,FALSE);return 0;
    case WM_MOUSEWHEEL:
        if(!modal&&(page==SAMPLES||page==WARNINGS))action(GET_WHEEL_DELTA_WPARAM(wp)>0?BACK:MORE);
        return 0;
    case WM_TIMER:KillTimer(hw,1);notice[0]=0;InvalidateRect(hw,NULL,FALSE);return 0;
    case WM_DESTROY:
        DeleteDC(canvas);DeleteObject(buffer);DeleteObject(editFont);
        for(int i=0;i<104;i++)for(int j=0;j<2;j++)if(fonts[i][j])DeleteObject(fonts[i][j]);
        PostQuitMessage(0);return 0;
    }
    return DefWindowProcW(hw,msg,wp,lp);
}
static int runWindow(HINSTANCE instance,HINSTANCE last,LPWSTR args,int show)
{
    (void)last;(void)args;

    DWORD len=GetModuleFileNameW(NULL,folder,MAX_PATH);
    if(!len||len>=MAX_PATH)return 1;
    wchar_t *slash=wcsrchr(folder,L'\\');
    if(!slash)return 1;
    *slash=0;
    if(!SetCurrentDirectoryW(folder)||!prepareFiles()||loadRows(DATA,&book)!=OK){
        MessageBoxW(NULL,L"请检查程序目录的写入权限和 samples.csv 的格式。",L"清风校园",MB_ICONERROR);return 1;
    }
    WNDCLASSW cls={0};
    cls.hInstance=instance;cls.lpfnWndProc=proc;cls.lpszClassName=L"C7CampusAir";
    cls.hCursor=LoadCursor(NULL,IDC_ARROW);cls.hIcon=LoadIcon(NULL,IDI_APPLICATION);
    RegisterClassW(&cls);
    RECT desk;SystemParametersInfoW(SPI_GETWORKAREA,0,&desk,0);
    int w=desk.right-desk.left,h=desk.bottom-desk.top;
    double k=fmin(1.15,fmin((w-52.)/WIDTH,(h-72.)/HEIGHT));
    RECT r={0,0,(int)(WIDTH*k),(int)(HEIGHT*k)};
    AdjustWindowRect(&r,WS_OVERLAPPEDWINDOW,FALSE);
    int a=r.right-r.left,b=r.bottom-r.top;
    HWND hw=CreateWindowW(cls.lpszClassName,L"清风校园    |    空气质量日报与超标预警",WS_OVERLAPPEDWINDOW|WS_CLIPCHILDREN,
        desk.left+(w-a)/2,desk.top+(h-b)/2,a,b,NULL,NULL,instance,NULL);
    if(!hw)return 1;
    ShowWindow(hw,show);
    MSG m;
    while(GetMessageW(&m,NULL,0,0)>0){
        if(m.message==WM_KEYDOWN){
            if(m.wParam==VK_ESCAPE&&modal){action(CANCEL);continue;}
            if(m.wParam==VK_RETURN&&(modal==CALENDAR||modal==CREATE_ROW||modal==EDIT_ROW)){action(SAVE);continue;}
            if(m.wParam==VK_TAB&&(modal==CREATE_ROW||modal==EDIT_ROW)){
                int start=modal==EDIT_ROW?3:0;
                int next=GetDlgCtrlID(GetFocus())-400+(GetKeyState(VK_SHIFT)<0?-1:1);
                if(next>8)next=start;
                if(next<start)next=8;
                SetFocus(field[next]);SendMessageW(field[next],EM_SETSEL,0,-1);continue;
            }
        }
        TranslateMessage(&m);DispatchMessageW(&m);
    }
    return 0;
}

/* 20250617231 关智文，站点日报、逐时折线和有效性显示。
   AI 生成监测视图与绘制代码。人工改写未登记。 */

void drawSites(void)
{
    for (int i=0;i<SITES;i++) {
        const Daily *d=day+i;
        int x=LEFT+i*277, g=d->grade, active=station==i;
        int bg=active?0xeffbf8:hover==STATION+i?0xf9fffe:PAPER;
        box(x,103,263,89,13,bg,active?GREEN:hover==STATION+i?0x89bdb7:EDGE);
        if (active) box(x+1,104,261,87,12,bg,GREEN);
        icon(IC_PIN,x+26,130,active?GREEN:GRAY);
        text(x+45,113,102,34,18,1,INK,0,sites[i]);
        text(x+19,148,136,28,14,0,GRAY,0,strf(L"%d 号站   ·   %d 小时",i+FIRST,d->rows));
        text(x+144,111,100,37,29,1,INK,2,valueText(-1,d->aqi));
        int dlen=33+(int)wcslen(grades[g])*14;
        dot(x+258-dlen,162,5,gradeDot[g]);
        text(x+140,148,104,28,14,1,gradeInk[g],2,grades[g]);
        hit(STATION+i,x,103,263,89);
    }
}
/* 这里的校园轮廓只做背景。站名、颜色、曲线和数字都取自当天记录。 */
static void tree(int x,int y,int r,int c)
{
    line(x,y,x,y-r*2,2,0x337d77);
    dot(x,y-r*2,r,c);
    dot(x+r/2,y-r-r/2,r*2/3,c);
}
static void building(int x,int y,int cols,int rows,int light,int shadow)
{
    int w=cols*9+7;
    box(x,y,w,rows*11+6,0,light,-1);
    box(x+w,y,10,rows*11+6,0,shadow,-1);
    box(x-1,y-2,w+12,3,0,shadow,-1);
    for (int i=0;i<cols;i++)
        for(int j=0;j<rows;j++)
            box(x+i*9+4,y+j*11+4,5,7,0,shadow,-1);
}
static void campus(int x,int y)
{
    int old=SaveDC(canvas);
    HRGN mask=CreateRoundRectRgn(2*x,2*y,2*(x+523),2*(y+267),58,58);
    SelectClipRgn(canvas,mask);DeleteObject(mask);
    fade(x,y,523,190,0xc0ebe9,0xf5fbec);
    dot(x+413,y+63,37,0xfdf6cf);
    for(int j=0;j<3;j++) {
        int a=x+235+j*87, v=y+42+(j==1?23:0);
        box(a,v,44,6,3,0xecfcf8,-1); dot(a+17,v-1,8,0xecfcf8);
        dot(a+26,v+1,6,0xecfcf8);
    }
    const int hill[][2]={{x+114,y+177},{x+236,y+115},{x+260,y+119},{x+305,y+96},
        {x+330,y+105},{x+370,y+85},{x+407,y+103},{x+462,y+71},
        {x+489,y+78},{x+524,y+59},{x+524,y+197},{x+114,y+197}};
    polygon(hill,11,0xa5d8d1);
    const int hill2[][2]={{x+149,y+186},{x+226,y+142},{x+258,y+140},{x+310,y+116},
        {x+371,y+143},{x+425,y+104},{x+485,y+119},{x+524,y+85},{x+524,y+191}};
    polygon(hill2,9,0x75bdb7);
    for(int a=229;a<524;a+=16)dot(x+a,y+161-(a%9),17,0x60b1a3);
    building(x+276,y+132,6,4,0xe8f7ed,0x7eb9b8);
    building(x+401,y+119,7,5,0xe6f5ee,0x62a5a9);
    building(x+309,y+125,10,5,0xfffaeb,0x71a4a4);
    box(x+340,y+96,34,80,0,0xfff9e7,-1);box(x+374,y+96,10,79,0,0x55969a,-1);
    for (int i=0;i<3;i++) box(x+344+i*10,y+125,5,44,0,0x45868a,-1);
    box(x+336,y+95,52,4,1,0x31767f,-1);
    const int roof[][2]={{x+335,y+95},{x+359,y+78},{x+388,y+95}};
    polygon(roof,3,0x177679);
    line(x+359,y+78,x+359,y+61,1,0x225d6a);
    dot(x+357,y+111,10,0x36797e);dot(x+357,y+111,8,0xfffdf1);
    line(x+357,y+111,x+357,y+105,1,DARK);line(x+357,y+111,x+361,y+113,1,DARK);
    for (int a=209;a<530;a+=14) {
        if (a>326 && a<393) continue;
        int r=7+(a*7%11);
        tree(x+a,y+183,r,a%4==1?0x398f81:0x56aa8e);
    }
    for (int a=241;a<531;a+=28)dot(x+a,y+185,15,0x247e76);
    box(x,y+183,525,85,0,0xf8fffc,-1);
    line(x+30,y+183,x+523,y+183,2,0xceeae2);
    RestoreDC(canvas,old);
}
static void feature(void)
{
    const Daily *d=day+station;
    int x=LEFT,y=212,g=d->grade;
    campus(x,y);
    text(x+25,y+18,200,30,18,1,INK,0,strf(L"%ls   /   AQI",sites[station]));
    text(x+21,y+44,154,85,68,1,INK,0,valueText(-1,d->aqi));
    int offset=d->aqi<0?143:d->aqi<10?79:d->aqi<100?123:165;
    tag(x+offset,y+76,g==1 || g==2 ? 52:90,gradeInk[g],gradeFill[g],grades[g]);
    text(x+26,y+126,198,26,15,0,DARK,0,g?L"首要污染物":L"数据状态");
    text(x+26,y+149,245,30,18,1,INK,0,g?itemList(d->primary):d->rows==0?L"当日未采样":d->aqi==0?L"全零待核":L"有效数据不足");
    int marks[]={0,50,100,150,200,300,500};
    for (int i=0;i<6;i++)box(x+25+79*i,y+210,77,9,4,gradeDot[i+1],-1);
    for (int i=0;i<7;i++)
        text(x+5+79*i,y+223,40,26,13,0,GRAY,1,strf(L"%d",marks[i]));
    if (g) {
        int cursor=x+25+79*(g-1)+76*(d->aqi-marks[g-1])/(marks[g]-marks[g-1]);
        const int tip[][2]={{cursor-6,y+197},{cursor+6,y+197},{cursor,y+206}};
        polygon(tip,3,INK);
    }
}
static void measures(void)
{
    const Daily *d=day+station;
    int x=781,y=212;
    panel(x,y,551,267);
    text(x+23,y+12,278,38,19,1,INK,0,L"污染物日评价");
    button(GO_DETAIL,x+425,y+13,113,33,-1,L"查看日报  ›",2);
    const int seq[]={PM25,PM10,O3,NO2,SO2,CO};
    for(int i=0;i<6;i++) {
        int p=seq[i],v=d->c[p],over=v>limit[p];
        int a=x+24+(i%3)*176, b=y+57+(i/3)*99;
        text(a,b,85,24,16,1,GRAY,0,pollutants[p]);
        if (over) text(a+88,b,56,24,13,1,RED,2,L"超标");
        text(a,b+23,87,39,26,1,INK,0,valueText(p,v));
        text(a+80,b+27,64,32,14,0,GRAY,2,units[p]);
        box(a,b+71,144,6,3,0xe3edef,-1);
        int width=v*108/limit[p];
        if (width>144) width=144;
        if (width>0) box(a,b+71,width,6,3,over?0xf38f43:0x0fa990,-1);
        line(a+108,b+68,a+108,b+79,1,0x617b89);
    }
}
/* 缺时刻保持断线，悬停时只显示这一小时的实测列。 */
static void curve(void)
{
    panel(LEFT,499,BODY,307);
    icon(IC_LINE,274,536,GREEN);
    text(293,515,190,40,19,1,INK,0,L"小时浓度变化");
    text(448,519,225,34,14,0,GRAY,0,strf(L"%ls    %ls",pollutants[series],units[series]));
    int seq[]={PM25,PM10,O3,NO2,SO2,CO};
    for (int i=0;i<6;i++) {
        int p=seq[i],x=833+i*80;
        if(series==p || hover==SERIES+p)box(x,518,73,35,8,series==p?MINT:PALE,-1);
        text(x,518,73,35,15,series==p,series==p?GREEN:GRAY,1,pollutants[p]);
        hit(SERIES+p,x,518,73,35);
    }
    int v[24],a[24],b[24],high=0,count=0;
    for(int i=0;i<24;i++) {
        int k=locate(&book,date,station+FIRST,i+1);
        v[i]=k<0 ? NA:book.row[k].v[series];
        if(v[i]>high)high=v[i];
        if(v[i]!=NA)count++;
    }
    if(!count) {
        text(LEFT,596,BODY,66,19,1,GRAY,1,L"当天没有这项污染物的小时读数");
        button(GO_RAW,708,667,154,42,IC_ADD,L"管理采样",0);
        return;
    }
    int unit=1;
    while(high>40*unit)unit*=10;
    int step=(high+4*unit-1)/(4*unit)*unit;
    if (step==0)step=1;
    int x1=330,x2=1286,y1=579,y2=751;
    for(int i=0;i<5;i++){
        int y=y2-i*43;
        text(248,y-14,67,28,13,0,GRAY,2,valueText(series,i*step));
        line(x1,y,x2,y,1,0xe4eeed);
    }
    for(int i=0;i<24;i++) {
        a[i]=x1+i*(x2-x1)/23;
        b[i]=y2-(y2-y1)*v[i]/(4*step);
        if(i==0 || i==23 || (i+1)%3==0)
            text(a[i]-32,y2+10,64,26,13,0,GRAY,1,strf(L"%02d:00",i+1));
    }
    for(int i=0;i<24;i++) {
        if (v[i]==NA) continue;
        if (i && v[i-1]!=NA) {
            POINT points[4]={{2*a[i-1],2*y2},{2*a[i-1],2*b[i-1]},{2*a[i],2*b[i]},{2*a[i],2*y2}};
            HRGN clip=CreatePolygonRgn(points,4,WINDING);
            SelectClipRgn(canvas,clip);
            fade(x1,y1,x2-x1+1,y2-y1,0xb7ebe1,0xf5fcfa);
            SelectClipRgn(canvas,NULL);DeleteObject(clip);
        }
    }
    for(int i=0;i<24;i++) {
        if (v[i]==NA) continue;
        if(i && v[i-1]!=NA)line(a[i-1],b[i-1],a[i],b[i],3,0x009581);
        dot(a[i],b[i],4,GREEN);dot(a[i],b[i],2,PAPER);
    }
    if (!modal && mouseY>=y1-7 && mouseY<=y2+4 && mouseX>=x1-13 && mouseX<x2+13) {
        int i=((mouseX-x1)*23+478)/956;
        if (i<0 || i>23) return;
        for(int y=y1;y<y2;y+=7)line(a[i],y,a[i],y+3,1,GREEN);
        if(v[i]>=0){dot(a[i],b[i],7,PAPER);dot(a[i],b[i],5,GREEN);}
        int x=a[i]+12;
        if(x>1117)x=a[i]-181;
        int y=v[i]>=0 && b[i]<650 ? 662:585;
        box(x,y,169,66,10,DARK,-1);
        text(x+13,y+4,146,26,14,0,0xc2e3e3,0,strf(L"%ls   %02d:00",sites[station],i+1));
        text(x+13,y+30,146,29,17,1,PAPER,0,v[i]<0?L"缺测":strf(L"%ls  %ls",valueText(series,v[i]),units[series]));
    }
}
void drawOverview(void)
{
    drawSites();
    feature();
    measures();
    curve();
}
void drawDaily(void)
{
    drawSites();
    const Daily *d=day+station;
    panel(LEFT,212,BODY,594);
    text(265,230,260,40,21,1,INK,0,strf(L"%ls  ·  日报明细",sites[station]));
    tag(496,237,112,gradeInk[d->grade],gradeFill[d->grade],
        d->grade?strf(L"%ls  %ls",valueText(-1,d->aqi),grades[d->grade]):d->aqi==0?L"全零待核":L"数据不足");
    button(GO_RAW,1162,229,144,40,IC_GRID,L"查看采样",0);
    text(266,276,790,30,15,0,GRAY,0,strf(L"有效采样行  %d / 24       首要污染物  %ls       超标项  %ls",
        d->rows,d->grade?itemList(d->primary):L"—",itemList(d->alarm)));
    const wchar_t *head[]={L"污染物",L"有效数",L"日评价浓度",L"单位",L"二级限值",L"分指数",L"评价结果"};
    const int xx[]={263,392,542,700,822,973,1122,1308};
    box(258,320,1054,42,7,PALE,-1);
    for(int i=0;i<7;i++)text(xx[i],320,xx[i+1]-xx[i],42,15,1,GRAY,1,head[i]);
    for(int p=0;p<N;p++) {
        int y=362+p*55,missing=d->c[p]==NA,over=d->c[p]>limit[p];
        const wchar_t *cells[]={pollutants[p],strf(L"%d %ls",d->count[p],p==O3?L"窗":L"小时"),
            valueText(p,d->c[p]),units[p],valueText(p,limit[p]),valueText(-1,d->iaqi[p])};
        for (int i=0;i<6;i++)text(xx[i],y,xx[i+1]-xx[i],55,16,i==0||i==2||i==5,INK,1,cells[i]);
        tag(1156,y+13,119,missing?GRAY:over?RED:GREEN,missing?BG:over?gradeFill[4]:MINT,
            missing?L"有效数不足":over?strf(L"超出 %ls",valueText(p,d->c[p]-limit[p])):L"未超标");
        line(265,y+55,1304,y+55,1,EDGE);
    }
    box(262,711,1045,77,10,0xf0f8f7,-1);
    icon(IC_HELP,290,748,GREEN);
    text(313,718,935,28,15,1,GREEN,0,d->c[O3]>=0?
        strf(L"臭氧最高 8 小时均值为 %d μg/m³，峰窗结束于 %02d:00",d->c[O3],d->peakEnd):
        L"臭氧有效窗口不足，不能确定日最大 8 小时均值");
    text(313,747,964,32,14,0,GRAY,0,L"其余五项至少需要 20 个有效小时。缺项时，已有分指数超过 100 的站点仍保留该最大值。");
}

/* 刘浩龙 20250617232 预警和原始记录表，AI 生成，未登记人工改写。 */
static void pager(int count,int per)
{
    totalPages=count?(count+per-1)/per:1;
    if(pageNo>=totalPages)pageNo=totalPages-1;
    text(270,751,500,40,15,0,GRAY,0,strf(L"共 %d 条    ·    第 %d / %d 页",count,pageNo+1,totalPages));
    if(pageNo)button(BACK,1100,751,96,38,-1,L"上一页",0);
    if(pageNo+1<totalPages)button(MORE,1206,751,96,38,-1,L"下一页",0);
}
int sampleHours(int *a)
{
    int n=0;
    for(int h=1;h<=24;h++){
        int k=locate(&book,date,FIRST+station,h),miss=k<0;
        if(k>=0)for(int j=0;j<N;j++)if(book.row[k].v[j]==NA)miss=1;
        if(!onlyMissing||miss)a[n++]=h;
    }
    return n;
}
void drawSamples(void)
{
    drawSites();
    panel(LEFT,212,BODY,594);
    text(264,229,290,44,20,1,INK,0,strf(L"%ls  ·  小时采样",sites[station]));
    button(MISSING,848,230,138,40,-1,onlyMissing?L"显示全部":L"仅看缺测",0);
    button(LOAD,997,230,145,40,IC_UPLOAD,L"导入 CSV",0);
    button(ADD,1154,230,151,40,IC_ADD,L"新增采样",1);
    int hours[24],n=sampleHours(hours);
    pager(n,10);
    box(258,285,1050,38,6,PALE,-1);
    for(int j=0;j<7;j++)text(265+j*119,285,114,38,15,1,GRAY,1,j?pollutants[j-1]:L"时刻");
    text(1112,285,181,38,15,1,GRAY,1,L"操作");
    if(!n)text(LEFT,437,BODY,70,19,1,GREEN,1,L"当天 24 小时均已完整录入");
    for(int i=0;i<10 && i+pageNo*10<n;i++){
        int h=hours[i+pageNo*10],k=locate(&book,date,FIRST+station,h),y=324+i*41;
        text(265,y,114,40,16,1,INK,1,strf(L"%02d:00",h));
        if(k<0){
            text(390,y,700,40,15,0,DIM,1,L"尚未采样");
            button(ROW_ADD+h,1160,y+3,90,34,-1,L"补录",2);
        }else{
            for(int j=0;j<N;j++){
                int v=book.row[k].v[j];
                text(384+j*119,y,114,40,16,0,v<0?RED:INK,1,valueText(j,v));
            }
            button(ROW_EDIT+h,1117,y+3,84,34,-1,L"修改",2);
            text(1214,y,77,40,15,1,RED,1,L"删除");hit(ROW_REMOVE+h,1214,y,77,40);
        }
        line(265,y+40,1300,y+40,1,EDGE);
    }
}
void drawWarnings(void)
{
    panel(LEFT,105,BODY,701);
    text(265,126,656,45,22,1,INK,0,strf(L"%d 个站点超标，共 %d 项预警",warnedSites,totalWarnings));
    for(int i=-1;i<4;i++)button(FILTER+i+1,265+(i+1)*124,191,114,38,-1,i<0?L"全部站点":sites[i],i==filterSite);
    text(935,190,360,40,15,0,GRAY,2,L"站内按超标倍数从高到低排列");
    int ids[24],ps[24],qs[24],n=0;
    for(int i=0;i<4;i++)if(filterSite<0||filterSite==i){
        int left=day[i].alarm;
        while(left){
            int p=nextWarning(day+i,left,qs+n);
            if(p<0)break;
            ids[n]=i;ps[n++]=p;left&=~(1<<p);
        }
    }
    pager(n,8);
    const wchar_t *names[]={L"站点",L"污染物",L"浓度",L"单位",L"限值",L"超出量",L"超标倍数",L"分指数",L"追溯"};
    box(258,255,1050,46,6,PALE,-1);
    for(int j=0;j<9;j++)text(260+j*116,255,115,46,15,1,GRAY,1,names[j]);
    if(!n)text(LEFT,410,BODY,80,19,1,GRAY,1,L"没有已确认的超标项，请在日报中核对缺测情况");
    for(int i=0;i<8&&i+8*pageNo<n;i++){
        int k=i+8*pageNo,s=ids[k],p=ps[k],q=qs[k],y=302+i*54,v=day[s].c[p];
        const wchar_t *cells[]={sites[s],pollutants[p],valueText(p,v),units[p],valueText(p,limit[p]),valueText(p,v-limit[p]),strf(L"%d.%02d",q/100,q%100),valueText(-1,day[s].iaqi[p])};
        for(int j=0;j<8;j++)text(260+j*116,y,115,54,16,j==0||j==5,j==5?RED:INK,1,cells[j]);
        button(WARNING_INFO+i,1196,y+9,96,36,-1,L"日报  ›",2);
        warningSite[i]=s;
        line(269,y+53,1299,y+53,1,EDGE);
    }
}
void drawHelp(void)
{
    panel(LEFT,105,BODY,701);
    const wchar_t *head[]={L"查看日报",L"补录与更正",L"批量导入",L"保存和导出",L"评价口径",L"项目说明"};
    const wchar_t *desc[]={
        L"点击顶部日期或左右箭头切换自然日。选择站点和指标，鼠标移到曲线上查看各小时读数。",
        L"进入采样管理。时刻为 1 至 24，缺测填 NA。修改已有记录时保留日期、站号和小时。",
        L"选择import.csv，首行须与小时采样表相同。任一行非法或重复时整批撤销。",
        L"修改后自动写入本地。导出会更新目录中的站点日报和超标明细。请勿与控制台同时编辑。",
        L"采用 GB 3095—2026 过渡阶段二级限值。CO 为 mg/m³，其余为 μg/m³。仅使用教学模拟数据。",
        L"物联网工程 B252  第11组   裴兴潞 · 关智文 · 刘浩龙    AI 生成程序与演示样本，人工改写未登记。"};
    for(int i=0;i<6;i++){
        text(277,135+i*105,940,34,19,1,GREEN,0,head[i]);
        text(277,174+i*105,1025,36,17,0,INK,0,desc[i]);
    }
    button(FOLDER,270,741,185,42,IC_FOLD,L"打开数据目录",0);
}

// 本地课堂演示账号，只控制界面入口，不保护磁盘上的 CSV 文件。
enum { LOGIN_USER=501, LOGIN_PASS, LOGIN_HINT };
static HFONT loginBody,loginTitle;
static HWND loginItem(HWND dlg,LPCWSTR type,LPCWSTR label,int id,DWORD style,
                      int x,int y,int w,int h,HFONT face)
{
    HWND item=CreateWindowExW(0,type,label,
        WS_CHILD|WS_VISIBLE|style,x,y,w,h,dlg,(HMENU)(INT_PTR)id,GetModuleHandleW(NULL),NULL);
    SendMessageW(item,WM_SETFONT,(WPARAM)face,TRUE);
    return item;
}

static void paintLogin(HWND dlg,HDC dc)
{
    HDC prev=canvas;
    canvas=CreateCompatibleDC(dc);
    HBITMAP bmp=CreateCompatibleBitmap(dc,1520,928);
    HGDIOBJ old=SelectObject(canvas,bmp);
    SetBkMode(canvas,TRANSPARENT);
    box(0,0,760,464,0,PAPER,-1);
    fade(0,0,360,240,0xe3faf4,0xc0ebe9);
    campus(-153,203); box(360,0,400,464,0,PAPER,-1);
    box(0,386,360,78,0,DARK,-1);
    box(32,38,42,42,13,GREEN,-1);
    icon(IC_AIR,53,59,PAPER);
    text(86,38,244,42,15,1,GREEN,0,L"C A M P U S   A I R");
    text(32,102,310,64,43,1,DARK,0,L"清风校园");
    text(34,170,310,30,18,0,0x296061,0,L"空气质量日报与超标预警");
    for(int i=0;i<4;i++){
        int x=22+84*i;
        dot(x+4,425,3,0x83e4c6);
        text(x+14,406,67,38,14,0,0xe4faf5,0,sites[i]);
    }
    text(412,45,300,46,29,1,DARK,0,L"用户登录");
    text(413,94,300,26,15,0,GRAY,0,L"登录后查看校园各站点的空气质量");
    for(int i=0;i<2;i++){
        int y=146+i*94;
        text(412,y,290,24,15,1,INK,0,i?L"密码":L"用户名");
        int focus=GetFocus()==GetDlgItem(dlg,i?LOGIN_PASS:LOGIN_USER);
        box(412,y+30,296,46,9,PAPER,focus?GREEN:0xc9d9db);
    }
    SetStretchBltMode(dc,HALFTONE);SetBrushOrgEx(dc,0,0,NULL);
    StretchBlt(dc,0,0,760,464,canvas,0,0,1520,928,SRCCOPY);
    SelectObject(canvas,old);DeleteObject(bmp);DeleteDC(canvas);canvas=prev;
}
static INT_PTR CALLBACK loginProc(HWND dlg,UINT msg,WPARAM wp,LPARAM lp)
{
    switch(msg){
    case WM_INITDIALOG:{
        SetWindowTextW(dlg,L"清风校园 | 用户登录");
        RECT r={0,0,760,464},desk;
        AdjustWindowRectEx(&r,GetWindowLongW(dlg,GWL_STYLE),FALSE,GetWindowLongW(dlg,GWL_EXSTYLE));
        SystemParametersInfoW(SPI_GETWORKAREA,0,&desk,0);
        int w=r.right-r.left,h=r.bottom-r.top;
        SetWindowPos(dlg,NULL,(desk.left+desk.right-w)/2,(desk.top+desk.bottom-h)/2,w,h,SWP_NOZORDER);
        loginBody=font(17,0);loginTitle=font(18,1);
        HWND user=loginItem(dlg,L"EDIT",L"",LOGIN_USER,WS_TABSTOP|ES_AUTOHSCROLL,425,188,270,24,loginBody);
        HWND pass=loginItem(dlg,L"EDIT",L"",LOGIN_PASS,WS_TABSTOP|ES_AUTOHSCROLL|ES_PASSWORD,425,282,270,24,loginBody);
        SendMessageW(user,EM_SETLIMITTEXT,63,0);SendMessageW(pass,EM_SETLIMITTEXT,63,0);
        loginItem(dlg,L"STATIC",L"",LOGIN_HINT,0,412,326,296,26,loginBody);
        loginItem(dlg,L"BUTTON",L"登录",IDOK,WS_TABSTOP|BS_OWNERDRAW,412,360,296,48,loginTitle);
        SendMessageW(dlg,DM_SETDEFID,IDOK,0);
        SetFocus(user);return FALSE;
    }
    case WM_ERASEBKGND:return TRUE;
    case WM_PAINT:{
        PAINTSTRUCT ps;HDC dc=BeginPaint(dlg,&ps);
        paintLogin(dlg,dc);EndPaint(dlg,&ps);return TRUE;
    }
    case WM_DRAWITEM:{
        DRAWITEMSTRUCT *b=(DRAWITEMSTRUCT*)lp;
        HDC dc=b->hDC;
        int savedDC=SaveDC(dc);
        FillRect(dc,&b->rcItem,GetStockObject(WHITE_BRUSH));
        HBRUSH bg=CreateSolidBrush(ink((b->itemState&ODS_SELECTED)?DARK:GREEN));
        SelectObject(dc,bg);SelectObject(dc,GetStockObject(NULL_PEN));
        RoundRect(dc,0,0,296,48,18,18);
        SetBkMode(dc,TRANSPARENT);SetTextColor(dc,ink(PAPER));SelectObject(dc,loginTitle);
        SetTextAlign(dc,TA_CENTER|TA_TOP); TextOutW(dc,148,12,L"登  录",4);
        if(b->itemState&ODS_FOCUS){RECT r={6,6,290,42};DrawFocusRect(dc,&r);}
        RestoreDC(dc,savedDC);DeleteObject(bg);return TRUE;
    }
    case WM_CTLCOLORDLG:return (INT_PTR)GetStockObject(WHITE_BRUSH);
    case WM_CTLCOLORSTATIC:
        SetTextColor((HDC)wp,ink(GetDlgCtrlID((HWND)lp)==LOGIN_HINT?RED:GREEN));
        SetBkColor((HDC)wp,RGB(255,255,255));
        return (INT_PTR)GetStockObject(WHITE_BRUSH);
    case WM_CLOSE:EndDialog(dlg,IDCANCEL);return TRUE;
    case WM_COMMAND:
        if(HIWORD(wp)==EN_SETFOCUS||HIWORD(wp)==EN_KILLFOCUS)InvalidateRect(dlg,NULL,FALSE);
        if(LOWORD(wp)==IDCANCEL){EndDialog(dlg,IDCANCEL);return TRUE;}
        if(LOWORD(wp)==IDOK){
            wchar_t user[64]={0},pass[64]={0};
            GetDlgItemTextW(dlg,LOGIN_USER,user,64);
            GetDlgItemTextW(dlg,LOGIN_PASS,pass,64);
            int ok=!wcscmp(user,L"admin")&&!wcscmp(pass,L"123456");
            int empty=!*user||!*pass;
            SecureZeroMemory(pass,sizeof pass);
            SetDlgItemTextW(dlg,LOGIN_PASS,L"");
            if(ok)EndDialog(dlg,IDOK);
            else{
                SetDlgItemTextW(dlg,LOGIN_HINT,empty?L"请输入用户名和密码。":L"用户名或密码错误，请重新输入。");
                SetFocus(GetDlgItem(dlg,*user?LOGIN_PASS:LOGIN_USER));
            }
            return TRUE;
        }
    }
    return FALSE;
}

static int showLogin(HINSTANCE app)
{
    struct {DLGTEMPLATE dlg; WORD menu,cls,title; DWORD padding;} form={0};
    form.dlg.style=WS_POPUP|WS_CLIPCHILDREN|WS_CAPTION|WS_SYSMENU|DS_MODALFRAME|DS_CENTER;
    form.dlg.cx=220;form.dlg.cy=200;
    INT_PTR result=DialogBoxIndirectParamW(app,&form.dlg,NULL,loginProc,0);
    DeleteObject(loginBody);DeleteObject(loginTitle);
    if(result==-1)MessageBoxW(NULL,L"无法创建登录窗口。",L"清风校园",MB_ICONERROR);
    return result==IDOK;
}

int main(void)
{
    SetProcessDPIAware();
    HINSTANCE app=GetModuleHandleW(NULL);
    if(!showLogin(app))return 0;
    return runWindow(app,NULL,NULL,SW_SHOWNORMAL);
}



