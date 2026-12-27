#include "PtyTerminal.h"

#include <QClipboard>
#include <QDir>
#include <QGuiApplication>
#include <QKeyEvent>
#include <QPainter>
#include <QWheelEvent>
#include <algorithm>
#include <cerrno>
#include <csignal>
#include <cstring>
#include <fcntl.h>
#include <pty.h>
#include <sys/ioctl.h>
#include <sys/prctl.h>
#include <sys/wait.h>
#include <unistd.h>

PtyTerminal::PtyTerminal(QQuickItem *parent) : QQuickPaintedItem(parent) {
    setFlag(ItemAcceptsInputMethod, true);
    setAcceptedMouseButtons(Qt::LeftButton | Qt::MiddleButton);
    setActiveFocusOnTab(true);
    setClip(true);
    setRenderTarget(QQuickPaintedItem::FramebufferObject);

    m_font = QFont(QStringLiteral("JetBrainsMono Nerd Font"));
    m_font.setStyleHint(QFont::Monospace);
    m_font.setFixedPitch(true);
    m_font.setPixelSize(13);

    const QFontMetricsF fm(m_font);
    m_cellW = std::max(6.0, fm.horizontalAdvance(QLatin1Char('M')));
    m_cellH = std::max(12.0, fm.height() + 2.0);
    m_ascent = fm.ascent() + 1.0;

    initVTerm(m_rows, m_cols);

    m_blinkTimer.setInterval(560);
    connect(&m_blinkTimer, &QTimer::timeout, this, [this]() {
        if (m_running && hasActiveFocus()) {
            m_blinkOn = !m_blinkOn;
            update();
        } else if (!m_blinkOn) {
            m_blinkOn = true;
            update();
        }
    });
}

PtyTerminal::~PtyTerminal() {
    stop();
    destroyVTerm();
}

void PtyTerminal::setBackgroundColor(const QColor &c) {
    if (m_bg != c) {
        m_bg = c;
        emit colorsChanged();
        update();
    }
}

void PtyTerminal::setForegroundColor(const QColor &c) {
    if (m_fg != c) {
        m_fg = c;
        emit colorsChanged();
        update();
    }
}

void PtyTerminal::setAccentColor(const QColor &c) {
    if (m_accent != c) {
        m_accent = c;
        emit colorsChanged();
        update();
    }
}

void PtyTerminal::initVTerm(int rows, int cols) {
    destroyVTerm();
    m_rows = std::max(4, rows);
    m_cols = std::max(16, cols);

    m_vt = vterm_new(m_rows, m_cols);
    vterm_set_utf8(m_vt, 1);
    vterm_output_set_callback(m_vt, &PtyTerminal::onVTermOutput, this);

    m_screen = vterm_obtain_screen(m_vt);
    std::memset(&m_callbacks, 0, sizeof(m_callbacks));
    m_callbacks.damage = &PtyTerminal::onDamage;
    m_callbacks.movecursor = &PtyTerminal::onMoveCursor;
    m_callbacks.sb_pushline = &PtyTerminal::onPushLine;
    m_callbacks.sb_popline = &PtyTerminal::onPopLine;

    vterm_screen_set_callbacks(m_screen, &m_callbacks, this);
    vterm_screen_enable_altscreen(m_screen, 1);
    vterm_screen_reset(m_screen, 1);
}

void PtyTerminal::destroyVTerm() {
    if (m_vt) {
        vterm_free(m_vt);
        m_vt = nullptr;
        m_screen = nullptr;
    }
}

int PtyTerminal::onDamage(VTermRect, void *user) {
    auto *self = static_cast<PtyTerminal *>(user);
    self->update();
    return 0;
}

int PtyTerminal::onMoveCursor(VTermPos pos, VTermPos, int visible, void *user) {
    auto *self = static_cast<PtyTerminal *>(user);
    self->m_cursorPos = pos;
    self->m_cursorVisible = (visible != 0);
    self->update();
    return 0;
}

int PtyTerminal::onPushLine(int cols, const VTermScreenCell *cells, void *user) {
    auto *self = static_cast<PtyTerminal *>(user);
    ScrollLine line;
    line.cells.resize(cols);
    for (int i = 0; i < cols; ++i) {
        line.cells[i] = cells[i];
    }
    self->m_scrollback.append(std::move(line));
    if (self->m_scrollback.size() > kMaxScrollbackLines) {
        self->m_scrollback.removeFirst();
    }
    return 0;
}

int PtyTerminal::onPopLine(int cols, VTermScreenCell *cells, void *user) {
    auto *self = static_cast<PtyTerminal *>(user);
    if (self->m_scrollback.isEmpty()) {
        return 0;
    }
    const ScrollLine line = self->m_scrollback.takeLast();
    for (int i = 0; i < cols; ++i) {
        if (i < line.cells.size()) {
            cells[i] = line.cells[i];
        } else {
            std::memset(&cells[i], 0, sizeof(VTermScreenCell));
            cells[i].width = 1;
        }
    }
    return 1;
}

void PtyTerminal::onVTermOutput(const char *s, size_t len, void *user) {
    auto *self = static_cast<PtyTerminal *>(user);
    self->writeRaw(s, len);
}

bool PtyTerminal::startCommand(const QString &program, const QStringList &args, const QString &cwd,
                               const QString &pathEnv) {
    stop();
    m_scrollback.clear();
    m_scrollOffset = 0;
    updateGridFromGeometry();
    initVTerm(m_rows, m_cols);

    // Build argv + env arrays before fork() so child stays strictly async-signal-safe.
    QVector<QByteArray> argvBytes;
    argvBytes.append(program.toLocal8Bit());
    for (const QString &a : args) {
        argvBytes.append(a.toLocal8Bit());
    }
    QVector<char *> argvPtrs;
    argvPtrs.reserve(argvBytes.size() + 1);
    for (QByteArray &b : argvBytes) {
        argvPtrs.append(b.data());
    }
    argvPtrs.append(nullptr);

    const QByteArray cwdBytes =
        (cwd.isEmpty() ? QDir::homePath() : cwd).toLocal8Bit();
    const QByteArray pathBytes = pathEnv.toLocal8Bit();

    winsize ws{};
    ws.ws_row = static_cast<unsigned short>(m_rows);
    ws.ws_col = static_cast<unsigned short>(m_cols);
    ws.ws_xpixel = static_cast<unsigned short>(std::max(1.0, width()));
    ws.ws_ypixel = static_cast<unsigned short>(std::max(1.0, height()));

    const pid_t parentPid = ::getpid();
    int masterFd = -1;
    const pid_t pid = ::forkpty(&masterFd, nullptr, nullptr, &ws);
    if (pid < 0) {
        return false;
    }

    if (pid == 0) {
        // Child process.
        ::prctl(PR_SET_PDEATHSIG, SIGTERM);
        if (::getppid() != parentPid) {
            ::_exit(1);
        }
        if (!cwdBytes.isEmpty()) {
            (void)::chdir(cwdBytes.constData());
        }
        ::setenv("TERM", "xterm-256color", 1);
        ::setenv("COLORTERM", "truecolor", 1);
        if (!pathBytes.isEmpty()) {
            ::setenv("PATH", pathBytes.constData(), 1);
        }
        ::execvp(argvPtrs[0], argvPtrs.data());
        ::_exit(127);
    }

    // Parent process.
    const int flags = ::fcntl(masterFd, F_GETFL, 0);
    if (flags >= 0) {
        ::fcntl(masterFd, F_SETFL, flags | O_NONBLOCK | O_CLOEXEC);
    }

    m_masterFd = masterFd;
    m_childPid = pid;
    m_running = true;
    m_blinkOn = true;
    m_blinkTimer.start();

    m_readNotifier = std::make_unique<QSocketNotifier>(m_masterFd, QSocketNotifier::Read);
    connect(m_readNotifier.get(), &QSocketNotifier::activated, this, &PtyTerminal::readFromPty);

    emit runningChanged();
    update();
    return true;
}

void PtyTerminal::stop() {
    m_blinkTimer.stop();
    m_readNotifier.reset();

    if (m_masterFd >= 0) {
        ::close(m_masterFd);
        m_masterFd = -1;
    }

    if (m_childPid > 0) {
        // Terminate child process group cleanly (SIGTERM -> wait -> SIGKILL).
        ::kill(-m_childPid, SIGTERM);
        int status = 0;
        bool exitedClean = false;
        for (int i = 0; i < 20; ++i) {
            if (::waitpid(m_childPid, &status, WNOHANG) == m_childPid) {
                exitedClean = true;
                break;
            }
            ::usleep(15000);
        }
        if (!exitedClean) {
            ::kill(-m_childPid, SIGKILL);
            ::waitpid(m_childPid, &status, 0);
        }
        m_childPid = -1;
    }

    if (m_running) {
        m_running = false;
        emit runningChanged();
    }
    update();
}

void PtyTerminal::readFromPty() {
    if (m_masterFd < 0 || !m_vt) {
        return;
    }
    char buf[8192];
    bool closed = false;
    for (;;) {
        const ssize_t n = ::read(m_masterFd, buf, sizeof(buf));
        if (n > 0) {
            m_scrollOffset = 0;
            vterm_input_write(m_vt, buf, static_cast<size_t>(n));
        } else if (n == 0) {
            closed = true;
            break;
        } else {
            if (errno == EAGAIN || errno == EWOULDBLOCK) {
                break;
            }
            closed = true;
            break;
        }
    }

    if (closed) {
        int status = 0;
        if (m_childPid > 0) {
            ::waitpid(m_childPid, &status, WNOHANG);
        }
        const int exitCode = WIFEXITED(status) ? WEXITSTATUS(status) : 0;
        stop();
        emit exited(exitCode);
    } else {
        update();
    }
}

void PtyTerminal::writeRaw(const char *data, size_t len) {
    if (m_masterFd < 0 || !data || len == 0) {
        return;
    }
    size_t sent = 0;
    while (sent < len) {
        const ssize_t n = ::write(m_masterFd, data + sent, len - sent);
        if (n > 0) {
            sent += static_cast<size_t>(n);
        } else if (errno == EAGAIN || errno == EINTR) {
            break;
        } else {
            break;
        }
    }
}

void PtyTerminal::writeText(const QString &text) {
    const QByteArray utf8 = text.toUtf8();
    writeRaw(utf8.constData(), static_cast<size_t>(utf8.size()));
}

void PtyTerminal::pasteClipboard() {
    if (auto *cb = QGuiApplication::clipboard()) {
        const QString txt = cb->text();
        if (!txt.isEmpty()) {
            writeText(txt);
        }
    }
}

void PtyTerminal::copyAllToClipboard() const {
    if (auto *cb = QGuiApplication::clipboard()) {
        cb->setText(screenText());
    }
}

void PtyTerminal::clearScrollback() {
    m_scrollback.clear();
    m_scrollOffset = 0;
    update();
}

QString PtyTerminal::screenText() const {
    if (!m_screen) {
        return {};
    }
    QStringList lines;
    for (int r = 0; r < m_rows; ++r) {
        QString line;
        for (int c = 0; c < m_cols; ++c) {
            VTermScreenCell cell{};
            vterm_screen_get_cell(m_screen, VTermPos{r, c}, &cell);
            if (cell.chars[0] == 0) {
                line.append(QLatin1Char(' '));
            } else {
                for (int k = 0; k < VTERM_MAX_CHARS_PER_CELL && cell.chars[k] != 0; ++k) {
                    line.append(QString::fromUcs4(
                        reinterpret_cast<const char32_t *>(&cell.chars[k]), 1));
                }
            }
            if (cell.width > 1) {
                c += cell.width - 1;
            }
        }
        while (line.endsWith(QLatin1Char(' '))) {
            line.chop(1);
        }
        lines.append(line);
    }
    return lines.join(QLatin1Char('\n'));
}

void PtyTerminal::updateGridFromGeometry() {
    const int newCols = std::max(20, static_cast<int>(std::floor((width() - 12.0) / m_cellW)));
    const int newRows = std::max(5, static_cast<int>(std::floor((height() - 10.0) / m_cellH)));
    if (newCols == m_cols && newRows == m_rows) {
        return;
    }
    m_cols = newCols;
    m_rows = newRows;
    if (m_vt) {
        vterm_set_size(m_vt, m_rows, m_cols);
    }
    if (m_masterFd >= 0) {
        winsize ws{};
        ws.ws_row = static_cast<unsigned short>(m_rows);
        ws.ws_col = static_cast<unsigned short>(m_cols);
        ws.ws_xpixel = static_cast<unsigned short>(std::max(1.0, width()));
        ws.ws_ypixel = static_cast<unsigned short>(std::max(1.0, height()));
        ::ioctl(m_masterFd, TIOCSWINSZ, &ws);
    }
    emit gridSizeChanged();
    update();
}

void PtyTerminal::geometryChange(const QRectF &newGeometry, const QRectF &oldGeometry) {
    QQuickPaintedItem::geometryChange(newGeometry, oldGeometry);
    if (newGeometry.size() != oldGeometry.size() && newGeometry.width() > 30 &&
        newGeometry.height() > 30) {
        updateGridFromGeometry();
    }
}

void PtyTerminal::mousePressEvent(QMouseEvent *event) {
    forceActiveFocus();
    if (event->button() == Qt::MiddleButton) {
        pasteClipboard();
    }
    event->accept();
}

void PtyTerminal::wheelEvent(QWheelEvent *event) {
    const int delta = event->angleDelta().y();
    if (delta > 0) {
        m_scrollOffset =
            std::min(static_cast<int>(m_scrollback.size()), m_scrollOffset + 3);
    } else if (delta < 0) {
        m_scrollOffset = std::max(0, m_scrollOffset - 3);
    }
    update();
    event->accept();
}

void PtyTerminal::keyPressEvent(QKeyEvent *event) {
    if (!m_running || !m_vt) {
        event->ignore();
        return;
    }

    const Qt::KeyboardModifiers mods = event->modifiers();
    const bool ctrl = mods.testFlag(Qt::ControlModifier);
    const bool shift = mods.testFlag(Qt::ShiftModifier);
    const bool alt = mods.testFlag(Qt::AltModifier);

    // Ctrl+Shift+V paste, Ctrl+Shift+C copy.
    if (ctrl && shift && event->key() == Qt::Key_V) {
        pasteClipboard();
        event->accept();
        return;
    }
    if (ctrl && shift && event->key() == Qt::Key_C) {
        copyAllToClipboard();
        event->accept();
        return;
    }

    m_scrollOffset = 0;
    m_blinkOn = true;

    VTermModifier vtMod = VTERM_MOD_NONE;
    if (shift) vtMod = static_cast<VTermModifier>(vtMod | VTERM_MOD_SHIFT);
    if (alt) vtMod = static_cast<VTermModifier>(vtMod | VTERM_MOD_ALT);
    if (ctrl) vtMod = static_cast<VTermModifier>(vtMod | VTERM_MOD_CTRL);

    switch (event->key()) {
    case Qt::Key_Return:
    case Qt::Key_Enter:
        vterm_keyboard_key(m_vt, VTERM_KEY_ENTER, vtMod);
        event->accept();
        return;
    case Qt::Key_Backspace:
        vterm_keyboard_key(m_vt, VTERM_KEY_BACKSPACE, vtMod);
        event->accept();
        return;
    case Qt::Key_Tab:
    case Qt::Key_Backtab:
        vterm_keyboard_key(m_vt, VTERM_KEY_TAB, vtMod);
        event->accept();
        return;
    case Qt::Key_Escape:
        vterm_keyboard_key(m_vt, VTERM_KEY_ESCAPE, vtMod);
        event->accept();
        return;
    case Qt::Key_Up:
        vterm_keyboard_key(m_vt, VTERM_KEY_UP, vtMod);
        event->accept();
        return;
    case Qt::Key_Down:
        vterm_keyboard_key(m_vt, VTERM_KEY_DOWN, vtMod);
        event->accept();
        return;
    case Qt::Key_Left:
        vterm_keyboard_key(m_vt, VTERM_KEY_LEFT, vtMod);
        event->accept();
        return;
    case Qt::Key_Right:
        vterm_keyboard_key(m_vt, VTERM_KEY_RIGHT, vtMod);
        event->accept();
        return;
    case Qt::Key_Home:
        vterm_keyboard_key(m_vt, VTERM_KEY_HOME, vtMod);
        event->accept();
        return;
    case Qt::Key_End:
        vterm_keyboard_key(m_vt, VTERM_KEY_END, vtMod);
        event->accept();
        return;
    case Qt::Key_PageUp:
        vterm_keyboard_key(m_vt, VTERM_KEY_PAGEUP, vtMod);
        event->accept();
        return;
    case Qt::Key_PageDown:
        vterm_keyboard_key(m_vt, VTERM_KEY_PAGEDOWN, vtMod);
        event->accept();
        return;
    case Qt::Key_Delete:
        vterm_keyboard_key(m_vt, VTERM_KEY_DEL, vtMod);
        event->accept();
        return;
    default:
        break;
    }

    if (ctrl && event->key() >= Qt::Key_A && event->key() <= Qt::Key_Z) {
        const char ch = static_cast<char>(event->key() - Qt::Key_A + 1);
        writeRaw(&ch, 1);
        event->accept();
        return;
    }

    const QString txt = event->text();
    if (!txt.isEmpty()) {
        writeText(txt);
        event->accept();
        return;
    }

    event->ignore();
}

QColor PtyTerminal::resolveColor(VTermColor col, bool isFg) const {
    if (VTERM_COLOR_IS_DEFAULT_FG(&col)) {
        return m_fg;
    }
    if (VTERM_COLOR_IS_DEFAULT_BG(&col)) {
        return m_bg;
    }
    if (VTERM_COLOR_IS_INDEXED(&col) && m_screen) {
        vterm_screen_convert_color_to_rgb(m_screen, &col);
    }
    if (VTERM_COLOR_IS_RGB(&col)) {
        return QColor(col.rgb.red, col.rgb.green, col.rgb.blue);
    }
    return isFg ? m_fg : m_bg;
}

void PtyTerminal::drawCell(QPainter *painter, int row, int col, const VTermScreenCell &cell) const {
    const qreal x = 6.0 + col * m_cellW;
    const qreal y = 5.0 + row * m_cellH;
    const qreal w = m_cellW * std::max<int>(1, cell.width);

    QColor fg = resolveColor(cell.fg, true);
    QColor bg = resolveColor(cell.bg, false);
    if (cell.attrs.reverse) {
        std::swap(fg, bg);
    }
    if (bg != m_bg) {
        painter->fillRect(QRectF(x, y, w, m_cellH), bg);
    }

    if (cell.chars[0] != 0 && cell.chars[0] != ' ') {
        QString ch;
        for (int k = 0; k < VTERM_MAX_CHARS_PER_CELL && cell.chars[k] != 0; ++k) {
            ch.append(QString::fromUcs4(reinterpret_cast<const char32_t *>(&cell.chars[k]), 1));
        }
        QFont f = m_font;
        if (cell.attrs.bold) f.setBold(true);
        if (cell.attrs.italic) f.setItalic(true);
        if (cell.attrs.underline) f.setUnderline(true);
        painter->setFont(f);
        painter->setPen(fg);
        painter->drawText(QPointF(x, y + m_ascent), ch);
    }
}

void PtyTerminal::paint(QPainter *painter) {
    painter->fillRect(boundingRect(), m_bg);
    if (!m_screen) {
        return;
    }

    const int sbSize = static_cast<int>(m_scrollback.size());
    for (int r = 0; r < m_rows; ++r) {
        const int sbIdx = sbSize - m_scrollOffset + r;
        if (m_scrollOffset > 0 && sbIdx >= 0 && sbIdx < sbSize) {
            const ScrollLine &line = m_scrollback[sbIdx];
            for (int c = 0; c < m_cols && c < line.cells.size(); ++c) {
                drawCell(painter, r, c, line.cells[c]);
                if (line.cells[c].width > 1) {
                    c += line.cells[c].width - 1;
                }
            }
        } else {
            const int screenRow = r - m_scrollOffset;
            if (screenRow < 0 || screenRow >= m_rows) {
                continue;
            }
            for (int c = 0; c < m_cols; ++c) {
                VTermScreenCell cell{};
                vterm_screen_get_cell(m_screen, VTermPos{screenRow, c}, &cell);
                drawCell(painter, r, c, cell);
                if (cell.width > 1) {
                    c += cell.width - 1;
                }
            }
        }
    }

    // Crisp block cursor when live (scrollOffset == 0).
    if (m_running && m_scrollOffset == 0 && m_cursorVisible && m_blinkOn &&
        m_cursorPos.row >= 0 && m_cursorPos.row < m_rows && m_cursorPos.col >= 0 &&
        m_cursorPos.col < m_cols) {
        const qreal cx = 6.0 + m_cursorPos.col * m_cellW;
        const qreal cy = 5.0 + m_cursorPos.row * m_cellH;
        QColor cur = m_accent;
        cur.setAlpha(hasActiveFocus() ? 200 : 90);
        painter->fillRect(QRectF(cx, cy, m_cellW, m_cellH), cur);
    }
}
