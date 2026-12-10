# Define the C++ compiler
CXX = g++

# Compiler flags: -Wall for warnings, -std for C++ standard, -I for include paths
# INCLUDES should be used when compiling source files into object files
CXXFLAGS = -Wall -std=c++17 $(INCLUDES)

# Include directories
INCLUDES = -I. -I./API -I./Impl

# Platform-specific settings
ifeq ($(OS),Windows_NT)
	IMPL_SRC = Impl/WindowWin32.cpp
	LDFLAGS = -lgdi32 -luser32
	TARGET = Main.exe
else
	IMPL_SRC = Impl/Window_Impl.cpp
	LDFLAGS = -lX11
	TARGET = Main
endif

# Source files list
# Use `wildcard` to automatically find .cpp files in specified directories
SRCS = $(wildcard API/*.cpp API/ImageLoader/*.cpp) $(IMPL_SRC)

# Object files (generated from source files)
# For each .cpp file in SRCS, replace .cpp with .o to get the object file name
OBJS = $(patsubst %.cpp,%.o,$(SRCS))

# The default rule (executed when you type 'make')
all: $(TARGET)

# Rule to link the executable from object files
$(TARGET): $(OBJS)
	$(CXX) $(OBJS) $(LDFLAGS) -o $(TARGET)

# Pattern rule to compile each .cpp file into a .o file
# $< is the first prerequisite (the .cpp file)
# $@ is the target (the .o file)
%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

TextureTests:
	$(CXX) $(CXXFLAGS) -I. -I./API Tests/TextureTests.cpp API/GraphicsDGL.cpp API/Textures.cpp -lgdi32 -luser32 -o TextureTests.exe

run:
	.\Main.exe

# Rule to clean up generated files
clean:
	rm -f $(OBJS) $(TARGET)


