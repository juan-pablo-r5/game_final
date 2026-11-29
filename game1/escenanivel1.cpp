#include "escenanivel1.h"
#include <QColor>
#include <QDebug>
#include <QFont>
#include <QImage>
#include <QRectF>
#include <QStringList>
#include <QTransform>
#include <stdexcept>

EscenaNivel1::~EscenaNivel1()
{
    qDeleteAll(m_sheetsCiudadanos);
    m_sheetsCiudadanos.clear();
    if (m_musicaNivel1) {
        m_musicaNivel1->stop();
        delete m_musicaNivel1;
        m_musicaNivel1 = nullptr;
    }
    if (m_audioNivel1) {
        delete m_audioNivel1;
        m_audioNivel1 = nullptr;
    }
}

void EscenaNivel1::inicializarSpritesCiudadanos()
{
    qDeleteAll(m_sheetsCiudadanos);
    m_sheetsCiudadanos.clear();
    m_framesCiudadanos.clear();

    const QStringList rutas = {
        ":/sprites/ciudadano1.png",
        ":/sprites/ciudadano2.png",
        ":/sprites/ciudadano3.png"
    };

    for (const QString &ruta : rutas) {
        QImage img(ruta);
        QVector<QPixmap> framesTipo;

        if (img.isNull()) {
            qWarning() << "No se pudo cargar" << ruta;
            m_sheetsCiudadanos.append(nullptr);
            m_framesCiudadanos.append(framesTipo);
            continue;
        }

        img = img.convertToFormat(QImage::Format_ARGB32);
        SpriteSheet *sheet = new SpriteSheet(ruta, 1);

        int inicioX = -1;
        for (int x = 0; x <= img.width(); ++x) {
            bool columnaConPixeles = false;

            if (x < img.width()) {
                for (int y = 0; y < img.height(); ++y) {
                    if (qAlpha(img.pixel(x, y)) > 20) {
                        columnaConPixeles = true;
                        break;
                    }
                }
            }

            if (columnaConPixeles && inicioX < 0) {
                inicioX = x;
            } else if (!columnaConPixeles && inicioX >= 0) {
                const int anchoFrame = x - inicioX;
                if (anchoFrame >= 6) {
                    sheet->configurarTamanoCuadro(anchoFrame, img.height());
                    QPixmap cuadro = sheet->obtenerImagenFija(QRect(inicioX, 0, anchoFrame, img.height()), false);
                    if (!cuadro.isNull()) {
                        framesTipo.append(cuadro);
                    }
                }
                inicioX = -1;
            }
        }

        if (framesTipo.size() > 1) {
            framesTipo.removeFirst();
        }

        m_sheetsCiudadanos.append(sheet);
        m_framesCiudadanos.append(framesTipo);
    }
}

void EscenaNivel1::inicializarCiudadanos()
{
    m_ciudadanos.clear();
    m_ciudadanosRescatados = 0;

    const double anchoMapa = static_cast<double>(qMax(800, m_escenario.ancho()));
    const QVector<double> posicionesX = {
        anchoMapa * 0.16,
        anchoMapa * 0.28,
        anchoMapa * 0.40,
        anchoMapa * 0.53,
        anchoMapa * 0.66,
        anchoMapa * 0.79,
        anchoMapa * 0.90
    };

    for (int i = 0; i < posicionesX.size(); ++i) {
        Ciudadano c;
        c.tipoSprite = i % 3;
        c.setActiva(true);
        c.setPosicion(posicionesX[i], 60.0);
        c.dirPatrulla = (i % 2 == 0) ? 1 : -1;
        c.velocidadX = 48.0 + (i % 3) * 10.0;
        c.velocidadY = 0.0;
        c.indiceFrame = 0;

        if (c.tipoSprite < m_framesCiudadanos.size() && !m_framesCiudadanos[c.tipoSprite].isEmpty()) {
            QPixmap f = m_framesCiudadanos[c.tipoSprite][0];
            c.frame = (c.dirPatrulla < 0) ? f.transformed(QTransform().scale(-1.0, 1.0)) : f;
        }
        m_ciudadanos.append(c);
    }
}

void EscenaNivel1::inicializarSpritesLlamas()
{
    m_framesLlama.clear();

    QImage img(":/sprites/llamas.jpg");
    if (img.isNull()) {
        qWarning() << "No se pudo cargar :/sprites/llamas.jpg";
        return;
    }

    img = img.convertToFormat(QImage::Format_ARGB32);
    for (int y = 0; y < img.height(); ++y) {
        for (int x = 0; x < img.width(); ++x) {
            const QColor c = img.pixelColor(x, y);
            // Elimina fondo oscuro/negro manteniendo llamas naranjas/amarillas
            if (c.red() < 40 && c.green() < 40 && c.blue() < 40) {
                img.setPixelColor(x, y, Qt::transparent);
            }
        }
    }

    const int mitadAlto = img.height() / 2;
    if (mitadAlto > 0) {
        QPixmap frame0 = QPixmap::fromImage(img.copy(0, 0, img.width(), mitadAlto));
        QPixmap frame1 = QPixmap::fromImage(img.copy(0, mitadAlto, img.width(), img.height() - mitadAlto));
        if (!frame0.isNull()) m_framesLlama.append(frame0);
        if (!frame1.isNull()) m_framesLlama.append(frame1);
    }
}

void EscenaNivel1::inicializarLlamas()
{
    m_llamas.clear();
    m_tiempoRalentizado = 0.0;
    m_tiempoAnimLlama = 0.0;
    m_indiceFrameLlama = 0;

    if (m_escenario.mapaColision().isNull()) {
        return;
    }

    const double anchoMapa = static_cast<double>(qMax(800, m_escenario.ancho()));
    const QVector<double> posicionesX = {
        anchoMapa * 0.20,
        anchoMapa * 0.47,
        anchoMapa * 0.73
    };

    for (double px : posicionesX) {
        ZonaLlama llama;
        llama.x = px;
        llama.y = 80.0;

        const int xCheck = qBound(0, static_cast<int>(llama.x + llama.ancho * 0.5), m_escenario.ancho() - 1);
        for (int y = 40; y < m_escenario.alto(); ++y) {
            if (m_escenario.esSuelo(xCheck, y) || m_escenario.esPared(xCheck, y)) {
                llama.y = static_cast<double>(y - llama.alto);
                break;
            }
        }
        m_llamas.append(llama);
    }
}

void EscenaNivel1::inicializar()
{
    m_estado = EstadoNivel::Jugando;
    m_puntosGanados = 0;
    m_tiempoRestante = 180.0;
    m_ciudadanosRescatados = 0;

    if (!m_escenario.cargarNivelPorNumero(1)) {
        throw std::runtime_error("No se pudo cargar el Nivel 1.");
    }
    if (!m_musicaNivel1) {
        m_musicaNivel1 = new QMediaPlayer();
        m_audioNivel1 = new QAudioOutput();
        m_musicaNivel1->setAudioOutput(m_audioNivel1);
        m_musicaNivel1->setSource(QUrl("qrc:/sounds/nivel1_music.mp3"));
        m_musicaNivel1->setLoops(QMediaPlayer::Infinite);
        m_audioNivel1->setVolume(0.55f);
        QObject::connect(m_musicaNivel1, &QMediaPlayer::errorOccurred,
                         [](QMediaPlayer::Error error, const QString &msg) {
                             qWarning() << "Error musica Nivel 1:" << error << msg;
                         });
    }
    if (m_musicaNivel1->playbackState() != QMediaPlayer::PlayingState) {
        m_musicaNivel1->play();
    }

    posicionarSpiderEnInicio();
    inicializarSpritesCiudadanos();
    inicializarCiudadanos();
    inicializarSpritesLlamas();
    inicializarLlamas();
}

void EscenaNivel1::actualizarCiudadanos(double dt)
{
    if (m_escenario.mapaColision().isNull()) {
        return;
    }

    const double sx = m_spider ? m_spider->getX() : m_spiderX;
    const double sy = m_spider ? m_spider->getY() : m_spiderY;
    const QRectF rectSpider(sx, sy, m_anchoSpider, m_altoSpider);
    const double limiteDer = static_cast<double>(qMax(0, m_escenario.ancho() - 36));

    for (Ciudadano &c : m_ciudadanos) {
        if (!c.estaActiva()) {
            continue;
        }

        c.actualizarLogica(dt);

        if (!c.enSuelo) {
            double cx = c.getX();
            double cy = c.getY();
            double cvx = 0.0;
            FisicasParametrizables::avanzarMovimientoParabolico(cx, cy, cvx, c.velocidadY, 520.0, dt);

            const int pieY = static_cast<int>(cy + c.alto);
            const int centroX = static_cast<int>(cx + c.ancho * 0.5);

            if (pieY < m_escenario.alto() &&
                (m_escenario.esSuelo(centroX, pieY) || m_escenario.esPared(centroX, pieY))) {
                c.setPosicion(cx, static_cast<double>(pieY - c.alto));
                c.velocidadY = 0.0;
                c.enSuelo = true;
            } else {
                c.setPosicion(cx, cy);
            }
        } else {
            c.velocidadY = 0.0;
            const int centroXActual = static_cast<int>(c.getX() + c.ancho * 0.5);
            const int pieYActual = static_cast<int>(c.getY() + c.alto + 3);
            if (pieYActual < m_escenario.alto() - 10 &&
                !m_escenario.esSuelo(centroXActual, pieYActual) &&
                !m_escenario.esPared(centroXActual, pieYActual)) {
                c.enSuelo = false;
            } else {
                const double candX = c.getX() + c.dirPatrulla * c.velocidadX * dt;
                const int xCheck = (c.dirPatrulla > 0)
                                       ? static_cast<int>(candX + c.ancho + 2)
                                       : static_cast<int>(candX - 2);
                const int yTop = static_cast<int>(c.getY() + 6);
                const int yMid = static_cast<int>(c.getY() + c.alto * 0.5);
                const int yBot = static_cast<int>(c.getY() + c.alto - 6);

                const bool fueraBorde = (candX <= 12.0 || candX >= limiteDer);
                const bool chocaObstaculo =
                    m_escenario.esPared(xCheck, yTop) ||
                    m_escenario.esPared(xCheck, yMid) ||
                    m_escenario.esPared(xCheck, yBot) ||
                    m_escenario.esSuelo(xCheck, yBot);

                if (fueraBorde || chocaObstaculo) {
                    c.dirPatrulla *= -1;
                } else {
                    c.setPosicion(candX, c.getY());
                }
            }
        }

        if (c.tiempoAnim >= 0.11) {
            c.tiempoAnim = 0.0;
            if (c.tipoSprite < m_framesCiudadanos.size() && !m_framesCiudadanos[c.tipoSprite].isEmpty()) {
                const auto &lista = m_framesCiudadanos[c.tipoSprite];
                c.indiceFrame = (c.indiceFrame + 1) % lista.size();
                QPixmap f = lista[c.indiceFrame];
                c.frame = (c.dirPatrulla < 0) ? f.transformed(QTransform().scale(-1.0, 1.0)) : f;
            }
        }

        const QRectF rectCiudadano(c.getX(), c.getY(), c.ancho, c.alto);
        if (rectSpider.intersects(rectCiudadano)) {
            c.setActiva(false);
            ++m_ciudadanosRescatados;
            m_puntosGanados += 150;
        }
    }
}

void EscenaNivel1::actualizarLlamas(double dt)
{
    if (!m_framesLlama.isEmpty()) {
        m_tiempoAnimLlama += dt;
        if (m_tiempoAnimLlama >= 0.12) {
            m_tiempoAnimLlama = 0.0;
            m_indiceFrameLlama = (m_indiceFrameLlama + 1) % m_framesLlama.size();
        }
    }

    if (m_tiempoRalentizado > 0.0) {
        m_tiempoRalentizado = qMax(0.0, m_tiempoRalentizado - dt);

        // Calcula velocidad frenada con friccion/ralentizacion y aplica friccion lineal adicional
        const double vxRalentizada = FisicasParametrizables::calcularVelocidadRalentizada(
            m_vx, 0.25, m_vx, 18.0, dt);
        double vxFinal = vxRalentizada;
        FisicasParametrizables::aplicarFriccionLineal(vxFinal, 140.0, dt, 15.0);

        m_spiderX += (vxFinal - m_vx) * dt;
        m_vx = vxFinal;
        if (m_spider) {
            m_spider->setPosicion(m_spiderX, m_spiderY);
            m_spider->setVelocidad(m_vx, m_vy);
        }
    }

    const double sx = m_spider ? m_spider->getX() : m_spiderX;
    const double sy = m_spider ? m_spider->getY() : m_spiderY;
    const QRectF rectSpider(sx, sy, m_anchoSpider, m_altoSpider);
    const double centroSpiderX = sx + m_anchoSpider * 0.5;
    const double centroSpiderY = sy + m_altoSpider * 0.5;

    for (ZonaLlama &llama : m_llamas) {
        if (llama.cooldown > 0.0) {
            llama.cooldown = qMax(0.0, llama.cooldown - dt);
        }

        const QRectF rectLlama(llama.x + 6.0, llama.y + 6.0, llama.ancho - 12.0, llama.alto - 6.0);
        if (llama.cooldown <= 0.0 && rectSpider.intersects(rectLlama)) {
            llama.cooldown = 1.25;
            m_tiempoRalentizado = 2.5;

            if (m_spider) {
                m_spider->recibirDano(15);
            }

            const double centroLlamaX = llama.x + llama.ancho * 0.5;
            const double centroLlamaY = llama.y + llama.alto * 0.5;
            const double masaSpider = m_spider ? m_spider->getMasa() : 1.5;
            const QPointF impulso = FisicasParametrizables::calcularImpulsoOndaChoque(
                QPointF(centroLlamaX, centroLlamaY),
                QPointF(centroSpiderX, centroSpiderY),
                110.0,
                320.0,
                masaSpider);
            aplicarEmpujeSpider(impulso.x(), impulso.y() - 96.0);
        }
    }
}

void EscenaNivel1::dibujarCiudadanos(QPainter &painter, double escala, int offsetX) const
{
    for (const Ciudadano &c : m_ciudadanos) {
        if (!c.estaActiva()) {
            continue;
        }

        const int screenX = offsetX + static_cast<int>((c.getX() - m_camaraX) * escala);
        const int screenY = static_cast<int>(c.getY() * escala);
        const int screenW = qMax(18, static_cast<int>(c.ancho * escala));
        const int screenH = qMax(26, static_cast<int>(c.alto * escala));
        const QRect destino(screenX, screenY, screenW, screenH);

        if (!c.frame.isNull()) {
            painter.drawPixmap(destino, c.frame);
        } else {
            painter.setBrush(QColor(60, 180, 255));
            painter.drawRect(destino);
        }
    }
}

void EscenaNivel1::dibujarLlamas(QPainter &painter, double escala, int offsetX) const
{
    const QPixmap frameActual = (!m_framesLlama.isEmpty() && m_indiceFrameLlama < m_framesLlama.size())
                                    ? m_framesLlama[m_indiceFrameLlama]
                                    : QPixmap();

    for (const ZonaLlama &llama : m_llamas) {
        const int screenX = offsetX + static_cast<int>((llama.x - m_camaraX) * escala);
        const int screenY = static_cast<int>(llama.y * escala);
        const int screenW = qMax(20, static_cast<int>(llama.ancho * escala));
        const int screenH = qMax(18, static_cast<int>(llama.alto * escala));
        const QRect destino(screenX, screenY, screenW, screenH);

        if (!frameActual.isNull()) {
            painter.drawPixmap(destino, frameActual);
        } else {
            painter.setBrush(QColor(255, 110, 20, 190));
            painter.drawRect(destino);
        }
    }
}

void EscenaNivel1::dibujar(QPainter &painter, double escala, int offsetX, int anchoMundoVisible, int altoVentana)
{
    EscenaBase::dibujar(painter, escala, offsetX, anchoMundoVisible, altoVentana);
    dibujarLlamas(painter, escala, offsetX);
    dibujarCiudadanos(painter, escala, offsetX);
}

void EscenaNivel1::dibujarHUD(QPainter &painter, int anchoVentana, int altoVentana, int puntuacionTotal) const
{
    Q_UNUSED(altoVentana);
    painter.save();

    const int totalSeg = static_cast<int>(m_tiempoRestante);
    const int minutos = totalSeg / 60;
    const int segundos = totalSeg % 60;
    const int vidaSpider = m_spider ? m_spider->getVida() : 100;

    painter.setPen(Qt::white);
    painter.setFont(QFont("Arial", 11, QFont::Bold));
    painter.drawText(20, 28,
                     QString("%1  |  Rescatados: %2 / %3  |  Vida: %4")
                         .arg(nombreNivel())
                         .arg(m_ciudadanosRescatados)
                         .arg(m_ciudadanos.size())
                         .arg(vidaSpider));
    painter.drawText(anchoVentana - 360, 28,
                     QString("Puntos: %1  |  Tiempo: %2:%3")
                         .arg(puntuacionTotal + m_puntosGanados)
                         .arg(minutos, 2, 10, QChar('0'))
                         .arg(segundos, 2, 10, QChar('0')));

    if (m_tiempoRalentizado > 0.0) {
        painter.setPen(QColor(255, 185, 60));
        painter.drawText(20, 52, QString("RALENTIZADO POR LLAMAS (%1s)").arg(m_tiempoRalentizado, 0, 'f', 1));
    }

    painter.restore();
}

void EscenaNivel1::actualizar(double dt, const QSet<int> &teclasActivas, int anchoMundoVisible, int altoVentana)
{
    Q_UNUSED(altoVentana);

    avanzarSpiderYColisiones(dt, teclasActivas);
    actualizarCamara(anchoMundoVisible);

    if (m_estado != EstadoNivel::Jugando) {
        return;
    }

    actualizarLlamas(dt);
    actualizarCiudadanos(dt);

    if (m_spider && !m_spider->estaActiva()) {
        m_estado = EstadoNivel::Derrota;
        return;
    }

    if (!m_ciudadanos.isEmpty() && m_ciudadanosRescatados >= m_ciudadanos.size()) {
        m_puntosGanados += 300;
        m_estado = EstadoNivel::Victoria;
        return;
    }

    m_tiempoRestante -= dt;
    if (m_tiempoRestante <= 0.0) {
        m_tiempoRestante = 0.0;
        m_estado = EstadoNivel::Derrota;
    }
}
