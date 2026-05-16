# Makefile - تحديث
CC = gcc
CFLAGS = -Wall -g -Iinclude
LDFLAGS = -lrt

SRCDIR = src
INCDIR = include
OBJDIR = obj
BINDIR = bin

# الملفات
IPC_SRC = $(SRCDIR)/ipc.c
IPC_OBJ = $(OBJDIR)/ipc.o

# الأهداف
TEST_SIMPLE_TARGET = $(BINDIR)/test_ipc
TEST_FULL_TARGET = $(BINDIR)/test_ipc_full

all: $(TEST_SIMPLE_TARGET) $(TEST_FULL_TARGET)

$(OBJDIR):
	mkdir -p $(OBJDIR) $(BINDIR)

$(IPC_OBJ): $(IPC_SRC) $(INCDIR)/ipc.h $(INCDIR)/shared_state.h $(INCDIR)/messages.h $(INCDIR)/config.h
	$(CC) $(CFLAGS) -c $< -o $@

# اختبار بسيط
$(TEST_SIMPLE_TARGET): $(OBJDIR) $(IPC_OBJ) $(SRCDIR)/test_ipc.c
	$(CC) $(CFLAGS) -o $@ $(SRCDIR)/test_ipc.c $(IPC_OBJ) $(LDFLAGS)

# اختبار كامل
$(TEST_FULL_TARGET): $(OBJDIR) $(IPC_OBJ) $(SRCDIR)/test_ipc_full.c
	$(CC) $(CFLAGS) -o $@ $(SRCDIR)/test_ipc_full.c $(IPC_OBJ) $(LDFLAGS)

clean:
	rm -rf $(OBJDIR) $(BINDIR)

run-simple: $(TEST_SIMPLE_TARGET)
	./$(TEST_SIMPLE_TARGET)

run-full: $(TEST_FULL_TARGET)
	./$(TEST_FULL_TARGET)

.PHONY: all clean run-simple run-full