#include "escenanivel2.h"
#include <QColor>
#include <QDebug>
#include <QFont>
#include <QImage>
#include <QPainter>
#include <QPen>
#include <QRectF>
#include <QtMath>
#include <stdexcept>

EscenaNivel2::~EscenaNivel2()
{
    delete m_spriteEnemigo;
    m_spriteEnemigo = nullptr;
    delete m_sonidoAtaque;
    m_sonidoAtaque = nullptr;
    delete m_audioAtaque;
    m_audioAtaque = nullptr;
}

void EscenaNivel2::inicializar()
{
    m_estado = EstadoNivel::Jugando;
    m_puntosGanados = 0;
    m_tiempoRestante = 90.0;
    m_integridadPalacio = 100;
    m_vidasSpider = 7;
    m_invencibilidadSpider = 0.0;
    m_cooldownDanoPalacio = 0.0;
    m_cooldownDisparo = 0.0;
    m_cooldownSpawnExtra = 8.0;
    m_maxEnemigosActivos = 2;
    aplicarEmpujeSpider(0.0, 0.0);
    m_telaranas.clear();

    if (!m_sonidoAtaque) {
        m_sonidoAtaque = new QMediaPlayer();
        m_audioAtaque = new QAudioOutput();
        m_sonidoAtaque->setAudioOutput(m_audioAtaque);
        m_sonidoAtaque->setSource(QUrl("qrc:/sounds/ataque.mp3"));
        m_audioAtaque->setVolume(0.75f);
        QObject::connect(m_sonidoAtaque, &QMediaPlayer::errorOccurred,
                         [](QMediaPlayer::Error error, const QString &errorString) {
                             qWarning() << "Error QMediaPlayer ataque:" << error << errorString;
                         });
    }

    if (!m_escenario.cargarNivelPorNumero(2)) {
        throw std::runtime_error("No se pudo cargar el Nivel 2.");
    }

    posicionarSpiderEnInicio();
    inicializarSpriteTelarana();
    inicializarEnemigos(4);
}

void EscenaNivel2::inicializarSpriteTelarana()
{
    m_spriteTelarana = QPixmap();
    m_tieneSpriteTelaranaValido = false;

    if (!m_spriteSpider) {
        return;
    }

    QPixmap recorte = m_spriteSpider->obtenerImagenFija(QRect(4, 14, 24, 34), false);
    if (recorte.isNull()) {
        return;
    }

    QImage img = recorte.toImage().convertToFormat(QImage::Format_ARGB32);
    for (int y = 0; y < img.height(); ++y) {
        for (int x = 0; x < img.width(); ++x) {
            QColor c = img.pixelColor(x, y);
            if (c.red() > 235 && c.green() > 235 && c.blue() > 235) {
                c.setAlpha(0);
                img.setPixelColor(x, y, c);
            }
        }
    }
    if (!m_sonidoAtaque) {
        m_sonidoAtaque = new QMediaPlayer();
        m_audioAtaque = new QAudioOutput();
        m_sonidoAtaque->setAudioOutput(m_audioAtaque);
        m_sonidoAtaque->setSource(QUrl("qrc:/sounds/ataque.mp3"));
        m_audioAtaque->setVolume(0.75f);
        QObject::connect(m_sonidoAtaque, &QMediaPlayer::errorOccurred,
                         [](QMediaPlayer::Error error, const QString &errorString) {
                             qWarning() << "Error QMediaPlayer ataque:" << error << errorString;
                         });
    }

    m_spriteTelarana = QPixmap::fromImage(img);
    m_tieneSpriteTelaranaValido = !m_spriteTelarana.isNull();
}

void EscenaNivel2::spawnEnemigo(int indice, double posXInicial)
{
    if (indice < 0 || indice >= m_enemigos.size()) {
        return;
    }

    EnemigoAgente &e = m_enemigos[indice];
    e.setActiva(true);
    e.reiniciarVida(2);
    e.golpesRecibidos = 0;
    e.tiempoRalentizado = 0.0;

    const double xAjustada = qBound(
        40.0,
        posXInicial,
        static_cast<double>(qMax(60, m_escenario.ancho() - e.ancho - 20)));
    e.setPosicion(xAjustada, 50.0);
    e.setVelocidad(0.0, 0.0);
    e.enSuelo = false;
    e.dirPatrulla = (e.getX() >= m_spiderX) ? -1 : 1;
    e.mirandoIzquierda = (e.dirPatrulla < 0);
    e.tiempoRespawn = 0.0;
    e.estado = EstadoAgente::Patrulla;

    if (m_spriteEnemigo) {
        e.frame = m_spriteEnemigo->obtenerCuadroAnimado(0, e.mirandoIzquierda);
    }

    if (!m_spriteBaseEnemigo.isNull()) {
        e.frame = !e.mirandoIzquierda
                      ? m_spriteBaseEnemigo.transformed(QTransform().scale(-1.0, 1.0))
                      : m_spriteBaseEnemigo;
    }
}

void EscenaNivel2::inicializarEnemigos(int cantidadTotal)
{
    m_spriteBaseEnemigo = QPixmap();

    try {
        delete m_spriteEnemigo;
        m_spriteEnemigo = nullptr;

        m_spriteEnemigo = new SpriteSheet(":/sprites/enemigo1.png", 1);
        m_spriteEnemigo->eliminarColorFondo(QColor(255, 255, 255), 25);
        m_spriteEnemigo->configurarTamanoCuadro(84, 98);
        m_spriteBaseEnemigo = m_spriteEnemigo->obtenerImagenFija(QRect(10, 8, 84, 98), false);
    } catch (const std::exception &e) {
        qWarning() << "No se pudo cargar enemigo1.png:" << e.what();
    }

    m_enemigos.clear();
    m_enemigos.resize(cantidadTotal);

    const double anchoMapa = static_cast<double>(qMax(400, m_escenario.ancho()));
    for (int i = 0; i < cantidadTotal; ++i) {
        const double xSpawn = anchoMapa * (0.62 + 0.10 * i);
        spawnEnemigo(i, xSpawn);
        if (i >= m_maxEnemigosActivos) {
            m_enemigos[i].setActiva(false);
            m_enemigos[i].tiempoRespawn = 2.0 + i * 2.5;
        }
    }
}

void EscenaNivel2::gestionarOleadasEnemigos(double dt)
{
    if (m_tiempoRestante <= 60.0 && m_maxEnemigosActivos < 3) {
        m_maxEnemigosActivos = 3;
    }
    if (m_tiempoRestante <= 30.0 && m_maxEnemigosActivos < 4) {
        m_maxEnemigosActivos = 4;
    }

    m_cooldownSpawnExtra -= dt;

    int vivosActuales = 0;
    for (const EnemigoAgente &e : m_enemigos) {
        if (e.estaActiva()) {
            ++vivosActuales;
        }
    }

    if (vivosActuales < m_maxEnemigosActivos && m_cooldownSpawnExtra <= 0.0) {
        for (int i = 0; i < m_enemigos.size(); ++i) {
            if (!m_enemigos[i].estaActiva() && m_enemigos[i].tiempoRespawn <= 0.0) {
                const double offsetSpawn = (i % 2 == 0)
                                               ? static_cast<double>(m_escenario.ancho() - 120)
                                               : static_cast<double>(m_escenario.ancho() * 0.72);
                spawnEnemigo(i, offsetSpawn);
                m_cooldownSpawnExtra = 1.6;
                break;
            }
        }
    }
}

QPointF EscenaNivel2::posicionInicialSpider() const
{
    const double xCentro = (m_escenario.ancho() > 0) ? (m_escenario.ancho() * 0.5) : 100.0;
    return QPointF(xCentro, 50.0);
}

void EscenaNivel2::dispararTelarana()
{
    if (m_cooldownDisparo > 0.0 || m_estado != EstadoNivel::Jugando) {
        return;
    }

    if (m_sonidoAtaque) {
        m_sonidoAtaque->stop();
        m_sonidoAtaque->setPosition(0);
        m_sonidoAtaque->play();
    }

    m_cooldownDisparo = 0.30;

    TelaranaProyectil web;
    const double velocidadWeb = 560.0;
    const double dir = m_mirandoIzquierda ? -1.0 : 1.0;

    web.x = m_mirandoIzquierda
                ? (m_spiderX - web.ancho)
                : (m_spiderX + m_anchoSpider);
    web.y = m_spiderY + m_altoSpider * 0.35;
    web.vx = dir * velocidadWeb + m_vx * 0.25;
    web.vy = -85.0;
    web.tiempoVida = 1.25;
    web.activa = true;

    m_telaranas.append(web);
}
void EscenaNivel2::actualizarTelaranas(double dt)
{
    if (m_cooldownDisparo > 0.0) {
        m_cooldownDisparo = qMax(0.0, m_cooldownDisparo - dt);
    }

    const double gravedadTelarana = 190.0;

    for (int i = 0; i < m_telaranas.size(); ++i) {
        TelaranaProyectil &w = m_telaranas[i];
        if (!w.activa) {
            continue;
        }

        // Fisica balistica centralizada de la telarana
        w.tiempoVida -= dt;
        FisicasParametrizables::avanzarMovimientoParabolico(
            w.x, w.y, w.vx, w.vy, gravedadTelarana, dt);

        if (w.tiempoVida <= 0.0 ||
            w.x < -40.0 || w.x > m_escenario.ancho() + 40.0 ||
            w.y > m_escenario.alto() + 40.0) {
            w.activa = false;
            continue;
        }

        const int checkX = static_cast<int>(w.x + w.ancho * 0.5);
        const int checkY = static_cast<int>(w.y + w.alto * 0.5);
        if (!m_escenario.mapaColision().isNull() &&
            (m_escenario.esPared(checkX, checkY) || m_escenario.esSuelo(checkX, checkY))) {
            w.activa = false;
            continue;
        }

        // Impacto contra enemigo: 1er disparo ralentiza + aplica friccion; 2do disparo elimina
        const QRectF rectWeb(w.x, w.y, w.ancho, w.alto);
        const QPointF centroImpacto(w.x + w.ancho * 0.5, w.y + w.alto * 0.5);

        for (int j = 0; j < m_enemigos.size(); ++j) {
            EnemigoAgente &e = m_enemigos[j];
            if (!e.estaActiva()) {
                continue;
            }
            const QRectF rectEnemigo(e.getX(), e.getY(), e.ancho, e.alto);
            if (rectWeb.intersects(rectEnemigo)) {
                w.activa = false;

                const QPointF centroEnemigo(e.getX() + e.ancho * 0.5, e.getY() + e.alto * 0.5);
                const QPointF impulso = FisicasParametrizables::calcularImpulsoOndaChoque(
                    centroImpacto,
                    centroEnemigo,
                    120.0,        // radioMaximo
                    480.0,        // intensidadMaxima
                    e.getMasa()   // masa heredada de EntidadBase
                    );

                const double limiteDer = static_cast<double>(
                    qMax(0, m_escenario.ancho() - e.ancho));
                const double nuevaX = qBound(0.0, e.getX() + impulso.x() * 0.08, limiteDer);
                double nuevaY = e.getY();
                double nuevoVy = e.getVy();
                if (e.enSuelo && impulso.y() < -35.0) {
                    nuevoVy = impulso.y() * 0.45;
                    e.enSuelo = false;
                }
                e.setPosicion(nuevaX, nuevaY);

                e.recibirDano(1);

                if (!e.estaActiva()) {
                    e.setVelocidad(0.0, 0.0);
                    m_puntosGanados += 150;
                    aprenderAgente(e, true, true);
                } else {
                    // Primera colision de la telarana: aplica friccion y ralentizacion al enemigo
                    e.tiempoRalentizado = 2.2;
                    double vxFrenada = FisicasParametrizables::calcularVelocidadRalentizada(
                        e.getVx(), 0.40, e.getVx(), 18.0, qMax(dt, 0.016));
                    FisicasParametrizables::aplicarFriccionLineal(
                        vxFrenada, 260.0 * e.getMasa(), qMax(dt, 0.016), 8.0);
                    e.setVelocidad(vxFrenada + impulso.x() * 0.35, nuevoVy);
                    m_puntosGanados += 40;
                    aprenderAgente(e, true, false);
                }
                break;
            }
        }
    }

    for (int i = m_telaranas.size() - 1; i >= 0; --i) {
        if (!m_telaranas[i].activa) {
            m_telaranas.removeAt(i);
        }
    }
}

void EscenaNivel2::aprenderAgente(EnemigoAgente &e, bool fueImpactado, bool fueEliminado)
{
    if (fueImpactado) {
        e.vecesImpactadoHistorial += 1;
        e.bonusVelocidadAprendida = qMin(42.0, e.bonusVelocidadAprendida + 6.0);
        e.bonusAlertaAprendido = qMin(90.0, e.bonusAlertaAprendido + 15.0);
    }

    if (fueEliminado) {
        e.vecesEliminadoHistorial += 1;
        e.bonusVelocidadAprendida = qMin(42.0, e.bonusVelocidadAprendida + 8.0);
        e.bonusAlertaAprendido = qMin(90.0, e.bonusAlertaAprendido + 15.0);
    }
}

EscenaNivel2::PercepcionAgente EscenaNivel2::percibirAgente(
    const EnemigoAgente &e,
    const QRectF &rectSpider,
    double radioAlertaEfectivo) const
{
    PercepcionAgente p;
    const double limiteDer = static_cast<double>(qMax(0, m_escenario.ancho() - e.ancho));
    const QRectF rectEnemigo(e.getX(), e.getY(), e.ancho, e.alto);

    p.distanciaSpider = qAbs(m_spiderX - e.getX());
    p.spiderEnRango = (p.distanciaSpider <= radioAlertaEfectivo);
    p.spiderAsuIzquierda = (m_spiderX < e.getX() - 6.0);
    p.estaRalentizado = (e.tiempoRalentizado > 0.0);
    p.cercaDelPalacio = (e.getX() <= 120.0);
    p.colisionaConSpider = rectSpider.intersects(rectEnemigo);
    p.enBordeIzquierdo = (e.getX() <= 15.0);
    p.enBordeDerecho = (e.getX() >= limiteDer - 15.0);

    return p;
}

void EscenaNivel2::razonarAgente(
    int idx,
    EnemigoAgente &e,
    const PercepcionAgente &percepcion,
    double dt,
    double &dirXSalida,
    double &velSalida)
{
    Q_UNUSED(dt);

    const double velocidadBase = 145.0;
    const double factorVelocidad = percepcion.estaRalentizado ? 0.40 : 1.0;
    velSalida = (velocidadBase + idx * 14.0 + e.bonusVelocidadAprendida) * factorVelocidad;

    if (percepcion.spiderEnRango) {
        e.estado = EstadoAgente::PerseguirSpider;
        if (percepcion.spiderAsuIzquierda) {
            dirXSalida = -1.0;
        } else if (m_spiderX > e.getX() + 6.0) {
            dirXSalida = 1.0;
        } else {
            dirXSalida = 0.0;
        }
    } else {
        e.estado = EstadoAgente::Patrulla;
        if (percepcion.enBordeIzquierdo || percepcion.enBordeDerecho) {
            e.dirPatrulla *= -1;
        }
        dirXSalida = static_cast<double>(e.dirPatrulla);
    }
}

void EscenaNivel2::actuarAgente(
    int idx,
    EnemigoAgente &e,
    const PercepcionAgente &percepcion,
    const QRectF &rectSpider,
    double dirX,
    double velDeseada,
    double dt)
{
    Q_UNUSED(rectSpider);

    const double gravedad = 980.0;
    const double maxVelocidadCaida = 750.0;
    const double limiteDer = static_cast<double>(qMax(0, m_escenario.ancho() - e.ancho));

    const double vxCalculada = dirX * velDeseada;
    double vyCalculada = qMin(maxVelocidadCaida, e.getVy() + gravedad * dt);
    e.setVelocidad(vxCalculada, vyCalculada);

    double posXActual = e.getX();
    double posYActual = e.getY();

    // Movimiento horizontal con fisica centralizada por sub-pasos y validacion de paredes
    const double despTotalX = e.getVx() * dt;
    const int pasosX = qMax(1, static_cast<int>(qCeil(qAbs(despTotalX) / 2.0)));
    const double dtPasoX = dt / pasosX;

    bool chocoPared = false;
    for (int i = 0; i < pasosX; ++i) {
        double candX = posXActual;
        double candY = posYActual;
        double candVx = e.getVx();
        double candVy = 0.0;

        FisicasParametrizables::avanzarMovimientoParabolico(
            candX, candY, candVx, candVy, 0.0, dtPasoX);
        candX = qBound(0.0, candX, limiteDer);

        const int xCheck = (e.getVx() > 0.0)
                               ? static_cast<int>(candX + e.ancho)
                               : static_cast<int>(candX);

        const int yTop = static_cast<int>(posYActual + 4);
        const int yMid = static_cast<int>(posYActual + e.alto * 0.5);
        const int yBot = static_cast<int>(posYActual + e.alto - 4);

        const bool golpeaPared = (e.getVx() != 0.0) && (
                                     m_escenario.esPared(xCheck, yTop) ||
                                     m_escenario.esPared(xCheck, yMid) ||
                                     m_escenario.esPared(xCheck, yBot)
                                     );

        if (golpeaPared) {
            e.setVelocidad(0.0, e.getVy());
            chocoPared = true;
            break;
        }
        posXActual = candX;
    }

    if (e.estado == EstadoAgente::Patrulla && chocoPared) {
        e.dirPatrulla *= -1;
    }

    // Gravedad y movimiento vertical con fisica centralizada por sub-pasos
    const double despTotalY = e.getVy() * dt;
    const int pasosY = qMax(1, static_cast<int>(qCeil(qAbs(despTotalY) / 2.0)));
    const double dtPasoY = dt / pasosY;
    e.enSuelo = false;

    for (int i = 0; i < pasosY; ++i) {
        double candX = posXActual;
        double candY = posYActual;
        double candVx = 0.0;
        double candVy = e.getVy();

        FisicasParametrizables::avanzarMovimientoParabolico(
            candX, candY, candVx, candVy, 0.0, dtPasoY);

        if (e.getVy() >= 0.0) {
            const int pieY = static_cast<int>(candY + e.alto);
            const int xPieIzq = static_cast<int>(posXActual + 6);
            const int xPieCentro = static_cast<int>(posXActual + e.ancho * 0.5);
            const int xPieDer = static_cast<int>(posXActual + e.ancho - 6);

            const bool tocaSuelo =
                m_escenario.esSuelo(xPieIzq, pieY) ||
                m_escenario.esSuelo(xPieCentro, pieY) ||
                m_escenario.esSuelo(xPieDer, pieY) ||
                m_escenario.esPared(xPieCentro, pieY);

            if (tocaSuelo) {
                posYActual = static_cast<double>(pieY - e.alto);
                e.setVelocidad(e.getVx(), 0.0);
                e.enSuelo = true;
                break;
            }
        }
        posYActual = candY;
    }

    e.setPosicion(posXActual, posYActual);

    if (e.getY() > m_escenario.alto()) {
        spawnEnemigo(idx, static_cast<double>(m_escenario.ancho() - 120));
        return;
    }

    const bool dirAnterior = e.mirandoIzquierda;
    if (dirX < -0.01) {
        e.mirandoIzquierda = true;
    } else if (dirX > 0.01) {
        e.mirandoIzquierda = false;
    }

    if (!m_spriteBaseEnemigo.isNull() && (e.frame.isNull() || e.mirandoIzquierda != dirAnterior)) {
        e.frame = !e.mirandoIzquierda
                      ? m_spriteBaseEnemigo.transformed(QTransform().scale(-1.0, 1.0))
                      : m_spriteBaseEnemigo;
    }

    // Interaccion 1: empuje y dano a Spider-Man
    if (percepcion.colisionaConSpider && m_invencibilidadSpider <= 0.0) {
        m_vidasSpider = qMax(0, m_vidasSpider - 1);
        m_invencibilidadSpider = 1.2;

        const double empDir = (m_spiderX < e.getX()) ? -1.0 : 1.0;
        aplicarEmpujeSpider(empDir * 340.0, -270.0);

        if (m_vidasSpider <= 0) {
            m_estado = EstadoNivel::Derrota;
            return;
        }
    }

    // Interaccion 2: dano al Palacio al alcanzar la zona izquierda
    if (percepcion.cercaDelPalacio && m_cooldownDanoPalacio <= 0.0) {
        m_cooldownDanoPalacio = 1.5;
        m_integridadPalacio = qMax(0, m_integridadPalacio - 10);
    }
}

void EscenaNivel2::actualizarEnemigos(double dt)
{
    if (m_escenario.mapaColision().isNull()) {
        return;
    }

    if (m_cooldownDanoPalacio > 0.0) {
        m_cooldownDanoPalacio = qMax(0.0, m_cooldownDanoPalacio - dt);
    }
    if (m_invencibilidadSpider > 0.0) {
        m_invencibilidadSpider = qMax(0.0, m_invencibilidadSpider - dt);
    }

    gestionarOleadasEnemigos(dt);

    const double radioDeteccionBase = 260.0;
    const QRectF rectSpider(m_spiderX, m_spiderY, m_anchoSpider, m_altoSpider);

    for (int idx = 0; idx < m_enemigos.size(); ++idx) {
        EnemigoAgente &e = m_enemigos[idx];

        if (!e.estaActiva()) {
            e.actualizarLogica(dt);
            continue;
        }

        e.actualizarLogica(dt);

        const double radioAlertaEfectivo = radioDeteccionBase + e.bonusAlertaAprendido;
        const PercepcionAgente percepcion = percibirAgente(e, rectSpider, radioAlertaEfectivo);

        double dirX = 0.0;
        double velDeseada = 0.0;
        razonarAgente(idx, e, percepcion, dt, dirX, velDeseada);
        actuarAgente(idx, e, percepcion, rectSpider, dirX, velDeseada, dt);

        if (m_estado != EstadoNivel::Jugando) {
            return;
        }
    }
}

void EscenaNivel2::dibujarEnemigos(QPainter &painter, double escala, int offsetX, int altoVentana) const
{
    Q_UNUSED(altoVentana);

    for (const EnemigoAgente &e : m_enemigos) {
        if (!e.estaActiva()) {
            continue;
        }

        const int screenX = offsetX + static_cast<int>((e.getX() - m_camaraX) * escala);
        const int screenY = static_cast<int>(e.getY() * escala);
        const int screenW = qMax(18, static_cast<int>(e.ancho * escala));
        const int screenH = qMax(26, static_cast<int>(e.alto * escala));
        const QRect destino(screenX, screenY, screenW, screenH);

        if (!e.frame.isNull()) {
            painter.drawPixmap(destino, e.frame);
            if (e.tiempoRalentizado > 0.0) {
                painter.save();
                painter.fillRect(destino, QColor(80, 190, 255, 95));
                painter.restore();
            }
        } else {
            painter.setBrush(e.tiempoRalentizado > 0.0 ? QColor(80, 170, 240) : QColor(40, 40, 60));
            painter.drawRect(destino);
        }
    }
}

void EscenaNivel2::dibujar(QPainter &painter, double escala, int offsetX, int anchoMundoVisible, int altoVentana)
{
    if (m_invencibilidadSpider > 0.0 && static_cast<int>(m_invencibilidadSpider * 10.0) % 2 == 0) {
        QPixmap respaldo = m_frameActualSpider;
        m_frameActualSpider = QPixmap();
        EscenaBase::dibujar(painter, escala, offsetX, anchoMundoVisible, altoVentana);
        m_frameActualSpider = respaldo;
    } else {
        EscenaBase::dibujar(painter, escala, offsetX, anchoMundoVisible, altoVentana);
    }

    dibujarEnemigos(painter, escala, offsetX, altoVentana);
    dibujarTelaranas(painter, escala, offsetX);
}

void EscenaNivel2::dibujarHUD(QPainter &painter, int anchoVentana, int altoVentana, int puntuacionTotal) const
{
    Q_UNUSED(altoVentana);
    painter.save();

    int activos = 0;
    for (const EnemigoAgente &e : m_enemigos) {
        if (e.estaActiva()) ++activos;
    }

    const int barX = anchoVentana - 220;
    const int barY = 38;
    const int barAncho = 195;
    const int barAlto = 12;
    const double ratioIntegridad = qBound(0.0, m_integridadPalacio / 100.0, 1.0);

    painter.save();
    painter.setPen(QPen(Qt::white, 1.5));
    painter.setBrush(QColor(30, 30, 40, 200));
    painter.drawRect(barX, barY, barAncho, barAlto);

    QColor colorBarra = QColor(70, 210, 120);
    if (m_integridadPalacio <= 30) {
        colorBarra = QColor(235, 65, 65);
    } else if (m_integridadPalacio <= 65) {
        colorBarra = QColor(245, 185, 55);
    }

    painter.setPen(Qt::NoPen);
    painter.setBrush(colorBarra);
    painter.drawRect(barX + 1, barY + 1,
                     static_cast<int>((barAncho - 2) * ratioIntegridad),
                     barAlto - 2);
    painter.restore();

    painter.setPen(Qt::white);
    painter.setFont(QFont("Arial", 11, QFont::Bold));
    painter.drawText(20, 28, QString("%1  |  Enemigos: %2  |  2 disparos = eliminar").arg(nombreNivel()).arg(activos));
    painter.drawText(anchoVentana - 520, 28,
                     QString("Vidas: %1  |  Puntos: %2  |  Palacio: %3%  |  Tiempo: %4s")
                         .arg(m_vidasSpider)
                         .arg(puntuacionTotal)
                         .arg(m_integridadPalacio)
                         .arg(static_cast<int>(m_tiempoRestante)));

    painter.restore();
}

void EscenaNivel2::dibujarTelaranas(QPainter &painter, double escala, int offsetX) const
{
    for (const TelaranaProyectil &w : m_telaranas) {
        if (!w.activa) {
            continue;
        }

        const int screenX = offsetX + static_cast<int>((w.x - m_camaraX) * escala);
        const int screenY = static_cast<int>(w.y * escala);
        const int screenW = qMax(16, static_cast<int>(w.ancho * escala));
        const int screenH = qMax(16, static_cast<int>(w.alto * escala));

        if (m_tieneSpriteTelaranaValido && !m_spriteTelarana.isNull()) {
            painter.drawPixmap(QRect(screenX, screenY, screenW, screenH), m_spriteTelarana);
        } else {
            painter.save();
            painter.setPen(QPen(Qt::white, 2));
            const int cx = screenX + screenW / 2;
            const int cy = screenY + screenH / 2;
            const int r = qMin(screenW, screenH) / 2;
            painter.drawEllipse(QPoint(cx, cy), r, r);
            painter.drawLine(cx - r, cy, cx + r, cy);
            painter.drawLine(cx, cy - r, cx, cy + r);
            painter.restore();
        }
    }
}

void EscenaNivel2::actualizar(double dt, const QSet<int> &teclasActivas, int anchoMundoVisible, int altoVentana)
{
    Q_UNUSED(altoVentana);

    if (teclasActivas.contains(Qt::Key_J) ||
        teclasActivas.contains(Qt::Key_E) ||
        teclasActivas.contains(Qt::Key_Control)) {
        dispararTelarana();
    }

    avanzarSpiderYColisiones(dt, teclasActivas);
    actualizarCamara(anchoMundoVisible); // Vista fija: m_camaraX = 0
    actualizarTelaranas(dt);
    actualizarEnemigos(dt);

    if (m_estado != EstadoNivel::Jugando) {
        return;
    }

    if (m_integridadPalacio <= 0 || m_vidasSpider <= 0) {
        m_estado = EstadoNivel::Derrota;
        return;
    }

    m_tiempoRestante -= dt;
    if (m_tiempoRestante <= 0.0) {
        m_tiempoRestante = 0.0;
        m_puntosGanados += 1000;
        m_estado = EstadoNivel::Victoria;
    }
}
