#!/usr/bin/env python3
"""Beta16 hotfix guards: search resilience, timeouts, busy clear.

Behavioral coverage lives in tests/stream_policy_smoke.cpp (timeouts,
empty-cache, stale-busy) and the embedded unit tests (DiscoveryTest,
SearchFallbackTest, StreamReliabilityTest). This smoke pins the
wiring and metadata so the hotfix cannot silently regress.
"""
import pathlib, re, sys
root = pathlib.Path(__file__).resolve().parent.parent
def read(p): return (root / p).read_text(encoding="utf-8", errors="ignore")
fail = []
def check(cond, msg):
    if not cond: fail.append(msg)

check(read("VERSION").strip() != "1.9.8" or int(read("BETA_ITERATION").strip()) in (0,) or int(read("BETA_ITERATION").strip()) >= 16, "BETA_ITERATION < 16")
check(read("VERSION").strip() != "1.9.8" or "Beta16" in read("levimod.json") or "Stable" in read("levimod.json"), "levimod not Beta16/Stable")  # 1.9.9+ inherits
check((root / "docs/1.9.8-BETA16.md").exists(), "Beta16 doc missing")

# Aurelis API stays removed.
for p in ["src/LeviMusic.cpp", "webui/index.html"]:
    s = read(p)
    check("altare" not in s and "aurelis-symphony" not in s,
          f"{p} hosted API host remains")
emb = "\n".join(read(str(p.relative_to(root)))
                for p in (root / "embedded_engine/src/main").rglob("*.java"))
check("altare" not in emb and "aurelis-symphony" not in emb,
      "embedded hosted API host remains")

# Native timeouts above Java resolve(35s)+prepare(20s) deadlines.
# Guard the Java deadline and its unit test together (CI run 51577656653
# failed testDebugUnitTest when only the deadline moved 22s -> 35s).
check("resolveDeadline(long now){return now+35000;}" in emb,
      "Java resolve deadline is not 35s")
recovery_test = read("embedded_engine/src/test/java/com/reaaurelis/levimusic/embedded/PlaybackRecoveryTest.java")
check("assertEquals(36000,deadline)" in recovery_test,
      "PlaybackRecoveryTest deadline expectation out of sync")
policy = read("src/StreamPolicy.hpp")
m = re.search(r"timeoutMs\(int attempt\) \{([^}]*)\}", policy)
check(m is not None, "timeoutMs missing")
if m:
    values = [int(v) for v in re.findall(r"return (\d+);", m.group(1))]
    check(len(values) >= 3 and values[0] >= 45000,
          f"attempt0 timeout {values} < 45s")
    check(all(v >= 30000 for v in values[1:]),
          f"retry timeouts {values} < 30s")
check("staleDiscoveryClearsBusy" in policy, "busy-clear policy missing")
check("usableUrl" in policy, "empty-cache guard missing")

native = read("src/LeviMusic.cpp")
check("clearBusyIfStale" in native, "finishDiscovery stale clear missing")
check('"invalidate"' in native or '\\"invalidate\\"' in native,
      "retry-1 async invalidate missing")
check("retryDeferUntil" in native, "discovery deferral bound missing")

# Embedded search resilience wiring.
check((root / "embedded_engine/src/main/java/com/reaaurelis/levimusic/"
       "embedded/SearchFallback.java").exists(), "SearchFallback missing")
manager = read("embedded_engine/src/main/java/com/reaaurelis/levimusic/"
               "embedded/MusicSourceManager.java")
check("resetCooldown" in manager, "cooldown reset missing")
check("tryPrimary" in manager and "tryFallback" in manager,
      "both-provider search missing")
local = read("embedded_engine/src/main/java/com/reaaurelis/levimusic/"
             "embedded/LocalEngine.java")
for token in ["typedAlternate", "typedCategoryAlternate", "youtubeSearch(input)",
              "providerOrder", "failedJson"]:
    check(token in local, f"LocalEngine {token} missing")

reliability = read("embedded_engine/src/main/java/com/reaaurelis/levimusic/"
                   "embedded/StreamReliability.java")
check("joinPrefetchRecheck" in reliability, "join-prefetch recheck missing")
check("hasCandidates" in reliability, "empty-cache guard missing")
playback = read("embedded_engine/src/main/java/com/reaaurelis/levimusic/"
                "embedded/AsyncPlayback.java")
check("joinedPrefetch" in playback, "join-prefetch wait missing")
check('"invalidate"' in playback, "invalidate command missing")

if fail:
    print("beta16_hotfix_smoke FAIL:"); [print(" -", f) for f in fail]; sys.exit(1)
print("beta16_hotfix_smoke OK")
