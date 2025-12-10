CXX = g++
CXXFLAGS = -std=c++17 -w -c
AR = ar
ARFLAGS = rcs

# Library name
LIB = libMemoryManager.a

# Library object
OBJECTS = MemoryManager.o

# Default target
all: $(LIB)

# Create the static library
$(LIB): $(OBJECTS)
	$(AR) $(ARFLAGS) $@ $^

# Compile source files to object files
%.o: %.cpp
	$(CXX) $(CXXFLAGS) $< -o $@

# Clean up
clean:
	rm -f $(OBJECTS) $(LIB)
