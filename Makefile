MAKEFLAGS += -r

# COMPILER = = = = = = =

CXX      := g++
CXXFLAGS := -std=c++20
CXXFLAGS += -g -O2
CXXFLAGS += -Wall -Wextra -Wpedantic
CXXFLAGS += -I./include/
CXXFLAGS += -lpthread
CXXFLAGS += -MMD -MP
# CXXFLAGS += -L.

AR       := ar

INC_DIR := include
LIB_DIR := lib
OUT_DIR := outputs

LIB_SRCS := src/stream/PNMStream.cpp

LIB_OBJS := $(patsubst src/%.cpp,$(OUT_DIR)/%.o,$(LIB_SRCS))
LIB_STATIC := $(LIB_DIR)/libpnmstream.a

DEMO_SRCS := examples/demo.cpp
DEMO_OBJS := $(OUT_DIR)/examples/demo.o
DEMO_BIN  := $(OUT_DIR)/pnmstream_demo

DEPS := $(LIB_OBJS:.o=.d) $(DEMO_OBJS:.o=.d)


# TOOLS = = = = = = = = = =

.PHONY: all clean test lib demo

all: lib demo

$(LIB_DIR):
	@mkdir -p $@

$(OUT_DIR)/stream/PNMStream.o: src/stream/PNMStream.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -I$(INC_DIR) -c $< -o $@

$(LIB_STATIC): $(LIB_OBJS)
	@mkdir -p $(LIB_DIR)
	$(AR) rcs $@ $(LIB_OBJS)

lib: $(LIB_STATIC)

$(OUT_DIR)/examples/demo.o: examples/demo.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -I$(INC_DIR) -c $< -o $@

$(DEMO_BIN): $(LIB_STATIC) $(DEMO_OBJS)
	$(CXX) $(CXXFLAGS) -o $@ $(DEMO_OBJS) -L$(LIB_DIR) -lpnmstream

demo: $(DEMO_BIN)

test:
	+$(MAKE) -C tests test

clean:
	rm -rf $(OUT_DIR) $(LIB_DIR)
	+$(MAKE) -C tests clean

-include $(DEPS)
