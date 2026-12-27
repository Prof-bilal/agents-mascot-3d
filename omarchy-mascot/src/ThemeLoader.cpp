#include "ThemeLoader.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QTextStream>

ThemeLoader::ThemeLoader(QObject *parent) : QObject(parent) {
    const QString configHome =
        QStandardPaths::writableLocation(QStandardPaths::ConfigLocation);
    m_themePath = configHome + QStringLiteral("/omarchy/current/theme/colors.toml");

    connect(&m_watcher, &QFileSystemWatcher::fileChanged, this, [this](const QString &) {
        if (QFileInfo::exists(m_themePath) && !m_watcher.files().contains(m_themePath)) {
            m_watcher.addPath(m_themePath);
        }
        reload();
    });

    const QString themeDir = QFileInfo(m_themePath).absolutePath();
    if (QDir(themeDir).exists()) {
        m_watcher.addPath(themeDir);
        connect(&m_watcher, &QFileSystemWatcher::directoryChanged, this, &ThemeLoader::reload);
    }
    if (QFileInfo::exists(m_themePath)) {
        m_watcher.addPath(m_themePath);
    }

    reload();
}

void ThemeLoader::reload() {
    QFile file(m_themePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return;
    }

    static const QRegularExpression kvRe(
        QStringLiteral(R"(^\s*([a-zA-Z0-9_]+)\s*=\s*["']?(#[0-9a-fA-F]{6,8})["']?\s*$)"));

    QColor bg = m_background;
    QColor surface = m_surface;
    QColor fg = m_foreground;
    QColor accent = m_accent;
    QColor border = m_border;

    QTextStream in(&file);
    while (!in.atEnd()) {
        const auto match = kvRe.match(in.readLine());
        if (!match.hasMatch()) {
            continue;
        }
        const QString key = match.captured(1);
        const QColor value(match.captured(2));
        if (!value.isValid()) {
            continue;
        }
        if (key == QLatin1String("background") || key == QLatin1String("bg")) {
            bg = value;
        } else if (key == QLatin1String("surface") || key == QLatin1String("color0")) {
            surface = value;
        } else if (key == QLatin1String("foreground") || key == QLatin1String("fg")) {
            fg = value;
        } else if (key == QLatin1String("accent") || key == QLatin1String("color4")) {
            accent = value;
        } else if (key == QLatin1String("border") || key == QLatin1String("color8")) {
            border = value;
        }
    }

    if (bg != m_background || surface != m_surface || fg != m_foreground || accent != m_accent ||
        border != m_border) {
        m_background = bg;
        m_surface = surface;
        m_foreground = fg;
        m_accent = accent;
        m_border = border;
        emit themeChanged();
    }
}
