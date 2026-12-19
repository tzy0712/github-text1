#pragma once

#include <string>

#include "min_heap.h"
#include "song_store.h"

// 音乐业务模块：热度计算、业务联动、持久化。
// TODO: 由王彦迪实现业务规则与 songs.txt 读写。
class MusicService {
public:
    MusicService(SongStore& store, MinHeap& heap);

    bool addMusic(const std::string& name,
                  const std::string& singer,
                  const std::string& url,
                  std::string& errMsg);
    Song* playMusic(const std::string& name, std::string& errMsg);
    Song* rateMusic(const std::string& name, double score, std::string& errMsg);
    bool bindLink(const std::string& name, const std::string& url, std::string& errMsg);

    bool loadFromFile(const std::string& filename = "songs.txt");
    bool saveToFile(const std::string& filename = "songs.txt") const;

private:
    SongStore& store_;
    MinHeap& heap_;
};
