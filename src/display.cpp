#include "display.h"

#include "music_service.h"

#include <iostream>

// TODO: 由李逸航实现（终端表格、欢迎信息、15 首预设测试数据）。
// 当前文件为可编译桩实现。

namespace {
void printStub(const char* functionName) {
    std::cout << "[Stub] " << functionName << " 未实现\n";
}
} // namespace

// TODO: 由李逸航实现
void Display::printWelcome() {
    printStub("Display::printWelcome");
}

// TODO: 由李逸航实现
void Display::printHotList(const std::vector<Song*>& top10) {
    (void)top10;
    printStub("Display::printHotList");
}

// TODO: 由李逸航实现
void Display::printSongList(const std::vector<Song*>& songs, const std::string& title) {
    (void)songs;
    (void)title;
    printStub("Display::printSongList");
}

// TODO: 由李逸航实现
void Display::printPlayResult(const Song* song, bool audioOpened) {
    (void)song;
    (void)audioOpened;
    printStub("Display::printPlayResult");
}

// TODO: 由李逸航实现
void Display::loadPresetTestData(MusicService& service) {
    (void)service;
    printStub("Display::loadPresetTestData");
}
