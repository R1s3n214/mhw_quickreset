# QuickReset

[English](README.md) | 简体中文

怪物猎人：世界（Iceborne）插件，用 [Stracker's Loader](https://www.nexusmods.com/monsterhunterworld/mods/1982) 加载。
在任务中按 `左Ctrl + F5`，自动返回据点、重新接取同一个任务并出发。过程中再按一次可以取消。

> 状态：已在游戏中成功重开任务（未装其他插件时）。建议先备份存档，并只在单人、离线时使用。

## 编译

需要 Visual Studio 2022（MSVC x64）。`loader.lib` 是 MSVC 的 C++ 库，不能用 MinGW。

```bash
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
```

## 安装

把 `build/Release/QuickReset.dll` 放到游戏目录的 `nativePC/plugins/`。
不要和 SharpPluginLoader 同时使用：它会改写同一批函数的开头，导致特征码找不到。


## 配置

首次运行后，DLL 旁边会生成 `QuickReset.ini`，改动在下次按热键时生效；两个热键的改动需要重启游戏。

| 字段 | 默认值 | 说明 |
| --- | --- | --- |
| `Hotkey` | `LCtrl+F5` | 最后一个是触发键。可用 `Ctrl` `Shift` `Alt`（加 `L`/`R` 区分左右）、`F1`–`F24`、字母、数字等 |
| `ControllerHotkey` | 空 | 手柄组合键，例如 `L3+R3` |
| `RestartMode` | `0` | `0` 经过据点；`1`–`3` 为直接重开，见下文 |
| `UseAbandon` | `0` | 仅用于模式 0。`0` 为从任务返回，`1` 为放弃任务。改为 `1` 后，需先手动放弃一次任务 |
| `QuestSettleSeconds` | `3` | 进入任务满多久后热键才生效 |
| `HubSettleSeconds` | `3` | 回到据点后等待多久再接任务 |
| `DepartDelaySeconds` | `2` | 接到任务后等待多久再出发 |
| `StepTimeoutSeconds` | `120` | 单个步骤的超时时间 |
| `DirectDelaySeconds` | `0.5` | 直接重开时，每次调用之间的间隔 |

`AbandonArgument` 由插件自动记录，不需要手动填写。

### 直接重开（实验性）

在任务中直接重新接取并出发，不经过结算和据点。可能无效、卡住或崩溃，测试前务必备份存档。
三种模式的区别是接取之前怎样清理当前任务：

- `1`：不清理
- `2`：先调用 `CancelQuest`
- `3`：先调用 `LeaveQuest`

## 限制

- 模式 0 会经过据点，有两次加载。
- 任务必须是在本次启动游戏后接取并出发的。
- 调查任务、聚魔之地、探索、联机和救援任务都没有专门处理。
- 结算倒计时期间不能重开。

## 代码

- `src/dllmain.cc`：DLL 入口，依次加载配置、查找函数、安装 hook
- `src/hooks.cc`：hook 的安装和 detour
- `src/mhw_game.cc`：和游戏的对接，读取状态、调用游戏函数
- `src/game_functions.cc`：游戏函数的类型、特征码和地址
- `src/singletons.cc`：后台查找游戏单例
- `src/game_image.cc`：游戏 exe 的代码段和数据段
- `src/config.cc`：ini 配置
- `src/input.cc`：检测热键是否按下
- `src/common.h`：共用的 Windows 头文件、日志和内存读取
- `src/restarter.h`：重开流程
- `src/memory_scan.h`：特征码扫描，按类型名查找单例
- `src/hotkey.h`：组合键解析
