# https://stackoverflow.com/questions/30573481/how-to-write-a-makefile-with-separate-source-and-header-directories
# g++ options:
# -g: debug info
# -o: output
# -c: compile

CC = g++

SRC_DIR = src
OBJ_DIR = obj
BIN_DIR = bin
SHDR_DIR = $(BIN_DIR)/shaders
RES_DIR = $(BIN_DIR)/resources
TXTR_DIR=$(RES_DIR)/textures
RES_OBJ_DIR = $(RES_DIR)/objects

TARGET := $(BIN_DIR)/main
SRC = $(wildcard $(SRC_DIR)/*.cpp)
OBJ = $(patsubst $(SRC_DIR)/%.cpp, $(OBJ_DIR)/%.o, $(SRC))

BUILD_START := $(shell date +%s%N)

# CPP: (C) (P)re(P)rocessor
# -I Preprossessor flag
CPPFLAGS = -Iinclude -MMD -MD 
# Some warnings about bad code
CFLAGS = -Wall -g
# -L Linker flag
# Disable if no lib/ directory
LDFLAGS = -Llib
LDLIBS = -lm

# OPENGL flags
OPENGL_FLAGS= \
			  -lGLEW\
			  -lGL\
			  -lX11\
			  -lpthread\
			  -lXrandr\
			  -lXi\
			  -ldl\
			  -lassimp\
			  `pkg-config --static --libs glfw3`
			  #-lglfw3
			  #-lGLESv2\

.PHONY : all clean # Makes sure no all file is built

# default target
all : $(TARGET) $(SHDR_DIR) $(TXTR_DIR) $(RES_OBJ_DIR)
	@echo Compile $(SRC)
	@echo Build $(OBJ)
	@echo Target $(TARGET)
	cp -rv shaders/* $(SHDR_DIR)
	cp -rv resources/textures/* $(TXTR_DIR)
	cp -rv resources/objects/*  $(RES_OBJ_DIR)
	@ms=$$(( ($$(date +%s%N) - $(BUILD_START)) / 1000000 )); \
	printf "Total build time: %d.%03d s\n" $$((ms / 1000)) $$((ms % 1000))

# Build OBJ files
$(TARGET) : $(OBJ) | $(BIN_DIR)
	@echo Building OBJ files
	$(CC) $(OPENGL_FLAGS) $(LDFLAGS) $^ $(LDLIBS) -o $@


# Compiles .cpp files
$(OBJ_DIR)/%.o : $(SRC_DIR)/%.cpp | $(OBJ_DIR)
	@echo Compiling .cpp files
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

# Creates bin/ if it doesnt exist
$(BIN_DIR) $(OBJ_DIR) $(SHDR_DIR) $(TXTR_DIR) $(RES_OBJ_DIR):
	mkdir -p $@

run:
	prime-run mangohud ./bin/main $(ARGS)

plot:
	python3 plot.py $(ARGS)

clean : $(BIN_DIR) $(OBJ_DIR)
	rm -rv $(BIN_DIR) $(OBJ_DIR)

-include $(OBJ:.o=.d)

.PHONY: all clean run plot
