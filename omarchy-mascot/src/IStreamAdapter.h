#pragma once

#include <QByteArrayView>
#include <QString>
#include <QVector>

struct StreamEvent {
    enum class Kind {
        Text,
        SessionId,
        Error,
        Unknown,
    };

    Kind kind = Kind::Unknown;
    QString text;
    QString sessionId;
};

class IStreamAdapter {
public:
    virtual ~IStreamAdapter() = default;
    virtual QVector<StreamEvent> parseLine(QByteArrayView line) = 0;
    virtual void reset() = 0;
};
