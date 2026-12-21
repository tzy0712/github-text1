#include "display.h"

#include "music_service.h"

#include <algorithm>
#include <cctype>
#include <iomanip>
#include <iostream>
#include <sstream>

/*
 * display.cpp -- 界面展示与测试数据模块（李逸航）
 *
 * 设计要点：
 *   1. 终端表格对齐：中文 UTF-8 字符在等宽终端占 2 列，ASCII 占 1 列，
 *      因此按“显示宽度”而不是字节数/字符数 padding。utf8Width() 手动解析
 *      UTF-8 码点并判定东亚宽字符，不依赖任何第三方库。
 *   2. 展示模块只格式化输出，不修改 Song 数据；唯一例外是
 *      loadPresetTestData 通过 MusicService 业务接口批量导入演示数据。
 */

namespace {

/* ---------------- UTF-8 显示宽度工具 ---------------- */

bool isWideCodePoint(unsigned int cp) {
    return (cp >= 0x1100 && cp <= 0x115F) ||      // 韩文字母
           (cp >= 0x2329 && cp <= 0x232A) ||      // 角括号
           (cp >= 0x2E80 && cp <= 0x303E) ||      // CJK 部首/标点
           (cp >= 0x3040 && cp <= 0xA4CF) ||      // 假名/注音/汉字
           (cp >= 0xAC00 && cp <= 0xD7A3) ||      // 韩文音节
           (cp >= 0xF900 && cp <= 0xFAFF) ||      // CJK 兼容表意文字
           (cp >= 0xFE10 && cp <= 0xFE19) ||      // 竖排标点
           (cp >= 0xFE30 && cp <= 0xFE6F) ||      // CJK 兼容形式
           (cp >= 0xFF00 && cp <= 0xFF60) ||      // 全角 ASCII
           (cp >= 0xFFE0 && cp <= 0xFFE6) ||      // 全角符号
           (cp >= 0x1F300 && cp <= 0x1FAFF) ||    // Emoji
           (cp >= 0x20000 && cp <= 0x3FFFD);      // CJK 扩展 B~F
}

/* 解析 UTF-8 字节流，返回终端显示宽度（宽字符=2，其余=1）。 */
int utf8Width(const std::string& s) {
    int width = 0;
    std::size_t i = 0;
    while (i < s.size()) {
        unsigned char c = static_cast<unsigned char>(s[i]);
        unsigned int cp = 0;
        std::size_t need = 1;

        if (c < 0x80) {
            cp = c; need = 1;
        } else if ((c & 0xE0) == 0xC0) {
            cp = c & 0x1F; need = 2;
        } else if ((c & 0xF0) == 0xE0) {
            cp = c & 0x0F; need = 3;
        } else if ((c & 0xF8) == 0xF0) {
            cp = c & 0x07; need = 4;
        } else {
            cp = c; need = 1;
        }

        std::size_t j = i + 1;
        for (; j < i + need && j < s.size(); ++j) {
            unsigned char cc = static_cast<unsigned char>(s[j]);
            if ((cc & 0xC0) != 0x80) break;
            cp = (cp << 6) | (cc & 0x3F);
        }
        if (j - i < need) {
            cp = c; need = 1;
        }
        width += isWideCodePoint(cp) ? 2 : 1;
        i += need;
    }
    return width;
}

/* 按显示宽度补齐字符串到 target 列。 */
std::string padTo(const std::string& s, int target, bool alignRight = false) {
    int w = utf8Width(s);
    if (w >= target) return s;
    std::string blank(static_cast<std::size_t>(target - w), ' ');
    return alignRight ? blank + s : s + blank;
}

/* ---------------- 表格绘制工具 ---------------- */

struct Column {
    std::string header;
    int width;
    bool right;
    Column(const std::string& h, int w, bool r = false)
        : header(h), width(w), right(r) {}
};

std::string sepLine(const std::vector<Column>& cols) {
    std::string line = "+";
    for (std::size_t i = 0; i < cols.size(); ++i) {
        line += std::string(static_cast<std::size_t>(cols[i].width) + 2, '-');
        line += "+";
    }
    return line;
}

void printRow(const std::vector<Column>& cols,
              const std::vector<std::string>& cells) {
    std::cout << "|";
    for (std::size_t i = 0; i < cols.size(); ++i) {
        std::string v = (i < cells.size() ? cells[i] : "");
        std::cout << " " << padTo(v, cols[i].width, cols[i].right) << " |";
    }
    std::cout << "\n";
}

void printTable(const std::vector<Column>& cols,
                const std::vector<std::vector<std::string> >& rows) {
    std::string sep = sepLine(cols);
    std::cout << sep << "\n";
    std::vector<std::string> heads;
    for (std::size_t i = 0; i < cols.size(); ++i) heads.push_back(cols[i].header);
    printRow(cols, heads);
    std::cout << sep << "\n";
    for (std::size_t r = 0; r < rows.size(); ++r) {
        printRow(cols, rows[r]);
    }
    std::cout << sep << "\n";
}

/* hot / list / search 三处共用统一列定义，保证风格一致 */
std::vector<Column> songColumns(const std::string& firstHeader) {
    std::vector<Column> cols;
    cols.push_back(Column(firstHeader, 4, true));
    cols.push_back(Column("歌名", 18));
    cols.push_back(Column("歌手", 14));
    cols.push_back(Column("播放量", 8, true));
    cols.push_back(Column("平均评分", 10, true));
    cols.push_back(Column("热度", 8, true));
    cols.push_back(Column("链接", 6));
    return cols;
}

std::string fixed1(double v) {
    std::ostringstream os;
    os << std::fixed << std::setprecision(1) << v;
    return os.str();
}

std::vector<std::string> songRow(int index, const Song* s) {
    std::vector<std::string> cells;
    cells.push_back(std::to_string(index));
    cells.push_back(s->name);
    cells.push_back(s->singer);
    cells.push_back(std::to_string(s->plays));
    cells.push_back(s->rateCount > 0 ? fixed1(s->avgScore) : "-");
    cells.push_back(fixed1(s->heat));
    cells.push_back(s->url.empty() ? "无" : "有");
    return cells;
}

bool valid(const Song* s) { return s != NULL; }

/* ---------------- 预设演示数据（15 首）---------------- */
struct PresetSong {
    const char* name;
    const char* singer;
    const char* url;
    int plays;
    double s1;
    double s2;   // 0 表示无第二次评分
    double s3;   // 0 表示无第三次评分
};

static const PresetSong PRESET[15] = {
    {"晴天",     "周杰伦", "https://www.soundhelix.com/examples/mp3/SoundHelix-Song-1.mp3",  28, 9.5, 9.0, 0 },
    {"七里香",   "周杰伦", "https://www.soundhelix.com/examples/mp3/SoundHelix-Song-2.mp3",  24, 9.0, 0,   0 },
    {"夜曲",     "周杰伦", "https://www.soundhelix.com/examples/mp3/SoundHelix-Song-3.mp3",  21, 8.5, 9.5, 0 },
    {"稻香",     "周杰伦", "https://www.soundhelix.com/examples/mp3/SoundHelix-Song-4.mp3",  19, 8.0, 0,   0 },
    {"青花瓷",   "周杰伦", "https://www.soundhelix.com/examples/mp3/SoundHelix-Song-5.mp3",  18, 9.5, 8.5, 9.0 },
    {"演员",     "薛之谦", "https://www.soundhelix.com/examples/mp3/SoundHelix-Song-6.mp3",  17, 8.0, 0,   0 },
    {"认真的雪", "薛之谦", "https://www.soundhelix.com/examples/mp3/SoundHelix-Song-7.mp3",  12, 7.5, 0,   0 },
    {"起风了",   "买辣椒也用券", "https://www.soundhelix.com/examples/mp3/SoundHelix-Song-8.mp3", 26, 9.0, 9.5, 0 },
    {"平凡之路", "朴树",   "https://www.soundhelix.com/examples/mp3/SoundHelix-Song-9.mp3",  20, 9.0, 0,   0 },
    {"句号",     "邓紫棋", "https://www.soundhelix.com/examples/mp3/SoundHelix-Song-10.mp3", 15, 8.0, 8.5, 0 },
    {"光年之外", "邓紫棋", "https://www.soundhelix.com/examples/mp3/SoundHelix-Song-11.mp3", 16, 9.0, 0,   0 },
    {"大山",     "草东没有派对", "https://www.soundhelix.com/examples/mp3/SoundHelix-Song-12.mp3", 11, 8.5, 0, 0 },
    {"孤勇者",   "陈奕迅", "https://www.soundhelix.com/examples/mp3/SoundHelix-Song-13.mp3", 27, 9.5, 9.0, 0 },
    {"海阔天空", "Beyond", "https://www.soundhelix.com/examples/mp3/SoundHelix-Song-14.mp3", 23, 9.5, 0,   0 },
    {"听海",     "张惠妹", "https://www.soundhelix.com/examples/mp3/SoundHelix-Song-15.mp3", 10, 7.0, 0,   0 },
};

} // anonymous namespace


/* ==================== Display 成员函数实现 ==================== */

void Display::printWelcome() {
    std::cout << "\n";
    std::cout << "============================================================\n";
    std::cout << "              音 乐 管 理 系 统  Music Manager\n";
    std::cout << "         基于哈希存储 / 索引最小堆 / KMP 检索\n";
    std::cout << "============================================================\n";
    std::cout << "指令用法一览：\n\n";

    std::vector<Column> cols;
    cols.push_back(Column("指令格式", 26));
    cols.push_back(Column("功能说明", 34));
    std::vector<std::vector<std::string> > rows;

#define CMDFORMAT(a, b) { std::string x[] = { (a), (b) }; rows.push_back(std::vector<std::string>(x, x + 2)); }
    CMDFORMAT("add <歌名> <歌手> [链接]", "添加新歌，链接可省略");
    CMDFORMAT("link <歌名> <链接>", "为已有歌曲绑定/修改播放链接");
    CMDFORMAT("play <歌名>", "播放歌曲：播放数+1、刷新榜单");
    CMDFORMAT("rate <歌名> <评分>", "评分(1~10)，自动重算热度");
    CMDFORMAT("hot", "查看实时 Top 10 飙升榜");
    CMDFORMAT("search <关键词>", "KMP 模糊搜索歌名或歌手");
    CMDFORMAT("list [歌手]", "查看全部歌曲 / 指定歌手的歌曲");
    CMDFORMAT("mute / unmute", "开关静音（静音时仅计数不播放）");
    CMDFORMAT("init", "一键导入 15 首预设演示歌曲");
    CMDFORMAT("help", "显示本帮助信息");
    CMDFORMAT("exit", "保存数据并退出系统");
#undef CMDFORMAT

    printTable(cols, rows);
    std::cout << "\n提示：请输入指令，例如 play 晴天；输入 exit 保存并退出。\n\n";
}

void Display::printHotList(const std::vector<Song*>& top10) {
    std::cout << "\n===== 飙升榜 TOP 10（按综合热度降序）=====\n";
    if (top10.empty()) {
        std::cout << "当前榜单为空，请先 add 添加歌曲或 init 导入演示数据。\n\n";
        return;
    }
    std::vector<Column> cols = songColumns("排名");
    std::vector<std::vector<std::string> > rows;
    int rank = 1;
    for (std::size_t i = 0; i < top10.size(); ++i) {
        if (!valid(top10[i])) continue;
        rows.push_back(songRow(rank++, top10[i]));
    }
    printTable(cols, rows);
    std::cout << "（热度 = 播放量 x 0.5 + 平均评分 x 5.0；评分保留 1 位小数）\n\n";
}

void Display::printSongList(const std::vector<Song*>& songs,
                            const std::string& title) {
    std::cout << "\n===== " << title << " =====\n";
    if (songs.empty()) {
        std::cout << "未找到匹配的歌曲，请检查关键词或先添加歌曲。\n\n";
        return;
    }
    std::vector<Column> cols = songColumns("序号");
    std::vector<std::vector<std::string> > rows;
    int index = 1;
    for (std::size_t i = 0; i < songs.size(); ++i) {
        if (!valid(songs[i])) continue;
        rows.push_back(songRow(index++, songs[i]));
    }
    printTable(cols, rows);
    std::cout << "共 " << index - 1 << " 首歌曲。\n\n";
}

void Display::printPlayResult(const Song* song, bool audioOpened) {
    std::cout << "\n---------------- 播放反馈 ----------------\n";
    if (!valid(song)) {
        std::cout << "播放失败：未找到该歌曲。\n";
    } else {
        std::cout << "正在播放：《" << song->name << "》  -  " << song->singer << "\n";
        std::cout << "播放次数：" << song->plays << " 次"
                  << "    最新热度：" << fixed1(song->heat) << "\n";
        if (audioOpened) {
            std::cout << "已拉起外部播放器 / 播放链接。\n";
        } else {
            std::cout << (song->url.empty()
                          ? "该歌曲未绑定播放链接，仅完成播放计数。"
                          : "当前为静音模式，仅完成播放计数，未弹出播放器。") << "\n";
        }
    }
    std::cout << "------------------------------------------\n\n";
}

void Display::loadPresetTestData(MusicService& service) {
    std::cout << "\n正在导入 15 首预设演示歌曲，请稍候……\n";
    int added = 0;
    std::string err;

    for (int i = 0; i < 15; ++i) {
        const PresetSong& p = PRESET[i];

        if (!service.addMusic(p.name, p.singer, p.url, err)) {
            std::cout << "跳过《" << p.name << "》：" << err << "\n";
            continue;
        }
        ++added;

        for (int k = 0; k < p.plays; ++k) {
            service.playMusic(p.name, err);
        }

        service.rateMusic(p.name, p.s1, err);
        if (p.s2 > 0.0) service.rateMusic(p.name, p.s2, err);
        if (p.s3 > 0.0) service.rateMusic(p.name, p.s3, err);
    }

    std::cout << "导入完成：成功添加 " << added << " 首，跳过 "
              << (15 - added) << " 首（已存在）。输入 hot 查看榜单。\n\n";
}
