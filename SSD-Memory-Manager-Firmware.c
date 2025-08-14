#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define NUM_BLOCKS 16      // Total number of blocks in the SSD
#define PAGES_PER_BLOCK 4  // Number of pages per block
#define PAGE_SIZE 4096     // Page size in bytes (4KB)
#define MAX_ERASE_COUNT 100 // Maximum erase cycles per block (simplified)

typedef struct {
    int erase_count;       // Number of erase cycles for the block
    int valid_pages;       // Number of valid pages in the block
    char* data[PAGES_PER_BLOCK]; // Simulated page data
} Block;

typedef struct {
    Block blocks[NUM_BLOCKS]; // Array of blocks
    int lba_to_pba[NUM_BLOCKS * PAGES_PER_BLOCK]; // Logical to physical block address mapping
} SSD;

// Initialize the SSD
void init_ssd(SSD* ssd) {
    for (int i = 0; i < NUM_BLOCKS; i++) {
        ssd->blocks[i].erase_count = 0;
        ssd->blocks[i].valid_pages = 0;
        for (int j = 0; j < PAGES_PER_BLOCK; j++) {
            ssd->blocks[i].data[j] = NULL;
        }
    }
    // Initialize LBA to PBA mapping to -1 (unmapped)
    for (int i = 0; i < NUM_BLOCKS * PAGES_PER_BLOCK; i++) {
        ssd->lba_to_pba[i] = -1;
    }
    printf("SSD initialized with %d blocks, %d pages per block.\n", NUM_BLOCKS, PAGES_PER_BLOCK);
}

// Find a block with the lowest erase count for writing
int find_lowest_erase_block(SSD* ssd) {
    int min_erase_count = MAX_ERASE_COUNT + 1;
    int selected_block = -1;

    for (int i = 0; i < NUM_BLOCKS; i++) {
        if (ssd->blocks[i].erase_count < min_erase_count && ssd->blocks[i].valid_pages < PAGES_PER_BLOCK) {
            min_erase_count = ssd->blocks[i].erase_count;
            selected_block = i;
        }
    }
    return selected_block;
}

// Erase a block and increment its erase count
void erase_block(SSD* ssd, int block_idx) {
    if (ssd->blocks[block_idx].erase_count >= MAX_ERASE_COUNT) {
        printf("Block %d has reached its erase limit!\n", block_idx);
        return;
    }

    for (int i = 0; i < PAGES_PER_BLOCK; i++) {
        if (ssd->blocks[block_idx].data[i] != NULL) {
            free(ssd->blocks[block_idx].data[i]);
            ssd->blocks[block_idx].data[i] = NULL;
        }
    }
    ssd->blocks[block_idx].valid_pages = 0;
    ssd->blocks[block_idx].erase_count++;
    printf("Block %d erased, erase count: %d\n", block_idx, ssd->blocks[block_idx].erase_count);
}

// Write data to an SSD page with wear leveling
int write_page(SSD* ssd, int lba, const char* data) {
    if (lba < 0 || lba >= NUM_BLOCKS * PAGES_PER_BLOCK) {
        printf("Invalid LBA: %d\n", lba);
        return -1;
    }

    // Check if LBA is already mapped
    if (ssd->lba_to_pba[lba] != -1) {
        // Invalidate old page (simplified, in reality, mark as stale)
        int old_pba = ssd->lba_to_pba[lba];
        int old_block = old_pba / PAGES_PER_BLOCK;
        int old_page = old_pba % PAGES_PER_BLOCK;
        if (ssd->blocks[old_block].data[old_page] != NULL) {
            free(ssd->blocks[old_block].data[old_page]);
            ssd->blocks[old_block].data[old_page] = NULL;
            ssd->blocks[old_block].valid_pages--;
        }
    }

    // Find a block with space and lowest erase count
    int block_idx = find_lowest_erase_block(ssd);
    if (block_idx == -1) {
        printf("No free blocks available!\n");
        return -1;
    }

    // If block is full or needs erase
    if (ssd->blocks[block_idx].valid_pages == PAGES_PER_BLOCK) {
        erase_block(ssd, block_idx);
    }

    // Find free page in the block
    int page_idx = -1;
    for (int i = 0; i < PAGES_PER_BLOCK; i++) {
        if (ssd->blocks[block_idx].data[i] == NULL) {
            page_idx = i;
            break;
        }
    }

    if (page_idx == -1) {
        printf("No free pages in block %d!\n", block_idx);
        return -1;
    }

    // Write data to the page
    ssd->blocks[block_idx].data[page_idx] = (char*)malloc(PAGE_SIZE);
    strncpy(ssd->blocks[block_idx].data[page_idx], data, PAGE_SIZE - 1);
    ssd->blocks[block_idx].data[page_idx][PAGE_SIZE - 1] = '\0';
    ssd->blocks[block_idx].valid_pages++;

    // Update LBA to PBA mapping
    int pba = block_idx * PAGES_PER_BLOCK + page_idx;
    ssd->lba_to_pba[lba] = pba;
    printf("Wrote to LBA %d -> PBA %d (Block %d, Page %d)\n", lba, pba, block_idx, page_idx);
    return 0;
}

// Read data from an SSD page
char* read_page(SSD* ssd, int lba) {
    if (lba < 0 || lba >= NUM_BLOCKS * PAGES_PER_BLOCK) {
        printf("Invalid LBA: %d\n", lba);
        return NULL;
    }

    int pba = ssd->lba_to_pba[lba];
    if (pba == -1) {
        printf("LBA %d not mapped!\n", lba);
        return NULL;
    }

    int block_idx = pba / PAGES_PER_BLOCK;
    int page_idx = pba % PAGES_PER_BLOCK;
    if (ssd->blocks[block_idx].data[page_idx] == NULL) {
        printf("No data in Block %d, Page %d\n", block_idx, page_idx);
        return NULL;
    }

    printf("Read from LBA %d -> PBA %d (Block %d, Page %d)\n", lba, pba, block_idx, page_idx);
    return ssd->blocks[block_idx].data[page_idx];
}

// Print SSD status (erase counts and valid pages)
void print_ssd_status(SSD* ssd) {
    printf("\nSSD Status:\n");
    for (int i = 0; i < NUM_BLOCKS; i++) {
        printf("Block %d: Erase Count = %d, Valid Pages = %d\n", 
               i, ssd->blocks[i].erase_count, ssd->blocks[i].valid_pages);
    }
}

// Free SSD resources
void free_ssd(SSD* ssd) {
    for (int i = 0; i < NUM_BLOCKS; i++) {
        for (int j = 0; j < PAGES_PER_BLOCK; j++) {
            if (ssd->blocks[i].data[j] != NULL) {
                free(ssd->blocks[i].data[j]);
            }
        }
    }
}

int main() {
    SSD ssd;
    init_ssd(&ssd);

    // Simulate some write operations
    write_page(&ssd, 0, "Data for LBA 0");
    write_page(&ssd, 1, "Data for LBA 1");
    write_page(&ssd, 0, "Updated data for LBA 0"); // Rewrite to same LBA
    write_page(&ssd, 2, "Data for LBA 2");
    write_page(&ssd, 3, "Data for LBA 3");
    write_page(&ssd, 4, "Data for LBA 4"); // May trigger block erase if block is full

    // Read some data
    char* data = read_page(&ssd, 0);
    if (data) printf("Data at LBA 0: %s\n", data);
    data = read_page(&ssd, 1);
    if (data) printf("Data at LBA 1: %s\n", data);

    // Print SSD status
    print_ssd_status(&ssd);

    // Clean up
    free_ssd(&ssd);
    return 0;
}