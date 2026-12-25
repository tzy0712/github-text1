# 音乐管理系统（C++17）

一个基于终端命令行的音乐管理课程项目，支持歌曲录入、播放计数、评分、热度 Top 10、KMP 模糊搜索、按歌手筛选、外部播放器联动，以及 `songs.txt` 文件持久化。

当前 `main` 已完成**全模块集成**：CLI 总控、哈希存储与 KMP 搜索、Top 10 索引最小堆、热度/评分业务与 `songs.txt` 持久化、终端展示与 15 首预设数据均已实现并接入同一个可执行程序。项目已通过 CMake Release 编译、`ctest` 和退出重启读档联调。

## 目录结构

```text
.
├── .gitignore
├── CMakeLists.txt
├── README.md
├── include/
│   ├── song.h              # 公共 Song 结构体契约
│   ├── song_store.h        # 高梓皓：存储与搜索接口
│   ├── min_heap.h          # 刘国超：Top 10 索引最小堆接口
│   ├── music_service.h     # 王彦迪：业务与持久化接口
│   ├── display.h           # 李逸航：终端展示接口
│   └── cli.h               # 童中延：CLI 解析与总控接口
├── src/
│   ├── main.cpp            # 童中延：主入口与生命周期管理
│   ├── cli.cpp             # 童中延：CLI 解析、播放联动、指令分发
│   ├── song_store.cpp      # 高梓皓：哈希存储与 KMP 搜索实现
│   ├── min_heap.cpp        # 刘国超：Top 10 索引最小堆实现
│   ├── music_service.cpp   # 王彦迪：业务规则与 songs.txt 持久化
│   └── display.cpp         # 李逸航：终端表格与 15 首预设数据
├── docs/
│   └── liyihang/           # 展示模块报告素材、截图与运行样例
└── tests/
    └── test_cli.cpp        # 童中延：CLI 独立测试（19 项断言）
```

`build/` 是构建产物目录，`songs.txt` 是运行时数据文件，二者均已加入 `.gitignore`，不要提交。

## 5 人分工与修改边界

| 成员 | 负责模块 | 专属修改文件 | 分支示例 |
| --- | --- | --- | --- |
| 童中延 | 项目脚手架、CLI 解析、跨平台播放联动、指令总控、CLI 测试 | `.gitignore`、`CMakeLists.txt`、`README.md`、`include/cli.h`、`src/cli.cpp`、`src/main.cpp`、`tests/test_cli.cpp` | `feat/cli-tzy` |
| 高梓皓 | 哈希存储 + KMP 模糊搜索 | `include/song_store.h`、`src/song_store.cpp` | `feat/store-gzh` |
| 刘国超 | 容量为 10 的索引最小堆 | `include/min_heap.h`、`src/min_heap.cpp` | `feat/heap-lgc` |
| 王彦迪 | 热度计算、业务联动、文件读写持久化 | `include/music_service.h`、`src/music_service.cpp` | `feat/service-wyd` |
| 李逸航 | 终端表格打印、15 首预设测试数据 | `include/display.h`、`src/display.cpp` | `feat/display-lyh` |

协作规则：

1. **只改自己负责的文件**，不要跨模块修改别人的实现，也不要在 `main.cpp` 里绕过接口补算法逻辑。
2. `include/song.h` 是五人共用契约，由组长维护；字段增删必须五人确认，不能由个人直接改动。
3. 接口签名如确需调整，先联系对应负责人，由其修改自己的 `.h/.cpp`，再由组长确认 `main.cpp`、测试和 `CMakeLists.txt` 不受影响。
4. `MusicService` 的增、播、评、绑操作由业务层负责自动保存；`MinHeap` 的堆序由堆模块负责；`Display` 只做展示，不直接改业务数据；`SongStore` 不越权维护堆。
5. 提交前至少保证整个工程可编译，`test_cli` 通过。

## Git 协作与分支流程（后续改动沿用）

远程仓库：`https://github.com/tzy0712/github-text1.git`。`main` 是稳定主线，**严禁直接 `git push origin main`**；全模块集成后的后续修复或增强，仍须走功能分支和 PR。

成员分工与固定分支：

| 成员 | 固定分支 | 对应实现文件 |
| --- | --- | --- |
| 高梓皓 | `feat/store-gzh` | `src/song_store.cpp`（需要时可补自己 header 的私有成员） |
| 刘国超 | `feat/heap-lgc` | `src/min_heap.cpp`（需要时可补自己 header 的私有成员） |
| 王彦迪 | `feat/service-wyd` | `src/music_service.cpp`（需要时可补自己 header 的私有成员） |
| 李逸航 | `feat/display-lyh` | `src/display.cpp`（需要时可补自己 header 的私有成员） |

统一流程：**`git clone` → 基于最新 `main` 切 `feat/xxx` 分支 → 只修改自己负责的文件 → 本地跑测试 → 推送功能分支 → 提 PR 合入 `main`**。以高梓皓为例：

```powershell
# 1. 克隆仓库（只需一次）
git clone https://github.com/tzy0712/github-text1.git
cd github-text1

# 2. 基于最新 main 切自己的功能分支
git switch main
git pull --ff-only
git switch -c feat/store-gzh

# 3. 只编辑自己对应的 src/*.cpp（需要时同步补自己 header 的私有成员）
#    ... 实现 src/song_store.cpp ...

# 4. 在仓库根目录编译并跑测试
cmake -S . -B build
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure

# 5. 只提交自己的文件，推送到自己的功能分支
git add include/song_store.h src/song_store.cpp
git commit -m "feat(store): implement hash storage and KMP search"
git push -u origin feat/store-gzh
```

6. 在 GitHub 发起 PR，目标分支选择 `main`，写清改动内容、测试命令和结果，等待组长或至少一位组员 review 后合并。
7. PR 合并前若 `main` 有新提交，可 `git fetch origin` 后在功能分支执行 `git rebase origin/main`，再 `git push --force-with-lease` 更新自己的分支；**任何情况下都不要直接 push `main`**。

PR 合入前检查：

- 只包含自己负责的文件，没有顺手改别人的文件或格式化无关代码。
- 工程可编译，`test_cli` 通过。
- PR 描述中写清修改内容、测试命令和结果；有接口约定变化时明确列出。
- 由组长或至少一位其他成员 review 后合入；禁止直接 push 到 `main`。

## 编译与运行

### 环境要求

- Windows（本次验收使用 Visual Studio 18 2026 生成器、CMake 4.1.2、MSVC 19.50）
- C++17 编译器
- CMake 3.16 及以上
- Windows 下 `CMakeLists.txt` 会自动链接 `shell32`（`ShellExecuteA`/`ShellExecuteW` 需要）

### Windows + Visual Studio（推荐，本次验收方式）

在仓库根目录执行：

```powershell
# 1. 配置工程
# 使用 Visual Studio 2022 时可显式指定：cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake -S . -B build

# 2. 编译 Release（追加 --clean-first 可强制全量重编）
cmake --build build --config Release

# 3. 运行主程序（songs.txt 从当前工作目录读取/生成，建议在仓库根目录执行）
.\build\Release\music_manager.exe

# 4. 运行 CLI 测试
ctest --test-dir build -C Release --output-on-failure
.\build\Release\test_cli.exe
```

- 主程序：`build\Release\music_manager.exe`
- CLI 测试程序：`build\Release\test_cli.exe`
- 当前 `test_cli` 共 19 项断言，`ctest` 注册 1 个测试目标。
- 最新集成验收结果：Release 编译 0 warning / 0 error，`ctest` 1/1 通过，`test_cli` 19/19 通过。
- 需要从干净状态重编时使用：`cmake --build build --config Release --clean-first`。

### MinGW / Ninja 等单配置生成器

使用独立的构建目录，并在配置时指定 `Release`：

```powershell
cmake -S . -B cmake-build-release -DCMAKE_BUILD_TYPE=Release
cmake --build cmake-build-release
.\cmake-build-release\music_manager.exe
ctest --test-dir cmake-build-release --output-on-failure
```

### 不用 CMake 的 g++ 备用方式（Windows/MinGW）

```powershell
New-Item -ItemType Directory -Force build\gpp | Out-Null

g++ -std=c++17 -Wall -Wextra -Iinclude `
  src/main.cpp src/cli.cpp src/song_store.cpp src/min_heap.cpp `
  src/music_service.cpp src/display.cpp `
  -o build\gpp\music_manager.exe -lshell32

g++ -std=c++17 -Wall -Wextra -Iinclude `
  tests/test_cli.cpp src/cli.cpp src/song_store.cpp src/min_heap.cpp `
  src/music_service.cpp src/display.cpp `
  -o build\gpp\test_cli.exe -lshell32

.\build\gpp\test_cli.exe
```

Linux/macOS 使用 g++ 时去掉 `-lshell32`。

Windows 下 `main()` 启动时会调用 `SetConsoleOutputCP(CP_UTF8)` 和 `SetConsoleCP(CP_UTF8)`，中文歌名、歌手和本地路径按 UTF-8 处理。命令行中带空格的参数请使用双引号包裹，例如：

```text
add "晴 天" "周 杰伦" "D:\music\my song.mp3"
```

## 支持的指令

| 指令 | 说明 |
| --- | --- |
| `add <歌名> <歌手> [链接]` | 新增歌曲，链接可省略 |
| `link <歌名> <链接>` | 为已有歌曲绑定或修改播放链接 |
| `play <歌名>` | 播放计数 +1，刷新热度与榜单；未静音且链接非空时尝试打开外部播放器 |
| `rate <歌名> <评分>` | 评分范围 1.0～10.0，更新平均分与热度 |
| `hot` | 打印实时 Top 10 |
| `search <关键词>` | 使用 KMP 模糊搜索 |
| `list` | 打印全部歌曲 |
| `list <歌手>` | 打印指定歌手的歌曲 |
| `mute` / `unmute` | 开启/关闭静音模式 |
| `init` | 加载 15 首预设测试数据 |
| `help` | 打印欢迎信息和指令说明 |
| `exit` | 保存并退出 |

指令名区分大小写；参数缺失、多余、评分非法、引号未闭合或指令未知时都会给出提示，程序不会崩溃。`exit` 或输入流结束（EOF）时，主循环会调用 `saveToFile("songs.txt")`，随后执行 `store.clear()`。

## 附录：并行开发需确认的 6 项实现细节（已固化）

以下 6 项已固化到当前实现，全组已按此完成集成；后续维护如确需调整，先在群里提出，经全组确认后由组长统一更新 README 和相关代码，不要个人擅自改变口径。

1. **歌名查重规则**：按完整歌名精确匹配，区分大小写；不做拼音归一化、大小写折叠、全半角转换或首尾空白裁剪。未加引号时空白是参数分隔符；双引号内的空白原样保留。重复歌名由 `SongStore`/`MusicService` 拒绝，并返回失败原因。
2. **允许重复评分**：不维护“用户”身份，同一首歌可以被重复评分；每次合法 `rateMusic` 都执行 `totalScore += score`、`rateCount += 1`，再刷新 `avgScore` 与 `heat`。评分范围为 1.0～10.0，CLI 和业务层都要校验，非数字、NaN、Inf 及越界值直接拒绝。
3. **热度/播放量相同时的字典序**：Top 10 按 `heat` 降序排列；`heat` 相同则比较 `plays`（降序）；二者都相同则按 `name` **升序**，采用 `std::string` 的字节字典序（UTF-8 字节序、区分大小写）。直接比较字段当前值，不先四舍五入。`MinHeap::isBetter(a, b)` 的“更优”定义为：`heat` 更大，或 `heat` 相等且 `plays` 更大，或二者相等且 `name` 更小。
4. **`songs.txt` 统一持久化格式**：UTF-8 文本，每首歌一行，固定 6 个 `|` 分隔字段：

   ```text
   name|singer|plays|totalScore|rateCount|url
   ```

   `url` 可为空，行尾仍保留最后一个 `|`；`avgScore`、`heat` 是由统计字段计算出的派生值，`heapIndex` 是运行时状态，三者均不写入文件。加载时由业务层根据 `plays/totalScore/rateCount` 重算 `avgScore` 和 `heat`（`rateCount == 0` 时 `avgScore = 0`），再由 `heap.rebuild` 重建 Top 10 堆。字段内容不做转义，因此约定歌名、歌手和链接中不包含 `|` 或换行。读取时忽略空行、兼容 CRLF；字段数不为 6、数值字段无法解析/非有限/为负、歌名或歌手为空的行整行跳过，继续读取其余行；重复歌名保留先读到的一条；文件无法打开时 `loadFromFile` 返回 `false`；文件成功打开但存在坏行时，跳过坏行、保留可解析的歌曲并返回 `true`。修改成功后业务层自动写回该文件。
5. **`init` 重复执行**：逐个调用 `service.addMusic` 处理 15 首预设歌曲；若返回失败（通常表示歌名已存在），跳过该首，不执行它后续的 `playMusic`/`rateMusic`，不中断其余预设；已存在歌曲的播放次数、评分和链接保持不变。重复执行 `init` 结果幂等。
6. **4 位组员的分支开发流程**：统一执行“`git clone` → 切 `feat/xxx` 分支 → 只修改自己负责的文件 → 本地编译并跑测试 → 推送功能分支 → 提 PR 合入 `main`”；全模块集成后的后续改动仍沿用该流程，分支名和完整命令见“Git 协作与分支流程”一节，严禁直接 push `main`。

补充约定：`mute` 状态由 `main.cpp` 维护。`isMuted` 是主循环中的局部布尔状态，初始为 `false`，只由 `mute`/`unmute` 修改；不写入 `songs.txt`，程序重启后恢复为非静音。静音只影响 `play` 是否调用 `openMediaUrl`，不影响播放计数、热度和 Top 10 更新；`display.printPlayResult(song, false)` 仍会调用。

## 模块实现说明

- **高梓皓**：在 `SongStore` 内实现哈希存储、按歌手筛选、KMP `buildNext`/`kmpMatch`、去重和析构释放；对外签名保持不变。
- **刘国超**：在 `MinHeap` 内实现容量 10 的索引最小堆，维护双向 `heapIndex`，`getSortedTop10` 返回排序后的指针副本且不破坏原堆结构。
- **王彦迪**：在 `MusicService` 内实现去重、播放、评分、链接绑定、热度重算、自动保存和加载重建；按附录约定的 6 字段格式读写 `songs.txt`；`addMusic`/`playMusic`/`rateMusic`/`bindLink` 的失败原因写入 `errMsg`。
- **李逸航**：在 `Display` 内实现欢迎信息、Top 10 表格、歌曲列表（空列表提示）、播放结果和 15 首预设数据；`init` 重复执行时不要覆盖已有歌曲。
- **童中延**：维护 `main.cpp` 生命周期、CLI 参数解析、静音状态、跨平台打开链接和指令路由；算法与业务逻辑不写入 `main.cpp`。
