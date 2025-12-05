# 📚 STM32 自适应冷却系统 - 文档索引

> 所有项目文档集中存放在此文件夹

---

## 📖 核心文档

### 快速入门
- **[QUICK_START.md](./QUICK_START.md)** - ⭐ **从这里开始** 5 分钟快速开始指南

### 项目信息
- **[PROJECT_STRUCTURE.md](./PROJECT_STRUCTURE.md)** - 项目目录结构说明
- **[PROJECT_COMPLETION.md](./PROJECT_COMPLETION.md)** - 项目完成状态报告
- **[IMPLEMENTATION_SUMMARY.md](./IMPLEMENTATION_SUMMARY.md)** - 实现总结

### 集成与部署
- **[INTEGRATION_GUIDE.md](./INTEGRATION_GUIDE.md)** - 完整集成指南
- **[FILE_STRUCTURE.md](./FILE_STRUCTURE.md)** - 文件结构详解

---

## 🔧 驱动程序文档

### 温度/湿度传感器 (AHT20)
- **[SENSOR_DRIVER_README.md](./SENSOR_DRIVER_README.md)** - AHT20 传感器驱动完整文档

### 风扇控制器
- **[FAN_DRIVER_README.md](./FAN_DRIVER_README.md)** - PWM 风扇驱动详细文档
- **[FAN_QUICK_REFERENCE.md](./FAN_QUICK_REFERENCE.md)** - 风扇 API 快速参考表

### SG90 舵机驱动 (窗户控制) ⭐ NEW
- **[SERVO_DRIVER_README.md](./SERVO_DRIVER_README.md)** - 舵机驱动完整文档
- **[SERVO_QUICK_REFERENCE.md](./SERVO_QUICK_REFERENCE.md)** - 舵机 API 快速参考表
- **[README_SERVO.md](./README_SERVO.md)** - 舵机快速总结

### PTC 加热片驱动 (温度控制) ⭐ NEW
- **[PTC_HEATER_README.md](./PTC_HEATER_README.md)** - PTC 驱动完整文档
- **[PTC_QUICK_REFERENCE.md](./PTC_QUICK_REFERENCE.md)** - PTC API 快速参考表

---

## 🧾 简历与评估文档

项目的简历与评估材料已统一放在 `docs/resume/`：

- **[RESUME_ONEPAGE.md](./resume/RESUME_ONEPAGE.md)** — 一页纸简历 (推荐用于简历投递)
- **[RESUME_QUICKSTART.md](./resume/RESUME_QUICKSTART.md)** — 快速概览与行动指南
- **[PROJECT_RESUME.md](./resume/PROJECT_RESUME.md)** — 完整项目简历 (中英双语)
- **[PROJECT_EVALUATION.md](./resume/PROJECT_EVALUATION.md)** — 专业评估报告
- **[RESUME_SUMMARY.md](./resume/RESUME_SUMMARY.md)** — 面试准备与展示指南


---

## 📚 按用途查看

### 📌 如果你想...

#### 快速了解项目
1. 阅读 [QUICK_START.md](./QUICK_START.md)
2. 查看 [PROJECT_STRUCTURE.md](./PROJECT_STRUCTURE.md)

#### 编译和部署
1. 阅读 [QUICK_START.md](./QUICK_START.md) 编译部分
2. 参考 [INTEGRATION_GUIDE.md](./INTEGRATION_GUIDE.md)

#### 理解代码架构
1. 阅读 [PROJECT_STRUCTURE.md](./PROJECT_STRUCTURE.md)
2. 阅读 [FILE_STRUCTURE.md](./FILE_STRUCTURE.md)
3. 查看各驱动程序 README

#### 使用 AHT20 温度/湿度传感器
- 阅读 [SENSOR_DRIVER_README.md](./SENSOR_DRIVER_README.md)

#### 使用风扇（自动/手动控制）
1. 快速参考: [FAN_QUICK_REFERENCE.md](./FAN_QUICK_REFERENCE.md)
2. 详细文档: [FAN_DRIVER_README.md](./FAN_DRIVER_README.md)

#### 使用舵机（自动窗户开关）
1. 快速参考: [SERVO_QUICK_REFERENCE.md](./SERVO_QUICK_REFERENCE.md)
2. 详细文档: [SERVO_DRIVER_README.md](./SERVO_DRIVER_README.md)
3. 快速总结: [README_SERVO.md](./README_SERVO.md)

#### 使用 PTC 加热片（温度控制）
1. 快速参考: [PTC_QUICK_REFERENCE.md](./PTC_QUICK_REFERENCE.md)
2. 详细文档: [PTC_HEATER_README.md](./PTC_HEATER_README.md)

#### 集成自己的驱动程序
- 阅读 [INTEGRATION_GUIDE.md](./INTEGRATION_GUIDE.md)

#### 故障排查
- 各驱动程序 README 都有故障排查部分

---

## 📊 文档统计

| 分类 | 文件数 | 说明 |
|------|--------|------|
| 入门文档 | 2 | QUICK_START, PROJECT_STRUCTURE |
| 项目文档 | 3 | PROJECT_COMPLETION, IMPLEMENTATION_SUMMARY, FILE_STRUCTURE |
| 集成文档 | 1 | INTEGRATION_GUIDE |
| 传感器文档 | 1 | SENSOR_DRIVER_README |
| 风扇文档 | 2 | FAN_DRIVER_README, FAN_QUICK_REFERENCE |
| 舵机文档 | 3 | SERVO_DRIVER_README, SERVO_QUICK_REFERENCE, README_SERVO |
| PTC 加热片文档 | 2 | PTC_HEATER_README, PTC_QUICK_REFERENCE ⭐ NEW |
| **合计** | **14** | **完整的项目文档** |

---

## 🎯 快速链接

```
docs/
├── README.md                      ← 你在这里
├── QUICK_START.md                 ⭐ 从这里开始
│
├─── 项目信息 ───────────────────
├── PROJECT_STRUCTURE.md
├── PROJECT_COMPLETION.md
├── IMPLEMENTATION_SUMMARY.md
├── FILE_STRUCTURE.md
├── INTEGRATION_GUIDE.md
│
├─── 传感器驱动 ─────────────────
├── SENSOR_DRIVER_README.md
│
├─── 风扇驱动 ──────────────────
├── FAN_DRIVER_README.md
├── FAN_QUICK_REFERENCE.md
│
├─── 舵机驱动 (NEW) ────────────
├── SERVO_DRIVER_README.md
├── SERVO_QUICK_REFERENCE.md
└── README_SERVO.md
│
└─── PTC 加热片驱动 (NEW) ─────
   ├── PTC_HEATER_README.md
   └── PTC_QUICK_REFERENCE.md
```

---

## ✅ 文档检查清单

- [x] 快速入门指南完整
- [x] 项目结构文档完整
- [x] 所有驱动程序都有详细文档
- [x] 所有驱动程序都有快速参考
- [x] 集成指南完整
- [x] 编译和部署说明完整
- [x] 故障排查指南完整
- [x] 代码示例充分

---

## 🚀 推荐阅读顺序

**第一次接触项目:**
1. 本文件 (5 分钟) - 了解文档结构
2. [QUICK_START.md](./QUICK_START.md) (5 分钟) - 快速开始
3. [PROJECT_STRUCTURE.md](./PROJECT_STRUCTURE.md) (5 分钟) - 理解项目

**开始开发:**
1. [INTEGRATION_GUIDE.md](./INTEGRATION_GUIDE.md) - 集成指南
2. 对应驱动程序的 README - 了解使用方法

**遇到问题:**
1. 查看相应驱动程序文档的故障排查部分
2. 查看 [IMPLEMENTATION_SUMMARY.md](./IMPLEMENTATION_SUMMARY.md) 了解实现细节

---

## 📞 相关文件位置

| 类型 | 位置 |
|------|------|
| 源代码 | `../Core/Src/` |
| 头文件 | `../Core/Inc/` |
| 驱动程序 | `../Drivers/` |
| CMake 配置 | `../CMakeLists.txt` |
| 构建输出 | `../build/Debug/` |
| **文档** | **本文件夹 (docs/)** |

---

## 📝 版本信息

- **项目**: STM32 自适应冷却系统
- **MCU**: STM32F407ZGTx
- **最后更新**: 2025-12-04
- **文档版本**: 1.0

---

## 🎉 开始使用

现在就开始吧！ 👇

**👉 [阅读 QUICK_START.md](./QUICK_START.md)**

