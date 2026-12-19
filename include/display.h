#pragma once

#include <string>
#include <vector>

#include "song.h"

class MusicService;

// 终端展示模块：负责表格输出与 15 首预设测试数据。
// TODO: 由李逸航实现展示格式与预设数据构造。
class Display {
public:
    void printWelcome();
    void printHotList(const std::vector<Song*>& top10);
    void printSongList(const std::vector<Song*>& songs, const std::string& title);
    void printPlayResult(const Song* song, bool audioOpened);
    void loadPresetTestData(MusicService& service);
};
