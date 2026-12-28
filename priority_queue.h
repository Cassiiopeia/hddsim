#ifndef PRIORITY_QUEUE_H
#define PRIORITY_QUEUE_H

#include "sim_info.h"
#include "task_queue.h"

typedef enum {
	FCFS,	// arrival order
	SSTF,	// nearest address first
	LOOK	// nearest address in the direction the head is moving
} policy_t;

typedef struct {
	task_t task;
	int order; // arrival order, breaks ties
} pq_entry_t;

typedef struct {
	pq_entry_t entries[TASK_QUEUE_DEPTH];
	int num_of_entries;
	int next_order;
	int direction; // LOOK: 1 = toward higher addresses, -1 = toward lower
	policy_t policy;
} priority_queue_t;

void pqInit(priority_queue_t* pq, policy_t policy);
int pqIsEmpty(const priority_queue_t* pq);
int pqIsFull(const priority_queue_t* pq);

// Return 0 on success, -1 when the queue is full (pqEnqueue) or empty (pqDequeue).
int pqEnqueue(priority_queue_t* pq, task_t task);
// The head moves after every request, so the priority is worked out here, not at insertion.
int pqDequeue(priority_queue_t* pq, int headAddress, task_t* task);

#endif
