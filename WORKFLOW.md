# WTSerial 工作流文档

本文档描述 WTSerial 项目的标准开发流程和操作规范，供团队成员参考。

## 文档说明

本文档包含两类内容，读者可根据需要选择性阅读：

### 工程师阅读（本文档 WORKFLOW.md）

| 文档 | 说明 | 是否提交到 Git |
|------|------|----------------|
| WORKFLOW.md | 标准操作流程、开发规范 | ✅ 是 |
| README.md | 项目使用说明、API 文档 | ✅ 是 |
| CHANGELOG.md | 版本变更记录 | ✅ 是 |
| examples/ | 示例代码 | ✅ 是 |

### Claude AI 阅读（CLAUDE.md）

| 文档 | 说明 | 是否提交到 Git |
|------|------|----------------|
| CLAUDE.md | Claude AI 配置指令，告诉 AI 如何工作 | ✅ 是 |
| .gitignore | Git 忽略规则 | ✅ 是 |

> **注意**: CLAUDE.md 和 WORKFLOW.md 都提交到 Git，供团队成员和 AI 助手共用配置。
> 但在**打包发布**时，CLAUDE.md 和 WORKFLOW.md 会被排除，用户只需要源码和必要的配置文件。

## 项目概述

WTSerial 是一个 Arduino C++ 库，提供可靠的串口通信框架，支持多种硬件模块（WT2003H 音频模块、WT3000T TTS 语音合成模块）。

## 开发环境

- **语言**: C++ (Arduino framework)
- **IDE**: Arduino IDE / PlatformIO
- **目标平台**: Arduino-compatible microcontrollers

## 项目结构

```
WTSerial/
├── WTSerial.h/cpp       # 核心通信框架 (3种模式)
├── WT2003H.h/cpp        # WT2003H 音频模块驱动
├── WT3000T.h/cpp        # WT3000T TTS 语音合成模块驱动
├── keywords.txt         # Arduino IDE 语法高亮配置
├── README.md            # 项目文档
├── examples/            # 示例代码
├── CLAUDE.md            # Claude AI 配置（团队共用）
├── WORKFLOW.md          # 工作流文档（团队共用）
└── .gitignore           # Git 忽略规则（团队共用）
```

## 核心概念

### SerialInterface

硬件抽象接口，支持任意通信方式（HardwareSerial、SoftwareSerial 等）。

### 通信模式

| 模式 | 说明 |
|------|------|
| Fire-and-forget | 只发不收，无需等待响应 |
| Blocking-ack | 阻塞确认，等待应答后再继续 |
| Retry | 带重发，自动重试可配置次数 |

### 校验类型

- **求和校验 (Sum check)**: 简单校验和
- **CRC32**: 循环冗余校验

## 开发流程

### 步骤 1: 拉取最新代码

开始编码前，先拉取远程最新代码：

```bash
# 拉取远程最新代码
git fetch origin

# 查看当前分支状态
git status

# 拉取并合并远程主分支
git pull origin main
# 或
git pull origin master
```

### 步骤 2: 代码开发

按照 Arduino sketch 模式编写代码：
- `setup()`: 初始化 Serial、模块配置
- `loop()`: 主循环逻辑

### 步骤 3: 代码审核

运行代码审核（可使用 Claude AI 或手动）：

```
当说"代码审核"、"review"或"代码审查"时，审核维度包括：
- 代码逻辑正确性
- 潜在的 bug 或边界条件遗漏
- 内存安全和资源管理
- 代码风格一致性
- Arduino 平台特定问题（如 Serial 未初始化）
```

### 步骤 4: 问题修复

根据审核建议修复问题。

### 步骤 5: 本地化（可选）

如需国际化支持，运行本地化流程：

```
当说"优化到这里"、"本地化"或"localize"时：
1. 识别硬编码的中文字符串
2. 提取到语言文件（i18n）
3. 替换为国际化调用
```

### 步骤 6: 编译验证

在 Arduino IDE 中验证编译：
- 菜单: 工具 → 验证编译 (Ctrl+U)
- 或 PlatformIO: `pio run -e <env>`

### 步骤 7: 生成文档（可选）

运行文档生成流程：

```
当说"生成文档"、"更新文档"或"doc"时：
1. 分析代码变更（函数新增/修改/删除）
2. 更新 API 文档
3. 更新 CHANGELOG
4. 同步 README 示例代码（如需要）
```

### 步骤 8: 提交代码

运行 Git 提交流程（遵循 Conventional Commits 规范）：

```
当说"提交"或"commit"时：
1. git status - 显示变更文件
2. git diff --stat - 显示变更统计
3. 提示用户确认提交内容
4. 按 Conventional Commits 规范生成提交信息
5. git commit -m "<type>(<scope>): <subject>"
6. 显示提交结果
```

#### 提交类型（Conventional Commits）

| 类型 | 说明 |
|------|------|
| `feat` | 新功能 |
| `fix` | Bug 修复 |
| `docs` | 文档更新 |
| `style` | 代码格式（不影响功能） |
| `refactor` | 重构（不影响功能） |
| `perf` | 性能优化 |
| `test` | 测试相关 |
| `chore` | 构建/工具相关 |

### 步骤 9: 推送（可选）

```
git push origin <branch>
```

## 发布流程

### 步骤 1: 确认版本号

确定新版本号（遵循语义化版本 Semantic Versioning）：

- **主版本号 (X.0.0)**: 不兼容的 API 修改
- **次版本号 (1.X.0)**: 新功能（向下兼容）
- **修订号 (1.0.X)**: Bug 修复（向下兼容）

### 步骤 2: 打包

运行打包流程：

```
当说"打包"或"release"时：
1. 提示输入版本号（如 1.0.0）
2. 扫描变更文件（git diff --name-only）
3. 更新 CHANGELOG.md（如有变更）
4. 生成 zip 压缩包 WTSerial-v{version}.zip
5. 显示打包结果
```

#### 打包命令（固定使用 zip 格式）

```bash
# 示例：打包版本 1.0.0
zip -r WTSerial-v1.0.0.zip WTSerial.h WTSerial.cpp WT2003H.h WT2003H.cpp \
    WT3000T.h WT3000T.cpp keywords.txt README.md CHANGELOG.md examples/ .gitignore

# 排除不需要的文件
zip -r WTSerial-v1.0.0.zip ... -x "*.gitignore" "CLAUDE.md" "WORKFLOW.md" ".git/*" ".claude/*"
```

#### 打包规则

```
打包产物包含:
├── WTSerial.h/cpp
├── WT2003H.h/cpp
├── WT3000T.h/cpp
├── keywords.txt
├── README.md
├── examples/
└── .gitignore     ← 用户需要此文件配置忽略规则

打包产物排除:
├── .git/          ← 由 .gitignore 自动处理
├── CLAUDE.md      ← 用户不需要（AI 配置）
└── WORKFLOW.md    ← 用户不需要（操作文档）
```

> **为什么保留 .gitignore？** 用户下载库后可能创建子模块或需要配置 Git 忽略规则，保留此文件方便用户。

### 步骤 3: 发布

将打包产物上传到发布平台。

## 完整工作流

```
1. 拉取 → 2. 代码开发 → 3. 代码审核 → 4. 问题修复 → 5. 本地化（可选）
                                              ↓
6. 编译验证 → 7. 生成文档（可选）→ 8. 提交代码
                                              ↓
                                    9. 推送（可选）
                                              ↓
                                    10. 发布 → 打包
```

> **重要提示**:
> 1. 每次开发前**必须**先拉取远程代码，保持本地代码最新。
> 2. 文档生成应在代码提交**之前**完成，确保提交包含最新的文档更新。

## 开发注意事项

- 这是一个头文件风格的库（实现在 .cpp 文件中）
- 所有代码设计为同步/非阻塞
- 示例遵循 Arduino sketch 模式 (`setup()` + `loop()`)
- `.gitignore` 和 `CLAUDE.md` 正常提交，用于团队共享配置
