#pragma once

#include <string>
#include <vector>

class Display;
class MinHeap;
class MusicService;
class SongStore;

// 按空白切分命令行，支持用双引号包裹带空格的参数。
// 若双引号未闭合，返回空列表并将 *success 置为 false；成功时置为 true。
std::vector<std::string> parseArgs(const std::string& line, bool* success = nullptr);

// 使用系统默认方式打开音频链接或本地路径。
// url 为空、包含控制字符或系统调用失败时返回 false；不会通过 shell 拼接命令。
bool openMediaUrl(const std::string& url);

// 解析并执行一条命令。
// isMuted 与 shouldExit 由 main.cpp 维护：静音状态只在本次运行有效，
// exit 指令设置 shouldExit，主循环随后负责保存 songs.txt 并清理 SongStore。
void handleCommand(const std::vector<std::string>& tokens,
                   MusicService& service,
                   SongStore& store,
                   MinHeap& heap,
                   Display& display,
                   bool& isMuted,
                   bool& shouldExit);
