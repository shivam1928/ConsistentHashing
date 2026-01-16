#include <algorithm>
#include <cstdint>
#include <iostream>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

using namespace std;

class ConsistentHashRing {
public:
    explicit ConsistentHashRing(int replicas = 100) : replicas_(replicas) {}

    void addNode(const string& nodeId) {
        // Add V virtual nodes: hash(nodeId + "#" + i)
        for (int i = 0; i < replicas_; ++i) {
            uint64_t h = hash64(nodeId + "#" + to_string(i));
            Entry e{h, nodeId};

            // Keep ring sorted by inserting at the right position (binary search).
            auto it = lower_bound(ring_.begin(), ring_.end(), e);
            ring_.insert(it, std::move(e));
        }
    }

    void removeNode(const string& nodeId) {
        // Remove all virtual nodes belonging to nodeId (O(N)).
        ring_.erase(
            remove_if(ring_.begin(), ring_.end(),
                      [&](const Entry& e) { return e.node == nodeId; }),
            ring_.end()
        );
    }

    // Returns the assigned node for the given key. Empty string if ring is empty.
    string getNode(const string& key) const {
        if (ring_.empty()) return "";

        uint64_t h = hash64(key);

        // First entry with hash >= h
        Entry probe{h, ""};
        auto it = lower_bound(ring_.begin(), ring_.end(), probe);

        // Wrap around if we hit the end.
        if (it == ring_.end()) it = ring_.begin();
        return it->node;
    }

    size_t size() const { return ring_.size(); }

private:
    struct Entry {
        uint64_t h;
        string node;
        bool operator<(const Entry& other) const {
            if (h != other.h) return h < other.h;
            return node < other.node; // tie-breaker for deterministic ordering
        }
    };

    vector<Entry> ring_;
    int replicas_;

    // Stable 64-bit FNV-1a hash (portable and deterministic).
    static uint64_t hash64(string_view s) {
        const uint64_t FNV_OFFSET = 14695981039346656037ull;
        const uint64_t FNV_PRIME  = 1099511628211ull;

        uint64_t h = FNV_OFFSET;
        for (unsigned char c : s) {
            h ^= (uint64_t)c;
            h *= FNV_PRIME;
        }
        return h;
    }
};

// ----- Example driver -----
int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    ConsistentHashRing ring(50); // 50 virtual nodes per physical node

    ring.addNode("nodeA");
    ring.addNode("nodeB");
    ring.addNode("nodeC");

    vector<string> keys = {"user:1", "user:2", "order:99", "session:abc", "file:x"};
    for (auto& k : keys) {
        cout << k << " -> " << ring.getNode(k) << "\n";
    }

    cout << "\nRemoving nodeB...\n";
    ring.removeNode("nodeB");

    for (auto& k : keys) {
        cout << k << " -> " << ring.getNode(k) << "\n";
    }

    return 0;
}
