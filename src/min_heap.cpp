#include "min_heap.h"

#include <iostream>

// TODO: 由刘国超实现（容量 10 的索引最小堆）。
// 当前文件为可编译桩实现。

namespace {
void printStub(const char* functionName) {
    std::cout << "[Stub] " << functionName << " 未实现\n";
}
} // namespace

// TODO: 由刘国超实现
void MinHeap::updateTop10(Song* song) {
    (void)song;
    printStub("MinHeap::updateTop10");
}

// TODO: 由刘国超实现
void MinHeap::rebuild(const std::vector<Song*>& allSongs) {
    (void)allSongs;
    printStub("MinHeap::rebuild");
}

// TODO: 由刘国超实现
std::vector<Song*> MinHeap::getSortedTop10() const {
    printStub("MinHeap::getSortedTop10");
    return {};
}

// TODO: 由刘国超实现
int MinHeap::getSize() const {
    printStub("MinHeap::getSize");
    return 0;
}
