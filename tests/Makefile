CXX      := g++
CXXSTD   := -std=c++20
CXXFLAGS := $(CXXSTD) -g -Wall -Wextra -Wpedantic -MMD -MP

INC_DIR  := ../include
OUT_DIR  := outputs

GTEST_LIBS := -lgtest -lgtest_main -lpthread

LIB_SRCS := ../src/stream/PNMStream.cpp

LIB_OBJS := $(OUT_DIR)/stream/PNMStream.o

TEST_SRCS := test_Math.cpp test_Pixel.cpp test_PNMStream.cpp test_Color.cpp test_ColorSpace.cpp test_Stability.cpp test_Utils.cpp
TEST_OBJS := $(addprefix $(OUT_DIR)/,$(TEST_SRCS:.cpp=.o))
TEST_BIN  := $(OUT_DIR)/test_pnmstream

DEPS := $(LIB_OBJS:.o=.d) $(TEST_OBJS:.o=.d)

.PHONY: all clean test

all: $(TEST_BIN)

# Generic rule: compile any .cpp to .o under outputs/
$(OUT_DIR)/%.o: %.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -I$(INC_DIR) -c $< -o $@

$(OUT_DIR)/%.o: ../src/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -I$(INC_DIR) -c $< -o $@

$(TEST_BIN): $(LIB_OBJS) $(TEST_OBJS)
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -o $@ $^ $(GTEST_LIBS)

test: $(TEST_BIN)
	./$(TEST_BIN)

clean:
	rm -rf $(OUT_DIR)

-include $(DEPS)
