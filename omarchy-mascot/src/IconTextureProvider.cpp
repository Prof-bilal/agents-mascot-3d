#include "IconTextureProvider.h"

#include <QDir>
#include <QFileInfo>
#include <QFont>
#include <QImageReader>
#include <QPainter>
#include <QStandardPaths>
#include <QSvgRenderer>
#include <QtMath>
#include <algorithm>
#include <cmath>

IconTextureProvider::IconTextureProvider() : QQuickImageProvider(QQuickImageProvider::Image) {}

void IconTextureProvider::registerIcon(const QString &id, const IconSpec &spec) {
    QMutexLocker locker(&m_mutex);
    m_specs.insert(id, spec);
}

QImage IconTextureProvider::requestImage(const QString &id, QSize *size,
                                         const QSize &requestedSize) {
    IconSpec spec;
    {
        QMutexLocker locker(&m_mutex);
        spec = m_specs.value(id);
    }
    if (spec.monogram.isEmpty()) {
        spec.monogram = id.left(2).toUpper();
    }
    if (!spec.accentColor.isValid()) {
        spec.accentColor = QColor(QStringLiteral("#89b4fa"));
    }

    int canvasPx = 256;
    if (requestedSize.isValid()) {
        canvasPx = std::clamp(std::max(requestedSize.width(), requestedSize.height()), 64, 512);
    }

    QImage img = renderSdfPillow(spec, canvasPx);
    if (size) {
        *size = img.size();
    }
    return img;
}

QString IconTextureProvider::resolveLocalIcon(const QStringList &candidateNames) {
    const QString dataHome = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation);
    const QString stateHome = QStandardPaths::writableLocation(QStandardPaths::StateLocation);
    // StateLocation may include appName suffix; climb to parent (~/.local/state) when needed.
    const QString stateBase = stateHome.endsWith(QLatin1String("/omarchy-mascot"))
                                  ? stateHome.left(stateHome.size() - 15)
                                  : stateHome;

    const QStringList searchDirs = {
        QStringLiteral(OMARCHY_MASCOT_SPRITES_DIR),
        QStringLiteral(OMARCHY_MASCOT_INSTALLED_SPRITES_DIR),
        dataHome + QStringLiteral("/icons/hicolor/scalable/apps"),
        stateBase + QStringLiteral("/omarchy/current/icons"),
        dataHome + QStringLiteral("/icons/hicolor/256x256/apps"),
        dataHome + QStringLiteral("/icons/hicolor/128x128/apps"),
        QStringLiteral("/usr/share/icons/hicolor/scalable/apps"),
        QStringLiteral("/usr/share/icons/hicolor/256x256/apps"),
        QStringLiteral("/usr/share/pixmaps"),
    };
    const QStringList exts = {QStringLiteral(".svg"), QStringLiteral(".png")};

    for (const QString &name : candidateNames) {
        if (name.isEmpty()) {
            continue;
        }
        if (QDir::isAbsolutePath(name) && QFileInfo::exists(name)) {
            return name;
        }
        for (const QString &dir : searchDirs) {
            for (const QString &ext : exts) {
                const QString full = dir + QLatin1Char('/') + name + ext;
                if (QFileInfo::exists(full)) {
                    return full;
                }
            }
        }
    }
    return {};
}

QImage IconTextureProvider::loadLocalIcon(const QString &path, int targetPx) {
    if (path.isEmpty() || !QFileInfo::exists(path)) {
        return {};
    }
    if (path.endsWith(QLatin1String(".svg"), Qt::CaseInsensitive)) {
        QSvgRenderer renderer(path);
        if (!renderer.isValid()) {
            return {};
        }
        QImage out(targetPx, targetPx, QImage::Format_ARGB32_Premultiplied);
        out.fill(Qt::transparent);
        // Preserve SVG viewBox aspect ratio (e.g. Clawd 15:10) anchored near bottom so legs rest cleanly.
        const QSizeF defSize = renderer.viewBoxF().isValid() ? renderer.viewBoxF().size()
                                                            : QSizeF(renderer.defaultSize());
        QRectF drawRect(0, 0, targetPx, targetPx);
        if (defSize.width() > 0 && defSize.height() > 0) {
            const qreal scale =
                std::min(targetPx / defSize.width(), targetPx / defSize.height());
            const qreal w = defSize.width() * scale;
            const qreal h = defSize.height() * scale;
            drawRect = QRectF((targetPx - w) * 0.5, targetPx - h, w, h);
        }
        QPainter p(&out);
        p.setRenderHint(QPainter::Antialiasing, true);
        renderer.render(&p, drawRect);
        return out;
    }

    QImageReader reader(path);
    reader.setAutoTransform(true);
    const QImage raw = reader.read();
    if (raw.isNull()) {
        return {};
    }
    return raw.scaled(targetPx, targetPx, Qt::KeepAspectRatio, Qt::SmoothTransformation)
        .convertToFormat(QImage::Format_ARGB32_Premultiplied);
}

void IconTextureProvider::drawMonogram(QImage &canvas, const QString &monogram, const QColor &fg) {
    QPainter p(&canvas);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setRenderHint(QPainter::TextAntialiasing, true);
    QFont font;
    font.setBold(true);
    font.setPixelSize(std::max(14, canvas.width() * 34 / 100));
    p.setFont(font);
    p.setPen(fg);
    p.drawText(canvas.rect(), Qt::AlignCenter, monogram.left(3));
}

QImage IconTextureProvider::renderSdfPillow(const IconSpec &spec, int canvasPx) {
    const int size = std::clamp(canvasPx, 32, 512);
    QImage out(size, size, QImage::Format_ARGB32_Premultiplied);
    out.fill(Qt::transparent);

    const float baseR = spec.accentColor.redF();
    const float baseG = spec.accentColor.greenF();
    const float baseB = spec.accentColor.blueF();

    // Directional key light (top-left-front) and viewer half-vector.
    const float lx = -0.38f, ly = -0.48f, lz = 0.79f;
    const float hx = lx * 0.5f, hy = ly * 0.5f, hz = (lz + 1.0f) * 0.5f;
    const float hLen = std::sqrt(hx * hx + hy * hy + hz * hz);
    const float nhx = hx / hLen, nhy = hy / hLen, nhz = hz / hLen;

    // If a real local icon exists, inflate the icon's own silhouette directly
    // with no rounded-square border/card behind it.
    const int iconPad = std::max(2, size * 6 / 256);
    const QImage localIcon = loadLocalIcon(spec.filePath, size - iconPad * 2);
    if (!localIcon.isNull()) {
        QImage src(size, size, QImage::Format_ARGB32_Premultiplied);
        src.fill(Qt::transparent);
        {
            QPainter p(&src);
            p.setRenderHint(QPainter::Antialiasing, true);
            p.setRenderHint(QPainter::SmoothPixmapTransform, true);
            const int ox = (size - localIcon.width()) / 2;
            const int oy = (size - localIcon.height()) / 2;
            p.drawImage(ox, oy, localIcon);
        }

        // Compute fast 2-pass approximate inside distance field from alpha channel.
        const int radius = std::max(6, size / 14);
        QVector<float> dist(static_cast<qsizetype>(size) * size, 0.0f);
        auto alphaAt = [&src, size](int x, int y) -> float {
            if (x < 0 || y < 0 || x >= size || y >= size) {
                return 0.0f;
            }
            return static_cast<float>(qAlpha(src.pixel(x, y))) / 255.0f;
        };

        for (int y = 0; y < size; ++y) {
            for (int x = 0; x < size; ++x) {
                if (alphaAt(x, y) > 0.2f) {
                    dist[y * size + x] = static_cast<float>(radius);
                }
            }
        }
        // Forward pass
        for (int y = 1; y < size; ++y) {
            for (int x = 1; x < size - 1; ++x) {
                const int idx = y * size + x;
                if (dist[idx] <= 0.0f) {
                    continue;
                }
                float d = dist[idx];
                d = std::min(d, dist[(y - 1) * size + x] + 1.0f);
                d = std::min(d, dist[y * size + (x - 1)] + 1.0f);
                d = std::min(d, dist[(y - 1) * size + (x - 1)] + 1.414f);
                d = std::min(d, dist[(y - 1) * size + (x + 1)] + 1.414f);
                dist[idx] = d;
            }
        }
        // Backward pass
        for (int y = size - 2; y >= 0; --y) {
            for (int x = size - 2; x >= 1; --x) {
                const int idx = y * size + x;
                if (dist[idx] <= 0.0f) {
                    continue;
                }
                float d = dist[idx];
                d = std::min(d, dist[(y + 1) * size + x] + 1.0f);
                d = std::min(d, dist[y * size + (x + 1)] + 1.0f);
                d = std::min(d, dist[(y + 1) * size + (x + 1)] + 1.414f);
                d = std::min(d, dist[(y + 1) * size + (x - 1)] + 1.414f);
                dist[idx] = d;
            }
        }

        auto sampleH = [&dist, size, radius](int x, int y) -> float {
            const int cx = std::clamp(x, 0, size - 1);
            const int cy = std::clamp(y, 0, size - 1);
            const float t = std::clamp(dist[cy * size + cx] / static_cast<float>(radius), 0.0f, 1.0f);
            return std::sqrt(std::max(0.0f, 1.0f - (1.0f - t) * (1.0f - t)));
        };

        const float heightScale = static_cast<float>(radius) * 0.65f;
        for (int y = 0; y < size; ++y) {
            const QRgb *srcRow = reinterpret_cast<const QRgb *>(src.constScanLine(y));
            QRgb *dstRow = reinterpret_cast<QRgb *>(out.scanLine(y));
            for (int x = 0; x < size; ++x) {
                const QRgb px = srcRow[x];
                const int a = qAlpha(px);
                if (a == 0) {
                    dstRow[x] = 0;
                    continue;
                }
                const float af = static_cast<float>(a) / 255.0f;
                // Un-premultiply color before lighting.
                float r = std::clamp(static_cast<float>(qRed(px)) / (255.0f * af), 0.0f, 1.0f);
                float g = std::clamp(static_cast<float>(qGreen(px)) / (255.0f * af), 0.0f, 1.0f);
                float b = std::clamp(static_cast<float>(qBlue(px)) / (255.0f * af), 0.0f, 1.0f);

                const float hL = sampleH(x - 1, y) * heightScale;
                const float hR = sampleH(x + 1, y) * heightScale;
                const float hU = sampleH(x, y - 1) * heightScale;
                const float hD = sampleH(x, y + 1) * heightScale;

                float nx = (hL - hR) * 0.5f;
                float ny = (hU - hD) * 0.5f;
                float nz = 1.0f;
                const float nLen = std::sqrt(nx * nx + ny * ny + nz * nz);
                nx /= nLen;
                ny /= nLen;
                nz /= nLen;

                const float ndotl = std::max(0.0f, nx * lx + ny * ly + nz * lz);
                const float ndoth = std::max(0.0f, nx * nhx + ny * nhy + nz * nhz);
                const float specLight = std::pow(ndoth, 24.0f) * 0.30f;
                const float rim = std::pow(std::clamp(1.0f - nz, 0.0f, 1.0f), 2.5f) * 0.16f;
                const float diffuse = 0.62f + 0.42f * ndotl;

                r = std::clamp(r * diffuse + specLight + rim, 0.0f, 1.0f);
                g = std::clamp(g * diffuse + specLight + rim, 0.0f, 1.0f);
                b = std::clamp(b * diffuse + specLight + rim, 0.0f, 1.0f);

                dstRow[x] = qRgba(static_cast<int>(r * a), static_cast<int>(g * a),
                                  static_cast<int>(b * a), a);
            }
        }
        return out;
    }

    // Monogram fallback when no local icon exists on disk.
    const float half = static_cast<float>(size) * 0.5f;
    const float margin = static_cast<float>(size) * 0.08f;
    const float boxHalf = half - margin;
    const float cornerR = boxHalf * 0.44f;
    const float innerHalf = boxHalf - cornerR;

    auto sdRoundedBox = [innerHalf, cornerR](float px, float py) -> float {
        const float qx = std::abs(px) - innerHalf;
        const float qy = std::abs(py) - innerHalf;
        const float outX = std::max(qx, 0.0f);
        const float outY = std::max(qy, 0.0f);
        return std::sqrt(outX * outX + outY * outY) + std::min(std::max(qx, qy), 0.0f) - cornerR;
    };

    auto domeHeight = [boxHalf](float d) -> float {
        if (d >= 0.0f) {
            return 0.0f;
        }
        const float t = std::clamp(-d / (boxHalf * 0.92f), 0.0f, 1.0f);
        return std::sqrt(std::max(0.0f, 1.0f - (1.0f - t) * (1.0f - t)));
    };

    QImage overlay(size, size, QImage::Format_ARGB32_Premultiplied);
    overlay.fill(Qt::transparent);
    const float lum = 0.2126f * baseR + 0.7152f * baseG + 0.0722f * baseB;
    const QColor fg =
        (lum > 0.6f) ? QColor(QStringLiteral("#181825")) : QColor(QStringLiteral("#ffffff"));
    drawMonogram(overlay, spec.monogram, fg);

    const float eps = 1.0f;
    const float heightScale = boxHalf * 0.36f;

    for (int y = 0; y < size; ++y) {
        QRgb *row = reinterpret_cast<QRgb *>(out.scanLine(y));
        const QRgb *ovRow = reinterpret_cast<const QRgb *>(overlay.constScanLine(y));
        const float py = static_cast<float>(y) + 0.5f - half;

        for (int x = 0; x < size; ++x) {
            const float px = static_cast<float>(x) + 0.5f - half;
            const float d = sdRoundedBox(px, py);

            const float cov = std::clamp(0.5f - d / 1.2f, 0.0f, 1.0f);
            if (cov <= 0.0f) {
                row[x] = 0;
                continue;
            }

            const float hL = domeHeight(sdRoundedBox(px - eps, py)) * heightScale;
            const float hR = domeHeight(sdRoundedBox(px + eps, py)) * heightScale;
            const float hU = domeHeight(sdRoundedBox(px, py - eps)) * heightScale;
            const float hD = domeHeight(sdRoundedBox(px, py + eps)) * heightScale;

            float nx = (hL - hR) / (2.0f * eps);
            float ny = (hU - hD) / (2.0f * eps);
            float nz = 1.0f;
            const float nLen = std::sqrt(nx * nx + ny * ny + nz * nz);
            nx /= nLen;
            ny /= nLen;
            nz /= nLen;

            const float ndotl = std::max(0.0f, nx * lx + ny * ly + nz * lz);
            const float ndoth = std::max(0.0f, nx * nhx + ny * nhy + nz * nhz);
            const float specLight = std::pow(ndoth, 28.0f) * 0.42f;
            const float rim = std::pow(std::clamp(1.0f - nz, 0.0f, 1.0f), 2.5f) * 0.25f;
            const float diffuse = 0.42f + 0.58f * ndotl;

            const QRgb ov = ovRow[x];
            const float ovA = static_cast<float>(qAlpha(ov)) / 255.0f;
            float r = baseR * (1.0f - ovA) + (static_cast<float>(qRed(ov)) / 255.0f);
            float g = baseG * (1.0f - ovA) + (static_cast<float>(qGreen(ov)) / 255.0f);
            float b = baseB * (1.0f - ovA) + (static_cast<float>(qBlue(ov)) / 255.0f);

            r = std::clamp(r * diffuse + specLight + rim * 0.8f, 0.0f, 1.0f);
            g = std::clamp(g * diffuse + specLight + rim * 0.85f, 0.0f, 1.0f);
            b = std::clamp(b * diffuse + specLight + rim * 1.0f, 0.0f, 1.0f);

            row[x] = qRgba(static_cast<int>(r * cov * 255.0f), static_cast<int>(g * cov * 255.0f),
                           static_cast<int>(b * cov * 255.0f), static_cast<int>(cov * 255.0f));
        }
    }

    return out;
}
