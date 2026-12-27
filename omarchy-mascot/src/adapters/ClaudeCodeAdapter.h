#pragma once

#include "IStreamAdapter.h"

class ClaudeCodeAdapter final : public IStreamAdapter {
public:
    QVector<StreamEvent> parseLine(QByteArrayView line) override;
    void reset() override;

    bool sawParseError() const { return m_sawParseError; }

private:
    bool m_sawParseError = false;
};
