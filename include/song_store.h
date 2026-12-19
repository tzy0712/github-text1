#pragma once

#include <string>
#include <vector>

#include "song.h"

// 歌曲存储模块：哈希存储 + KMP 模糊搜索。
// TODO: 由高梓皓实现类内逻辑；当前接口供其他模块并行编译。
class SongStore {
public:
    SongStore() = default;
    ~SongStore();

    bool addSong(const std::string& name,
                 const std::string& singer,
                 const std::string& url = "");
    Song* findByName(const std::string& name) const;
    std::vector<Song*> findBySinger(const std::string& singer) const;
    std::vector<Song*> searchByKeyword(const std::string& keyword) const;
    const std::vector<Song*>& getAllSongs() const;
    void clear();

private:
    // 当前仅为桩占位，高梓皓可替换为自己的哈希表与全量列表。
    std::vector<Song*> songs_;
};
