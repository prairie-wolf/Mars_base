# 火星基地失控 72 小时

`mars_sim` 是一个用 C11 编写的命令行模拟器，可处理 1～72 个时间片。每个时间片先应用事件，再尝试执行预定行动，最后结算资源并判断基地是否存活。基地失败时结束仿真。

## 一、组员分工

本项目为个人课程设计。

| 姓名 | 学号 | 具体分工 | 对应文件或成果 |
| --- | --- | --- | --- |
|  |  | 解析并校验输入，设计基地状态，实现逐轮仿真、计分与结果输出，编写回归脚本并整理项目文档。 | 根目录下的 C 源文件、`sim.h`、`Makefile`、`tests/*.sh`、README 和项目报告 |

## 二、项目文件组织结构

```text
Mars_base/
├── main.c          # 组织初始化、仿真、计分和输出，处理错误
├── sim.h           # 公共状态类型、错误码和函数声明
├── input.c         # 解析命令行参数，读取并整理输入记录
├── init.c          # 检查六个初始字段并填入基地状态
├── turn.c          # 预检脚本，逐轮执行事件和行动
├── state.c         # 结算资源，判定存活并计算得分
├── output.c        # 按固定顺序写出十二行仿真结果
├── Makefile        # 构建 mars_sim 并清理编译产物
├── README.md       # 分工、文件结构和运行方法
├── 项目报告.docx    # 模块设计、数据结构、功能完成情况和测试结果
└── tests/
    ├── base.txt        # 四轮公开样例的基地初值
    ├── events.txt      # 四轮事件，按行与行动配对
    ├── actions.txt     # 四轮行动，与 events.txt 一起使用
    ├── one_turn.sh     # 单轮执行顺序、行动条件和资源边界
    ├── multi_turn.sh   # 公开样例、跨轮状态、72 轮上限和提前结束
    └── input_errors.sh # 非法输入的退出码、错误原因和输出路径
```

## 三、必要的补充说明

### 构建与运行

在装有 GCC 和 GNU Make 的 Linux 环境中，从项目根目录构建并运行四轮公开样例。

```sh
make clean && make
./mars_sim --base tests/base.txt --events tests/events.txt --actions tests/actions.txt --output result.txt
cat result.txt
```

| 必需参数 | 文件内容 |
| --- | --- |
| `--base FILE` | 初始电力、氧气、水、温度、舱体完整度和机器人数量。六个字段各占一行，可换序。 |
| `--events FILE` | 首行是事件数（1～72），随后每行一个事件，含 1～3 对资源名和整数变化量。 |
| `--actions FILE` | 首行是行动数，须与事件数相同。每行行动与同序号的事件配对。 |
| `--output FILE` | 结果写入此路径。正常结果固定 12 行，包括存活状态、已处理轮数、资源、计数和得分。 |

示例应得到 `RESULT SURVIVED`、`TIME 4`、`POWER 45` 和 `SCORE 35`。构建后运行 `sh tests/one_turn.sh` 和 `sh tests/multi_turn.sh` 可验证单轮和多轮结果。

### 错误诊断

非法输入会以非零状态退出。若结果路径可写，文件中会写出两行诊断。以初始值 `POWER -100` 为例：

```text
RESULT ERROR
REASON Base field POWER out of range (0 to 1000): -100
```

当事件数与行动数不一致时，退出码为 `2`，并给出两者的数量。事件与行动的格式错误会指出记录序号，空行不计入序号。结果路径缺失或写入失败时，错误信息会写到标准错误流。

构建后可运行 `sh tests/input_errors.sh` 检查错误信息和退出码。
