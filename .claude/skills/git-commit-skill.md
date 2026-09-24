# Git 提交助手 / Git Commit Assistant

自动化的 git 提交工作流，帮助生成规范的提交信息并执行提交。

Automated git commit workflow to generate standardized commit messages and execute commits.

## 使用方式 / How to Use

```
/git-commit
```

或直接说 "提交" / "commit"

## 工作流程 / Workflow

```
1. 检查 git 状态，显示待提交文件
2. 分析修改内容，生成提交信息草稿
3. 提示用户确认或修改
4. 执行 git add + git commit
5. 返回提交结果
```

## 触发方式 / Trigger

当你说以下关键词时，我会执行 git 提交：

When you say these keywords, I will perform git commit:

- "提交" / "commit"
- "代码审核后提交" / "commit after review"

## 输出示例 / Output Example

```
## 待提交文件 / Files to Commit
M  WTSerial.cpp
M  WTSerial.h

## 提交信息草稿 / Commit Message Draft

feat: 添加串口通信优化

- 优化发送逻辑
- 修复缓冲区溢出问题

## 操作 / Actions

请确认提交信息，或输入修改后的内容。

确认后我将执行：
git add WTSerial.cpp WTSerial.h
git commit -m "feat: 添加串口通信优化

- 优化发送逻辑
- 修复缓冲区溢出问题"
```

## 注意事项 / Notes

- 不会强制提交，会先征求你的确认
- 使用 Conventional Commits 规范生成提交信息
- 自动添加 co-authored-by
