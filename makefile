CC = gcc
CFLAGS = -Wall -Wextra -Werror

OBJS = driver.o scanner.o parser.o ast-print.o codegen.o

compile : $(OBJS)
	$(CC) $(CFLAGS) $(OBJS) -o compile

driver.o : driver.c
	$(CC) $(CFLAGS) -c driver.c -o driver.o

scanner.o : scanner.c scanner.h
	$(CC) $(CFLAGS) -c scanner.c -o scanner.o

parser.o : parser.c parser.h scanner.h ast.h codegen.h
	$(CC) $(CFLAGS) -c parser.c -o parser.o

ast-print.o : ast-print.c ast.h
	$(CC) $(CFLAGS) -c ast-print.c -o ast-print.o

codegen.o : codegen.c codegen.h ast.h parser.h scanner.h
	$(CC) $(CFLAGS) -c codegen.c -o codegen.o

clean :
	rm -f compile $(OBJS)
