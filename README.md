# HDD simulator

A small hard disk drive simulator in C. It reads a list of read and write requests, serves them in the order a scheduling policy picks, and reports where the time went.

## Install

You need `gcc` and `make`.

```
git clone https://github.com/Cassiiopeia/hddsim.git
cd hddsim
make        # builds ./main
make test   # builds and runs the tests
```

## Usage

```
./main [fcfs|sstf|look] [workload file] [result file]
```

With no arguments it runs `fcfs` on `workload.txt` and writes `result.txt`.

### Workload

One request per line: type (`R` or `W`), logical address in sectors, sector count.

```
W 100 3
R 103 5
```

A line that is malformed or points outside the disk is skipped with a warning. The workload has no arrival times, so every request arrives at 0 ms.

- `workload.txt`: six requests, all on one track
- `workload_wide.txt`: 200 random requests across the whole disk

## Simulation settings

All of them are in `sim_info.h`.

| Name | Value | Meaning |
|---|---|---|
| `SECTOR_SIZE` | 512 bytes | |
| `SECTORS_PER_TRACK` | 800 | |
| `TOTAL_TRACKS` | 10,000 | disk size: 8,000,000 sectors (4.1 GB) |
| `SEEK_TIME` | 15 ms | average seek |
| `SEEK_SETTLE_TIME` | 1 ms | shortest seek |
| `ROTATE_LATENCY` | 8 ms | one full rotation |
| `TRANSFER_RATE` | 50 MB/s | |
| `COMMAND_OVERHEAD` | 30 ms | per request |
| `TASK_QUEUE_DEPTH` | 32 | requests the policy can choose from |
| `CYCLE_POWER_CONSUMPTION` | 0.01 W | per request |
| `ERROR_RATE` | 0.0001 % | not used in the calculation yet |

### Policies

| Policy | Next request |
|---|---|
| `fcfs` | the one that arrived first |
| `sstf` | the one nearest to the head |
| `look` | the nearest one in the direction the head is moving; turns around when none is left |

### Time per request

`COMMAND_OVERHEAD + seek + rotation + transfer`

- **Seek:** 0 on the same track. Otherwise it grows with the number of tracks crossed, and one third of the disk takes `SEEK_TIME`.
- **Rotation:** how long the platter needs to bring the sector under the head, from the angle it has when the head arrives.
- **Transfer:** bytes divided by `TRANSFER_RATE`.

## Results

`./main <policy> workload_wide.txt`:

| | fcfs | sstf | look |
|---|---|---|---|
| Total time | 9994.01 ms | 7314.54 ms | 7266.54 ms |
| Seek | 3122.39 ms | 425.97 ms | 405.75 ms |
| Rotation | 807.29 ms | 824.23 ms | 796.45 ms |
| Average wait | 5023.54 ms | 3630.26 ms | 3604.46 ms |
| Average response | 5073.51 ms | 3666.83 ms | 3640.79 ms |

- **Average wait:** from arrival to the start of service (I/O wait).
- **Average response:** from arrival to the end of service.

Choosing a nearer request cuts the seek time to about one seventh. Rotation and transfer barely change, because the policy looks only at the address.

## License

None has been chosen yet.

## Contact

Open an issue at https://github.com/Cassiiopeia/hddsim/issues.

## History

| Date | Change |
|---|---|
| 2026-12 | Priority queue with FCFS, SSTF and LOOK, head movement and rotation, wait and response times, tests |
| 2024-02 | Task queue |
| 2023 | First version |
