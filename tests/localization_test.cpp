#include "main_window.h"
#include "language.h"
#include "process_text.h"

#include <QTemporaryDir>
#include <QElapsedTimer>

#define CHECK(condition) do { if (!(condition)) { qCritical("line %d: %s", __LINE__, #condition); return 1; } } while (0)

static QByteArray readFile(const QString& path)
{
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
}

static QAction* actionNamed(QWidget& window, const QString& text)
{
    for (auto* action : window.findChildren<QAction*>())
        if (action->text() == text) return action;
    return nullptr;
}

int main(int argc, char** argv)
{
    const auto args = startupArguments(argc, argv);
    if (args.contains("--emit")) {
        QFile output, error;
        CHECK(output.open(stdout, QIODevice::WriteOnly) && error.open(stderr, QIODevice::WriteOnly));
        output.write("\xf0\xa0");
        output.flush();
        QThread::msleep(100);
        error.write("\xff");
        output.write("\xae\xb7");
        return 7;
    }
    if (args.contains("--no-metadata")) {
        const auto parsed = startupOptions(args);
        CHECK(parsed.valid && !parsed.mycelStorageEnabled);
        CHECK(readFile(QDir(parsed.rootPath).filePath(QStringLiteral("会议纪要.md"))) == "sample");
        return 0;
    }
    QCoreApplication::setAttribute(Qt::AA_ShareOpenGLContexts);
    QApplication app(argc, argv);
    QTemporaryDir sandbox;
    CHECK(sandbox.isValid());
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, sandbox.path());
    app.setOrganizationName("MycelTests");
    app.setApplicationName("Localization");
    CHECK(uiLanguage() == "zh_CN");
    QSettings().setValue("ui/language", "invalid");
    CHECK(uiLanguage() == "zh_CN");
    QSettings().clear();
    CHECK(!QSettings().contains("ui/language"));

    QProcess child;
    child.start(args.at(1), {"--version"});
    CHECK(child.waitForFinished() && child.exitCode() == 0);
    CHECK(child.readAllStandardOutput().trimmed() == "Mycel " MYCEL_VERSION);
    QDir root(sandbox.filePath(QStringLiteral("资料 库/研发（上海）/项目甲𠮷　")));
    CHECK(root.mkpath("."));
    root = QDir(root.canonicalPath());
    QFile note(root.filePath(QStringLiteral("会议纪要.md")));
    CHECK(note.open(QIODevice::WriteOnly) && note.write("sample") == 6);
    note.close();
    child.start(app.applicationFilePath(), {"--no-metadata", "--", root.path()});
    CHECK(child.waitForFinished() && child.exitCode() == 0);
    CHECK(!root.exists(".mycel"));
    CHECK(startupOptions({"mycel", note.fileName()}).rootPath == root.canonicalPath());
    CHECK(!startupOptions({"mycel", root.filePath(QStringLiteral("不存在"))}).valid);
    CHECK(!startupOptions({"mycel", ""}).valid);
    CHECK(startupOptions({"mycel", "-v"}).showVersion);
    for (int n : {23, 24, 25}) {
        const auto label = shortLabel(QString(n, QChar(0x6587)) + QStringLiteral("𠮷.txt"));
        CHECK(label.isValidUtf16() && label.endsWith(QStringLiteral("…")));
    }
    CHECK(shortLabel(QString(24, QChar(0x6587)) + QStringLiteral("e\u0301.txt")) ==
          QString(24, QChar(0x6587)) + QStringLiteral("…"));
    for (auto name : {QStringLiteral("资料%20甲.txt"), QStringLiteral("资料 甲.txt"),
                      QStringLiteral("预算 #50% & 进度.txt")}) {
        const auto path = root.filePath(name);
        auto metadata = archiveCommentObject(archiveComment("file", {{"path", name}}), "file");
        CHECK(metadata && metadata->value("path").toString() == name);
        CHECK(QUrl::fromEncoded(QUrl::fromLocalFile(path).toEncoded()).toLocalFile() == path);
    }
    const auto linked = root.filePath(QStringLiteral("关联目标.txt"));
    CHECK(QFile::copy(note.fileName(), linked));
    CHECK(root.mkpath(QStringLiteral("子根/.mycel")));
    CHECK(root.mkpath(QStringLiteral("../外部目录/.mycel")));
    const auto screenshots = qEnvironmentVariable("MYCEL_TEST_SCREENSHOTS");
    for (bool jp : {false, true, false}) {
        CHECK(uiLanguage() == (jp ? "ja_JP" : "zh_CN"));
        UiTranslations translators(uiLanguage());
        CHECK(QCoreApplication::translate("Mycel", "検索") == (jp ? QStringLiteral("検索") : QStringLiteral("搜索")));
        CHECK(QCoreApplication::translate("Mycel", "パターン1") ==
              (jp ? QStringLiteral("パターン1") : QStringLiteral("布局方案 1")));
        QMessageBox standard(QMessageBox::Question, "Mycel", "?", QMessageBox::Cancel);
        CHECK(standard.button(QMessageBox::Cancel)->text().contains(jp ? QStringLiteral("キャンセル") : QStringLiteral("取消")));
        ProcessText stream;
        auto bytes = QStringLiteral("字形𠮷.txt").toUtf8();
        const auto first = stream.read(bytes.left(8), false);
        CHECK(first + stream.read(bytes.mid(8), true) == QString::fromUtf8(bytes));
        ProcessText broken;
        CHECK(broken.read(QByteArray::fromHex("e4b8"), true).contains("UTF-8"));
        ProcessText invalid;
        CHECK(invalid.read(QByteArray::fromHex("ff"), false).contains("UTF-8"));

        StartupOptions options = startupOptions({"mycel", root.path()});
        if (!root.exists(".mycel")) {
            bool chinese = false;
            QTimer::singleShot(0, [&] {
                auto* box = qobject_cast<QMessageBox*>(app.activeModalWidget());
                if (!box) return;
                if (!screenshots.isEmpty()) box->grab().save(QDir(screenshots).filePath("startup.png"));
                chinese = box->text().contains(QStringLiteral("根文件夹")) &&
                          box->defaultButton()->text() == QStringLiteral("创建 .mycel");
                box->defaultButton()->click();
            });
            CHECK(resolveStartupStorageMode(options) && chinese);
            CHECK(root.mkpath(".mycel/boards"));
            QFile links(root.filePath(".mycel/links.json"));
            CHECK(links.open(QIODevice::WriteOnly));
            links.write(u8R"({"version":1,"links":[{"from":"会议纪要.md","to":"关联目标.txt"}]})");
            QFile external(root.filePath(".mycel/external-roots.json"));
            CHECK(external.open(QIODevice::WriteOnly));
            external.write(u8R"({"version":1,"links":[{"dir":"","target":"../外部目录"}]})");
            QFile layout(root.filePath(QStringLiteral(".mycel/boards/パターン1.json")));
            CHECK(layout.open(QIODevice::WriteOnly));
            layout.write(u8R"({"version":1,"cards":{"会议纪要.md":{"x":22,"y":33,"visible":true}}})");
            QFile state(root.filePath(".mycel/view.json"));
            CHECK(state.open(QIODevice::WriteOnly));
            state.write(u8R"({"board":{"active":true,"pattern":"パターン1"}})");
        }
        CHECK(recentRootPaths().contains(options.rootPath));
        MainWindow window(options.rootPath, true);
        // Opening a folder must not initialize the multimedia backend.
        CHECK(!window.findChild<QMediaPlayer*>());
        CHECK(!window.findChild<QVideoWidget*>());
        window.show();
        QElapsedTimer timer;
        timer.start();
        while (!window.boardModeActive() && timer.elapsed() < 5000)
            app.processEvents(QEventLoop::AllEvents, 50);
        CHECK(window.boardModeActive());
        if (!screenshots.isEmpty())
            CHECK(window.grab().save(QDir(screenshots).filePath(uiLanguage() + ".png")));
        CHECK(actionNamed(window, jp ? QStringLiteral("設定") : QStringLiteral("设置")));
        if (!jp) {
            auto run = [&](const QString& program, const QStringList& arguments, bool python) {
                int code = -999;
                window.runProcessWithOutputDialog("test", program, arguments, root.path(),
                                                  [&](int status) { code = status; }, python);
                timer.restart();
                while (code == -999 && timer.elapsed() < 10000)
                    app.processEvents(QEventLoop::AllEvents, 50);
                auto* dialog = window.findChild<QDialog*>(QString(), Qt::FindDirectChildrenOnly);
                QString output;
                if (dialog) {
                    if (auto* text = dialog->findChild<QPlainTextEdit*>()) output = text->toPlainText();
                    dialog->close();
                    app.sendPostedEvents(nullptr, QEvent::DeferredDelete);
                }
                return std::make_pair(code, output);
            };
            auto split = run(app.applicationFilePath(), {"--emit"}, false);
            CHECK(split.first == 7 && split.second.contains(QStringLiteral("𠮷")) && split.second.contains("UTF-8"));
            if (args.size() > 2 && QFileInfo(args.at(2)).isFile()) {
                QFile script(root.filePath(QStringLiteral("脚本.py")));
                CHECK(script.open(QIODevice::WriteOnly));
                script.write(u8"import sys, pathlib\nprint('资料/会议纪要.md')\nprint('字形𠮷.txt', file=sys.stderr)\n"
                             "pathlib.Path(sys.argv[2]).write_bytes(pathlib.Path(sys.argv[1]).read_bytes())\n");
                script.close();
                auto result = run(args.at(2), {script.fileName(), note.fileName(), QStringLiteral("输出.txt")}, true);
                CHECK(result.first == 0 && result.second.contains(QStringLiteral("资料/会议纪要.md")));
                CHECK(result.second.contains(QStringLiteral("字形𠮷.txt")));
                CHECK(readFile(root.filePath(QStringLiteral("输出.txt"))) == "sample");
            }
        }
        window.setBoardMode(false);
        CHECK(window.hasIncomingFileLinkPath(linked));
        const auto* subroot = window.nodeForPath(root.filePath(QStringLiteral("子根")));
        CHECK(subroot && subroot->isSubRoot);
        const auto original = root.filePath(QStringLiteral("副本%20.txt"));
        const auto renamed = root.filePath(QStringLiteral("新名称 #50% & 𠮷.txt"));
        CHECK(QFile::copy(note.fileName(), original));
        CHECK(window.renamePathTo(original, QFileInfo(renamed).fileName()));
        CHECK(!QFile::exists(original) && readFile(renamed) == "sample");
        window.performUndo();
        CHECK(!QFile::exists(renamed) && readFile(original) == "sample");
        window.performRedo();
        CHECK(!QFile::exists(original) && readFile(renamed) == "sample");
        CHECK(window.nodeForPath(renamed));
        QTimer::singleShot(0, [] {
            if (auto* box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget()))
                box->button(QMessageBox::Yes)->click();
        });
        window.deleteFile(window.nodeForPath(renamed));
        CHECK(!QFile::exists(renamed));
        window.performUndo();
        CHECK(readFile(renamed) == "sample");
        window.performRedo();
        CHECK(!QFile::exists(renamed));
        CHECK(readFile(root.filePath(".mycel/external-roots.json")).contains(u8"../外部目录"));
        window.setBoardMode(true);
        auto* toggle = actionNamed(window, jp ? QStringLiteral("简体中文") : QStringLiteral("日本語"));
        CHECK(toggle);
        QTimer::singleShot(0, [] { if (auto* box = QApplication::activeModalWidget()) box->close(); });
        toggle->trigger();
        window.close();
        CHECK(readFile(note.fileName()) == "sample");
        CHECK(QDir(root.filePath(".mycel/boards")).entryList({"*.json"}, QDir::Files) ==
              QStringList{QStringLiteral("パターン1.json")});
        CHECK(readFile(root.filePath(QStringLiteral(".mycel/boards/パターン1.json"))).contains(u8"会议纪要.md"));
    }
    return 0;
}
