/* demo_visual.c : animated 404 OS screens (Gantt charts, memory bars, disk map).
 * On a terminal: colours, block glyphs and short delays.
 * When piped: plain ASCII, no delays (tests stay automatic). */
#include <stdio.h>
#include <string.h>
#include "esinos.h"
#include "mem.h"
#include "fs.h"
#include "ui.h"

/* Unicode glyphs on a terminal, plain ASCII otherwise */
static const char *BLK(void) { return ui_is_tty() ? "█" : "#"; }
static const char *FRG(void) { return ui_is_tty() ? "░" : "."; }

/* ---------------- WEEK 1 : CPU SCHEDULING ---------------- */

typedef struct { int p, s, e; } Seg;   /* Gantt segment: process index, start, end */

/* Read "name arrival burst priority" rows from a file into procs[] */
static int load_file(const char *path) {
    FILE *f = fopen(path, "r");
    int n = 0;
    if (f == NULL) { n_procs = 0; return 0; }
    while (n < MAX_PROCS &&
           fscanf(f, "%7s %d %d %d", procs[n].name, &procs[n].arrival_ms,
                  &procs[n].burst_ms, &procs[n].priority) == 4) {
        procs[n].finish_ms = 0;
        n++;
    }
    fclose(f);
    n_procs = n;
    return n;
}

/* Simulate one algorithm (0=FCFS 1=SJF 2=RR 3=PRIO); fill seg[], return count.
 * path == NULL uses the built-in workloads, otherwise the given file.
 * Side effect: procs[] is loaded and finish_ms is set (used for the metrics). */
static int sched_sim(int algo, const char *path, Seg *seg) {
    static const int WL[4] = { 0, 1, 0, 2 };   /* same workloads as full_demo */
    int fin[MAX_PROCS] = {0};                  /* non-preemptive: finished flags */
    int ns = 0, t = 0, k;

    if (path != NULL) {
        if (load_file(path) == 0) { return 0; }
    } else {
        load_workloads(WL[algo]);
    }

    if (algo == 2) {                            /* Round Robin, quantum 4 */
        int q[QCAP], head = 0, count = 0, rem[MAX_PROCS], done = 0, next = 0;
        sort_by_arrival();
        for (k = 0; k < n_procs; k++) { rem[k] = procs[k].burst_ms; }
        while (done < n_procs) {
            int p, run;
            /* enqueue every process that has arrived by time t */
            while (next < n_procs && procs[next].arrival_ms <= t && count < QCAP) {
                q[(head + count) % QCAP] = next;
                count++;
                next++;
            }
            if (count == 0) {                   /* CPU idle: jump to next arrival */
                if (next < n_procs) { t = procs[next].arrival_ms; continue; }
                break;
            }
            p = q[head];
            head = (head + 1) % QCAP;
            count--;
            run = (4 < rem[p]) ? 4 : rem[p];    /* run one quantum at most */
            if (ns < 64) { seg[ns].p = p; seg[ns].s = t; seg[ns].e = t + run; ns++; }
            t += run;
            rem[p] -= run;
            /* newcomers during this slice go before the preempted process */
            while (next < n_procs && procs[next].arrival_ms <= t && count < QCAP) {
                q[(head + count) % QCAP] = next;
                count++;
                next++;
            }
            if (rem[p] > 0) {                   /* quantum expired: back of queue */
                if (count < QCAP) { q[(head + count) % QCAP] = p; count++; }
            } else {
                procs[p].finish_ms = t;
                done++;
            }
        }
        return ns;
    }

    /* Non-preemptive: choose the best key among processes that have arrived.
     * FCFS key = arrival, SJF key = burst, Priority key = priority. */
    for (k = 0; k < n_procs; k++) {
        int best = -1, i;
        for (i = 0; i < n_procs; i++) {
            int key, bkey;
            if (fin[i] || procs[i].arrival_ms > t) { continue; }
            key = (algo == 0) ? procs[i].arrival_ms
                : (algo == 1) ? procs[i].burst_ms : procs[i].priority;
            if (best >= 0) {
                bkey = (algo == 0) ? procs[best].arrival_ms
                     : (algo == 1) ? procs[best].burst_ms : procs[best].priority;
                if (key >= bkey) { continue; }   /* ties keep the lowest index */
            }
            best = i;
        }
        if (best < 0) {                         /* CPU idle: jump to next arrival */
            for (i = 0; i < n_procs; i++) {
                if (!fin[i] && (best < 0 || procs[i].arrival_ms < procs[best].arrival_ms)) {
                    best = i;
                }
            }
            t = procs[best].arrival_ms;
        }
        seg[ns].p = best;
        seg[ns].s = t;
        seg[ns].e = t + procs[best].burst_ms;
        ns++;
        t += procs[best].burst_ms;
        procs[best].finish_ms = t;
        fin[best] = 1;
    }
    return ns;
}

/* Draw one framed Gantt chart plus the metrics table */
static void week1_one(int algo, const char *path) {
    static const char *PAL[4] = { UI_CYAN, UI_YELLOW, UI_MAGENTA, UI_WHITE };
    static const char *TITLE[4] = {
        "SCHEDULING - FCFS", "SCHEDULING - SJF",
        "SCHEDULING - ROUND ROBIN (q=4)", "SCHEDULING - PRIORITY"
    };
    Seg seg[64];
    int ns = sched_sim(algo, path, seg);
    int i, x, cursor = 0, span = 0, scale;
    double sumw = 0.0, sumt = 0.0;

    ui_frame_begin(TITLE[algo]);
    if (ns == 0) {
        printf("   fichier introuvable ou vide\n");
        ui_frame_end();
        return;
    }

    for (i = 0; i < ns; i++) {
        if (seg[i].e > span) { span = seg[i].e; }
    }
    scale = (span > 50) ? 2 : 1;                /* shrink long timelines */

    ui_color(UI_GREEN);
    printf("   GANTT CHART\n");
    ui_reset();
    printf("   ");
    for (i = 0; i < ns; i++) {
        int gap = (seg[i].s - cursor) / scale;  /* idle time before this segment */
        int w = (seg[i].e - seg[i].s) / scale;
        if (w < 1) { w = 1; }
        for (x = 0; x < gap; x++) { fputs(FRG(), stdout); }
        ui_color(PAL[seg[i].p % 4]);
        printf("%s", procs[seg[i].p].name);
        for (x = 0; x < w; x++) { fputs(BLK(), stdout); }
        ui_reset();
        ui_sleep(80);                           /* animation (terminal only) */
        cursor = seg[i].e;
    }
    printf("\n   0%*d ms\n\n", span / scale + 2, span);

    /* turnaround = finish - arrival ; waiting = turnaround - burst */
    printf("   %-6s %7s %7s %7s %7s\n", "proc", "arrive", "burst", "wait", "turn");
    for (i = 0; i < n_procs; i++) {
        int turn = procs[i].finish_ms - procs[i].arrival_ms;
        int wait = turn - procs[i].burst_ms;
        sumt += turn;
        sumw += wait;
        printf("   %-6s %7d %7d %7d %7d\n", procs[i].name,
               procs[i].arrival_ms, procs[i].burst_ms, wait, turn);
    }
    printf("   avg waiting = %.2f   avg turnaround = %.2f\n",
           sumw / n_procs, sumt / n_procs);
    ui_frame_end();
}

/* Built-in workloads: FCFS, SJF, RR, Priority one after another */
static void week1(void) {
    int a;
    for (a = 0; a < 4; a++) { week1_one(a, NULL); }
}

/* Same four charts, but for a user workload file (menu option 2) */
void demo_custom_visual(const char *path) {
    int a;
    for (a = 0; a < 4; a++) { week1_one(a, path); }
}

/* ---------------- WEEK 2 : MEMORY ---------------- */

/* One horizontal bar whose length is the number of page faults */
static void bar(const char *label, const char *color, int faults) {
    int x;
    printf("   %-8s ", label);
    ui_color(color);
    for (x = 0; x < faults; x++) {
        fputs(BLK(), stdout);
        ui_sleep(40);
    }
    ui_reset();
    printf(" %d\n", faults);
}

static void week2(void) {
    int refs[MAX_REFS];
    int n = load_refs(refs);                    /* shared helper from demo_core.c */

    ui_frame_begin("MEMORY - PAGE REPLACEMENT");
    printf("   %d references, 3 frames\n", n);
    bar("FIFO", UI_YELLOW,  mem_run_fifo(refs, n, 3, 0));
    bar("LRU",  UI_CYAN,    mem_run_lru(refs, n, 3, 0));
    bar("OPT",  UI_MAGENTA, mem_run_optimal(refs, n, 3, 0));
    /* Belady's anomaly: more frames, yet more faults with FIFO */
    printf("   Belady : FIFO %d defauts (3 cadres) -> %d (4 cadres)\n",
           mem_run_fifo(refs, n, 3, 0), mem_run_fifo(refs, n, 4, 0));
    ui_frame_end();
}

/* ---------------- WEEK 3 : FILE SYSTEM ---------------- */

static void week3(void) {
    static const char MSG[] = "demo 404 OS";
    unsigned char bits[(DISK_BLOCKS + 7) / 8];  /* raw bitmap, 1 bit per block */
    int size = 0, blocks[FS_MAX_BLOCKS];
    int b;

    ui_frame_begin("FILE SYSTEM");
    fs_format();                                /* fresh disk.img */
    fs_create("notes");
    fs_write("notes", MSG, (int)strlen(MSG));
    fs_ls();                                    /* inode table */

    /* Disk map: one glyph per block (used = solid, free = light) */
    if (fs_bitmap_get(bits, (int)sizeof bits) == 0) {
        printf("   DISK MAP (%s = used, %s = free)\n   ", BLK(), FRG());
        for (b = 0; b < DISK_BLOCKS; b++) {
            int used = (bits[b / 8] >> (b % 8)) & 1;
            ui_color(used ? UI_GREEN : UI_DIM);
            fputs(used ? BLK() : FRG(), stdout);
            ui_reset();
            if ((b + 1) % 32 == 0) { printf("\n   "); }
            ui_sleep(10);
        }
        printf("\n");
    }
    if (fs_stat_get("notes", &size, blocks) == 0) {
        printf("   notes : %d octets, blocs", size);
        for (b = 0; b < FS_MAX_BLOCKS && blocks[b] >= 0; b++) { printf(" %d", blocks[b]); }
        printf("\n");
    }
    ui_frame_end();
}

/* Entry point shared by ./demo and ./esinos: 1 = sched, 2 = memory, 3 = fs */
void demo_week_visual(int which) {
    if (which == 1)      { week1(); }
    else if (which == 2) { week2(); }
    else if (which == 3) { week3(); }
}
