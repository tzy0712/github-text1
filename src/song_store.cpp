#include "song_store.h"

#include <iostream>

// TODO: 由高梓皓实现（哈希存储 + KMP 模糊搜索）。
// 当前文件为可编译桩实现，未实现搜索、去重、哈希索引等逻辑。

namespace {
void printStub(const char* functionName) {
    std::cout << "[Stub] " << functionName << " 未实现\n";
}
} // namespace

SongStore::~SongStore() {
    clear();
}

// TODO: 由高梓皓实现
bool SongStore::addSong(const std::string& name,
                        const std::string& singer,
                        const std::string& url) {
    (void)name;
    (void)singer;
    (void)url;
    printStub("SongStore::addSong");
    return false;
}

// TODO: 由高梓皓实现
Song* SongStore::findByName(const std::string& name) const {
    (void)name;
    printStub("SongStore::findByName");
    return nullptr;
}

// TODO: 由高梓皓实现
std::vector<Song*> SongStore::findBySinger(const std::string& singer) const {
    (void)singer;
    printStub("SongStore::findBySinger");
    return {};
}

// TODO: 由高梓皓实现
std::vector<Song*> SongStore::searchByKeyword(const std::string& keyword) const {
    (void)keyword;
    printStub("SongStore::searchByKeyword");
    return {};
}

// TODO: 由高梓皓实现
const std::vector<Song*>& SongStore::getAllSongs() const {
    printStub("SongStore::getAllSongs");
    return songs_;
}

// TODO: 由高梓皓实现
void SongStore::clear() {
    printStub("SongStore::clear");
    songs_.clear();
}
