#include <stdlib.h>
#include "priority_queue.h"

void pqInit(priority_queue_t* pq, policy_t policy) {
	pq->num_of_entries = 0;
	pq->next_order = 0;
	pq->direction = 1;
	pq->policy = policy;
}

int pqIsEmpty(const priority_queue_t* pq) {
	return pq->num_of_entries == 0;
}

int pqIsFull(const priority_queue_t* pq) {
	return pq->num_of_entries == TASK_QUEUE_DEPTH;
}

int pqEnqueue(priority_queue_t* pq, task_t task) {
	if (pqIsFull(pq)) {
		return -1;
	}
	pq->entries[pq->num_of_entries].task = task;
	pq->entries[pq->num_of_entries].order = pq->next_order++;
	pq->num_of_entries++;
	return 0;
}

// Lower is served first. -1 means "not in this direction" (LOOK only).
static int priorityOf(const priority_queue_t* pq, const pq_entry_t* entry, int headAddress) {
	int distance = entry->task.logicalAddress - headAddress;

	switch (pq->policy) {
	case SSTF:
		return abs(distance);
	case LOOK:
		return distance * pq->direction >= 0 ? abs(distance) : -1;
	default:
		return entry->order;
	}
}

static int findNext(const priority_queue_t* pq, int headAddress) {
	int best = -1;
	int bestPriority = 0;

	for (int i = 0; i < pq->num_of_entries; i++) {
		int priority = priorityOf(pq, &pq->entries[i], headAddress);
		if (priority < 0) {
			continue;
		}
		if (best < 0 || priority < bestPriority ||
				(priority == bestPriority && pq->entries[i].order < pq->entries[best].order)) {
			best = i;
			bestPriority = priority;
		}
	}
	return best;
}

int pqDequeue(priority_queue_t* pq, int headAddress, task_t* task) {
	if (pqIsEmpty(pq)) {
		return -1;
	}

	int next = findNext(pq, headAddress);
	if (next < 0) { // LOOK: nothing left this way, turn around
		pq->direction = -pq->direction;
		next = findNext(pq, headAddress);
	}

	*task = pq->entries[next].task;
	pq->entries[next] = pq->entries[--pq->num_of_entries];
	return 0;
}
