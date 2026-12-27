#pragma once

#include <QColor>
#include <QFileSystemWatcher>
#include <QObject>
#include <QString>

class ThemeLoader : public QObject {
    Q_OBJECT
    Q_PROPERTY(QColor background READ background NOTIFY themeChanged)
    Q_PROPERTY(QColor surface READ surface NOTIFY themeChanged)
    Q_PROPERTY(QColor foreground READ foreground NOTIFY themeChanged)
    Q_PROPERTY(QColor accent READ accent NOTIFY themeChanged)
    Q_PROPERTY(QColor border READ border NOTIFY themeChanged)

public:
    explicit ThemeLoader(QObject *parent = nullptr);

    QColor background() const { return m_background; }
    QColor surface() const { return m_surface; }
    QColor foreground() const { return m_foreground; }
    QColor accent() const { return m_accent; }
    QColor border() const { return m_border; }

signals:
    void themeChanged();

private slots:
    void reload();

private:
    QString m_themePath;
    QFileSystemWatcher m_watcher;
    QColor m_background{"#1e1e2e"};
    QColor m_surface{"#28283d"};
    QColor m_foreground{"#cdd6f4"};
    QColor m_accent{"#89b4fa"};
    QColor m_border{"#45475a"};
};
