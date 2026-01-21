# 
# This Makefile is for the ISOS project and ensure compatibility with the CI.
# Make sure to include this file in your root Makefile (i.e., at the top-level of your repository).
#

# Initialize this variable to point to the directory holding your header if any.
# Otherwise, the CI will consider the top-level directory.
INCLUDE_DIR=./include

# Initialize this variable with a space separated list of the paths to the loader source files (not the library).
# You can use some make native function such as wildcard if you want.
SRC_FILES=./src/loader.c ./src/utils.c

# Uncomment this and initialize it to the correct path(s) to your source files if your project sources are not located in `src`.
vpath %.c path/to/src

INCLUDE_DIR=./include/
LIB_DIR=./lib/
SRC_DIR=./src/
TEST_DIR=./test/
DEBUG ?= 0
BONUS2 ?= 0
CFLAGS = -DDEBUG=$(DEBUG) -DBONUS2=$(BONUS2) -std=c11

EXEC = isos_loader
LIB = libshared.so

all : $(LIB) $(EXEC)

# les .so
libshared.so: $(LIB_DIR)libshared.c $(INCLUDE_DIR)libshared.h
	gcc -nostdlib -fPIC -shared -fvisibility=hidden -Wl,-e,not_foo_and_bar -o $(LIB_DIR)libshared.so $(LIB_DIR)libshared.c -I$(INCLUDE_DIR)

# les .o
loader.o: $(SRC_DIR)loader.c $(INCLUDE_DIR)utils.h
	gcc $(CFLAGS) -c -o $(SRC_DIR)loader.o $(SRC_DIR)loader.c -I$(INCLUDE_DIR)

utils.o: $(SRC_DIR)utils.c $(INCLUDE_DIR)utils.h
	gcc $(CFLAGS) -c -o $(SRC_DIR)utils.o $(SRC_DIR)utils.c -I$(INCLUDE_DIR)

# les executables
isos_loader: loader.o utils.o
	gcc -o isos_loader $(SRC_DIR)loader.o $(SRC_DIR)utils.o -I$(INCLUDE_DIR) -L$(LIB_DIR) -rdynamic
ifneq ($(BONUS2),0)
	python3 src/encrypt_lib.py
endif

clean:
	rm -f $(EXEC) $(LIB_DIR)*.so $(SRC_DIR)*.o


