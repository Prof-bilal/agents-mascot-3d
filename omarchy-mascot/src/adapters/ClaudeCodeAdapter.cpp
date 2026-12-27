#include "ClaudeCodeAdapter.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

QVector<StreamEvent> ClaudeCodeAdapter::parseLine(QByteArrayView line) {
    const QByteArray trimmed = QByteArray(line).trimmed();
    if (trimmed.isEmpty()) {
        return {};
    }

    QJsonParseError err;
    const QJsonDocument doc = QJsonDocument::fromJson(trimmed, &err);
    if (err.error != QJsonParseError::NoError || !doc.isObject()) {
        m_sawParseError = true;
        StreamEvent ev;
        ev.kind = StreamEvent::Kind::Error;
        ev.text = QString::fromUtf8(trimmed);
        return {ev};
    }

    const QJsonObject obj = doc.object();
    QVector<StreamEvent> events;

    const QString sid = obj.value(QStringLiteral("session_id")).toString();
    if (!sid.isEmpty()) {
        StreamEvent ev;
        ev.kind = StreamEvent::Kind::SessionId;
        ev.sessionId = sid;
        events.append(ev);
    }

    const QString type = obj.value(QStringLiteral("type")).toString();
    if (type == QLatin1String("assistant")) {
        const QJsonObject msg = obj.value(QStringLiteral("message")).toObject();
        const QJsonArray content = msg.value(QStringLiteral("content")).toArray();
        for (const QJsonValue &val : content) {
            const QJsonObject block = val.toObject();
            if (block.value(QStringLiteral("type")).toString() == QLatin1String("text")) {
                const QString text = block.value(QStringLiteral("text")).toString();
                if (!text.isEmpty()) {
                    StreamEvent ev;
                    ev.kind = StreamEvent::Kind::Text;
                    ev.text = text;
                    events.append(ev);
                }
            }
        }
    } else if (type == QLatin1String("result")) {
        const bool isError = obj.value(QStringLiteral("is_error")).toBool(false);
        const QString result = obj.value(QStringLiteral("result")).toString();
        if (isError) {
            StreamEvent ev;
            ev.kind = StreamEvent::Kind::Error;
            ev.text = result;
            events.append(ev);
        } else if (!result.isEmpty()) {
            StreamEvent ev;
            ev.kind = StreamEvent::Kind::Text;
            ev.text = result;
            events.append(ev);
        }
    } else if (events.isEmpty()) {
        StreamEvent ev;
        ev.kind = StreamEvent::Kind::Unknown;
        events.append(ev);
    }

    return events;
}

void ClaudeCodeAdapter::reset() { m_sawParseError = false; }
