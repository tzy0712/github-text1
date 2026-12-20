#include "min_heap.h"
#include <algorithm>

namespace {
// a 比 b 差返回 true
bool worseThan(const Song* a, const Song* b) {
    if (a->heat != b->heat)
        return a->heat < b->heat;
    if (a->plays != b->plays)
        return a->plays < b->plays;
    return a->name > b->name;
}
}

void MinHeap::updateTop10(Song* song) {
    if (!song) return;
    const int MAX_CAP = 10;
    if (heap.size() < MAX_CAP) {
        heap.push_back(song);
        int i = static_cast<int>(heap.size()) - 1;
        while (i > 0) {
            int p = (i - 1) / 2;
            if (!worseThan(heap[i], heap[p])) break;
            std::swap(heap[i], heap[p]);
            i = p;
        }
    } else {
        if (worseThan(heap[0], song)) {
            heap[0] = song;
            int i = 0;
            int n = static_cast<int>(heap.size());
            while (true) {
                int l = i * 2 + 1;
                int r = i * 2 + 2;
                int best = i;
                if (l < n && worseThan(heap[best], heap[l])) best = l;
                if (r < n && worseThan(heap[best], heap[r])) best = r;
                if (best == i) break;
                std::swap(heap[i], heap[best]);
                i = best;
            }
        }
    }
}

void MinHeap::rebuild(const std::vector<Song*>& allSongs) {
    heap.clear();
    for (Song* s : allSongs) {
        updateTop10(s);
    }
}

std::vector<Song*> MinHeap::getSortedTop10() const {
    auto res = heap;
    std::sort(res.begin(), res.end(), [](const Song* a, const Song* b) {
        if (a->heat != b->heat) return a->heat > b->heat;
        if (a->plays != b->plays) return a->plays > b->plays;
        return a->name < b->name;
    });
    return res;
}

int MinHeap::getSize() const {
    return static_cast<int>(heap.size());
}
