CXX = g++
AR = ar
CPPFLAGS += -Iinc

BUILD = build
LIB = $(BUILD)/libneat.a
TEST = $(BUILD)/test_xor

SOURCES = $(wildcard src/*.cpp src/*/*.cpp)
OBJECTS = $(SOURCES:%.cpp=$(BUILD)/%.o)

all: $(LIB)

$(LIB): $(OBJECTS)
	rm -f $@
	$(AR) rcs $@ $^

$(BUILD)/%.o: %.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -MMD -MP -c $< -o $@

$(TEST): $(BUILD)/test/xor.o $(LIB)
	$(CXX) $(LDFLAGS) -o $@ $^

test: $(TEST)
	./$(TEST)

clean:
	rm -rf $(BUILD)

-include $(OBJECTS:.o=.d) $(BUILD)/test/xor.d

.PHONY: all test clean
