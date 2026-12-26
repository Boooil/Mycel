#pragma once

#include <QCoreApplication>
#include <QStringDecoder>

class ProcessText {
public:
    QString read(QByteArray bytes, bool final)
    {
        // Qt 6.4 has no finalize(). An ASCII sentinel flushes an incomplete UTF-8 sequence.
        if (final) bytes.append('\n');
        QString text = decoder_.decode(bytes);
        if (final) text.chop(1);
        if (!reported_ && decoder_.hasError()) {
            text += QCoreApplication::translate("Mycel", "\n[出力の文字コードが UTF-8 ではありません]\n");
            reported_ = true;
        }
        return text;
    }

private:
    QStringDecoder decoder_{QStringDecoder::Utf8};
    bool reported_ = false;
};
