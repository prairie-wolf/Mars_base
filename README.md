# 火星基地失控 72 小时

`mars_sim` 是一个用 C11 编写的命令行模拟器。每个时间片先应用事件，再尝试执行预定行动，最后结算资源并判断基地是否存活。课程目标是处理 1～72 个时间片，当前版本支持 1 个时间片。

## 构建与运行

在装有 GCC 和 GNU Make 的 Linux 环境中，从项目根目录执行以下命令。示例使用公开样例的初始基地和第一轮事件、行动。

```sh
make clean && make
demo=$(mktemp -d)
printf '1\nSOLAR_FAULT POWER -20 HULL -5\n' > "$demo/events.txt"
printf '1\nACTIVATE ROBOT\n' > "$demo/actions.txt"
./mars_sim --base tests/base.txt --events "$demo/events.txt" --actions "$demo/actions.txt" --output "$demo/result.txt"
cat "$demo/result.txt"
```

| 必需参数 | 文件内容 |
| --- | --- |
| `--base FILE` | 初始电力、氧气、水、温度、舱体完整度和机器人数量。六个字段各占一行，可换序。 |
| `--events FILE` | 首行是事件数，随后每行一个事件，含 1～3 对资源名和整数变化量。 |
| `--actions FILE` | 首行是行动数，须与事件数相同。每行行动与同序号的事件配对。 |
| `--output FILE` | 结果写入此路径。正常结果固定 12 行，包括存活状态、已处理轮数、资源、计数和得分。 |

示例应得到 `RESULT SURVIVED`、`TIME 1`、`POWER 80` 和 `SCORE 30`。构建后运行 `sh tests/one_turn.sh`，可逐行比对完整结果并检查数量不匹配时的退出码。

## 模块分工

本项目为个人课程设计，各模块按职责划分。

| 文件 | 职责 |
| --- | --- |
| `main.c`、`sim.h` | 主函数安排执行顺序，公共头文件定义基地状态、环境和函数接口。 |
| `input.c`、`init.c` | 解析命令行参数和输入记录，读取并校验初始基地。 |
| `turn.c` | 应用事件的资源变化与故障，检查并执行行动。 |
| `state.c`、`output.c` | 结算资源、判定生存、计算得分，并按指定格式写出结果。 |
| `tests/` | 公开样例输入和单时间片回归脚本。 |
