#include "escenanivel1.h"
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
        c.indiceFrame = 0;

        if (c.tipoSprite < m_framesCiudadanos.size() && !m_framesCiudadanos[c.tipoSprite].isEmpty()) {
            QPixmap f = m_framesCiudadanos[c.tipoSprite][0];
            c.frame = (c.dirPatrulla < 0) ? f.transformed(QTransform().scale(-1.0, 1.0)) : f;
        }
        m_ciudadanos.append(c);
    }
}

void EscenaNivel1::inicializar()
{
    m_estado = EstadoNivel::Jugando;
    m_puntosGanados = 0;
    m_tiempoRestante = 180.0;

    if (!m_escenario.cargarNivelPorNumero(1)) {
        throw std::runtime_error("No se pudo cargar el Nivel 1.");
    }

    posicionarSpiderEnInicio();
    inicializarSpritesCiudadanos();
    inicializarCiudadanos();
}

void EscenaNivel1::actualizarCiudadanos(double dt)
{
    if (m_escenario.mapaColision().isNull()) {
        return;
    }

    const QRectF rectSpider(m_spiderX, m_spiderY, m_anchoSpider, m_altoSpider);
    const double limiteDer = static_cast<double>(qMax(0, m_escenario.ancho() - 36));

    for (Ciudadano &c : m_ciudadanos) {
        if (!c.estaActiva()) {
            continue;
        }

        c.actualizarLogica(dt);

        if (!c.enSuelo) {
            const double nuevaY = c.getY() + 260.0 * dt;
            const int pieY = static_cast<int>(nuevaY + c.alto);
            const int centroX = static_cast<int>(c.getX() + c.ancho * 0.5);

            if (pieY < m_escenario.alto() &&
                (m_escenario.esSuelo(centroX, pieY) || m_escenario.esPared(centroX, pieY))) {
                c.setPosicion(c.getX(), static_cast<double>(pieY - c.alto));
                c.enSuelo = true;
            } else {
                c.setPosicion(c.getX(), nuevaY);
            }
        } else {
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

void EscenaNivel1::dibujar(QPainter &painter, double escala, int offsetX, int anchoMundoVisible, int altoVentana)
{
    EscenaBase::dibujar(painter, escala, offsetX, anchoMundoVisible, altoVentana);
    dibujarCiudadanos(painter, escala, offsetX);
}

void EscenaNivel1::dibujarHUD(QPainter &painter, int anchoVentana, int altoVentana, int puntuacionTotal) const
{
    Q_UNUSED(altoVentana);
    painter.save();

    const int totalSeg = static_cast<int>(m_tiempoRestante);
    const int minutos = totalSeg / 60;
    const int segundos = totalSeg % 60;

    painter.setPen(Qt::white);
    painter.setFont(QFont("Arial", 11, QFont::Bold));
    painter.drawText(20, 28,
                     QString("%1  |  Rescatados: %2 / %3")
                         .arg(nombreNivel())
                         .arg(m_ciudadanosRescatados)
                         .arg(m_ciudadanos.size()));
    painter.drawText(anchoVentana - 360, 28,
                     QString("Puntos: %1  |  Tiempo: %2:%3")
                         .arg(puntuacionTotal + m_puntosGanados)
                         .arg(minutos, 2, 10, QChar('0'))
                         .arg(segundos, 2, 10, QChar('0')));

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

    actualizarCiudadanos(dt);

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
