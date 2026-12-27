#pragma once

#include <QColor>
#include <QFont>
#include <QFontMetricsF>
#include <QQuickPaintedItem>
#include <QSocketNotifier>
#include <QString>
#include <QStringList>
#include <QTimer>
#include <QVector>
#include <memory>

#include <vterm.h>

class PtyTerminal : public QQuickPaintedItem {
    Q_OBJECT
    Q_PROPERTY(bool running READ isRunning NOTIFY runningChanged)
    Q_PROPERTY(int rows READ rows NOTIFY gridSizeChanged)
    Q_PROPERTY(int cols READ cols NOTIFY gridSizeChanged)
    Q_PROPERTY(QColor backgroundColor READ backgroundColor WRITE setBackgroundColor NOTIFY
                   colorsChanged)
    Q_PROPERTY(QColor foregroundColor READ foregroundColor WRITE setForegroundColor NOTIFY
                   colorsChanged)
    Q_PROPERTY(QColor accentColor READ accentColor WRITE setAccentColor NOTIFY colorsChanged)

public:
    static constexpr int kMaxScrollbackLines = 1000;

    explicit PtyTerminal(QQuickItem *parent = nullptr);
    ~PtyTerminal() override;

    bool isRunning() const { return m_running; }
    int rows() const { return m_rows; }
    int cols() const { return m_cols; }

    QColor backgroundColor() const { return m_bg; }
    void setBackgroundColor(const QColor &c);
    QColor foregroundColor() const { return m_fg; }
    void setForegroundColor(const QColor &c);
    QColor accentColor() const { return m_accent; }
    void setAccentColor(const QColor &c);

    Q_INVOKABLE bool startCommand(const QString &program, const QStringList &args,
                                  const QString &cwd, const QString &pathEnv = QString());
    Q_INVOKABLE void stop();
    Q_INVOKABLE void writeText(const QString &text);
    Q_INVOKABLE void pasteClipboard();
    Q_INVOKABLE void copyAllToClipboard() const;
    Q_INVOKABLE void clearScrollback();
    Q_INVOKABLE QString screenText() const;

    void paint(QPainter *painter) override;

signals:
    void runningChanged();
    void gridSizeChanged();
    void colorsChanged();
    void exited(int status);

protected:
    void geometryChange(const QRectF &newGeometry, const QRectF &oldGeometry) override;
    void keyPressEvent(QKeyEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;

private:
    struct ScrollLine {
        QVector<VTermScreenCell> cells;
    };

    static int onDamage(VTermRect rect, void *user);
    static int onMoveCursor(VTermPos pos, VTermPos oldpos, int visible, void *user);
    static int onPushLine(int cols, const VTermScreenCell *cells, void *user);
    static int onPopLine(int cols, VTermScreenCell *cells, void *user);
    static void onVTermOutput(const char *s, size_t len, void *user);

    void initVTerm(int rows, int cols);
    void destroyVTerm();
    void updateGridFromGeometry();
    void readFromPty();
    void writeRaw(const char *data, size_t len);
    QColor resolveColor(VTermColor col, bool isFg) const;
    void drawCell(QPainter *painter, int row, int col, const VTermScreenCell &cell) const;

    VTerm *m_vt = nullptr;
    VTermScreen *m_screen = nullptr;
    VTermScreenCallbacks m_callbacks{};

    int m_masterFd = -1;
    pid_t m_childPid = -1;
    bool m_running = false;
    std::unique_ptr<QSocketNotifier> m_readNotifier;

    QFont m_font;
    qreal m_cellW = 8.0;
    qreal m_cellH = 17.0;
    qreal m_ascent = 13.0;
    int m_rows = 24;
    int m_cols = 80;

    VTermPos m_cursorPos{0, 0};
    bool m_cursorVisible = true;
    bool m_blinkOn = true;
    QTimer m_blinkTimer;

    QVector<ScrollLine> m_scrollback;
    int m_scrollOffset = 0;

    QColor m_bg{"#11111b"};
    QColor m_fg{"#cdd6f4"};
    QColor m_accent{"#89b4fa"};
};
