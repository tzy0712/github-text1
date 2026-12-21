#pragma once

#include <cstddef>
#include <string>
#include <vector>

#include "song.h"

// 歌曲存储模块：哈希存储 + KMP 模糊搜索。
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
    struct HashNode;

    // 曲库拥有所有 Song* 与哈希节点，禁止浅拷贝，避免重复释放。
    SongStore(const SongStore&) = delete;
    SongStore& operator=(const SongStore&) = delete;

    // 手写 KMP（不依赖标准库的字符串查找）。
    static std::vector<int> buildNext(const std::string& pattern);
    static bool kmpMatch(const std::string& text, const std::string& pattern);
    static bool kmpMatch(const std::string& text,
                         const std::string& pattern,
                         const std::vector<int>& next);

    // 手写链地址法哈希表。
    static std::size_t hashName(const std::string& name, std::size_t bucketCount);
    static bool isPrime(std::size_t value);
    static std::size_t nextPrime(std::size_t value);

    HashNode* findNode(const std::string& name) const;
    void ensureBuckets();
    void rehash(std::size_t newBucketCount);
    void freeAll();

    // 全量歌曲指针列表（保持录入顺序，供 getAllSongs/存盘/建堆使用）。
    std::vector<Song*> songs_;
    // 桶数组：每个桶是同一条 HashNode 单链表的表头。
    std::vector<HashNode*> buckets_;
    std::size_t bucketCount_ = 0;
};
