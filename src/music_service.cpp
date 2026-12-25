#include "music_service.h"

#include <cerrno>
#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <limits>
#include <locale>
#include <sstream>
#include <string>
#include <vector>

namespace {

constexpr double kPlayHeatWeight = 0.5;
constexpr double kAvgScoreHeatWeight = 5.0;
constexpr double kMinScore = 1.0;
constexpr double kMaxScore = 10.0;

// 持久化字段以 '|' 分隔、每首歌占一行；这两类字符不转义，因此直接拒绝。
bool containsFieldSeparator(const std::string& value) {
    for (char ch : value) {
        if (ch == '|' || ch == '\n' || ch == '\r') {
            return true;
        }
    }
    return false;
}

// 根据统计字段重新计算派生字段：avgScore 与 heat。
void refreshDerivedFields(Song& song) {
    if (song.rateCount > 0) {
        song.avgScore =
            song.totalScore / static_cast<double>(song.rateCount);
    } else {
        song.avgScore = 0.0;
    }
    song.heat = static_cast<double>(song.plays) * kPlayHeatWeight +
                song.avgScore * kAvgScoreHeatWeight;
}

// 严格解析非负整数：只接受十进制数字，避免把尾部垃圾/空白当成有效数据。
bool parseNonNegativeInt(const std::string& text, int& value) {
    if (text.empty()) {
        return false;
    }

    long long result = 0;
    for (char ch : text) {
        if (ch < '0' || ch > '9') {
            return false;
        }
        result = result * 10 + static_cast<long long>(ch - '0');
        if (result > std::numeric_limits<int>::max()) {
            return false;
        }
    }

    value = static_cast<int>(result);
    return true;
}

// 解析非负有限浮点数。strtod 负责数值转换，这里补上整串消费、有限性与符号校验。
bool parseNonNegativeDouble(const std::string& text, double& value) {
    if (text.empty()) {
        return false;
    }

    errno = 0;
    char* end = nullptr;
    const double parsed = std::strtod(text.c_str(), &end);
    if (end == text.c_str() || end == nullptr || *end != '\0' ||
        errno == ERANGE || !std::isfinite(parsed) || parsed < 0.0) {
        return false;
    }

    value = parsed;
    return true;
}

// 将一行拆成恰好 6 个字段；字段数不足或超出都认为该行损坏。
bool splitFields(const std::string& line, std::vector<std::string>& fields) {
    fields.clear();
    std::size_t start = 0;
    for (std::size_t i = 0; i < line.size(); ++i) {
        if (line[i] != '|') {
            continue;
        }
        if (fields.size() >= 6) {
            return false;
        }
        fields.push_back(line.substr(start, i - start));
        start = i + 1;
    }

    if (fields.size() >= 6) {
        return false;
    }
    fields.push_back(line.substr(start));
    return fields.size() == 6;
}

std::string formatDouble(double value) {
    std::ostringstream out;
    out.imbue(std::locale::classic());
    // 保证 totalScore 写盘后可精确回读，避免多次评分后累计误差继续放大。
    out << std::setprecision(std::numeric_limits<double>::max_digits10) << value;
    return out.str();
}

} // namespace

MusicService::MusicService(SongStore& store, MinHeap& heap)
    : store_(store), heap_(heap) {
}

bool MusicService::addMusic(const std::string& name,
                            const std::string& singer,
                            const std::string& url,
                            std::string& errMsg) {
    errMsg.clear();

    if (name.empty()) {
        errMsg = "歌名不能为空。";
        return false;
    }
    if (singer.empty()) {
        errMsg = "歌手不能为空。";
        return false;
    }
    if (containsFieldSeparator(name) || containsFieldSeparator(singer) ||
        containsFieldSeparator(url)) {
        errMsg = "歌名、歌手和链接中不能包含 '|' 或换行。";
        return false;
    }
    if (store_.findByName(name) != nullptr) {
        errMsg = "歌名已存在：" + name;
        return false;
    }
    if (!store_.addSong(name, singer, url)) {
        errMsg = "添加歌曲失败。";
        return false;
    }

    Song* song = store_.findByName(name);
    if (song == nullptr) {
        errMsg = "添加歌曲失败：无法在曲库中找到新歌曲。";
        return false;
    }

    refreshDerivedFields(*song);
    heap_.updateTop10(song);

    // 内存操作已经成功；若落盘失败，保留数据并给出警告。
    if (!saveToFile()) {
        errMsg = "歌曲已添加，但自动保存 songs.txt 失败。";
    }
    return true;
}

Song* MusicService::playMusic(const std::string& name, std::string& errMsg) {
    errMsg.clear();

    Song* song = store_.findByName(name);
    if (song == nullptr) {
        errMsg = "未找到歌曲：" + name;
        return nullptr;
    }
    if (song->plays == std::numeric_limits<int>::max()) {
        errMsg = "播放次数已达到上限。";
        return nullptr;
    }

    ++song->plays;
    refreshDerivedFields(*song);

    // 重建榜单可以避免同一指针在容量未满时被重复插入，顺序仍由 MinHeap 负责。
    heap_.rebuild(store_.getAllSongs());

    if (!saveToFile()) {
        errMsg = "播放计数已更新，但自动保存 songs.txt 失败。";
    }
    return song;
}

Song* MusicService::rateMusic(const std::string& name,
                              double score,
                              std::string& errMsg) {
    errMsg.clear();

    if (!std::isfinite(score) || score < kMinScore || score > kMaxScore) {
        errMsg = "评分必须是 1.0 到 10.0 之间的有限数字。";
        return nullptr;
    }

    Song* song = store_.findByName(name);
    if (song == nullptr) {
        errMsg = "未找到歌曲：" + name;
        return nullptr;
    }
    if (song->rateCount == std::numeric_limits<int>::max()) {
        errMsg = "评分次数已达到上限。";
        return nullptr;
    }
    if (!std::isfinite(song->totalScore + score)) {
        errMsg = "累计评分超出可表示范围。";
        return nullptr;
    }

    song->totalScore += score;
    ++song->rateCount;
    refreshDerivedFields(*song);

    // 评分变化会影响排序，重建榜单保证 Top 10 与当前数据一致。
    heap_.rebuild(store_.getAllSongs());

    if (!saveToFile()) {
        errMsg = "评分已更新，但自动保存 songs.txt 失败。";
    }
    return song;
}

bool MusicService::bindLink(const std::string& name,
                            const std::string& url,
                            std::string& errMsg) {
    errMsg.clear();

    if (url.empty()) {
        errMsg = "链接不能为空。";
        return false;
    }
    if (containsFieldSeparator(url)) {
        errMsg = "链接中不能包含 '|' 或换行。";
        return false;
    }

    Song* song = store_.findByName(name);
    if (song == nullptr) {
        errMsg = "未找到歌曲：" + name;
        return false;
    }

    song->url = url;
    if (!saveToFile()) {
        errMsg = "链接已更新，但自动保存 songs.txt 失败。";
    }
    return true;
}

bool MusicService::loadFromFile(const std::string& filename) {
    std::ifstream in(filename, std::ios::in | std::ios::binary);
    if (!in.is_open()) {
        return false;
    }

    // 文件已成功打开，后续以文件内容为准重新构建曲库与榜单。
    store_.clear();
    heap_.rebuild(store_.getAllSongs());

    std::string line;
    bool firstLine = true;
    while (std::getline(in, line)) {
        if (firstLine) {
            firstLine = false;
            // 兼容 Windows 记事本等工具可能写入的 UTF-8 BOM。
            if (line.size() >= 3 &&
                static_cast<unsigned char>(line[0]) == 0xEF &&
                static_cast<unsigned char>(line[1]) == 0xBB &&
                static_cast<unsigned char>(line[2]) == 0xBF) {
                line.erase(0, 3);
            }
        }
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        if (line.empty()) {
            continue;
        }

        std::vector<std::string> fields;
        if (!splitFields(line, fields)) {
            continue;
        }

        const std::string& name = fields[0];
        const std::string& singer = fields[1];
        const std::string& playsText = fields[2];
        const std::string& totalScoreText = fields[3];
        const std::string& rateCountText = fields[4];
        const std::string& url = fields[5];

        if (name.empty() || singer.empty() ||
            containsFieldSeparator(name) || containsFieldSeparator(singer) ||
            containsFieldSeparator(url)) {
            continue;
        }

        int plays = 0;
        double totalScore = 0.0;
        int rateCount = 0;
        if (!parseNonNegativeInt(playsText, plays) ||
            !parseNonNegativeDouble(totalScoreText, totalScore) ||
            !parseNonNegativeInt(rateCountText, rateCount)) {
            continue;
        }

        // 重复歌名只保留文件中先读到的那一条。
        if (store_.findByName(name) != nullptr) {
            continue;
        }
        if (!store_.addSong(name, singer, url)) {
            continue;
        }

        Song* song = store_.findByName(name);
        if (song == nullptr) {
            continue;
        }
        song->plays = plays;
        song->totalScore = totalScore;
        song->rateCount = rateCount;
        refreshDerivedFields(*song);
    }

    heap_.rebuild(store_.getAllSongs());
    return true;
}

bool MusicService::saveToFile(const std::string& filename) const {
    std::ofstream out(filename, std::ios::out | std::ios::trunc | std::ios::binary);
    if (!out.is_open()) {
        return false;
    }
    out.imbue(std::locale::classic());

    const std::vector<Song*>& songs = store_.getAllSongs();
    for (std::size_t i = 0; i < songs.size(); ++i) {
        const Song* song = songs[i];
        if (song == nullptr) {
            continue;
        }
        out << song->name << '|'
            << song->singer << '|'
            << song->plays << '|'
            << formatDouble(song->totalScore) << '|'
            << song->rateCount << '|'
            << song->url << '\n';
    }

    out.flush();
    return out.good();
}
