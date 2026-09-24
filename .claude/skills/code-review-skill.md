# WTSerial 代码审核助手 / Code Review Assistant

在本地化之前，对代码进行质量审核并提供优化建议。

Perform code quality review and provide optimization suggestions before localization.

## 使用方式 / How to Use

```
/code-review
```

## 审核维度 / Review Dimensions

### 1. 代码风格 / Code Style

- 命名规范（变量、函数、类）
- 缩进和格式
- 注释质量和完整性

### 2. 潜在问题 / Potential Issues

- 空指针/数组越界风险
- 资源泄漏（内存、文件句柄）
- 逻辑错误

### 3. 性能优化 / Performance Optimization

- 不必要的内存分配
- 循环优化
- 算法复杂度

### 4. 安全性 / Security

- 输入验证
- 缓冲区溢出
- 整数溢出

### 5. 可维护性 / Maintainability

- 函数过长或职责过多
- 代码重复
- 耦合度过高

## 输出格式 / Output Format

审核报告包含以下部分：

```
## 代码审核报告 / Code Review Report

### 严重问题 / Critical Issues 🔴

| 文件 | 行号 | 问题 | 建议 |
|------|------|------|------|
| xxx.h | 45 | 问题描述 | 修复建议 |

### 改进建议 / Improvements 🟡

| 文件 | 问题 | 建议 |
|------|------|------|
| xxx.cpp | 问题描述 | 修复建议 |

### 亮点 / Highlights 🟢

- xxx

### 统计 / Statistics
- 文件数: X
- 问题数: X (高: X, 中: X, 低: X)
```

## 触发方式 / Trigger

当你说以下关键词时，我会执行代码审核：

When you say these keywords, I will perform code review:

- "代码审核" / "code review"
- "代码审查" / "review"

## 工作流程 / Workflow

```
用户: "代码审核" 或 "review"
我: 执行代码审核
我: 输出审核报告
用户: 确认无需修改 / "优化到这里"
我: 执行本地化 (localize-skill)
```

## 注意事项 / Notes

- 只提供建议，不自动修改代码
- 严重问题会标记为 🔴
- 改进建议会标记为 🟡
- 亮点会标记为 🟢
