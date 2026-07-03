# Makefile — 理论计算机科学基础实验 (C语言实现)

CC      = gcc
CFLAGS  = -Wall -Wextra -std=c11 -g
TARGET  = cfgpda

OBJS = common.o cfg.o pda.o io_utils.o epsilon.o unit.o useless.o transform.o pda_to_cfg.o repl.o

.PHONY: all clean run test

all: $(TARGET)

$(TARGET): $(OBJS) main.o test_task1.o test_task2.o test_extra.o
	$(CC) $(CFLAGS) -o $@ $^

# 核心模块
common.o: common.c common.h
	$(CC) $(CFLAGS) -c $<

cfg.o: cfg.c cfg.h common.h
	$(CC) $(CFLAGS) -c $<

pda.o: pda.c pda.h common.h
	$(CC) $(CFLAGS) -c $<

io_utils.o: io_utils.c io_utils.h cfg.h pda.h common.h
	$(CC) $(CFLAGS) -c $<

# 算法模块
epsilon.o: epsilon.c epsilon.h cfg.h common.h
	$(CC) $(CFLAGS) -c $<

unit.o: unit.c unit.h cfg.h common.h
	$(CC) $(CFLAGS) -c $<

useless.o: useless.c useless.h cfg.h common.h
	$(CC) $(CFLAGS) -c $<

transform.o: transform.c transform.h epsilon.h unit.h useless.h cfg.h
	$(CC) $(CFLAGS) -c $<

pda_to_cfg.o: pda_to_cfg.c pda_to_cfg.h cfg.h pda.h common.h
	$(CC) $(CFLAGS) -c $<

# 测试和主程序
test_task1.o: test_task1.c cfg.h transform.h
	$(CC) $(CFLAGS) -c $<

test_task2.o: test_task2.c pda.h pda_to_cfg.h transform.h
	$(CC) $(CFLAGS) -c $<

main.o: main.c repl.h
	$(CC) $(CFLAGS) -c $<

repl.o: repl.c repl.h io_utils.h cfg.h pda.h transform.h pda_to_cfg.h common.h
	$(CC) $(CFLAGS) -c $<

test_extra.o: test_extra.c cfg.h pda.h transform.h pda_to_cfg.h epsilon.h unit.h useless.h
	$(CC) $(CFLAGS) -c $<

clean:
	rm -f *.o $(TARGET).exe $(TARGET)

run: $(TARGET)
	./$(TARGET)

test: $(TARGET)
	./$(TARGET) all
