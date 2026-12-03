CC = gcc
CFLAGS = -Wall -Wextra -Iinclude
SRC = src/main.c src/utils.c src/reports.c src/dept_batch_section.c src/course.c src/registration.c src/section.c src/grades.c src/payment.c src/list.c src/ui.c
TARGET = bin/app.exe
TEST_TARGET = bin/registration_rules_test.exe
TEST_SOURCES = src/utils.c src/list.c src/ui.c src/dept_batch_section.c src/course.c src/registration.c src/section.c src/grades.c tests/registration_rules_test.c

all: $(TARGET)

$(TARGET): $(SRC)
	@mkdir -p bin
	$(CC) $(CFLAGS) $(SRC) -o $(TARGET)

$(TEST_TARGET): $(TEST_SOURCES)
	@mkdir -p bin
	$(CC) $(CFLAGS) $(TEST_SOURCES) -o $(TEST_TARGET)

test: $(TEST_TARGET)
	./$(TEST_TARGET)

clean:
	@rm -f $(TARGET) $(TEST_TARGET)

run: $(TARGET)
	./$(TARGET)

.PHONY: all clean run test