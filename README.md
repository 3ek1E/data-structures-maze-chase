# 数据结构吃豆人

数据结构课程设计作业二。使用 C11 实现 Windows 控制台迷宫游戏，包含豆子链表、循环队列与图的广度优先搜索、顺序表排行榜和二叉技能树。

## 编译运行

在 Windows 10 或 11 上使用支持 C11 的 MinGW GCC。在仓库根目录打开 PowerShell，确认 `gcc --version` 可以运行。使用 Code::Blocks 自带的 MinGW 时，可在当前终端把其 `MinGW\bin` 目录加入 `PATH`。

```powershell
New-Item -ItemType Directory -Force build | Out-Null
gcc -std=c11 -Wall -Wextra -Wpedantic -O2 src/main.c src/game.c src/structures.c -o build/maze_chase.exe
.\build\maze_chase.exe
```

输入 1 至 15 位字母、数字、下划线或短横线作为昵称，直接回车使用 `You`。彩色棋盘中的 `C` 表示玩家，`G` 表示幽灵，点号表示豆子。

| 按键 | 操作 |
| --- | --- |
| 方向键或 WASD | 移动，按下新方向可提前准备转弯 |
| P | 暂停或继续 |
| Q | 提前结束当前对局并查看结算 |
| Enter | 关闭结算画面 |

每颗豆子计 10 分。碰到幽灵扣 1 条命，仍有生命时角色回到出生点，分数和剩余豆子保留。清空 266 颗豆子即可通关，3 条生命耗尽则游戏失败。游戏结束时显示前十名与技能树。完成的对局记录到当前工作目录的 `leaderboard.tsv`，重复启动可读取历史成绩，同分按记录先后排列。

## 数据结构与入口

| 功能 | 实现 | 关键操作 |
| --- | --- | --- |
| 豆子管理 | 单链表 `LinkedList` | 扫描地图并头插、遍历绘制、按坐标摘链、维护剩余数 |
| 幽灵追踪 | 隐式无权图 `Graph` 和循环队列 `Queue` | 四邻接扩展、入队标记访问、前驱回溯，每 4 个游戏节拍沿最短路径走一步 |
| 排行榜 | 固定容量顺序表 `Leaderboard` | 读入成绩并插入前十名，按分数稳定冒泡排序 |
| 技能树 | 二叉树 `BinaryTreeNode` | 创建左右子树，先序展示，递归统计节点、层数和叶子 |

`src/structures.c` 实现基础数据结构，`src/game.c` 实现地图和游戏规则，`src/main.c` 负责控制台和成绩记录。

## 测试与报告

```powershell
gcc -std=c11 -Wall -Wextra -Wpedantic -O2 -Isrc tests/maze_tests.c src/game.c src/structures.c -o build/maze_tests.exe
.\build\maze_tests.exe
```

测试包含队列满空和回绕、链表计数、最短路径与不可达点、并列分数排名、技能树递归、地图连通性和游戏状态转换。

课程报告包含设计步骤、复杂度分析、测试结果和运行截图。 [数据结构课程设计报告](doc/数据结构课程设计报告.docx)
