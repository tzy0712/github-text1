#include "song_store.h"

#include <cstddef>
#include <string>
#include <vector>

namespace {

const std::size_t kInitialBucketCount = 101; // 初始桶数（质数，减少冲突）

} // namespace

// 哈希表节点：只保存歌曲指针，歌曲对象由 SongStore 统一创建和释放。
struct SongStore::HashNode {
    Song* song = nullptr;
    HashNode* next = nullptr;
};

// ============================================================================
// 手写 KMP 字符串匹配（区分大小写，按 UTF-8 字节比较）
// ============================================================================

std::vector<int> SongStore::buildNext(const std::string& pattern) {
    std::vector<int> next(pattern.size(), 0);
    int matched = 0; // pattern[0..i] 的最长相等前后缀长度
    for (std::size_t i = 1; i < pattern.size(); ++i) {
        while (matched > 0 &&
               pattern[i] != pattern[static_cast<std::size_t>(matched)]) {
            matched = next[static_cast<std::size_t>(matched - 1)];
        }
        if (pattern[i] == pattern[static_cast<std::size_t>(matched)]) {
            ++matched;
        }
        next[i] = matched;
    }
    return next;
}

bool SongStore::kmpMatch(const std::string& text, const std::string& pattern) {
    if (pattern.empty()) {
        return true; // 空模式串约定为匹配任意文本
    }
    if (text.size() < pattern.size()) {
        return false;
    }

    const std::vector<int> next = buildNext(pattern);
    return kmpMatch(text, pattern, next);
}

bool SongStore::kmpMatch(const std::string& text,
                         const std::string& pattern,
                         const std::vector<int>& next) {
    if (pattern.empty()) {
        return true;
    }
    if (text.size() < pattern.size()) {
        return false;
    }

    std::size_t matched = 0; // 当前已匹配的模式串长度
    for (std::size_t i = 0; i < text.size(); ++i) {
        while (matched > 0 && text[i] != pattern[matched]) {
            matched = static_cast<std::size_t>(next[matched - 1]);
        }
        if (text[i] == pattern[matched]) {
            ++matched;
        }
        if (matched == pattern.size()) {
            return true;
        }
    }
    return false;
}

// ============================================================================
// 哈希辅助
// ============================================================================

std::size_t SongStore::hashName(const std::string& name,
                                std::size_t bucketCount) {
    if (bucketCount == 0) {
        return 0;
    }
    // BKDR Hash：h = h * 131 + c。按字节计算，UTF-8 字符串同样稳定。
    std::size_t hash = 0;
    for (std::size_t i = 0; i < name.size(); ++i) {
        hash = hash * 131u + static_cast<unsigned char>(name[i]);
    }
    return hash % bucketCount;
}

bool SongStore::isPrime(std::size_t value) {
    if (value < 2) {
        return false;
    }
    if (value % 2 == 0) {
        return value == 2;
    }
    for (std::size_t divisor = 3; divisor <= value / divisor; divisor += 2) {
        if (value % divisor == 0) {
            return false;
        }
    }
    return true;
}

std::size_t SongStore::nextPrime(std::size_t value) {
    if (value <= 2) {
        return 2;
    }
    if (value % 2 == 0) {
        ++value;
    }
    while (!isPrime(value)) {
        value += 2;
    }
    return value;
}

// ============================================================================
// 构造、析构与哈希表内部操作
// ============================================================================

SongStore::~SongStore() {
    clear();
}

void SongStore::freeAll() {
    // 先释放哈希节点，再释放 Song 对象（节点中保存了 Song*）。
    for (std::size_t i = 0; i < buckets_.size(); ++i) {
        HashNode* node = buckets_[i];
        while (node != nullptr) {
            HashNode* next = node->next;
            delete node;
            node = next;
        }
    }
    buckets_.clear();

    for (std::size_t i = 0; i < songs_.size(); ++i) {
        delete songs_[i];
    }
    songs_.clear();
    bucketCount_ = 0;
}

void SongStore::clear() {
    freeAll();
}

void SongStore::ensureBuckets() {
    if (bucketCount_ != 0) {
        return;
    }
    // 先换入新数组再更新桶数，保证异常时对象仍保持一致。
    std::vector<HashNode*> fresh(kInitialBucketCount, nullptr);
    buckets_.swap(fresh);
    bucketCount_ = kInitialBucketCount;
}

void SongStore::rehash(std::size_t newBucketCount) {
    // 只重新链接已有节点，不重新分配 Song 与 HashNode，外部 Song* 继续有效。
    std::vector<HashNode*> newBuckets(newBucketCount, nullptr);
    for (std::size_t i = 0; i < buckets_.size(); ++i) {
        HashNode* node = buckets_[i];
        while (node != nullptr) {
            HashNode* next = node->next;
            const std::size_t index =
                hashName(node->song->name, newBucketCount);
            node->next = newBuckets[index];
            newBuckets[index] = node;
            node = next;
        }
    }
    buckets_.swap(newBuckets);
    bucketCount_ = newBucketCount;
}

SongStore::HashNode* SongStore::findNode(const std::string& name) const {
    if (bucketCount_ == 0 || buckets_.empty()) {
        return nullptr;
    }
    const std::size_t index = hashName(name, bucketCount_);
    for (HashNode* node = buckets_[index]; node != nullptr; node = node->next) {
        if (node->song != nullptr && node->song->name == name) {
            return node;
        }
    }
    return nullptr;
}

// ============================================================================
// 对外接口
// ============================================================================

bool SongStore::addSong(const std::string& name,
                        const std::string& singer,
                        const std::string& url) {
    if (name.empty()) {
        return false; // 歌名是唯一主键，不允许为空
    }
    if (findByName(name) != nullptr) {
        return false; // 歌名已存在
    }

    ensureBuckets();

    Song* song = nullptr;
    bool pushed = false;
    try {
        song = new Song();
        song->name = name;
        song->singer = singer;
        song->url = url;
        // plays/totalScore/rateCount/avgScore/heat 使用 Song 默认值 0，
        // heapIndex 使用默认值 -1。

        songs_.push_back(song);
        pushed = true;

        const std::size_t index = hashName(name, bucketCount_);
        HashNode* node = new HashNode();
        node->song = song;
        node->next = buckets_[index];
        buckets_[index] = node; // 之后不再有可抛异常的操作
    } catch (...) {
        if (pushed) {
            songs_.pop_back();
        }
        delete song;
        throw;
    }

    // 装载因子超过 0.75 时扩容，新桶数取约 2 倍的下一个质数。
    if (songs_.size() * 4 > bucketCount_ * 3) {
        try {
            rehash(nextPrime(bucketCount_ * 2 + 1));
        } catch (...) {
            // 扩容失败不影响已插入数据，旧桶继续工作。
        }
    }
    return true;
}

Song* SongStore::findByName(const std::string& name) const {
    HashNode* node = findNode(name);
    return node == nullptr ? nullptr : node->song;
}

std::vector<Song*> SongStore::findBySinger(const std::string& singer) const {
    std::vector<Song*> result;
    if (singer.empty()) {
        return result;
    }
    // 同一关键词对整个曲库只需构造一次 next 数组。
    const std::vector<int> next = buildNext(singer);
    for (std::size_t i = 0; i < songs_.size(); ++i) {
        if (kmpMatch(songs_[i]->singer, singer, next)) {
            result.push_back(songs_[i]);
        }
    }
    return result;
}

std::vector<Song*> SongStore::searchByKeyword(const std::string& keyword) const {
    std::vector<Song*> result;
    if (keyword.empty()) {
        return result;
    }
    // 同一关键词对整个曲库只需构造一次 next 数组。
    const std::vector<int> next = buildNext(keyword);
    for (std::size_t i = 0; i < songs_.size(); ++i) {
        Song* song = songs_[i];
        if (kmpMatch(song->name, keyword, next) ||
            kmpMatch(song->singer, keyword, next)) {
            result.push_back(song);
        }
    }
    return result;
}

const std::vector<Song*>& SongStore::getAllSongs() const {
    return songs_;
}
