#include <assert.h>
#include <stdint.h>
#include <stdio.h>

#include "sst.h"
#include "sst_mpool.h"

static unsigned int faultCount;

void DBC_fault_handler(char const *module, int label) {
    fprintf(stderr, "[DBC] %s:%d\n", module, label);
    ++faultCount;
}

#define BLK_SIZE 16U
#define N_BLK    4U

static uint8_t poolSto[N_BLK * BLK_SIZE];
static uint8_t otherSto[N_BLK * BLK_SIZE];

static void test_init(void) {
    SST_MPool mp;
    SST_MPool_init(&mp, poolSto, sizeof(poolSto), BLK_SIZE);

    assert(SST_MPool_getBlockSize(&mp) == BLK_SIZE);
    assert(SST_MPool_getFree(&mp) == N_BLK);
    assert(SST_MPool_getUse(&mp) == 0U);
    assert(SST_MPool_getMin(&mp) == N_BLK);
    assert(faultCount == 0U);
}

static void test_get_put(void) {
    SST_MPool mp;
    void *blk[N_BLK];
    SST_MPool_init(&mp, poolSto, sizeof(poolSto), BLK_SIZE);

    for (uint16_t i = 0U; i < N_BLK; ++i) {
        blk[i] = SST_MPool_get(&mp);
        assert(blk[i] != (void *)0);
        assert((uint8_t *)blk[i] >= poolSto);
        assert((uint8_t *)blk[i] < &poolSto[sizeof(poolSto)]);
        for (uint16_t j = 0U; j < i; ++j) {
            assert(blk[i] != blk[j]);
        }
    }

    // the pool is empty, so no more blocks are handed out
    assert(SST_MPool_get(&mp) == (void *)0);
    assert(SST_MPool_getUse(&mp) == N_BLK);
    assert(SST_MPool_getFree(&mp) == 0U);
    assert(SST_MPool_getMin(&mp) == 0U);

    for (uint16_t i = 0U; i < N_BLK; ++i) {
        SST_MPool_put(&mp, blk[i]);
    }
    assert(SST_MPool_getFree(&mp) == N_BLK);
    assert(SST_MPool_getUse(&mp) == 0U);
    // the minimum # of free blocks is a sticky high-water mark
    assert(SST_MPool_getMin(&mp) == 0U);
    assert(faultCount == 0U);
}

static void test_block_round_up(void) {
    SST_MPool mp;
    SST_MPool_init(&mp, poolSto, sizeof(poolSto), BLK_SIZE - 4U);

    // the block size is rounded up to a whole number of free links
    SST_MPoolSize const sz = SST_MPool_getBlockSize(&mp);
    assert(sz >= (BLK_SIZE - 4U));
    assert((sz % (SST_MPoolSize)sizeof(void *)) == 0U);
    assert(faultCount == 0U);
}

static void test_foreign_block(void) {
    SST_MPool mp;
    SST_MPool_init(&mp, poolSto, sizeof(poolSto), BLK_SIZE);

    // a block that does not belong to this pool is rejected
    SST_MPool_put(&mp, otherSto);
    assert(faultCount > 0U);
}

int main(void) {
    test_init();
    test_get_put();
    test_block_round_up();
    test_foreign_block();
    return 0;
}
