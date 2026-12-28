#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "disk.h"
#include "priority_queue.h"
#include "sim_info.h"
#include "task_queue.h"

#define MAX 					100

typedef struct {
	int requests;
	long long sectors;
	double seek;
	double rotation;
	double transfer;
	double wait;		// from arrival to the start of service
	double response;	// from arrival to the end of service
	double power;
} stats_t;

static int parsePolicy(const char* name, policy_t* policy) {
	if (strcmp(name, "fcfs") == 0) {
		*policy = FCFS;
	} else if (strcmp(name, "sstf") == 0) {
		*policy = SSTF;
	} else if (strcmp(name, "look") == 0) {
		*policy = LOOK;
	} else {
		return -1;
	}
	return 0;
}

// Reads the next valid request. Returns 0 at the end of the file.
static int readTask(FILE* inputFile, task_t* task) {
	char line[MAX];
	char type;

	while (fgets(line, sizeof(line), inputFile) != NULL) {
		if (sscanf(line, " %c %d %d", &type, &task->logicalAddress, &task->sectorCount) == 3 &&
				(type == 'R' || type == 'W') &&
				task->logicalAddress >= 0 && task->sectorCount > 0 &&
				task->logicalAddress <= TOTAL_SECTORS - task->sectorCount) {
			task->requestType = type == 'W' ? WRITE : READ;
			return 1;
		}
		if (line[strspn(line, " \t\r\n")] != '\0') {
			fprintf(stderr, "WARNING: skipped line: %s\n", line);
		}
	}
	return 0;
}

static void simulate(FILE* inputFile, policy_t policy, stats_t* stats) {
	priority_queue_t queue;
	disk_t disk = { 0.0, 0 };
	task_t task;
	int more = 1;

	pqInit(&queue, policy);
	while (1) {
		// Keep the queue full, so that the policy has requests to choose from.
		while (more && !pqIsFull(&queue)) {
			more = readTask(inputFile, &task);
			if (more) {
				pqEnqueue(&queue, task);
			}
		}
		if (pqDequeue(&queue, disk.headAddress, &task) < 0) {
			break;
		}

		// The workload has no arrival times: every request arrives at 0 ms.
		stats->wait += disk.now;
		service_time_t t = serveTask(&disk, &task);
		stats->response += disk.now;

		stats->requests++;
		stats->sectors += task.sectorCount;
		stats->seek += t.seek;
		stats->rotation += t.rotation;
		stats->transfer += t.transfer;
		stats->power += CYCLE_POWER_CONSUMPTION;
	}
}

int main(int argc, char* argv[]) {
	const char* policyName = argc > 1 ? argv[1] : "fcfs";
	const char* inputName = argc > 2 ? argv[2] : "workload.txt";
	const char* outputName = argc > 3 ? argv[3] : "result.txt";
	policy_t policy;
	stats_t stats = { 0 };

	if (parsePolicy(policyName, &policy) < 0) {
		fprintf(stderr, "Usage: %s [fcfs|sstf|look] [workload file] [result file]\n", argv[0]);
		return 1;
	}

	FILE* inputFile = fopen(inputName, "r");
	if (inputFile == NULL) {
		perror("ERROR: inputFile open failed");
		return 1;
	}
	FILE* outputFile = fopen(outputName, "w");
	if (outputFile == NULL) {
		perror("ERROR: outputFile open failed");
		fclose(inputFile);
		return 1;
	}

	simulate(inputFile, policy, &stats);

	int count = stats.requests > 0 ? stats.requests : 1; // no division by zero
	fprintf(outputFile,
			"<< HDDSIM-TEST-RESULT >>\n"
			"Policy = %s\n"
			"Total Requests = %d\n"
			"Total Sectors = %lld\n"
			"Total Time = %.2f ms\n"
			"  Overhead = %.2f ms\n"
			"  Seek = %.2f ms\n"
			"  Rotation = %.2f ms\n"
			"  Transfer = %.2f ms\n"
			"Average Wait = %.2f ms\n"
			"Average Response = %.2f ms\n"
			"Total Power = %.2f W\n",
			policyName, stats.requests, stats.sectors,
			stats.requests * COMMAND_OVERHEAD + stats.seek + stats.rotation + stats.transfer,
			stats.requests * COMMAND_OVERHEAD, stats.seek, stats.rotation, stats.transfer,
			stats.wait / count, stats.response / count, stats.power);

	fclose(inputFile);
	fclose(outputFile);
	return 0;
}
