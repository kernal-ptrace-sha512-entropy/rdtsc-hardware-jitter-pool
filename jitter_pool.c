#include <stdio.h>
#include <stdint.h>
#include <unistd.h>

#define POOL_WORDS 8
#define ROTR64(x, n) (((x) >> (n)) | ((x) << (64 - (n))))

/* Read 64-bit CPU Time-Stamp Counter directly via x86_64 assembly */
static inline uint64_t read_tsc(void) {
    uint32_t lo, hi;
    __asm__ __volatile__ ("rdtsc" : "=a"(lo), "=d"(hi));
    return ((uint64_t)hi << 32) | lo;
}

/* Non-linear ARX (Add-Rotate-XOR) state permutation */
static void mix_pool(uint64_t pool[POOL_WORDS], uint64_t sample) {
    for (int i = 0; i < POOL_WORDS; i++) {
        uint64_t prev = pool[(i + POOL_WORDS - 1) & (POOL_WORDS - 1)];
        pool[i] ^= sample + 0x9e3779b97f4a7c15ULL + (prev << 6) + (prev >> 2);
        pool[i] = ROTR64(pool[i], (i * 7 + 13) & 63) ^ prev;
        sample = ROTR64(sample ^ pool[i], 19);
    }
}

int main(void) {
    uint64_t entropy_pool[POOL_WORDS] = {
        0x6a09e667f3bcc908ULL, 0xbb67ae8584caa73bULL,
        0x3c6ef372fe94f82bULL, 0xa54ff53a5f1d36f1ULL,
        0x510e527fade682d1ULL, 0x9b05688c2b3e6c1fULL,
        0x1f83d9abfb41bd6bULL, 0x5be0cd19137e2179ULL
    };

    /* Harvest CPU execution timing jitter across 4096 scheduler micro-loops */
    for (int round = 0; round < 4096; round++) {
        uint64_t t0 = read_tsc();
        for (volatile int spin = 0; spin < 64; spin++);
        uint64_t t1 = read_tsc();
        mix_pool(entropy_pool, t1 - t0);
    }

    printf("[+] 512-Bit Hardware Jitter Digest:\n    ");
    for (int i = 0; i < POOL_WORDS; i++) {
        printf("%016lx", entropy_pool[i]);
        if (i == 3) printf("\n    ");
    }
    printf("\n");
    return 0;
}
