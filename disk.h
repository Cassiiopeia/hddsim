#ifndef DISK_H
#define DISK_H

#include "task_queue.h"

typedef struct {
	double now;			// ms since the start
	int headAddress;	// sector right after the last one served
} disk_t;

typedef struct {
	double seek;
	double rotation;
	double transfer;
	double total;		// the three above + COMMAND_OVERHEAD
} service_time_t;

double seekTime(int fromAddress, int toAddress);
double rotationTime(double now, int address);
double transferTime(int sectorCount);

// Serves one request: moves the head and the clock, and returns where the time went.
service_time_t serveTask(disk_t* disk, const task_t* task);

#endif
