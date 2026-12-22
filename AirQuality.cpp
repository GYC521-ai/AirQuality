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

/* C7  责任模块：采样管理、控制台与组装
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
/* C7  责任模块：统计与分级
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

/* C7  责任模块：CSV、预警明细与报表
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

int main(void)
{
    if (!prepareFiles()) {
        fputs("Cannot initialize samples.csv\n", stderr);
        return 1;
    }
    return runProgram();
}
