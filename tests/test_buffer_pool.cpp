
#include <gtest/gtest.h>
#include "buffer_pool.h"
#include "lru.h"
#include "clock.h"

TEST(BufferPoolTest, FirstAccessIsMiss) {
    LRU policy;
    BufferPool pool(3, policy);

    pool.Access(1, 'R');

    EXPECT_EQ(pool.GetStats().misses, 1);
    EXPECT_EQ(pool.GetStats().hits, 0);
}

TEST(BufferPoolTest, RepeatedAccessIsHit) {
    LRU policy;
    BufferPool pool(3, policy);

    pool.Access(1, 'R');
    pool.Access(1, 'R');

    EXPECT_EQ(pool.GetStats().hits, 1);
    EXPECT_EQ(pool.GetStats().misses, 1);
}

TEST(BufferPoolTest, FullPoolCausesEviction) {
    LRU policy;
    BufferPool pool(2, policy);

    pool.Access(1, 'R');
    pool.Access(2, 'R');
    pool.Access(3, 'R');

    EXPECT_EQ(pool.GetStats().evictions, 1);
}

TEST(BufferPoolTest, DirtyPageWriteback) {
    LRU policy;
    BufferPool pool(1, policy);

    pool.Access(1, 'W');
    pool.Access(2, 'R');

    EXPECT_EQ(pool.GetStats().writebacks, 1);
}

TEST(BufferPoolTest, CleanPageNoWriteback) {
    LRU policy;
    BufferPool pool(1, policy);

    pool.Access(1, 'R');
    pool.Access(2, 'R');

    EXPECT_EQ(pool.GetStats().writebacks, 0);
}

TEST(BufferPoolTest, WriteHitMarksPageDirty) {
    LRU policy;
    BufferPool pool(1, policy);

    pool.Access(1, 'R');
    pool.Access(1, 'W');
    pool.Access(2, 'R');

    EXPECT_EQ(pool.GetStats().hits, 1);
    EXPECT_EQ(pool.GetStats().writebacks, 1);
}

TEST(BufferPoolTest, HitRatioCalculation) {
    LRU policy;
    BufferPool pool(2, policy);

    pool.Access(1, 'R');
    pool.Access(1, 'R');

    EXPECT_DOUBLE_EQ(pool.HitRatio(), 0.5);
}

TEST(BufferPoolTest, NoFinalFlush) {
    LRU policy;
    BufferPool pool(2, policy);

    pool.Access(1, 'W');
    pool.Access(2, 'W');

    EXPECT_EQ(pool.GetStats().writebacks, 0);
}

TEST(LRUTest, EvictsLeastRecentlyUsed) {
    LRU policy;

    policy.RecordAccess(1);
    policy.RecordAccess(2);
    policy.RecordAccess(3);
    policy.RecordAccess(1);

    EXPECT_EQ(policy.Evict(), 2);
}

TEST(LRUTest, RemovesPageCorrectly) {
    LRU policy;

    policy.RecordAccess(1);
    policy.RecordAccess(2);
    policy.Remove(1);

    EXPECT_EQ(policy.Size(), 1);
    EXPECT_EQ(policy.Evict(), 2);
}

TEST(ClockTest, InitialEviction) {
    Clock policy(3);

    policy.RecordAccess(1);
    policy.RecordAccess(2);
    policy.RecordAccess(3);

    EXPECT_EQ(policy.Evict(), 1);
}

TEST(ClockTest, SecondChance) {
    Clock policy(3);
    BufferPool pool(3, policy);

    pool.Access(1, 'R');
    pool.Access(2, 'R');
    pool.Access(3, 'R');
    pool.Access(4, 'R');
    pool.Access(2, 'R');
    pool.Access(5, 'R');

    EXPECT_EQ(pool.GetStats().hits, 1);
    EXPECT_EQ(pool.GetStats().misses, 5);
    EXPECT_EQ(pool.GetStats().evictions, 2);

    // Page 2 should have received a second chance.
    pool.Access(2, 'R');

    EXPECT_EQ(pool.GetStats().hits, 2);
}
