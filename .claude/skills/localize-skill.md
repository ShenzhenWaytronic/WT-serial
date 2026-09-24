# WTSerial 本地化助手 / Localization Assistant

将项目文档翻译为英文，并将代码注释改为中英对照格式。

Translate project documentation to English and convert code comments to Chinese-English bilingual format.

## 使用方式 / How to Use

```
/localize-skill
```

## 功能 / Features

### 1. 文档翻译 / Document Translation

- 扫描项目中的 `.md` 文件
- 生成对应的英文版本 (`*.en.md`)
- 保留原文，中英并存

### 2. 注释中文化 / Comment Bilingualization

将代码注释转换为中英对照格式：

**格式 / Format**:
```cpp
/* 中文描述 / English description */
```

**示例 / Example**:

Before:
```cpp
// Initialize the serial interface
void begin(unsigned long baudrate);
```

After:
```cpp
/* 初始化串口接口 / Initialize the serial interface */
void begin(unsigned long baudrate);
```

## 触发方式 / Trigger

当你说以下关键词时，我会自动执行本地化：

When you say these keywords, I will automatically perform localization:

- "优化到这里" / "optimize here"
- "本地化" / "localize"
- "国际化" / "internationalize"

## 工作流程 / Workflow

1. **扫描文件 / Scan Files**
   - 代码文件: `.h`, `.cpp`
   - 文档文件: `.md`

2. **处理代码 / Process Code**
   - 识别现有注释
   - 转换为中英对照格式
   - 保持代码可读性

3. **处理文档 / Process Documentation**
   - 提取关键信息
   - 翻译为英文
   - 生成双语版本

## 注意事项 / Notes

- 只处理ASCII注释，保留原有中文注释
- 保持注释与代码同步更新
- 翻译时保留技术术语的准确性
