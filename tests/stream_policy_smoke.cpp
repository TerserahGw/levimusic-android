// Smoke test for src/StreamPolicy.hpp (pure logic, no I/O).
// Build: g++ -std=c++20 -Wall -Wextra -Werror -Isrc tests/stream_policy_smoke.cpp

#include <cstdio>
#include <string>
#include <vector>

#include "StreamPolicy.hpp"

namespace {

int failures = 0;
int checks = 0;

void check(bool condition, const char* expression, int line) {
    ++checks;
    if (!condition) {
        ++failures;
        std::printf("FAIL line %d: %s\n", line, expression);
    }
}

#define CHECK(expr) check(static_cast<bool>(expr), #expr, __LINE__)

using namespace lyra_stream;

void testRetryLadder() {
    CHECK(retryPath(0, false) == Path::Embedded);
    CHECK(retryPath(1, false) == Path::Reresolve);
    CHECK(retryPath(2, false) == Path::LowerQuality);
    CHECK(retryPath(3, false) == Path::GiveUp);
    CHECK(retryPath(3, true) == Path::OfflineFile);
    CHECK(retryPath(4, true) == Path::GiveUp);
    CHECK(canRetry(0, false));
    CHECK(canRetry(1, false));
    CHECK(!canRetry(2, false));  // next would be offline-or-give-up
    CHECK(canRetry(2, true));
    CHECK(!canRetry(3, true));
    CHECK(backoffMs(1) == 400);
    CHECK(backoffMs(2) == 1200);
    CHECK(backoffMs(3) == 2500);
    CHECK(backoffMs(9) == 2500);
    CHECK(droppedQuality(0) == 1);
    CHECK(droppedQuality(3) == 1);
    CHECK(droppedQuality(1) == 1);
    CHECK(std::string(pathName(Path::Embedded)) == "embedded");
    CHECK(std::string(pathName(Path::OfflineFile)) == "offline-file");
    CHECK(statusText(Path::Reresolve, 1).find("retry 1/3") !=
          std::string::npos);
    CHECK(statusText(Path::GiveUp, 3).find("failed") != std::string::npos);
    CHECK(timeoutText(2).find("timed out") != std::string::npos);
}

void testTimeout() {
    // Beta16: native pending timeouts must stay above the embedded
    // Java deadlines (resolve 35s + prepare 20s); Beta15's 20s/12s
    // cancelled valid cold resolves.
    CHECK(timeoutMs(0) >= 45000);
    CHECK(timeoutMs(1) >= 30000);
    CHECK(timeoutMs(2) >= 30000);
    CHECK(timeoutMs(0) > kJavaResolveDeadlineMs + kJavaPrepareDeadlineMs);
    CHECK(timeoutMs(1) > kJavaResolveDeadlineMs + kJavaPrepareDeadlineMs);
    CHECK(timeoutMs(2) > kJavaResolveDeadlineMs + kJavaPrepareDeadlineMs);
    CHECK(!pendingTimedOut(20000, 0));   // Beta15 timeout: still valid
    CHECK(!pendingTimedOut(42000, 0));   // inside Java resolve+prepare budget
    CHECK(!pendingTimedOut(12000, 1));   // Beta15 retry timeout
    CHECK(pendingTimedOut(timeoutMs(0), 0));
    CHECK(pendingTimedOut(60000, 2));
    CHECK(!pendingTimedOut(0, 0));
}

void testStaleDiscoveryBusy() {
    // Stale finish with nothing newer pending clears the busy flag.
    CHECK(staleDiscoveryClearsBusy(true, false));
    // A newer pending search owns the flag; stale result must not clear.
    CHECK(!staleDiscoveryClearsBusy(true, true));
    // A current (non-stale) finish never uses the stale path.
    CHECK(!staleDiscoveryClearsBusy(false, false));
    CHECK(!staleDiscoveryClearsBusy(false, true));
}

void testPrefetch() {
    CHECK(prefetchWindowMs(2, false, 5) == 120000);
    CHECK(prefetchWindowMs(1, false, 5) == 90000);
    CHECK(prefetchWindowMs(0, false, 5) == 45000);
    CHECK(prefetchWindowMs(0, true, 10) == 45000);
    CHECK(prefetchWindowMs(1, true, 10) == 90000);
    // Early trigger: 80s left on Balanced already prefetches (the old
    // trigger waited until 35s).
    CHECK(shouldPrefetch(80000, 240000, 1, false, 5, true));
    CHECK(!shouldPrefetch(100000, 240000, 1, false, 5, true));
    CHECK(shouldPrefetch(110000, 240000, 2, false, 5, true));
    CHECK(!shouldPrefetch(80000, 240000, 0, false, 5, true));
    CHECK(shouldPrefetch(40000, 240000, 0, true, 5, false));
    CHECK(!shouldPrefetch(80000, 240000, 1, false, 5, false));
    // Short track: halfway point.
    CHECK(shouldPrefetch(40000, 90000, 1, false, 5, true));
    CHECK(!shouldPrefetch(0, 90000, 1, false, 5, true));
    CHECK(!shouldPrefetch(-5, 90000, 1, false, 5, true));
}

void testSkipAndPause() {
    CHECK(duplicateStart(true, true, 100));
    CHECK(!duplicateStart(true, true, 400));
    CHECK(!duplicateStart(false, true, 100));  // different track wins
    CHECK(!duplicateStart(true, false, 100));  // not pending: restart ok
    CHECK(longPause(kLongPauseMs));
    CHECK(!longPause(kLongPauseMs - 1));
    CHECK(reuseAfterPause(true, false, false));
    CHECK(!reuseAfterPause(true, true, false));
    CHECK(!reuseAfterPause(true, false, true));
    CHECK(!reuseAfterPause(false, false, false));
}

void testListeningCredit() {
    CHECK(listeningCreditMs(100, true, true) == 100);
    // Worker stall while playing: credited, not capped at 1s.
    CHECK(listeningCreditMs(3000, true, true) == 3000);
    CHECK(listeningCreditMs(60000, true, true) == kListeningCreditCapMs);
    CHECK(listeningCreditMs(100, false, true) == 0);
    CHECK(listeningCreditMs(100, true, false) == 0);
    CHECK(listeningCreditMs(0, true, true) == 0);
    CHECK(listeningCreditMs(-5, true, true) == 0);
}

void testEstimateMinutes() {
    const std::int64_t now = 100LL * 24 * 3600 * 1000;
    const std::int64_t min = 60000;
    CHECK(estimateMinutesFromEvents({}, now, 7) == 0);
    // Outside the window.
    CHECK(estimateMinutesFromEvents({now - 8 * 24 * 60 * min}, now, 7) == 0);
    // One play: typical-track estimate, recap is not stuck at 0.
    CHECK(estimateMinutesFromEvents({now - 60 * min}, now, 7) == 3);
    // Three plays 4 minutes apart: 4 + 4 + 3.
    CHECK(estimateMinutesFromEvents(
              {now - 12 * min, now - 8 * min, now - 4 * min}, now, 7) == 11);
    // Long gap capped at 12 minutes.
    CHECK(estimateMinutesFromEvents({now - 300 * min, now - 4 * min}, now,
                                    7) == 15);
    // Unsorted input still works.
    CHECK(estimateMinutesFromEvents({now - 4 * min, now - 12 * min,
                                     now - 8 * min},
                                    now, 7) == 11);
}

void testUrlCache() {
    UrlCache cache;
    CHECK(cache.get("a", 0).empty());
    cache.put("a", {"https://x/1", "https://x/2"}, 1000);
    CHECK(cache.get("a", 2000).size() == 2);
    CHECK(cache.get("a", 1000 + kUrlCacheTtlMs - 1).size() == 2);
    // Expired: treated as absent so the caller re-resolves.
    CHECK(cache.get("a", 1000 + kUrlCacheTtlMs).empty());
    CHECK(cache.size() == 0);
    cache.put("", {"https://x"}, 0);
    cache.put("b", {}, 0);
    CHECK(cache.size() == 0);
    // Beta16: empty / no-URL replies are never stored or served, and
    // putting one drops any older entry for that id.
    cache.put("empty", {"", "http://insecure.example/a"}, 0);
    CHECK(cache.get("empty", 1).empty());
    CHECK(cache.size() == 0);
    cache.put("mixed", {"", "https://x/ok"}, 0);
    CHECK(cache.get("mixed", 1).size() == 1);
    CHECK(cache.get("mixed", 1).front() == "https://x/ok");
    cache.put("mixed", {}, 2);
    CHECK(cache.get("mixed", 3).empty());
    CHECK(cache.size() == 0);
    // Replace same id.
    cache.put("b", {"https://x/old"}, 0);
    cache.put("b", {"https://x/new"}, 10);
    CHECK(cache.size() == 1);
    CHECK(cache.get("b", 20).front() == "https://x/new");
    cache.invalidate("b");
    CHECK(cache.get("b", 20).empty());
    // Capacity: oldest evicted, recent kept.
    for (int i = 0; i < 12; ++i) {
        cache.put("t" + std::to_string(i), {"https://x/" + std::to_string(i)},
                  100 + i);
    }
    CHECK(cache.size() == kUrlCacheCapacity);
    CHECK(cache.get("t0", 200).empty());
    CHECK(cache.get("t11", 200).size() == 1);
    // Clock going backwards does not resurrect entries.
    cache.put("c", {"https://x/c"}, 100000);
    CHECK(cache.get("c", 50000).empty());
    cache.clear();
    CHECK(cache.size() == 0);
}

}  // namespace

int main() {
    testRetryLadder();
    testTimeout();
    testStaleDiscoveryBusy();
    testPrefetch();
    testSkipAndPause();
    testListeningCredit();
    testEstimateMinutes();
    testUrlCache();
    std::printf("stream_policy_smoke: %d checks, %d failures\n", checks,
                failures);
    return failures == 0 ? 0 : 1;
}
