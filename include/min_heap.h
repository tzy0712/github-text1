#pragma once

#include <vector>

#include "song.h"

// Top 10 索引最小堆：容量 10，支持原地更新。
// TODO: 由刘国超实现堆结构、比较规则与 heapIndex 同步。
class MinHeap {
public:
    void updateTop10(Song* song);
    void rebuild(const std::vector<Song*>& allSongs);
    std::vector<Song*> getSortedTop10() const;
    int getSize() const;
private:
    std::vector<Song*> heap;
};
