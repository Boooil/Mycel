# Mycel 简体中文维护与验收记录

## 实现与工具

基线为 Mycel 0.11.0，提交 f711d848466a1b0fde6c2444370c992c749eb670。界面语言保存在 QSettings 的 ui/language，值为 zh_CN 或 ja_JP。翻译器在启动对话框前安装，应用退出时销毁。语言改变后要重启。日文直接使用源码中的日文和英文原文。

Windows 使用 VS 2022 和 Qt 6.8.3 MSVC x64 套件。除 Qt Widgets、Network 和 Multimedia 外，还需要 Qt Tools（LinguistTools、lupdate、lrelease）、qmake 和 Qt Translations。Ubuntu 打包依赖见 .github/workflows/release.yml。Qt 6.8.3 的 MSVC 工程已传递 -utf-8。更换套件后检查应用与测试的实际编译参数。

mycel_ui 是应用与离屏测试共用的对象库。CMake 从当前 Qt 套件查询语言包目录，缺少 qtbase_zh_CN.qm 或 qtbase_ja.qm 时停止配置。两个语言包和应用的 mycel_zh_CN.qm 都编入 /i18n 资源，不依赖系统运行时翻译目录。Qt 6.8.3 的 qttranslations SPDX 清单对两个文件均给出 BSD-3-Clause 或商业许可。打包时保留 translations/Qt-NOTICE.txt，替换 Qt 发行版时复核其许可。

## 文案清单和例外

[翻译目录](../translations/mycel_zh_CN.ts)记录原文、译文、上下文和 lupdate 相对位置。按以下入口核对交互。新文案采用固定上下文 Mycel，先翻译整句再填入参数。不要翻译路径、JSON 键或用译文判断操作。参数含文件名时优先一次传入多个字符串，避免把文件名中的 %1 等再次解析成参数。

| 流程 | 主要入口 | 验收重点 |
| --- | --- | --- |
| 启动与搜索 | tree_model.h、main.cpp、main_window_core/search | 首启选项、历史、菜单、快捷键帮助、正文匹配和空结果 |
| 文件与关联 | main_window_actions/dragdrop/links/filesystem/history/persistence | 删除对象与后果、关联方向、脚本输出、归档筛选项、重名与失败提示 |
| 看板与画布 | main_window_board、node_item.h | 区分隐藏卡片、删除布局方案和删除文件。新名称避开已有文件 |
| 编辑与预览 | main_window_preview、text_editor.h、preview_widgets.h | 未保存警告、文件冲突、加载失败、缩略图和播放按钮 |

统一用词为节点、根文件夹、子根目录、外部根目录、看板、卡片、布局方案、正文匹配、撤销和重做。文件之间用“关联”，网页 URL 用“链接”。语言自称保留简体中文和日本語。NewFile、NewFolder、命令、扩展名、格式徽标、调试日志和导出协议沿用上游。网页图片 alt 匹配值及 Markdown 注音规则是解析常量。应用自有渲染脚本没有单独的日文界面文案。第三方网页、用户内容与系统原生对话框不在应用翻译范围。

## 同步上游

先检查新增的界面调用、动态文本、脚本编码和路径转换。固定使用 Qt 6.8.3 更新目录，正常构建不更新 TS。下列命令在仓库根目录执行，按实际构建目录替换 build。

~~~sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --target update_translations
git diff -- translations/mycel_zh_CN.ts
python3 scripts/check_translations.py
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure --no-tests=error
~~~

复核新增和移除条目，完成译文后再次提取。只提交 TS。校验脚本检查缺译、参数及重复次数、换行、标签、助记键和部分未标记的界面字面量。仍须人工检查拼接文本、脚本和资源。设置 MYCEL_TEST_SCREENSHOTS 为已存在的目录可保存离屏测试截图。Windows 的 offscreen 插件需要通过 QT_QPA_FONTDIR 指向含中文 TTF 的测试字体目录。

## 2026-12-26 Windows 验证

- Windows x64，MSVC 19.37，CMake 3.24.2，Qt 6.8.3，Python 3.10。原版 Release 通过 6/6 项，汉化后通过 7/7 项。未启用 WebEngine、Qt PDF、libzip。
- 278 条有效译文通过校验，重复提取无变化。使用目录副本临时加入一个菜单项，提取新增 1 条并保留 278 条旧译文。
- 离屏实测首启中文、Qt 标准按钮、语言菜单、中文和日文往返、中文子根目录、文件关联、外部根目录记录、已有日文看板、重命名和删除后的撤销与重做。使用临时目录和独立设置，旧版格式样本由测试生成。没有操作用户项目。
- 真实子进程测试宽字符参数、版本输出、Python 中文路径与双流输出、分块 UTF-8、非法字节和退出码 7。其他用例覆盖文件移动、自然排序、全半角搜索、字素边界、URL 及归档路径元数据。
- 在中文目录部署后，仅在 PATH 保留 Windows 系统目录，使用部署的 DLL 和另加的 offscreen 插件运行共用界面测试，调用部署程序检查版本。离屏环境使用单独的中文 TTF 后确认启动框、菜单和中文卡片可读。测试字体和离屏插件不随测试版交付。

## 尚未满足正式发布条件

待验证 macOS、Linux、Qt 6.4.2、Windows 非中文代码页、三平台正式安装包与干净系统。还需使用原版实际生成和重开的样本完成双向兼容验收，测试可选预览模块、完整归档与拖放、只读目录、系统文件管理器启动、主题和高 DPI。离屏测试不代替上述验收。发布前留存上个稳定安装包。文案问题可切回日文，出现路径错写、丢失或损坏时停止发布，保存副本与日志并回退版本，不自动改写用户数据。
