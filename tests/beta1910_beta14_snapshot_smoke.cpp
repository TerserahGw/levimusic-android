// 1.9.10 Beta14 snapshot hardening: segment input mutation tests.
// Mutating any single keyed input (string, int, bool, list element)
// must move the revision; unchanged inputs must not rebuild.
#include "../src/SnapshotSegments.hpp"

#include <cassert>
#include <cstdio>
#include <string>
#include <vector>

using namespace lm_snapshot;

struct Inputs {
    std::string name = "Recently Played";
    std::string source = "@browse:MPRE1";
    int color = 3;
    bool enabled = true;
    std::vector<std::string> ids = {"a", "b", "c"};
};

static std::string keyOf(const Inputs& in) {
    KeyBuilder kb;
    kb.add(in.name).add(in.source).addInt(in.color).addBool(in.enabled);
    for (const auto& id : in.ids) kb.add(id);
    return kb.take();
}
static std::string buildOf(const Inputs& in) {
    std::string o = ",\"seg\":{\"name\":\"" + in.name +
                    "\",\"source\":\"" + in.source +
                    "\",\"color\":" + std::to_string(in.color) +
                    ",\"enabled\":" + (in.enabled ? "true" : "false") +
                    ",\"ids\":[";
    for (size_t i = 0; i < in.ids.size(); ++i) {
        if (i) o += ',';
        o += "\"" + in.ids[i] + "\"";
    }
    return o + "]}}";
}

int main() {
    SegmentCache cache;
    Inputs base;
    int builds = 0;
    auto resolve = [&](const Inputs& in) {
        return cache.resolve(keyOf(in), [&] {
            ++builds;
            return buildOf(in);
        });
    };
    auto r0 = resolve(base);
    assert(builds == 1 && r0.second == 1);
    auto r1 = resolve(base);
    assert(builds == 1 && r1.second == r0.second);  // no rebuild, no bump

    // Each single-input mutation moves rev exactly once.
    std::vector<Inputs> mutants;
    { Inputs m = base; m.name = "Other"; mutants.push_back(m); }
    { Inputs m = base; m.source = "@browse:MPRE2"; mutants.push_back(m); }
    { Inputs m = base; m.color = 4; mutants.push_back(m); }
    { Inputs m = base; m.enabled = false; mutants.push_back(m); }
    { Inputs m = base; m.ids[0] = "z"; mutants.push_back(m); }
    { Inputs m = base; m.ids[2] = "z"; mutants.push_back(m); }
    { Inputs m = base; m.ids.push_back("d"); mutants.push_back(m); }
    { Inputs m = base; m.ids.pop_back(); mutants.push_back(m); }
    uint64_t prev = r0.second;
    for (const auto& m : mutants) {
        auto r = resolve(m);
        assert(r.second == prev + 1);
        prev = r.second;
        auto again = resolve(m);
        assert(again.second == prev);  // stable after mutation
    }
    // Returning to base content bumps again (bytes differ from last).
    auto back = resolve(base);
    assert(back.second == prev + 1);
    assert(*back.first == buildOf(base));
    std::printf("beta1910_beta14_snapshot_smoke OK builds=%d rev=%llu\n",
                builds, (unsigned long long)back.second);
    return 0;
}
