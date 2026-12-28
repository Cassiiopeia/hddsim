#include <stdio.h>
#include "disk.h"
#include "priority_queue.h"
#include "sim_info.h"
#include "task_queue.h"

static int failures = 0;

#define CHECK(cond) do { \
	if (!(cond)) { \
		printf("  FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
		failures++; \
	} \
} while (0)

static int near(double a, double b) {
	double diff = a - b;
	return diff < 1e-6 && diff > -1e-6;
}

static task_t makeTask(int idx) {
	task_t task = { idx % 2, (idx + 2) * 10 + 3, (idx + 1) * 8 };
	return task;
}

static int sameTask(const task_t* a, const task_t* b) {
	return a->requestType == b->requestType &&
		a->logicalAddress == b->logicalAddress &&
		a->sectorCount == b->sectorCount;
}

static void testTaskQueue(void) {
	task_queue_t queue;
	task_t task;

	printf("task queue: full, empty, order, wrap-around\n");
	initQueue(&queue);
	CHECK(isEmpty(&queue));
	CHECK(dequeue(&queue, &task) == -1);

	// Two rounds, so that the pointers pass the end of the array.
	for (int round = 0; round < 2; round++) {
		for (int i = 0; i < TASK_QUEUE_DEPTH; i++) {
			CHECK(enqueue(&queue, makeTask(i)) == 0);
		}
		CHECK(isFull(&queue));
		CHECK(enqueue(&queue, makeTask(0)) == -1);
		CHECK(dequeue(&queue, NULL) == -2);

		for (int i = 0; i < TASK_QUEUE_DEPTH; i++) {
			task_t expected = makeTask(i);
			CHECK(dequeue(&queue, &task) == 0);
			CHECK(sameTask(&task, &expected));
		}
		CHECK(isEmpty(&queue));
		CHECK(dequeue(&queue, &task) == -1);
	}
	freeQueue(&queue);
}

static void checkOrder(policy_t policy, const int* expected) {
	static const int addresses[] = { 5000, 900, 1500, 200, 1100 };
	priority_queue_t pq;
	task_t task;
	int head = 1000;

	pqInit(&pq, policy);
	for (int i = 0; i < 5; i++) {
		task_t request = { READ, addresses[i], 1 };
		CHECK(pqEnqueue(&pq, request) == 0);
	}
	for (int i = 0; i < 5; i++) {
		CHECK(pqDequeue(&pq, head, &task) == 0);
		CHECK(task.logicalAddress == expected[i]);
		head = task.logicalAddress;
	}
	CHECK(pqIsEmpty(&pq));
	CHECK(pqDequeue(&pq, head, &task) == -1);
}

static void testPriorityQueue(void) {
	static const int fcfs[] = { 5000, 900, 1500, 200, 1100 };
	static const int sstf[] = { 900, 1100, 1500, 200, 5000 };
	static const int look[] = { 1100, 1500, 5000, 900, 200 };
	priority_queue_t pq;
	task_t task;

	printf("priority queue: FCFS, SSTF, LOOK, ties, full\n");
	checkOrder(FCFS, fcfs);
	checkOrder(SSTF, sstf);
	checkOrder(LOOK, look);

	// Same distance on both sides: the one that arrived first goes first.
	pqInit(&pq, SSTF);
	pqEnqueue(&pq, (task_t){ READ, 1200, 1 });
	pqEnqueue(&pq, (task_t){ READ, 800, 1 });
	pqDequeue(&pq, 1000, &task);
	CHECK(task.logicalAddress == 1200);

	pqInit(&pq, FCFS);
	for (int i = 0; i < TASK_QUEUE_DEPTH; i++) {
		CHECK(pqEnqueue(&pq, makeTask(i)) == 0);
	}
	CHECK(pqIsFull(&pq));
	CHECK(pqEnqueue(&pq, makeTask(0)) == -1);
}

static void testDisk(void) {
	disk_t disk = { 0.0, 0 };
	task_t task = { READ, SECTORS_PER_TRACK / 2, 1000 };

	printf("disk: seek, rotation, transfer, clock\n");
	CHECK(near(seekTime(0, SECTORS_PER_TRACK - 1), 0.0)); // same track
	CHECK(seekTime(0, SECTORS_PER_TRACK) > SEEK_SETTLE_TIME);
	CHECK(near(seekTime(0, SECTORS_PER_TRACK * (TOTAL_TRACKS / 4)), 1.0 + 14.0 * 0.75));
	CHECK(near(seekTime(8000, 0), seekTime(0, 8000)));

	CHECK(near(rotationTime(0.0, 0), 0.0));
	CHECK(near(rotationTime(0.0, SECTORS_PER_TRACK / 2), ROTATE_LATENCY / 2));
	CHECK(near(rotationTime(6.0, SECTORS_PER_TRACK / 2), 6.0)); // just missed it
	CHECK(near(rotationTime(ROTATE_LATENCY * 3, 0), 0.0));

	CHECK(near(transferTime(1000), 10.24)); // 512,000 bytes at 50 MB/s

	// Overhead 30 ms leaves the platter at 6 ms of 8, so half a track is 6 ms away.
	service_time_t t = serveTask(&disk, &task);
	CHECK(near(t.seek, 0.0));
	CHECK(near(t.rotation, 6.0));
	CHECK(near(t.total, COMMAND_OVERHEAD + 6.0 + 10.24));
	CHECK(near(disk.now, t.total));
	CHECK(disk.headAddress == SECTORS_PER_TRACK / 2 + 1000);
}

int main(void) {
	testTaskQueue();
	testPriorityQueue();
	testDisk();

	printf(failures == 0 ? "ALL TESTS PASSED\n" : "%d CHECKS FAILED\n", failures);
	return failures == 0 ? 0 : 1;
}
