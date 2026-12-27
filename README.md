# 宝石消消乐 · 核心算法与算法测试集

gem.h 定义结构体和接口，gem.c 实现算法，tests.c 是独立测试程序，results.txt 是实际运行输出。源码使用 UTF-8 编码。棋盘为 6×6，颜色为 R、G、Y、B、P。每颗计 10 分，级联逐轮累加。

## 在 CLion 中运行

1. 解压后选择 File → Open，打开含有 CMakeLists.txt 的 gem_match 文件夹。
2. 等待 CMake 加载完成，在运行配置中选中 `gem_console`，点击绿色运行按钮。
3. 在控制台输入 `3 3 4 3` 后按回车。每轮从左到右显示消除、下落、补充三个阶段，点号表示空位。三轮累计分数依次为 30、60、90。

控制台使用从 1 开始的行列号。输入四个用空格分隔的数字，依次表示第一颗的行、列和第二颗的行、列。每次输入后按回车。

| 输入 | 作用 |
|---|---|
| `h` | 用二叉树比较走法，显示首轮消除最多的交换坐标及首轮得分 |
| `u` | 从栈顶取回上一步的棋盘、总分和随机数状态，一次撤销这步的全部连消 |
| `r` | 回到初始棋盘，清零分数及撤销记录 |
| `q` | 显示最终分数并退出 |

演示撤销时在三轮连消后输入 `u`，再输入 `3 3 4 3`，可以逐轮对照补充结果。程序使用固定种子 142。运行自动测试时选择 `gem_tests`，控制台应显示 9 行 PASS，末行是 ALL PASSED。

gem 是核心算法静态库。界面组可在同一 CMake 工程中用 `target_link_libraries(界面目标名 PRIVATE gem)` 链接它。CTest 中的 gem_regression 会运行整套测试。

## 命令行运行

在解压目录打开 Visual Studio 2022 的 x64 Native Tools Command Prompt，执行

```bat
cl /utf-8 /std:c11 /W4 /WX gem.c tests.c /Fe:tests.exe
tests.exe
```

使用支持 C11 的 GCC 时可执行

```sh
gcc -std=c11 -Wall -Wextra gem.c tests.c -o tests
```

Windows 运行 .\tests.exe，Linux 运行 ./tests。末行应为 ALL PASSED。提交给界面组时只需加入 gem.c 和 gem.h，测试文件自带 main。

## 接入示例

```c
#include "gem.h"

void example_turn(void)
{
    Game game;
    Report report;
    init(&game, 142);
    Move m = {{2,2}, {3,2}};
    if (play(&game, m, &report) == OK_MOVE) {
        /* 读取 game.now.cell 绘制棋盘，game.now.score 为 90。
           report.rounds 为 3，前三个 cleared 元素依次为 3、3、3。
           report.frames[0] 的 after_clear、after_fall、after_refill
           分别保存首轮的消除、下落、补充快照。 */
        undo(&game);
    }
}
```

实际对局在开始时调用一次 init，后续点击事件共用同一个 Game。界面显示第 3 行第 3 列时传入 (2,2)。每行恰好存 6 个字符，打印可用 printf("%.6s", game.now.cell[r])。自定义局面须填满且 scan 返回的 count 为 0。

play 返回 BAD_POS 表示越界或不相邻，NO_MATCH 表示交换未形成三连，FULL_HISTORY 表示 32 次撤销记录已满，ROUND_LIMIT 表示第 64 轮结束后仍有匹配。失败时保留原局面，报告轮数清零。历史满后当前实现需先撤销或重新初始化才能接受有效走法。hint 返回 0 表示无可行走法，此时不读取输出坐标。

## 测试与答辩

| 课件第 8 页要求 | tests.c 中的函数 | 判断依据 |
|---|---|---|
| 无效交换 | invalid | 相邻交换无匹配时，棋盘、分数、种子、栈深均保持原值 |
| 交叉匹配 | cross | 第 3 行第 3、4 列交换，横竖各三颗，中心共享，合计 5 颗 50 分 |
| 连续级联 | replay | 种子 142 三轮共 90 分，逐格比对最终棋盘，无空位、无残留三连，一次撤销后重走结果一致 |
| 边界格 | invalid、extra | 四条边合法相邻交换、四方向越界、末列三至六连 |

演示时可把 replay 的种子从 1 换到 142，观察相同交换如何触发不同的补充序列。两个期望棋盘已在 main 中写死，修改下落方向或补充顺序会触发检查。

- 栈保存一次交换前的完整局面。只存两个坐标无法找回被消除的宝石。structures 用连续入栈和逆序出栈检查后进先出，extra 检查栈满时回滚。
- 队列保存本轮待消除坐标。seen 负责去重，队列负责按发现顺序处理。structures 用全红棋盘检验容量和队尾绕回。
- 二叉树用于扩展提示。叶子表示 60 种相邻交换，59 个内部结点逐层比较，根保存首轮消除数最多的走法。advice 逐一试走核对最大值，并检查无解棋盘。若只求一次最大值，线性遍历也能完成，树便于展示每组候选的比较过程。
- 若棋盘有 M 个格子，一轮扫描、消除、下落合计 O(M)，K 轮为 O(KM)。栈顶移动和单次入队、出队为 O(1)，复制整个快照需 O(M)，H 个快照占 O(HM)。提示枚举 O(M) 个候选，每次复制和扫描为 O(M)，总时间 O(M²)，树占 O(M) 空间。
