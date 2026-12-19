#include "cli.h"

#include "display.h"
#include "min_heap.h"
#include "music_service.h"
#include "song_store.h"

#include <cerrno>
#include <cctype>
#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <iostream>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <shellapi.h>
#elif defined(__APPLE__) || defined(__linux__)
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#endif

namespace {

bool isSafeMediaUrl(const std::string& url) {
    if (url.empty()) {
        return false;
    }
    for (unsigned char ch : url) {
        // 拒绝 NUL、换行等控制字符，避免把异常内容交给系统打开接口。
        if (ch < 0x20 || ch == 0x7F) {
            return false;
        }
    }
    return true;
}

#ifdef _WIN32
std::wstring utf8ToWide(const std::string& text) {
    if (text.empty()) {
        return {};
    }
    const int textLength = static_cast<int>(text.size());
    const int wideLength = MultiByteToWideChar(
        CP_UTF8, MB_ERR_INVALID_CHARS, text.data(), textLength, nullptr, 0);
    if (wideLength <= 0) {
        return {};
    }

    std::wstring wide(static_cast<std::size_t>(wideLength), L'\0');
    if (MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, text.data(), textLength,
                            wide.data(), wideLength) == 0) {
        return {};
    }
    return wide;
}

std::string wideToAnsi(const std::wstring& text) {
    if (text.empty()) {
        return {};
    }

    const int textLength = static_cast<int>(text.size());
    BOOL usedDefault = FALSE;
    const int ansiLength = WideCharToMultiByte(
        CP_ACP, WC_NO_BEST_FIT_CHARS, text.data(), textLength,
        nullptr, 0, nullptr, &usedDefault);
    if (ansiLength <= 0) {
        return {};
    }

    std::string ansi(static_cast<std::size_t>(ansiLength), '\0');
    if (WideCharToMultiByte(CP_ACP, WC_NO_BEST_FIT_CHARS, text.data(), textLength,
                            ansi.data(), ansiLength, nullptr, &usedDefault) == 0) {
        return {};
    }
    // 存在 ANSI 无法表示的字符时，交给 Unicode 版本兜底。
    if (usedDefault != FALSE) {
        return {};
    }
    return ansi;
}
#endif

bool parseScore(const std::string& text, double& score) {
    if (text.empty()) {
        return false;
    }

    errno = 0;
    char* end = nullptr;
    const double value = std::strtod(text.c_str(), &end);
    if (end == text.c_str() || end == nullptr || *end != '\0' ||
        errno == ERANGE || !std::isfinite(value)) {
        return false;
    }

    score = value;
    return true;
}

void printUsageError(const char* usage) {
    std::cout << "参数错误：用法 " << usage << "。\n";
}

void printActionFailure(const char* action, const std::string& errMsg) {
    std::cout << action << "失败：" << (errMsg.empty() ? "未知原因。" : errMsg) << '\n';
}

} // namespace

std::vector<std::string> parseArgs(const std::string& line, bool* success) {
    if (success != nullptr) {
        *success = true;
    }

    std::vector<std::string> tokens;
    std::string current;
    bool inQuotes = false;
    bool tokenStarted = false;

    std::size_t start = 0;
    // 容忍 Windows 管道/文本文件在首行携带的 UTF-8 BOM。
    if (line.size() >= 3 &&
        static_cast<unsigned char>(line[0]) == 0xEF &&
        static_cast<unsigned char>(line[1]) == 0xBB &&
        static_cast<unsigned char>(line[2]) == 0xBF) {
        start = 3;
    }

    for (std::size_t i = start; i < line.size(); ++i) {
        const char ch = line[i];
        if (ch == '"') {
            inQuotes = !inQuotes;
            tokenStarted = true;
        } else if (!inQuotes &&
                   std::isspace(static_cast<unsigned char>(ch)) != 0) {
            if (tokenStarted) {
                tokens.push_back(current);
                current.clear();
                tokenStarted = false;
            }
        } else {
            current.push_back(ch);
            tokenStarted = true;
        }
    }

    if (inQuotes) {
        if (success != nullptr) {
            *success = false;
        }
        return {};
    }

    if (tokenStarted) {
        tokens.push_back(current);
    }
    return tokens;
}

bool openMediaUrl(const std::string& url) {
    if (!isSafeMediaUrl(url)) {
        return false;
    }

#if defined(_WIN32)
    // CLI 内部统一使用 UTF-8；先按系统 ANSI 代码页调用 ShellExecuteA。
    // 若存在 ANSI 无法表示的字符，再使用 ShellExecuteW 兜底。
    const std::wstring wideUrl = utf8ToWide(url);
    if (wideUrl.empty()) {
        return false;
    }

    const std::string ansiUrl = wideToAnsi(wideUrl);
    if (!ansiUrl.empty()) {
        const HINSTANCE ansiResult = ShellExecuteA(
            nullptr, "open", ansiUrl.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
        if (reinterpret_cast<INT_PTR>(ansiResult) > 32) {
            return true;
        }
    }

    const HINSTANCE wideResult = ShellExecuteW(
        nullptr, L"open", wideUrl.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
    return reinterpret_cast<INT_PTR>(wideResult) > 32;
#elif defined(__APPLE__) || defined(__linux__)
#if defined(__APPLE__)
    constexpr const char* kOpener = "open";
#else
    constexpr const char* kOpener = "xdg-open";
#endif
    const pid_t pid = fork();
    if (pid == 0) {
        // 使用 exec 直接把 url 作为独立参数传递，不拼接 shell 命令。
        execlp(kOpener, kOpener, url.c_str(), static_cast<char*>(nullptr));
        _exit(127);
    }
    if (pid < 0) {
        return false;
    }

    int status = 0;
    while (waitpid(pid, &status, 0) < 0) {
        if (errno != EINTR) {
            return false;
        }
    }
    return WIFEXITED(status) && WEXITSTATUS(status) == 0;
#else
    return false;
#endif
}

void handleCommand(const std::vector<std::string>& tokens,
                   MusicService& service,
                   SongStore& store,
                   MinHeap& heap,
                   Display& display,
                   bool& isMuted,
                   bool& shouldExit) {
    if (tokens.empty()) {
        return;
    }

    const std::string& command = tokens[0];

    if (command == "add") {
        if (tokens.size() != 3 && tokens.size() != 4) {
            printUsageError("add <歌名> <歌手> [链接]");
            return;
        }
        if (tokens[1].empty() || tokens[2].empty()) {
            std::cout << "参数错误：歌名和歌手不能为空。\n";
            return;
        }

        const std::string url = tokens.size() == 4 ? tokens[3] : "";
        std::string errMsg;
        if (service.addMusic(tokens[1], tokens[2], url, errMsg)) {
            std::cout << "添加成功：" << tokens[1] << " - " << tokens[2] << "。\n";
        } else {
            printActionFailure("添加", errMsg);
        }
        return;
    }

    if (command == "link") {
        if (tokens.size() != 3) {
            printUsageError("link <歌名> <链接>");
            return;
        }
        if (tokens[2].empty()) {
            std::cout << "参数错误：链接不能为空。\n";
            return;
        }

        std::string errMsg;
        if (service.bindLink(tokens[1], tokens[2], errMsg)) {
            std::cout << "绑定成功：" << tokens[1] << "。\n";
        } else {
            printActionFailure("绑定", errMsg);
        }
        return;
    }

    if (command == "play") {
        if (tokens.size() != 2) {
            printUsageError("play <歌名>");
            return;
        }
        if (tokens[1].empty()) {
            std::cout << "参数错误：歌名不能为空。\n";
            return;
        }

        std::string errMsg;
        Song* song = service.playMusic(tokens[1], errMsg);
        if (song == nullptr) {
            printActionFailure("播放", errMsg);
            return;
        }

        bool audioOpened = false;
        if (!isMuted && !song->url.empty()) {
            audioOpened = openMediaUrl(song->url);
            if (!audioOpened) {
                std::cout << "提示：外部播放器打开失败，播放次数已更新。\n";
            }
        } else if (isMuted && !song->url.empty()) {
            std::cout << "静音模式：已跳过外部播放器。\n";
        }
        display.printPlayResult(song, audioOpened);
        return;
    }

    if (command == "rate") {
        if (tokens.size() != 3) {
            printUsageError("rate <歌名> <评分>");
            return;
        }
        if (tokens[1].empty()) {
            std::cout << "参数错误：歌名不能为空。\n";
            return;
        }

        double score = 0.0;
        if (!parseScore(tokens[2], score)) {
            std::cout << "参数错误：评分必须是数字，例如 8.5。\n";
            return;
        }
        if (score < 1.0 || score > 10.0) {
            std::cout << "参数错误：评分必须在 1.0 到 10.0 之间。\n";
            return;
        }

        std::string errMsg;
        Song* song = service.rateMusic(tokens[1], score, errMsg);
        if (song == nullptr) {
            printActionFailure("评分", errMsg);
            return;
        }
        std::cout << "评分成功：" << song->name << " 本次评分 " << score
                  << "，当前平均分 " << song->avgScore
                  << "，热度 " << song->heat << "。\n";
        return;
    }

    if (command == "hot") {
        if (tokens.size() != 1) {
            printUsageError("hot");
            return;
        }
        display.printHotList(heap.getSortedTop10());
        return;
    }

    if (command == "search") {
        if (tokens.size() != 2) {
            printUsageError("search <关键词>");
            return;
        }
        if (tokens[1].empty()) {
            std::cout << "参数错误：搜索关键词不能为空。\n";
            return;
        }
        const std::vector<Song*> matches = store.searchByKeyword(tokens[1]);
        display.printSongList(matches, "搜索结果：" + tokens[1]);
        return;
    }

    if (command == "list") {
        if (tokens.size() == 1) {
            display.printSongList(store.getAllSongs(), "全部歌曲");
            return;
        }
        if (tokens.size() == 2) {
            if (tokens[1].empty()) {
                std::cout << "参数错误：歌手名不能为空。\n";
                return;
            }
            const std::vector<Song*> songs = store.findBySinger(tokens[1]);
            display.printSongList(songs, "歌手：" + tokens[1]);
            return;
        }
        printUsageError("list [歌手]");
        return;
    }

    if (command == "mute") {
        if (tokens.size() != 1) {
            printUsageError("mute");
            return;
        }
        isMuted = true;
        std::cout << "已开启静音模式，后续 play 不会调用外部播放器。\n";
        return;
    }

    if (command == "unmute") {
        if (tokens.size() != 1) {
            printUsageError("unmute");
            return;
        }
        isMuted = false;
        std::cout << "已关闭静音模式。\n";
        return;
    }

    if (command == "init") {
        if (tokens.size() != 1) {
            printUsageError("init");
            return;
        }
        display.loadPresetTestData(service);
        return;
    }

    if (command == "help") {
        if (tokens.size() != 1) {
            printUsageError("help");
            return;
        }
        display.printWelcome();
        return;
    }

    if (command == "exit") {
        if (tokens.size() != 1) {
            printUsageError("exit");
            return;
        }
        std::cout << "正在保存并退出...\n";
        shouldExit = true;
        return;
    }

    std::cout << "未知指令：" << (command.empty() ? "(空)" : command)
              << "。输入 help 查看支持的指令。\n";
}
