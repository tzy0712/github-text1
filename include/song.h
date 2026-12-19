#pragma once

#include <string>

struct Song {
    std::string name;        // 歌名（唯一主键）
    std::string singer;      // 歌手
    int plays = 0;           // 播放次数
    double totalScore = 0.0; // 累计总评分
    int rateCount = 0;       // 评分人数
    double avgScore = 0.0;   // 平均评分 = totalScore / rateCount
    double heat = 0.0;       // 综合热度 = plays * 0.5 + avgScore * 5.0
    std::string url;         // 可选：歌曲播放链接或本地音频路径
    int heapIndex = -1;      // 在 Top 10 最小堆中的下标，-1 表示不在榜内
};
