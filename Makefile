# ==============================
# Compilation Parameters
# ==============================
# C++ compiler to use
CXX = g++

# Compiler flags:
# -Wall     -> enable all common warnings
# -Wextra   -> enable extra warnings
# -O2       -> optimization level 2 (good balance between speed and compilation time)
CXXFLAGS = -Wall -Wextra -O2

# Linker flags:
# -lssl     -> link OpenSSL SSL library
# -lcrypto  -> link OpenSSL Crypto library
LDFLAGS = -lssl -lcrypto

# ==============================
# Executable Names
# ==============================
# Output binaries
TARGET_SEAL = seal
TARGET_OPEN = open

# ==============================
# Source Files
# ==============================
# Source code paths
SRC_SEAL = src/seal.cpp
SRC_OPEN = src/open.cpp

# ==============================
# Default Rule
# ==============================
# Build all executables
all: $(TARGET_SEAL) $(TARGET_OPEN)

# ==============================
# Build Rules
# ==============================
# Compile the "seal" program
$(TARGET_SEAL): $(SRC_SEAL)
	$(CXX) $(CXXFLAGS) $(SRC_SEAL) -o $(TARGET_SEAL) $(LDFLAGS)

# Compile the "open" program
$(TARGET_OPEN): $(SRC_OPEN)
	$(CXX) $(CXXFLAGS) $(SRC_OPEN) -o $(TARGET_OPEN) $(LDFLAGS)

# ==============================
# Cleaning Rules
# ==============================
# Remove compiled binaries and object files
clean:
	rm -f $(TARGET_SEAL) $(TARGET_OPEN) *.o

# Deep clean:
# Also remove generated test files (encrypted, decrypted, and keys)
distclean: clean
	rm -f *.enc *.dec *.pem