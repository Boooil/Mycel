#pragma once

#include <QDir>
#include <QFileInfo>
#include <QTextBoundaryFinder>
#ifdef Q_OS_WIN
#include <QtCore/qt_windows.h>
#include <shellapi.h>
#endif

inline QStringList startupArguments(int argc, char** argv)
{
    QStringList result;
#ifdef Q_OS_WIN
    Q_UNUSED(argv)
    auto args = CommandLineToArgvW(GetCommandLineW(), &argc);
    if (!args) return {};
    for (int i = 0; i < argc; ++i)
        result << QString::fromWCharArray(args[i]);
    LocalFree(args);
#else
    for (int i = 0; i < argc; ++i) {
        const auto value = QString::fromLocal8Bit(argv[i]);
        if (value.toLocal8Bit() != QByteArray(argv[i])) return {};
        result << value;
    }
#endif
    for (const auto& value : result)
        if (!value.isValidUtf16()) return {};
    return result;
}

inline QString graphemePrefix(const QString& text, qsizetype limit)
{
    if (text.size() <= limit) return text;
    QTextBoundaryFinder boundary(QTextBoundaryFinder::Grapheme, text);
    boundary.setPosition(limit);
    return text.left(boundary.isAtBoundary() ? limit : boundary.toPreviousBoundary());
}

inline QString shortLabel(const QString& text)
{
    return text.size() <= 26 ? text : graphemePrefix(text, 25) + QStringLiteral("…");
}

inline QString normalizedDirectoryPath(const QString& path)
{
    QFileInfo info(path);
    const QString absolutePath = info.absoluteFilePath();
    const QString canonicalPath = QDir(absolutePath).canonicalPath();
    return canonicalPath.isEmpty() ? QDir(absolutePath).absolutePath() : canonicalPath;
}

struct StartupOptions {
    QString rootPath;
    bool mycelStorageEnabled = true;
    bool valid = true;
    bool showVersion = false;
};

inline StartupOptions startupOptions(const QStringList& arguments)
{
    StartupOptions options;
    QString rootArgument;
    bool supplied = false;
    bool endOfOptions = false;

    for (int i = 1; i < arguments.size(); ++i) {
        const QString argument = arguments.at(i);
        if (!endOfOptions && argument == QStringLiteral("--")) {
            endOfOptions = true;
            continue;
        }
        if (!endOfOptions && (argument == QStringLiteral("--no-mycel") ||
                              argument == QStringLiteral("--no-metadata"))) {
            options.mycelStorageEnabled = false;
            continue;
        }
        if (!endOfOptions && (argument == QStringLiteral("--version") ||
                              argument == QStringLiteral("-v"))) {
            options.showVersion = true;
            continue;
        }
        if (!supplied) {
            supplied = true;
            rootArgument = argument;
        }
    }

    const QFileInfo entry(supplied ? rootArgument : QDir::currentPath());
    options.rootPath = entry.isFile() ? entry.absolutePath() : entry.filePath();
    const QFileInfo root(options.rootPath);
    options.valid = !arguments.isEmpty() && entry.isReadable() && root.isDir() && root.isReadable();
#ifndef Q_OS_WIN
    options.valid = options.valid && root.isExecutable();
#endif
    if (options.valid) options.rootPath = normalizedDirectoryPath(options.rootPath);
    return options;
}
