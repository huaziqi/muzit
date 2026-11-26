# Muzit UI 组件库

基于 Qt 6 Widgets，C++17；命名空间 `muzit::ui`。仅依赖 Qt Widgets，
可通过 `src/ui/components/components.pri` 引入其他 qmake 项目，并将 `src` 加入 INCLUDEPATH。
组件库不访问网络、配置文件或下载服务。

## 主题入口

在 QApplication 创建之后、窗口创建之前调用：

```cpp
#include "ui/theme/theme.h"
using namespace muzit::ui;
ThemeManager::instance().apply(Theme::light());
```

运行时换色（已有窗口与后续创建的控件都生效）：

```cpp
auto theme = ThemeManager::instance().theme();
theme.setAccent(QColor("#5865c7"));
ThemeManager::instance().apply(theme);
// 或 apply(Theme::dark());
```

`setAccent()` 同步派生悬停、按下和焦点颜色，并根据相对亮度选择黑/白文字。
深浅主题是完整配色，切换预设会重置强调色；需要保留时自行再次 setAccent。
复杂品牌配色可以直接修改 Theme 的语义字段；自定义颜色需为有效、不透明颜色，
各状态的对比度仍应人工检查。主题切换暂不写入 Config。

ThemeManager 在 GUI 线程使用，管理整个 QApplication 的 palette、font 和 QSS。
自绘控件从 `theme()` 取色，连接 `themeChanged` 后 `update()`；不要缓存旧颜色。
几何规范放在 `Metrics`，页面布局由页面负责；目前不支持运行时切换整套密度/圆角。

## 组件

| 类型 | 用途 / 定制 |
| --- | --- |
| Button | Secondary / Primary / Ghost / Danger / Navigation；Small / Medium / Large；继承 QPushButton |
| IconButton | 12 种内置矢量符号，自动跟随主题、禁用和选中颜色；必须传入可访问名称 |
| Text | Body / Secondary / Heading / Title / Danger；默认纯文本，避免把用户输入当 HTML |
| WrappedLabel | 纯文本自动换行，连续网址/标识符也能断行，适合自适应卡片的标题和简介 |
| CollapsiblePanel | 内容裁剪式展开/收起；支持中途反向操作，动画期间不压缩内部文字与按钮 |
| TextField | 带清除按钮的 QLineEdit；setError 设置错误边框、提示及可访问描述 |
| FormField | 标签、任意字段 QWidget、帮助/错误信息；字段由布局接管所有权 |
| Card | 带统一内边距的面板；通过 contentLayout() 添加内容 |
| SegmentedControl | 互斥选项；唯一非负 ID；currentChanged 也响应程序设置，首次添加会选中第一项 |
| EmptyState | 标题、说明、可选操作按钮；actionRequested 交由业务处理 |

原生 QComboBox、QSpinBox、文本编辑器、菜单、页签、列表、进度条、水平滑块、
滚动条统一使用主题样式；复选框、单选框等保留 Qt 原生交互和调色板。
不为只有样式差异的控件增加空壳子类。

```cpp
#include "ui/components/controls.h"
auto *submit = new Button(tr("开始下载"), this);
submit->setVariant(ButtonVariant::Primary);
submit->setControlSize(ControlSize::Medium);
connect(submit, &QPushButton::clicked, this, &YourWidget::startDownload);
```

`setBusy(true)` 禁用按钮并显示“处理中…”，阻止鼠标、键盘和 click() 重复触发；
`setBusy(false)` 恢复进入前的显式 enabled 状态，不改变原文字。业务代码需要更新
enabled 时应在结束 busy **之后**调用 setEnabled。Busy 无旋转动画。
普通按钮可使用 Qt 的 setIcon；自定义外部图标需自行提供主题适配。

## 扩展规则

- 页面使用 variant/role 表达含义，避免局部 setStyleSheet 覆盖全局主题。
- 旧控件可调用 `setRole(widget, "secondary")` 或 `setUiProperty()`，内部负责重新 polish。
- 动态属性改变后需要刷新样式，见 [Qt 官方说明](https://doc.qt.io/qt-6/stylesheet-syntax.html)。
- 不把 BV 号、MusicItem、下载管理器等业务对象传入通用组件。
- 添加有状态组件时，保留焦点、键盘、禁用、父对象生命周期行为，并补相应测试。
- 不给文字按钮写死宽度；小号是最小尺寸，字体和系统缩放可以撑大控件。
- 新样式同步加入预览页，检查浅色/深色、焦点、禁用和较长文本。

## 预览与验证

用 Qt Creator 打开 `examples/ui-gallery/ui-gallery.pro`，选择桌面 Qt 6 Kit 后运行。
预览支持深浅主题、自定义强调色、按钮状态、表单错误、进度联动。
它无需 FFmpeg 或网络。命令行参数：`--dark`、`--smoke`、`--capture <png路径>`。

用 Qt Creator 打开 `tests/ui-components/ui-components.pro` 运行 QtTest。
覆盖运行时换色、无效强调色、加载状态、父级禁用恢复、键盘操作、分段选项 ID/信号、
表单校验恢复与所有权。完整应用继续使用根目录 `muzit.pro`。

现有主导航、标题栏、下载页已接入；窗口背景使用主题色。
本轮不重构探索页的响应式布局，也不实现播放器业务、主题设置页或主题持久化。
操作系统原生文件/颜色对话框由系统控制外观。

## 视频卡片宽度

探索卡片介绍区最大 360px；封面按卡片宽度缩放，最大 180px。榜单根据滚动视口实际宽度按每列约 360px 分配 1–3 列。视频结果简介最大 640px，卡片窄于 600px 时操作按钮移到下方。长文本通过 WrappedLabel 换行，过长内容允许纵向滚动。

WrappedLabel 最多缓存 4 种宽度的文本排版；文字、字体、对齐或边距变化时自动失效。
CollapsiblePanel 接管传入内容控件的父对象，外层裁剪高度使用最长 160ms 的 OutCubic 动画；
反向点击从当前高度继续。动画期间改变面板宽度时直接完成到目标状态，避免沿旧宽度继续动画。
视频列表保留垂直滚动条宽度，避免展开导致所有标题重新换行。
