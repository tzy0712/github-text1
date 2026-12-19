#include "cli.h"

#include "display.h"
#include "min_heap.h"
#include "music_service.h"
#include "song_store.h"

#include <iostream>
#include <string>
#include <vector>

namespace {

int gFailures = 0;

void expect(bool condition, const std::string& name) {
    if (condition) {
        std::cout << "[PASS] " << name << "\n";
    } else {
        ++gFailures;
        std::cout << "[FAIL] " << name << "\n";
    }
}

} // namespace

int main() {
    // ---------- parseArgs ----------
    bool ok = false;
    std::vector<std::string> tokens = parseArgs("add 晴天 周杰伦", &ok);
    expect(ok && tokens == std::vector<std::string>{"add", "晴天", "周杰伦"},
           "parseArgs：普通参数按空白切分");

    tokens = parseArgs(R"(add "My Song" "Singer Name" "D:\music\my song.mp3")", &ok);
    expect(ok &&
               tokens == std::vector<std::string>{
                             "add", "My Song", "Singer Name", R"(D:\music\my song.mp3)"},
           "parseArgs：双引号包裹带空格参数");

    tokens = parseArgs("add \"晴 天\" \"周 杰伦\"", &ok);
    expect(ok && tokens == std::vector<std::string>{"add", "晴 天", "周 杰伦"},
           "parseArgs：中文参数引号内空格原样保留");

    tokens = parseArgs("   \t  ", &ok);
    expect(ok && tokens.empty(), "parseArgs：空行/纯空白返回空列表");

    tokens = parseArgs("", &ok);
    expect(ok && tokens.empty(), "parseArgs：空字符串返回空列表");

    tokens = parseArgs("\xEF\xBB\xBFhelp", &ok);
    expect(ok && tokens == std::vector<std::string>{"help"},
           "parseArgs：忽略行首 UTF-8 BOM");

    tokens = parseArgs("add \"晴天 周杰伦", &ok);
    expect(!ok && tokens.empty(), "parseArgs：未闭合引号返回失败和空列表");

    tokens = parseArgs(R"(add "" "A")", &ok);
    expect(ok && tokens == std::vector<std::string>{"add", "", "A"},
           "parseArgs：保留引号内的空参数");

    // ---------- openMediaUrl ----------
    expect(!openMediaUrl(""), "openMediaUrl：空地址直接返回 false");
    expect(!openMediaUrl(std::string("bad\nurl")),
           "openMediaUrl：控制字符地址直接返回 false");

    // ---------- handleCommand ----------
    {
        SongStore store;
        MinHeap heap;
        MusicService service(store, heap);
        Display display;
        bool isMuted = false;
        bool shouldExit = false;

        handleCommand({}, service, store, heap, display, isMuted, shouldExit);
        handleCommand({"add"}, service, store, heap, display, isMuted, shouldExit);
        handleCommand({"add", "晴天"}, service, store, heap, display, isMuted, shouldExit);
        handleCommand({"link", "晴天"}, service, store, heap, display, isMuted, shouldExit);
        handleCommand({"play"}, service, store, heap, display, isMuted, shouldExit);
        handleCommand({"rate", "晴天"}, service, store, heap, display, isMuted, shouldExit);
        handleCommand({"hot", "extra"}, service, store, heap, display, isMuted, shouldExit);
        handleCommand({"search"}, service, store, heap, display, isMuted, shouldExit);
        handleCommand({"list", "周杰伦", "extra"},
                      service, store, heap, display, isMuted, shouldExit);
        handleCommand({"mute", "extra"}, service, store, heap, display, isMuted, shouldExit);
        handleCommand({"unmute", "extra"}, service, store, heap, display, isMuted, shouldExit);
        handleCommand({"init", "extra"}, service, store, heap, display, isMuted, shouldExit);
        handleCommand({"help", "extra"}, service, store, heap, display, isMuted, shouldExit);
        handleCommand({"exit", "extra"}, service, store, heap, display, isMuted, shouldExit);
        expect(!isMuted && !shouldExit,
               "handleCommand：参数缺失/多余时给出提示且不改变状态");

        const std::vector<std::string> badScores = {
            "abc", "9abc", "", "nan", "inf", "1e999", "0", "10.1", "-1", "  "
        };
        for (const std::string& badScore : badScores) {
            handleCommand({"rate", "晴天", badScore},
                          service, store, heap, display, isMuted, shouldExit);
        }
        expect(!isMuted && !shouldExit,
               "handleCommand：非法评分字符串被拦截且不崩溃");

        handleCommand({"rate", "晴天", "9.5"},
                      service, store, heap, display, isMuted, shouldExit);
        expect(!isMuted && !shouldExit,
               "handleCommand：合法数值评分进入业务层且不崩溃");

        handleCommand({"mute"}, service, store, heap, display, isMuted, shouldExit);
        expect(isMuted && !shouldExit, "handleCommand：mute 切换为静音");
        handleCommand({"mute"}, service, store, heap, display, isMuted, shouldExit);
        expect(isMuted, "handleCommand：重复 mute 保持静音");
        handleCommand({"unmute"}, service, store, heap, display, isMuted, shouldExit);
        expect(!isMuted, "handleCommand：unmute 取消静音");
        handleCommand({"unmute"}, service, store, heap, display, isMuted, shouldExit);
        expect(!isMuted, "handleCommand：重复 unmute 保持非静音");

        handleCommand({"foobar"}, service, store, heap, display, isMuted, shouldExit);
        expect(!isMuted && !shouldExit, "handleCommand：未知指令容错");

        handleCommand({"exit"}, service, store, heap, display, isMuted, shouldExit);
        expect(shouldExit, "handleCommand：exit 设置退出标记");
    }

    if (gFailures == 0) {
        std::cout << "\n全部 CLI 测试通过。\n";
        return 0;
    }
    std::cout << "\n" << gFailures << " 项 CLI 测试失败。\n";
    return 1;
}
