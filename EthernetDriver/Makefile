# Define the C++ compiler
CXX = g++

# Define compiler flags
CXXFLAGS = -Wall -std=c++17

# Source directory
SRCDIR = source

# Output directory for the executable
OUTDIR = output

# Source directory for the shared
LIBSRCDIR = source/Lib/source

# include directory for the shared
INCDIR = source/Lib/include
SINCDIR = source/Lib

# Compiler flag to specify include directory
INCLUDES = -I$(INCDIR)
SINCLUDES = -I$(SINCDIR)
# Output directory for the shared
LIBOUTDIR = source/Lib

# Name of the source file
SRCNAME = RawServer.cpp
SRCNAME1 = nclient.cpp

# Name of the executable
EXENAME = server
EXENAME1 = nclient

# Name of the source file for shared lib
LIBSRCNAME = tcpudp.cpp

# Name of the so file for shared lib
LIBNAME = tcpudp.so


# Full path to the source files
SRC = $(SRCDIR)/$(SRCNAME)
SRC1 = $(SRCDIR)/$(SRCNAME1)
LIBSRC = $(LIBSRCDIR)/$(LIBSRCNAME)
HEADER = $(INCDIR)/NetSocket.h
SHEADER = 
# Full path to the output executable
TARGET = $(OUTDIR)/$(EXENAME)
TARGET1 = $(OUTDIR)/$(EXENAME1)
SHARED_LIB = $(LIBOUTDIR)/$(LIBNAME)






# Default target: build the server
#all: $(TARGET) $(TARGET1) 
# Build the shared lib along with target.
all: $(SHARED_LIB) $(TARGET) $(TARGET1) 


# Rule to build the executable
$(TARGET): $(SRC)
	@mkdir -p $(OUTDIR) # Create the output directory if it doesn't exist
	$(CXX) $(CXXFLAGS) $(SRC) -o $(TARGET)
	@echo "Built $(EXENAME) in $(OUTDIR)"
	
	
$(TARGET1): $(SRC1) $(SHEADER) $(HEADER)	
	$(CXX) $(CXXFLAGS) $(INCLUDES) $(SINCLUDES)  $(SRC1) -o $(TARGET1)
	@echo "Built $(EXENAME1) in $(OUTDIR)"


$(SHARED_LIB): $(LIBSRC) $(HEADER)
	$(CXX) $(CXXFLAGS) $(INCLUDES) $(LIBSRC) -shared -o $(SHARED_LIB)
	#$(CXX) -shared $< -o $@


# Clean rule to remove generated files
clean:
	@rm -f $(TARGET)
	@echo "Cleaned up $(EXENAME)"
	@rm -f $(TARGET1)
	@echo "Cleaned up $(EXENAME1)"
	@rm -f $(SHARED_LIB)
	@echo "Cleaned up $(LIBNAME)"

.PHONY: all clean
