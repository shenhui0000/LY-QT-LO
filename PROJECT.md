# LY-QT-LO 灵医本地版

## 项目定位

LY-Tauri（Tauri + Vue）的 Qt5 C++ 重构版本。**本地版**，功能逻辑本地写死，不走云端配置下发。

- **不是** LY-QT（LY-QT 是另一套带授权码、云端配置下发的商业版产品）
- 参考了 LY-QT 的架构设计决策（触发策略、通知方案等），但代码独立

### 为何从 Tauri 重构

Tauri + Vue 在 Windows 7 上 WebView2 渲染模糊、抗锯齿失效，硬性技术限制无法修复。

---

## 技术栈

| 项目 | 选型 |
|------|------|
| UI 框架 | Qt 5.15.2（最后支持 Win7 的 LTS 版本） |
| 语言 | C++17 |
| 构建 | CMake 3.16+ |
| 数据库 | SQLite（Qt5 内置 QSqlDatabase） |
| AI 接口 | OpenAI 兼容接口（Base URL + API Key + 模型名，用户自填） |
| 平台目标 | Windows 7 SP1 x64 及以上，macOS 开发调试 |

不使用 Qt WebEngine（Win7 支持差）。

---

## 核心功能

### 已规划

1. **悬浮球** — 屏幕常驻，可拖拽，点击展开主面板，有新结果时显示红点角标
2. **智能分析（临床洞察）** — 自动检测输入空闲 → 截屏 → 模板匹配 → 发送 AI 分析 → 结果卡片展示
3. **AI 对话** — 流式对话，类 ChatGPT 界面，历史保留在会话内
4. **本地模板系统** — 从 `templates/*.json` 加载，支持进程名/窗口类/标题正则匹配
5. **识别历史** — 本地 SQLite 存储，支持按患者 ID 查询
6. **气泡通知** — 右下角淡入淡出，2.5 秒自动消失，纯 Qt 自绘（Win7 兼容）

### 待实现

- [ ] 病历转录（录音 → ASR → 结构化病历 → 回填目标窗口）
- [ ] 万能报告识别（摄像头拍照 → AI VL 识别）
- [ ] 患者回顾（按身份证号/病历号聚合历史）
- [ ] 区域截屏框选标定工具
- [ ] UIAutomation 回填（`SetValue` + `SendInput` 降级）
- [ ] Win7 安装包（NSIS + VC++ Runtime 集成）
- [ ] CI/CD（GitHub Actions windows-2019）

---

## 项目结构

```
LY-QT-LO/
├── CMakeLists.txt
├── PROJECT.md              ← 本文件
├── templates/              ← 本地模板 JSON（用户可自定义）
│   └── his_example.json
├── resources/
│   ├── icons/
│   └── resources.qrc
└── src/
    ├── main.cpp
    ├── app/
    │   ├── Application.h/cpp       # 单例，持有所有服务，信号连接中枢
    │   └── SettingsManager.h/cpp   # INI 配置（AI参数/截屏模式/悬浮球位置）
    ├── core/
    │   ├── AiClient.h/cpp          # OpenAI 兼容 HTTP 客户端（分析 + 流式对话）
    │   ├── IdleWatcher.h/cpp       # 全局键鼠 Hook，输入空闲检测
    │   ├── ScreenCapture.h/cpp     # 截屏（活动窗口/全屏/区域）+ pHash 防抖
    │   ├── WindowWatcher.h/cpp     # 前台窗口轮询，窗口切换信号
    │   └── Pipeline.h/cpp          # 串联：空闲→截屏→模板匹配→AI分析
    ├── storage/
    │   ├── LocalDb.h/cpp           # SQLite 识别历史存取
    │   └── TemplateStore.h/cpp     # 加载 templates/*.json，正则标题匹配
    └── ui/
        ├── FloatBall.h/cpp         # 悬浮球（拖拽/点击/角标/忙碌动画）
        ├── MainPanel.h/cpp         # 主面板（460×700，智能分析 + AI对话 Tab）
        ├── BubbleNotify.h/cpp      # 右下角气泡通知
        ├── DiagnosisView.h/cpp     # 识别结果卡片列表
        ├── ChatView.h/cpp          # 流式对话视图
        └── SettingsDialog.h/cpp    # 设置界面（AI配置 + 截屏参数）
```

---

## 关键设计决策

### 触发策略（输入空闲检测）

LY-Tauri 的问题：窗口切换 + 2s轮询 + 2s确认稳定 = 最差延迟 6s。

本版策略：
```
全局 Hook 记录键盘/点击时间戳（鼠标移动不计入）
QTimer 每 500ms 检查：距上次活动 ≥ 2500ms → 截屏
截屏 pHash 与上次比对 → 相同跳过，不同 → 发送 AI 分析
识别中有新输入 → 取消当前请求，重置计时
```
典型触发延迟约 3s。

### AI 接入

用户在设置界面填写：
- **API Base URL**（支持 OpenAI 官方、Ollama 本地、任意兼容接口）
- **API Key**
- **模型名称**（如 `gpt-4o`、`qwen2.5-vl`、`llama3`）

配置存本地 INI 文件（`%APPDATA%/LingYi/LingYiLO.ini`），明文存储，无加密（本地工具定位）。

### 通知方案

不使用 Windows 系统通知（Win7 上无法自定义样式）。  
改用 `BubbleNotify`：QWidget 自绘，`QPropertyAnimation` 淡入淡出，2.5s 自动消失。

### 模板系统

模板为本地 JSON 文件（`templates/*.json`），格式与 LY-Tauri 的 `Template` 结构兼容。  
通过进程名、窗口类名、标题正则三者匹配目标窗口。  
AI 的系统提示词、输出 schema、消息配置均在模板中定义，无云端下发。

---

## 与 LY-Tauri 的主要差异

| 维度 | LY-Tauri | LY-QT-LO |
|------|----------|-----------|
| 渲染引擎 | WebView2（Win7 模糊） | Qt Widgets（原生清晰） |
| 触发延迟 | 最差 ~6s | 典型 ~3s |
| AI 配置 | 加密存数据库，运维复杂 | INI 文件，用户直接填写 |
| 本地 OCR | PaddleOCR dll ~150MB | 无，截屏直接发 AI（VL 模式） |
| 气泡高度 | JS 字符数估算（不准） | Qt layout 自动计算 |
| 窗口通信 | Tauri IPC emit/listen | Qt 信号槽（同进程） |
| 配置下发 | 云端授权码 | 本地 JSON 模板，无云端依赖 |
| 单文件规模 | FloatPanel.vue 5000+ 行 | 拆为独立类，最大约 300 行 |

---

## 开发环境

```bash
# macOS 开发
brew install qt@5
export Qt5_DIR=$(brew --prefix qt@5)/lib/cmake/Qt5
cmake -B build -DQt5_DIR=$Qt5_DIR && cmake --build build

# Windows 构建（Qt 5.15.2 MSVC 2019）
# 通过 aqtinstall 或 GitHub Actions jurplel/install-qt-action@v3
```

编码：全部 UTF-8（无 BOM），Windows 编译加 `/utf-8` 开关。

---

## 进度记录

| 日期 | 内容 |
|------|------|
| 2026-06-05 | 项目初始化，完成全量骨架代码（所有 .h/.cpp 文件） |
| 2026-06-07 | 一比一重构补全：LocalDb（模板CRUD+助手会话）、SettingsManager（多助手/功能模块/识别配置全量字段）、SettingsDialog（双栏完整复刻 SettingsWide）、HistoryWindow（历史双栏）、TemplateListWindow（模板管理）、TemplateEditorWindow（模板编辑）、DevLoginDialog（开发者验证）、MainPanel（集成历史/模板/开发者工具入口） |
| 2026-06-07 (轮2) | FloatBall 扩展为 mini 气泡态（inline 气泡卡片，含 level 色条/标题/副标题/关闭）、WindowPickerWindow（窗口枚举+信息展示+选择创建模板）、Application 接入 Pipeline→气泡驱动逻辑、MainPanel 接入 WindowPickerWindow 完整流程 |
| — | 待：首次编译验证，平台层 Win 截屏/Hook 实现 |
| — | 待：填充 templates/ 实际业务模板 |
| — | 待：Win7 打包测试 |
