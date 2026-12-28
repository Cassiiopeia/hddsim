#include <math.h>
#include <stdlib.h>
#include "disk.h"
#include "sim_info.h"

// Grows linearly with the distance. One third of the disk, the average distance
// of a random seek, takes exactly SEEK_TIME.
double seekTime(int fromAddress, int toAddress) {
	int distance = abs(toAddress / SECTORS_PER_TRACK - fromAddress / SECTORS_PER_TRACK);

	if (distance == 0) {
		return 0.0;
	}
	return SEEK_SETTLE_TIME +
		(SEEK_TIME - SEEK_SETTLE_TIME) * 3.0 * distance / TOTAL_TRACKS;
}

// The platter keeps turning, so the wait depends on when the head arrives.
double rotationTime(double now, int address) {
	double headAngle = fmod(now, ROTATE_LATENCY) / ROTATE_LATENCY;
	double sectorAngle = (double)(address % SECTORS_PER_TRACK) / SECTORS_PER_TRACK;
	double wait = sectorAngle - headAngle;

	return (wait < 0 ? wait + 1.0 : wait) * ROTATE_LATENCY;
}

double transferTime(int sectorCount) {
	double bytesPerMs = TRANSFER_RATE * 1000.0; // 1 MB/s = 1000 bytes/ms

	return sectorCount * (double)SECTOR_SIZE / bytesPerMs;
}

service_time_t serveTask(disk_t* disk, const task_t* task) {
	service_time_t t;

	t.seek = seekTime(disk->headAddress, task->logicalAddress);
	t.rotation = rotationTime(disk->now + COMMAND_OVERHEAD + t.seek, task->logicalAddress);
	t.transfer = transferTime(task->sectorCount);
	t.total = COMMAND_OVERHEAD + t.seek + t.rotation + t.transfer;

	disk->now += t.total;
	disk->headAddress = task->logicalAddress + task->sectorCount;
	return t;
}
