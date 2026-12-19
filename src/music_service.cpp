#include "music_service.h"

#include <iostream>

// TODO: 由王彦迪实现（热度计算、业务联动、文件持久化）。
// 当前文件为可编译桩实现。

namespace {
void printStub(const char* functionName) {
    std::cout << "[Stub] " << functionName << " 未实现\n";
}
} // namespace

MusicService::MusicService(SongStore& store, MinHeap& heap)
    : store_(store), heap_(heap) {
}

// TODO: 由王彦迪实现
bool MusicService::addMusic(const std::string& name,
                            const std::string& singer,
                            const std::string& url,
                            std::string& errMsg) {
    (void)name;
    (void)singer;
    (void)url;
    printStub("MusicService::addMusic");
    errMsg = "[Stub] MusicService::addMusic 未实现";
    return false;
}

// TODO: 由王彦迪实现
Song* MusicService::playMusic(const std::string& name, std::string& errMsg) {
    (void)name;
    printStub("MusicService::playMusic");
    errMsg = "[Stub] MusicService::playMusic 未实现";
    return nullptr;
}

// TODO: 由王彦迪实现
Song* MusicService::rateMusic(const std::string& name,
                              double score,
                              std::string& errMsg) {
    (void)name;
    (void)score;
    printStub("MusicService::rateMusic");
    errMsg = "[Stub] MusicService::rateMusic 未实现";
    return nullptr;
}

// TODO: 由王彦迪实现
bool MusicService::bindLink(const std::string& name,
                            const std::string& url,
                            std::string& errMsg) {
    (void)name;
    (void)url;
    printStub("MusicService::bindLink");
    errMsg = "[Stub] MusicService::bindLink 未实现";
    return false;
}

// TODO: 由王彦迪实现
bool MusicService::loadFromFile(const std::string& filename) {
    (void)filename;
    printStub("MusicService::loadFromFile");
    return false;
}

// TODO: 由王彦迪实现
bool MusicService::saveToFile(const std::string& filename) const {
    (void)filename;
    printStub("MusicService::saveToFile");
    return false;
}
