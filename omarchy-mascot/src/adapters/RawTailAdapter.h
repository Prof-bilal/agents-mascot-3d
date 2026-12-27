#pragma once

#include "IStreamAdapter.h"

class RawTailAdapter final : public IStreamAdapter {
public:
    QVector<StreamEvent> parseLine(QByteArrayView line) override;
    void reset() override;

    // Chunk-safe ANSI escape stripper (handles split CSI sequences across reads).
    QString stripAnsiChunk(QByteArrayView chunk);

private:
    enum class AnsiState {
        Normal,
        Escape,
        Csi,
    };
    AnsiState m_state = AnsiState::Normal;
};
