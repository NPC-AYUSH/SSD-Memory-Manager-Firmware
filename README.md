SSD Memory Manager
A C-based SSD memory manager simulating flash memory with dynamic wear leveling and garbage collection.
Features

Dynamic wear leveling to evenly distribute block erases.
Garbage collection to reclaim space from blocks with invalid pages.
LBA-to-PBA mapping for read/write operations.
Simulates 16 blocks, each with 4 pages (4KB).
Status reporting for erase counts and valid pages.

Prerequisites

GCC compiler.
Linux, macOS, or Windows (with MinGW/MSYS2 or WSL).

Setup

Clone the repository:git clone https://github.com/your-username/ssd-memory-manager.git
cd ssd-memory-manager


Install GCC:
Linux: sudo apt install build-essential
macOS: brew install gcc
Windows: Use MinGW/MSYS2 or WSL.



Compilation
gcc -Wall -g -o ssd_manager ssd_manager.c

Usage
Run the program:
./ssd_manager  # Linux/macOS
ssd_manager.exe  # Windows

Output includes SSD initialization, write operations (with garbage collection), reads, and status:
SSD initialized with 16 blocks, 4 pages per block.
Wrote to LBA 0 -> PBA 0 (Block 0, Page 0)
...
No free blocks, initiating garbage collection...
Data at LBA 0: Data for LBA 0
SSD Status:
Block 0: Erase Count = 0, Valid Pages = 4
...

Limitations

Simplified: No static wear leveling or TRIM.
Fixed-size: 16 blocks, 4 pages/block.
Software-only simulation.

Contributing
Fork, make changes, and submit a pull request.