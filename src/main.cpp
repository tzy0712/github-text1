#include "cli.h"
#include "display.h"
#include "min_heap.h"
#include "music_service.h"
#include "song_store.h"

#include <exception>
#include <iostream>
#include <string>
#include <vector>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

int main() {
#ifdef _WIN32
    // 控制台与 C++ 字符串统一使用 UTF-8，保证中文命令和数据显示正常。
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif

    SongStore store;
    MinHeap heap;
    MusicService service(store, heap);
    Display display;

    const std::string dataFile = "songs.txt";

    if (!service.loadFromFile(dataFile)) {
        std::cout << "[提示] 未能加载 " << dataFile
                  << "（首次运行或文件不可读），将从空曲库开始。\n";
    } else {
        std::cout << "已从 " << dataFile << " 加载歌曲数据。\n";
    }
    display.printWelcome();

    bool isMuted = false;
    bool shouldExit = false;
    std::string line;

    while (!shouldExit) {
        std::cout << "> " << std::flush;
        if (!std::getline(std::cin, line)) {
            std::cout << '\n';
            break;
        }

        bool parseOk = true;
        const std::vector<std::string> tokens = parseArgs(line, &parseOk);
        if (!parseOk) {
            std::cout << "参数错误：存在未闭合的双引号。\n";
            continue;
        }
        if (tokens.empty()) {
            continue;
        }

        try {
            handleCommand(tokens, service, store, heap, display,
                          isMuted, shouldExit);
        } catch (const std::exception& ex) {
            std::cout << "指令执行异常：" << ex.what() << "\n";
        } catch (...) {
            std::cout << "指令执行发生未知异常。\n";
        }
    }

    bool saved = false;
    try {
        saved = service.saveToFile(dataFile);
    } catch (const std::exception& ex) {
        std::cout << "保存 " << dataFile << " 时发生异常：" << ex.what() << "\n";
    } catch (...) {
        std::cout << "保存 " << dataFile << " 时发生未知异常。\n";
    }

    if (saved) {
        std::cout << "歌曲数据已保存到 " << dataFile << "。\n";
    } else {
        std::cout << "[提示] 退出时未能保存 " << dataFile << "。\n";
    }

    store.clear();
    std::cout << "已退出音乐管理系统。\n";
    return 0;
}
