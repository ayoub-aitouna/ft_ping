CC = gcc
CXX = g++
CFLAGS = -Wall -Wextra  -MMD -MP 
LDFLAGS = -lm

SRC = $(wildcard src/*.c src/**/*.c)
TARGET_NAME = ft_ping
BUILD_DIR = build
BIN_DIR = bin

OBJS_DIR = $(BUILD_DIR)/objs
TARGET = ${BIN_DIR}/${TARGET_NAME}
OBJS=$(patsubst %.c, $(OBJS_DIR)/%.o, ${SRC})
DEPS=$(OBJS:.o=.d)

.PHONY: all
all: ${TARGET}

${TARGET}: ${OBJS}
	mkdir -p ${dir $@}
	$(CC) -o $@ $(OBJS) $(LDFLAGS)

$(OBJS_DIR)/%.o: %.c
	@mkdir -p ${dir $@}
	@$(CC) -c $(CFLAGS) -o $@ $<

.PHONY: clean
clean:
	@rm -rf $(OBJS) $(DEPS)
	@echo "deleted [Objects|Dependency files] & ${TARGET}"

.PHONY: fclean
fclean: clean
	@rm -rf  build bin
	@echo "deleted build directory"

.PHONY: re
re : fclean  ${TARGET}

.PHONY: spinup
spinup:
	@echo "Staring Docker Container" 
	@docker build -t ft_ping .
	@docker run -v $${PWD}:/app -it ft_ping zsh


.PHONY: help
help:
	@echo "Usage: make [target]"
	@echo "Targets:"
	@echo "   all      Build the project (default target)"
	@echo "   clean    Remove object files and intermediate build files"
	@echo "   fclean   Remove the build directory"
	@echo "   re       Clean and rebuild"
	@echo "   spinup   create a container and launch it for testing"
	@echo "   help     Show this help message"
	
-include $(DEPS)