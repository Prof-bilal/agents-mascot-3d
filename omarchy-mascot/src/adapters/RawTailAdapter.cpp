#include "RawTailAdapter.h"

QString RawTailAdapter::stripAnsiChunk(QByteArrayView chunk) {
    QByteArray out;
    out.reserve(chunk.size());
    for (char ch : chunk) {
        const unsigned char c = static_cast<unsigned char>(ch);
        switch (m_state) {
        case AnsiState::Normal:
            if (c == 0x1B) {
                m_state = AnsiState::Escape;
            } else {
                out.append(ch);
            }
            break;
        case AnsiState::Escape:
            if (c == '[') {
                m_state = AnsiState::Csi;
            } else {
                m_state = AnsiState::Normal;
            }
            break;
        case AnsiState::Csi:
            if (c >= 0x40 && c <= 0x7E) {
                m_state = AnsiState::Normal;
            }
            break;
        }
    }
    return QString::fromUtf8(out);
}

QVector<StreamEvent> RawTailAdapter::parseLine(QByteArrayView line) {
    const QString cleaned = stripAnsiChunk(line);
    if (cleaned.isEmpty()) {
        return {};
    }
    StreamEvent ev;
    ev.kind = StreamEvent::Kind::Text;
    ev.text = cleaned;
    return {ev};
}

void RawTailAdapter::reset() { m_state = AnsiState::Normal; }
