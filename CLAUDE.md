# CLAUDE.md

This file provides guidance for working with this codebase. Edit this file to add project-specific context that helps Claude understand and assist you better.

## 项目概览 / Project Overview

WTSerial 是一个 Arduino C++ 库，提供可靠的串口通信框架，支持多种硬件模块。

WTSerial is an Arduino C++ library providing reliable serial communication framework with support for hardware modules.

## 技术栈 / Tech Stack

- **语言 / Language**: C++ (Arduino framework)
- **目标平台 / Target Platform**: Arduino-compatible microcontrollers

## 项目结构 / Project Structure

```
WTSerial/
├── WTSerial.h/cpp       # 核心通信框架 (3种模式)
├── WT2003H.h/cpp        # WT2003H 音频模块驱动
├── WT3000T.h/cpp        # WT3000T TTS 语音合成模块驱动
├── keywords.txt         # Arduino IDE 语法高亮配置
├── README.md            # 项目文档
├── examples/            # 示例代码
├── CLAUDE.md            # Claude AI 配置
├── WORKFLOW.md          # 工作流文档（团队共用）
└── .gitignore           # Git 忽略规则（团队共用）
```

## 核心概念 / Key Concepts

- **SerialInterface**: 硬件抽象接口，支持任意通信方式
- **通信模式 / Communication Modes**:
  - Fire-and-forget: 只发不收，无需等待响应
  - Blocking-ack: 阻塞确认，等待应答后再继续
  - Retry: 带重发，自动重试可配置次数
- **校验类型 / Checksum Types**: 求和校验 (Sum check), CRC32

## 开发注意事项 / Development Notes

- 这是一个头文件风格的库（实现在 .cpp 文件中）
- 所有代码设计为同步/非阻塞
- 示例遵循 Arduino sketch 模式 (`setup()` + `loop()`)

## 代码审核工作流 / Code Review Workflow

当你说"代码审核"、"review"或"代码审查"时，我会：

1. 分析代码逻辑正确性
2. 检查潜在的 bug 或边界条件遗漏
3. 评估内存安全和资源管理
4. 检查代码风格一致性
5. 识别 Arduino 平台特定问题（如 Serial 未初始化）

When you say "code review", I will:
1. Analyze code logic correctness
2. Check for potential bugs or missing edge cases
3. Evaluate memory safety and resource management
4. Verify code style consistency
5. Identify Arduino-specific issues (e.g., uninitialized Serial)

## 本地化工作流 / Localization Workflow

当你说"优化到这里"、"本地化"或"localize"时，我会：
1. 识别硬编码的中文字符串
2. 提取到语言文件（i18n）
3. 替换为国际化调用

When you say "optimize here", "localize", or "internationalize", I will:
1. Identify hardcoded Chinese strings
2. Extract them to language files (i18n)
3. Replace with internationalization calls

## 文档生成工作流 / Documentation Workflow

当你说"生成文档"、"更新文档"或"doc"时，我会：

1. 分析代码变更（函数新增/修改/删除）
2. 更新 API 文档
3. 更新 CHANGELOG.md（如有变更）
4. 同步 README.md 示例代码（如需要）

When you say "generate docs", "update docs", or "doc", I will:
1. Analyze code changes (functions added/modified/removed)
2. Update API documentation
3. Update CHANGELOG.md (if changes exist)
4. Sync README.md examples (if needed)

## 打包发布工作流 / Release Workflow

当你说"打包"或"release"时，我会：

1. 提示输入版本号（如 1.0.0）
2. 扫描变更文件（`git diff --name-only`）
3. 更新 CHANGELOG.md（如有变更）
4. 生成 zip 压缩包 `WTSerial-v{version}.zip`
   - 使用 `zip` 命令固定格式
   - 排除 `.git/` 目录
   - 排除 `CLAUDE.md`、`WORKFLOW.md`（用户不需要）
   - 保留 `.gitignore`（用户需要此文件）
5. 显示打包结果

When you say "package" or "release", I will:
1. Prompt for version number (e.g., 1.0.0)
2. Scan changed files (`git diff --name-only`)
3. Update CHANGELOG.md (if changes exist)
4. Generate `WTSerial-v{version}.zip` using zip command
   - Fixed zip format
   - Exclude `.git/` directory
   - Exclude `CLAUDE.md`, `WORKFLOW.md` (users don't need these)
   - Keep `.gitignore` (users need this)
5. Show package result

## Git 提交工作流 / Git Commit Workflow

当你说"提交"或"commit"时，我会：

1. 执行 `git status`，显示变更文件
2. 执行 `git diff --stat`，显示变更统计
3. 提示用户确认提交内容
4. 按 Conventional Commits 规范生成提交信息
5. 执行 `git commit -m "<type>(<scope>): <subject>"`
6. 显示提交结果

提交类型规范 / Commit Types:
- `feat`: 新功能
- `fix`: Bug 修复
- `docs`: 文档更新
- `style`: 代码格式（不影响功能）
- `refactor`: 重构（不影响功能）
- `perf`: 性能优化
- `test`: 测试相关
- `chore`: 构建/工具相关

When you say "commit", I will:
1. Run `git status` to show changed files
2. Run `git diff --stat` to show change statistics
3. Prompt for confirmation of commit content
4. Generate commit message per Conventional Commits
6. Execute `git commit -m "<type>(<scope>): <subject>"`
7. Show commit result

Commit types:
- `feat`: New feature
- `fix`: Bug fix
- `docs`: Documentation update
- `style`: Code formatting (no functional change)
- `refactor`: Refactoring (no functional change)
- `perf`: Performance improvement
- `test`: Test related
- `chore`: Build/tool related

## 完整工作流 / Complete Workflow

```
1. "拉取" → git fetch && git pull
2. "代码审核" → code-review-skill
3. 根据审核建议修复问题（如有）
4. "优化到这里" → localize-skill（可选）
5. 编译验证（Arduino: Ctrl+U）
6. "生成文档" → doc-generation-skill（可选）
7. "提交" → git-commit-skill
8. 推送（可选）: git push
9. "打包" → release-skill（发布前）
```

> **重要提示**:
> - 每次开发前**必须**先拉取远程代码
> - 文档生成应在代码提交**之前**完成

> **Important**:
> - Must pull remote code before development
> - Documentation should be generated **before** committing code
