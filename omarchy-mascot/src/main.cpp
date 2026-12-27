#include "ArenaEngine.h"
#include "CliRunner.h"
#include "IconTextureProvider.h"
#include "ManifestLoader.h"
#include "OverlayController.h"
#include "PhysicsEngine.h"
#include "PtyTerminal.h"
#include "ThemeLoader.h"

#include <QDir>
#include <QGuiApplication>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLocalServer>
#include <QLocalSocket>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickWindow>
#include <QStandardPaths>
#include <QTextStream>
#include <cstdio>
#include <cstring>

#include <wayland-client.h>

namespace {

QString socketPath() {
    const QString runtimeDir =
        QStandardPaths::writableLocation(QStandardPaths::RuntimeLocation);
    if (!runtimeDir.isEmpty()) {
        return runtimeDir + QStringLiteral("/omarchy-mascot.sock");
    }
    return QDir::tempPath() + QStringLiteral("/omarchy-mascot.sock");
}

struct WaylandProbeState {
    bool connected = false;
    bool hasLayerShell = false;
};

void registryGlobalHandler(void *data, wl_registry *, uint32_t, const char *interface, uint32_t) {
    auto *state = static_cast<WaylandProbeState *>(data);
    if (std::strcmp(interface, "zwlr_layer_shell_v1") == 0) {
        state->hasLayerShell = true;
    }
}

void registryGlobalRemoveHandler(void *, wl_registry *, uint32_t) {}

const wl_registry_listener kRegistryListener = {
    registryGlobalHandler,
    registryGlobalRemoveHandler,
};

WaylandProbeState probeWaylandLayerShell() {
    WaylandProbeState state;
    wl_display *display = wl_display_connect(nullptr);
    if (!display) {
        return state;
    }
    state.connected = true;
    wl_registry *registry = wl_display_get_registry(display);
    wl_registry_add_listener(registry, &kRegistryListener, &state);
    wl_display_roundtrip(display);
    wl_registry_destroy(registry);
    wl_display_disconnect(display);
    return state;
}

int runDoctor(bool jsonOutput) {
    const WaylandProbeState wl = probeWaylandLayerShell();
    const QString pathEnv = ManifestLoader::resolveLoginShellPath();
    QStringList warnings;
    const QVector<AgentManifestEntry> catalog = ManifestLoader::loadCatalog(
        ManifestLoader::defaultBundledManifestPath(), ManifestLoader::userOverrideManifestPath(),
        pathEnv, &warnings);

    int installedCount = 0;
    for (const AgentManifestEntry &e : catalog) {
        if (e.installed) {
            ++installedCount;
        }
    }

    if (jsonOutput) {
        QJsonArray agentsArr;
        for (const AgentManifestEntry &e : catalog) {
            QJsonObject a;
            a.insert(QStringLiteral("id"), e.id);
            a.insert(QStringLiteral("name"), e.name);
            a.insert(QStringLiteral("binary"), e.binary);
            a.insert(QStringLiteral("installed"), e.installed);
            a.insert(QStringLiteral("resolved_path"), e.resolvedBinary);
            a.insert(QStringLiteral("icon_source"),
                     e.resolvedIcon.isEmpty() ? QStringLiteral("monogram") : e.resolvedIcon);
            a.insert(QStringLiteral("adapter_tier"), e.adapterTier);
            a.insert(QStringLiteral("prompt_mode"), e.promptMode);
            agentsArr.append(a);
        }
        QJsonArray warnArr;
        for (const QString &w : warnings) {
            warnArr.append(w);
        }
        QJsonObject obj;
        obj.insert(QStringLiteral("phase"), 2);
        obj.insert(QStringLiteral("wayland_connected"), wl.connected);
        obj.insert(QStringLiteral("zwlr_layer_shell_v1"), wl.hasLayerShell);
        obj.insert(QStringLiteral("renderer"), QStringLiteral("sdf-2.5d-pillow-qtquick"));
        obj.insert(QStringLiteral("socket_path"), socketPath());
        obj.insert(QStringLiteral("catalog_count"), static_cast<int>(catalog.size()));
        obj.insert(QStringLiteral("installed_count"), installedCount);
        obj.insert(QStringLiteral("agents"), agentsArr);
        obj.insert(QStringLiteral("warnings"), warnArr);
        QTextStream(stdout) << QJsonDocument(obj).toJson(QJsonDocument::Indented);
    } else {
        QTextStream out(stdout);
        out << "omarchy-mascot --doctor\n";
        out << "  wayland_connected:   " << (wl.connected ? "yes" : "no") << "\n";
        out << "  zwlr_layer_shell_v1: " << (wl.hasLayerShell ? "yes" : "no") << "\n";
        out << "  catalog_entries:     " << catalog.size() << " (" << installedCount
            << " installed)\n";
        out << "  socket_path:         " << socketPath() << "\n\n";
        for (const AgentManifestEntry &e : catalog) {
            out << "  [" << (e.installed ? "OK" : "--") << "] " << e.id.leftJustified(13)
                << " tier=" << e.adapterTier << " mode=" << e.promptMode.leftJustified(5)
                << " icon=" << (e.resolvedIcon.isEmpty() ? "monogram" : "local   ")
                << " path=" << (e.installed ? e.resolvedBinary : QStringLiteral("(not found)"))
                << "\n";
        }
        for (const QString &w : warnings) {
            out << "  warning: " << w << "\n";
        }
    }
    return wl.hasLayerShell ? 0 : 1;
}

} // namespace

int main(int argc, char *argv[]) {
    bool wantDoctor = false;
    bool wantJson = false;
    bool wantToggle = false;
    bool wantDebug = false;
    bool wantLogPrompts = false;
    bool wantAll = false;
    bool wantArena = false;
    QString reactAgent;
    QString reactKind;
    for (int i = 1; i < argc; ++i) {
        const QByteArray arg(argv[i]);
        if (arg == "--doctor") {
            wantDoctor = true;
        } else if (arg == "--json") {
            wantJson = true;
        } else if (arg == "--toggle") {
            wantToggle = true;
        } else if (arg == "--debug") {
            wantDebug = true;
        } else if (arg == "--log-prompts") {
            wantLogPrompts = true;
        } else if (arg == "--all") {
            wantAll = true;
        } else if (arg == "--arena") {
            wantArena = true;
        } else if (arg == "--react" && i + 2 < argc) {
            reactAgent = QString::fromLocal8Bit(argv[i + 1]);
            reactKind = QString::fromLocal8Bit(argv[i + 2]);
            i += 2;
        }
    }

    if (wantDoctor) {
        return runDoctor(wantJson);
    }

    const QString sock = socketPath();
    if (!reactAgent.isEmpty()) {
        QLocalSocket client;
        client.connectToServer(sock);
        if (!client.waitForConnected(500)) {
            return 1;
        }
        const QByteArray cmd =
            QByteArray("REACT ") + reactAgent.toUtf8() + ' ' + reactKind.toUtf8() + '\n';
        client.write(cmd);
        client.waitForBytesWritten(500);
        client.disconnectFromServer();
        return 0;
    }
    if (wantToggle) {
        QLocalSocket client;
        client.connectToServer(sock);
        if (!client.waitForConnected(500)) {
            if (wantDebug) {
                std::fprintf(stderr, "[omarchy-mascot] no running instance at %s\n",
                             sock.toLocal8Bit().constData());
            }
            return 1;
        }
        client.write("TOGGLE\n");
        client.waitForBytesWritten(500);
        client.disconnectFromServer();
        return 0;
    }

    QGuiApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("omarchy-mascot"));
    app.setApplicationVersion(QStringLiteral("0.2.0"));

    // Probe existing instance; clean stale socket after crash/SIGKILL.
    {
        QLocalSocket probe;
        probe.connectToServer(sock);
        if (probe.waitForConnected(200)) {
            probe.write("SHOW\n");
            probe.waitForBytesWritten(200);
            return 0;
        }
        QLocalServer::removeServer(sock);
    }

    const QString pathEnv = ManifestLoader::resolveLoginShellPath();
    QStringList warnings;
    const QVector<AgentManifestEntry> catalog = ManifestLoader::loadCatalog(
        ManifestLoader::defaultBundledManifestPath(), ManifestLoader::userOverrideManifestPath(),
        pathEnv, &warnings);
    if (wantDebug) {
        for (const QString &w : warnings) {
            std::fprintf(stderr, "[omarchy-mascot] warning: %s\n", w.toLocal8Bit().constData());
        }
    }

    OverlayController overlay;
    PhysicsEngine physics;
    ThemeLoader theme;
    CliRunner runner;
    ArenaEngine arena(&physics);
    runner.setCatalog(catalog);
    runner.setLoginPath(pathEnv);
    runner.setDebugLogging(wantDebug, wantLogPrompts);

    auto *iconProvider = new IconTextureProvider();
    // Default cap: show up to 6 installed mascots along the bottom edge; pass --all for all 20.
    const int maxVisible = wantAll ? 20 : 6;
    const qreal mascotSize = wantAll ? 68.0 : 96.0;
    int shown = 0;
    for (const AgentManifestEntry &e : catalog) {
        iconProvider->registerIcon(e.id, {e.monogram, e.accentColor, e.resolvedIcon});
        // Register optional animated hurt / ko sprite frames (e.g. claude_hurt.svg, claude_ko.svg).
        const QString hurtPath = IconTextureProvider::resolveLocalIcon({e.id + QStringLiteral("_hurt")});
        iconProvider->registerIcon(e.id + QStringLiteral("_hurt"),
                                   {e.monogram, e.accentColor,
                                    hurtPath.isEmpty() ? e.resolvedIcon : hurtPath});
        const QString koPath = IconTextureProvider::resolveLocalIcon({e.id + QStringLiteral("_ko")});
        iconProvider->registerIcon(e.id + QStringLiteral("_ko"),
                                   {e.monogram, e.accentColor,
                                    koPath.isEmpty() ? e.resolvedIcon : koPath});
        if (!e.installed || shown >= maxVisible) {
            continue;
        }
        physics.addMascot(e.id, e.name, e.monogram, e.accentColor, mascotSize);
        if (wantDebug) {
            std::fprintf(stderr, "[omarchy-mascot] mascot %s tier=%s icon=%s\n",
                         e.id.toLocal8Bit().constData(), e.adapterTier.toLocal8Bit().constData(),
                         e.resolvedIcon.isEmpty() ? "(monogram)"
                                                  : e.resolvedIcon.toLocal8Bit().constData());
        }
        ++shown;
    }

    if (shown == 0) {
        physics.populateDefaultSpikeMascots();
        for (const MascotBody &b : physics.bodies()) {
            iconProvider->registerIcon(b.id, {b.monogram, b.accentColor, {}});
        }
    }

    arena.configureFromCatalog(catalog);
    if (wantArena) {
        arena.setArenaActive(true);
    }

    QLocalServer server;
    if (server.listen(sock)) {
        QObject::connect(&server, &QLocalServer::newConnection, &server,
                         [&server, &overlay, &physics]() {
                             while (QLocalSocket *conn = server.nextPendingConnection()) {
                                 QObject::connect(conn, &QLocalSocket::readyRead, conn,
                                                  [conn, &overlay, &physics]() {
                                                      const QByteArray msg =
                                                          conn->readAll().trimmed();
                                                      if (msg == "TOGGLE") {
                                                          overlay.toggleVisible();
                                                      } else if (msg == "SHOW") {
                                                          overlay.setOverlayVisible(true);
                                                      } else if (msg.startsWith("REACT ")) {
                                                          const QList<QByteArray> parts =
                                                              msg.split(' ');
                                                          if (parts.size() >= 3) {
                                                              const QString agentId =
                                                                  QString::fromUtf8(parts[1]);
                                                              const QByteArray kind = parts[2];
                                                              if (kind == "win") {
                                                                  physics.celebrate(agentId);
                                                              } else if (kind == "hurt") {
                                                                  physics.hurtAgent(agentId);
                                                              }
                                                          }
                                                      }
                                                      conn->disconnectFromServer();
                                                  });
                                 QObject::connect(conn, &QLocalSocket::disconnected, conn,
                                                  &QObject::deleteLater);
                             }
                         });
    } else if (wantDebug) {
        std::fprintf(stderr, "[omarchy-mascot] failed to listen on %s: %s\n",
                     sock.toLocal8Bit().constData(),
                     server.errorString().toLocal8Bit().constData());
    }

    qmlRegisterType<PtyTerminal>("OmarchyMascot", 1, 0, "PtyTerminal");

    QQmlApplicationEngine engine;
    engine.addImageProvider(QStringLiteral("mascot"), iconProvider);
    engine.rootContext()->setContextProperty(QStringLiteral("overlayController"), &overlay);
    engine.rootContext()->setContextProperty(QStringLiteral("physicsEngine"), &physics);
    engine.rootContext()->setContextProperty(QStringLiteral("themeLoader"), &theme);
    engine.rootContext()->setContextProperty(QStringLiteral("cliRunner"), &runner);
    engine.rootContext()->setContextProperty(QStringLiteral("arenaEngine"), &arena);

    QObject::connect(
        &engine, &QQmlApplicationEngine::objectCreated, &app,
        [&overlay, &physics](QObject *obj, const QUrl &) {
            auto *win = qobject_cast<QQuickWindow *>(obj);
            if (!win) {
                return;
            }
            overlay.attachWindow(win);
            const QRect avail = overlay.availableGeometry();
            physics.setBounds(QRectF(0, 0, avail.width(), avail.height()));
            QObject::connect(&overlay, &OverlayController::availableGeometryChanged, &physics,
                             [&overlay, &physics]() {
                                 const QRect g = overlay.availableGeometry();
                                 physics.setBounds(QRectF(0, 0, g.width(), g.height()));
                             });
        },
        Qt::DirectConnection);

    engine.loadFromModule("OmarchyMascot", "Main");
    if (engine.rootObjects().isEmpty()) {
        return 1;
    }

    if (wantDebug) {
        std::fprintf(stderr, "[omarchy-mascot] started pid=%lld mascots=%d catalog=%d\n",
                     static_cast<long long>(QCoreApplication::applicationPid()), shown,
                     static_cast<int>(catalog.size()));
    }

    return app.exec();
}
