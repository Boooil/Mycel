#pragma once

#include <QCoreApplication>
#include <QSettings>
#include <QTranslator>

inline QString uiLanguage()
{
    return QSettings().value(QStringLiteral("ui/language")).toString() == QStringLiteral("ja_JP")
        ? QStringLiteral("ja_JP") : QStringLiteral("zh_CN");
}

class UiTranslations {
public:
    explicit UiTranslations(const QString& language)
    {
        const bool japanese = language == QStringLiteral("ja_JP");
        install(base_, japanese ? QStringLiteral(":/i18n/qtbase_ja.qm")
                                : QStringLiteral(":/i18n/qtbase_zh_CN.qm"));
        if (!japanese) install(app_, QStringLiteral(":/i18n/mycel_zh_CN.qm"));
    }

private:
    static void install(QTranslator& translator, const QString& path)
    {
        if (!translator.load(path) || !QCoreApplication::installTranslator(&translator))
            qWarning("Cannot install translation %s", qPrintable(path));
    }

    QTranslator base_;
    QTranslator app_;
};
