
#include <gtest/gtest.h>
#include <utility>
#include "buffer_pool.h"
#include "lru.h"
#include "clock.h"
#include "lru2.h"
#include "arc.h"

namespace {

void RunTinyTrace(BufferPool& pool) {
    const std::pair<int, char> accesses[] = {
        {1, 'R'}, {2, 'R'}, {3, 'W'}, {1, 'R'}, {4, 'R'}, {2, 'R'},
        {5, 'W'}, {1, 'R'}, {2, 'R'}, {3, 'R'}, {4, 'W'}, {5, 'R'},
        {1, 'R'}, {6, 'R'}, {2, 'R'}, {1, 'W'}, {3, 'R'}, {7, 'R'},
        {1, 'R'}, {2, 'R'}, {3, 'R'}, {4, 'R'}, {5, 'R'}, {1, 'R'}
    };

    for (const auto& access : accesses) {
        pool.Access(access.first, access.second);
    }
}

}  // namespace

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

TEST(LRU2Test, EvictsPageWithFewerThanTwoAccessesFirst) {
    LRU2 policy;

    policy.RecordAccess(1);
    policy.RecordAccess(1);
    policy.RecordAccess(2);
    policy.RecordAccess(2);
    policy.RecordAccess(3);

    EXPECT_EQ(policy.Evict(), 3);
}

TEST(LRU2Test, EvictsPageWithOldestSecondMostRecentAccess) {
    LRU2 policy;

    policy.RecordAccess(1);
    policy.RecordAccess(2);
    policy.RecordAccess(1);
    policy.RecordAccess(2);

    EXPECT_EQ(policy.Evict(), 1);
}

TEST(LRU2Test, EvictsEarliestFirstAccessAmongPagesSeenOnce) {
    LRU2 policy;

    policy.RecordAccess(1);
    policy.RecordAccess(2);
    policy.RecordAccess(3);
    policy.RecordAccess(2);

    EXPECT_EQ(policy.Evict(), 1);
}

TEST(LRU2Test, RemoveResetsPageHistory) {
    LRU2 policy;

    policy.RecordAccess(1);
    policy.RecordAccess(1);
    policy.Remove(1);

    policy.RecordAccess(1);
    policy.RecordAccess(2);
    policy.RecordAccess(2);

    EXPECT_EQ(policy.Evict(), 1);
}

TEST(LRU2Test, WorksWithBufferPoolEvictions) {
    LRU2 policy;
    BufferPool pool(2, policy);

    pool.Access(1, 'R');
    pool.Access(2, 'R');
    pool.Access(1, 'R');
    pool.Access(3, 'R');
    pool.Access(2, 'R');

    const Statistics stats = pool.GetStats();
    EXPECT_EQ(stats.hits, 1);
    EXPECT_EQ(stats.misses, 4);
    EXPECT_EQ(stats.evictions, 2);
}

TEST(LRU2Test, MatchesTinyTraceExpectedResults) {
    LRU2 policy;
    BufferPool pool(3, policy);

    RunTinyTrace(pool);

    const Statistics stats = pool.GetStats();
    EXPECT_EQ(stats.hits, 9);
    EXPECT_EQ(stats.misses, 15);
    EXPECT_EQ(stats.evictions, 12);
    EXPECT_EQ(stats.writebacks, 3);
    EXPECT_DOUBLE_EQ(pool.HitRatio(), 0.375);
}

TEST(ARCTest, B1GhostHitAdaptsReplacement) {
    ARC policy(2);
    BufferPool pool(2, policy);

    pool.Access(1, 'R');
    pool.Access(2, 'R');
    pool.Access(1, 'R');
    pool.Access(3, 'R');
    pool.Access(2, 'R');  // B1 ghost hit
    pool.Access(1, 'R');  // B2 ghost hit after the replacement

    const Statistics stats = pool.GetStats();
    EXPECT_EQ(stats.hits, 1);
    EXPECT_EQ(stats.misses, 5);
    EXPECT_EQ(stats.evictions, 3);
}

TEST(ARCTest, MatchesTinyTraceExpectedResults) {
    ARC policy(3);
    BufferPool pool(3, policy);

    RunTinyTrace(pool);

    const Statistics stats = pool.GetStats();
    EXPECT_EQ(stats.hits, 6);
    EXPECT_EQ(stats.misses, 18);
    EXPECT_EQ(stats.evictions, 15);
    EXPECT_EQ(stats.writebacks, 4);
    EXPECT_DOUBLE_EQ(pool.HitRatio(), 0.25);
}