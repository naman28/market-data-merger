CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -pthread
INCLUDES = -Iinclude
SRCDIR = src
OBJDIR = obj
TESTDIR = test
TESTOBJDIR = $(OBJDIR)/test
BINDIR = bin

SOURCES = $(wildcard $(SRCDIR)/*.cpp)
OBJECTS = $(patsubst $(SRCDIR)/%.cpp,$(OBJDIR)/%.o,$(SOURCES))
MAIN_OBJECT = $(OBJDIR)/main.o
EXECUTABLE = $(BINDIR)/market_data_merger

TEST_SOURCES = $(wildcard $(TESTDIR)/*.cpp)
TEST_OBJECTS = $(patsubst $(TESTDIR)/%.cpp,$(TESTOBJDIR)/%.o,$(TEST_SOURCES))
TEST_EXECUTABLE = $(BINDIR)/test_market_data_merger

all: $(EXECUTABLE) $(TEST_EXECUTABLE)

$(EXECUTABLE): $(filter-out $(MAIN_OBJECT), $(OBJECTS)) $(MAIN_OBJECT)
	@mkdir -p $(BINDIR)
	$(CXX) $(CXXFLAGS) $(filter-out $(MAIN_OBJECT), $(OBJECTS)) $(MAIN_OBJECT) -o $@

$(TEST_EXECUTABLE): $(filter-out $(MAIN_OBJECT), $(OBJECTS)) $(TEST_OBJECTS)
	@mkdir -p $(BINDIR)
	$(CXX) $(CXXFLAGS) $(filter-out $(MAIN_OBJECT), $(OBJECTS)) $(TEST_OBJECTS) -o $@

$(OBJDIR)/%.o: $(SRCDIR)/%.cpp
	@mkdir -p $(OBJDIR)
	$(CXX) $(CXXFLAGS) $(INCLUDES) -c $< -o $@

$(TESTOBJDIR)/%.o: $(TESTDIR)/%.cpp
	@mkdir -p $(TESTOBJDIR)
	$(CXX) $(CXXFLAGS) $(INCLUDES) -c $< -o $@

$(MAIN_OBJECT): $(SRCDIR)/main.cpp
	@mkdir -p $(OBJDIR)
	$(CXX) $(CXXFLAGS) $(INCLUDES) -c $< -o $@

clean:
	rm -rf $(OBJDIR) $(TESTOBJDIR) $(BINDIR)

.PHONY: all clean
