#pragma once

#include <QColor>
#include <QHash>
#include <QImage>
#include <QMutex>
#include <QQuickImageProvider>
#include <QString>

struct IconSpec {
    QString monogram;
    QColor accentColor;
    QString filePath; // Optional local SVG/PNG path.
};

class IconTextureProvider : public QQuickImageProvider {
public:
    IconTextureProvider();

    void registerIcon(const QString &id, const IconSpec &spec);
    QImage requestImage(const QString &id, QSize *size, const QSize &requestedSize) override;

    // Pure CPU SDF-inflated pillow renderer (safe on worker threads, testable headless).
    static QImage renderSdfPillow(const IconSpec &spec, int canvasPx);
    // Resolves the first existing local SVG/PNG icon matching any candidate name.
    static QString resolveLocalIcon(const QStringList &candidateNames);

private:
    static QImage loadLocalIcon(const QString &path, int targetPx);
    static void drawMonogram(QImage &canvas, const QString &monogram, const QColor &fg);

    QMutex m_mutex;
    QHash<QString, IconSpec> m_specs;
};
