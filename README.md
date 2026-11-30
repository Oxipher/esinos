# esinos — A Simulated Operating System Kernel

**Course:** Operating Systems (Systèmes d'Exploitation) — UIR / ESIN
**Project 4:** `esinos`, simulated OS kernel (Advanced)
**Team:** Wiam Jlida, Yasmine Senhaji , Lilia Jaloun — TPF

`esinos` is a user-space simulation of three OS subsystems written in C:
a **CPU scheduler**, a **paged memory manager** and a **mini inode-based
file system** (bonus). Everything is driven from one interactive menu with a
retro green "404 OS" interface.

## Features

### 1. CPU scheduler (`sched/`)
- FCFS, SJF (non-preemptive), Round Robin (quantum = 4 ms), Priority (non-preemptive, lower number = higher priority)
- Gantt chart plus average waiting and turnaround time
- Built-in workloads or your own file (`data/workload.txt`)

### 2. Memory manager (`mem/`)
- Paging with logical → physical address translation (page size 4096 B, 16 pages)
- Page replacement: FIFO, LRU, Optimal (Belady), with a verbose step-by-step trace
- Demonstration of Belady's anomaly with FIFO
- TLB simulation (3 entries, LRU) and Effective Access Time (EAT)

### 3. File system, bonus (`fs/`)
- Disk image `disk.img`: 64 blocks of 64 bytes
- Layout: block 0 superblock, block 1 free-block bitmap, blocks 2–5 inode table, blocks 6–63 data
- 8 inodes of 32 bytes, 3 direct block pointers per file (max 192 bytes), file names up to 11 characters
- Operations: format, create, write, read, delete, ls

## Project structure

```
repo/
├── README.md
├── report.pdf
├── demo.mp4
└── code/
    ├── Makefile
    ├── .gitignore
    ├── main.c            main menu (./esinos)
    ├── demo.c            desktop interface (./demo)
    ├── demo_core.c       text demo (menu option 4) + shared reference loader
    ├── demo_visual.c     animated screens (Gantt, memory bars, disk map)
    ├── menu.c            standalone file-system menu (./menu)
    ├── workload.c        built-in workloads, sort_by_arrival
    ├── esinos.h          shared types and prototypes
    ├── sched/            fcfs.c  sjf.c  rr.c  priority.c
    ├── mem/              mem.h  translate.c  fifo.c  lru.c  optimal.c  tlb.c
    ├── fs/               fs.h  fs.c
    ├── ui/               ui.h  ui.c
    ├── util/             gantt.c  metrics.c
    ├── data/             references.txt  workload.txt
    └── tests/            run.sh  test_memory.c  test_fs.c  fs_check.c  expected.txt
```

## Build and run

Requirements: Linux (or WSL), `gcc`, `make`, a terminal with UTF-8 and ANSI colour support.

All commands must be run from inside `code/`, because the data files and
`disk.img` are found relative to the current directory.

```bash
cd code
make clean && make      # builds esinos, demo, menu and the test programs
./esinos                # main menu
./demo                  # desktop-style interface
```

## Using the menu (`./esinos`)

| Option | What it does |
|---|---|
| `1` Scheduling | Animated Gantt charts for FCFS, SJF, RR and Priority on the built-in workloads |
| `2` Your workload | Same four charts, using `data/workload.txt` |
| `3` Memory | Animated FIFO / LRU / OPT fault bars, then a submenu (below) |
| `4` Full demo | Text demo of scheduling and memory; answer `1` for step by step |
| `5` File system | Animated disk map, then a submenu to manage `disk.img` |
| `0` Quit | Exit |

**Memory submenu**
1. *Translation*: type a logical address and see page, offset, frame and physical address, or a page fault. Pages 0 and 1 are preloaded.
2. *FIFO step by step and tables*: eviction trace, then FIFO / LRU / Optimal comparison for 1 to 4 frames.
3. *TLB and EAT*: hit rate on the reference string and EAT for several hit rates.

**File-system submenu**: format, create, write, read, delete, ls.
Run `format` first if `disk.img` does not exist yet.

## Input files

**`data/workload.txt`**: one process per line (max 8): `name arrival_ms burst_ms priority`
```
A 0 8 2
B 1 4 1
C 2 9 3
D 3 5 2
```

**`data/references.txt`**: page references separated by spaces. If the file is missing or empty, the default string `1 2 3 4 1 2 5 1 2 3 4 5` is used.

## Expected results (built-in data)

| Algorithm | Workload | Avg waiting | Avg turnaround |
|---|---|---|---|
| FCFS | P1=24, P2=3, P3=3 | 17.00 | 27.00 |
| SJF | P1=6, P2=8, P3=7, P4=3 | 7.00 | 13.00 |
| RR (q=4) | P1=24, P2=3, P3=3 | 5.67 | 15.67 |
| Priority | P1..P5 | 8.20 | 12.00 |

| Frames | FIFO | LRU | Optimal |
|---|---|---|---|
| 3 | 9 | 10 | 7 |
| 4 | 10 | 8 | 6 |

FIFO goes from 9 faults (3 frames) to 10 (4 frames): **Belady's anomaly**.
TLB access times: EAT = 140 ns at h = 80 %, 130 ns at 90 %, 120 ns at 100 %.

## Tests

```bash
cd code
make test
```

Runs `test_memory`, `fs_check write` / `read`, `test_fs`, `demo` and
`tests/run.sh`. A successful run prints `WEEK 2 MEMORY GREEN`,
`FS WEEK 3 GREEN` and `WEEK 1 SCHED GREEN`.

When stdout is not a terminal (pipes, tests), colours, animations and delays
are disabled and the plain text output is used, so tests stay automatic.

## Course concepts covered

- **Scheduling:** FCFS, SJF, Round Robin, Priority; Gantt chart; waiting and turnaround time; preemption (only RR is preemptive here)
- **Memory:** page vs frame, page table, page fault, FIFO / LRU / Optimal, Belady's anomaly, TLB and EAT, virtual memory
- **File system:** inode, free-block bitmap, direct block allocation, superblock

## Limitations

- SJF and Priority are non-preemptive; at most 8 processes per workload.
- Files are limited to 192 bytes and 8 files per disk.
- Priority uses "lower number = higher priority".

## Deliverables

- `code/`: commented source code
- `report.pdf`: approach, difficulties, results, links with the course
- `demo.mp4`: demonstration video (camera off)

## Authors
- Wiam Jlida.
- Yasmine Senhaji.
- Lilia Jaloun.
