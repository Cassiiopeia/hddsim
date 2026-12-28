# compiler 
CC = gcc

# compile option
CFLAGS = -Wall -Wextra -g
LDLIBS = -lm

# build execute file name 
TARGET = main
TEST_TARGET = test_task_queue

# files shared by the simulator and the tests
COMMON = task_queue.c priority_queue.c disk.c
HEADERS = sim_info.h task_queue.h priority_queue.h disk.h

# basic execute file 
all: $(TARGET)

# Rule of execute file 
$(TARGET): main.c $(COMMON) $(HEADERS)
	$(CC) $(CFLAGS) -o $@ main.c $(COMMON) $(LDLIBS)

$(TEST_TARGET): test_task_queue.c $(COMMON) $(HEADERS)
	$(CC) $(CFLAGS) -o $@ test_task_queue.c $(COMMON) $(LDLIBS)

# build and run the tests
test: $(TEST_TARGET)
	./$(TEST_TARGET)

# clean file
clean:
	rm -f $(TARGET) $(TEST_TARGET)

.PHONY: all test clean
