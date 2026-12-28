#ifndef SIM_INFO_H
#define SIM_INFO_H

#define SECTOR_SIZE 			512		// 1 sector = 512 bytes
#define SEEK_TIME				15.0	// ms, average seek (one third of the disk)
#define SEEK_SETTLE_TIME		1.0		// ms, shortest seek (to the next track)
#define ROTATE_LATENCY 			8.0		// ms, one full rotation (about 7200 RPM)
#define TRANSFER_RATE			50.0	// MB/s
#define COMMAND_OVERHEAD		30.0	// ms
#define ERROR_RATE				(0.0001) // percentage, not used in the calculation yet
#define CYCLE_POWER_CONSUMPTION	(0.01)	// Watt
#define TASK_QUEUE_DEPTH 		32		// queue depth 32

#define SECTORS_PER_TRACK		800
#define TOTAL_TRACKS			10000
#define TOTAL_SECTORS			(SECTORS_PER_TRACK * TOTAL_TRACKS)

#endif
