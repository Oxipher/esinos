/* demo_core.c : text demo (menu option 4) and the shared reference loader. */
#include <stdio.h>
#include "esinos.h"
#include "mem.h"

/* Fallback reference string used when data/references.txt cannot be read */
static const int DEFAULT_REFS[12] = {1, 2, 3, 4, 1, 2, 5, 1, 2, 3, 4, 5};

/* Pause until the user presses Enter */
static void wait_step(void) {
    int c;
    printf("--- Entree pour la suite de la demo ---\n");
    while ((c = getchar()) != '\n' && c != EOF) { }
}

/* Load page references from file; fall back to DEFAULT_REFS if missing/empty.
 * Not static: also used by demo_visual.c (declared in esinos.h). */
int load_refs(int *refs) {
    int i;
    int n = mem_read_refs("data/references.txt", refs, MAX_REFS);
    if (n < 1) {
        printf("data/references.txt absent ou vide : chaine par defaut\n");
        for (i = 0; i < 12; i++) { refs[i] = DEFAULT_REFS[i]; }
        n = 12;
    }
    return n;
}

/* Full non-visual demo: scheduling, then memory and TLB.
 * step = 1 waits for Enter between stages. */
void full_demo(int step) {
    int refs[MAX_REFS];
    int n, f3, f4;

    /* --- Scheduling: each algorithm on its own workload --- */
    printf("=== DEMO COMPLETE : ordonnancement ===\n");
    load_workloads(0);
    fcfs_run();
    if (step) { wait_step(); }
    load_workloads(1);
    sjf_run();
    if (step) { wait_step(); }
    load_workloads(0);
    rr_run(4);
    if (step) { wait_step(); }
    load_workloads(2);
    prio_run();
    if (step) { wait_step(); }

    /* --- Memory: FIFO trace, Belady's anomaly, comparison tables, TLB/EAT --- */
    printf("=== DEMO COMPLETE : memoire ===\n");
    n = load_refs(refs);

    mem_init();
    mem_run_fifo(refs, n, 3, 1);          /* verbose = step-by-step trace */
    if (step) { wait_step(); }

    f3 = mem_run_fifo(refs, n, 3, 0);
    f4 = mem_run_fifo(refs, n, 4, 0);
    printf("anomalie de Belady : FIFO %d defauts a 3 cadres, %d a 4\n", f3, f4);
    if (step) { wait_step(); }
    mem_compare_fifo_lru(refs, n, 4);
    if (step) { wait_step(); }
    mem_compare_all(refs, n, 4);
    if (step) { wait_step(); }
    mem_tlb_report(refs, n);
}
