#include "spiderman.h"
#include <QDebug>
#include <QImage>
#include <QTransform>
#include <QtMath>
#include <stdexcept>

SpiderMan::SpiderMan(QObject *parent)
    : QObject(parent)
    , EntidadBase(150.0, 500.0, 1.5, 100)
    , m_spriteSheet(nullptr)
    , m_timerAnimacion(new QTimer(this))
    , m_mirandoDerecha(true)
    , m_enSuelo(false)
    , m_coyoteFrames(0)
    , m_velocidadBase(260.0)
    , m_gravedadBase(980.0)
    , m_impulsoSaltoBase(-460.0)
{
    try {
        m_spriteSheet = new SpriteSheet(":/sprites/spider.jpg", 2);
        m_spriteSheet->configurarTamanoCuadro(32, 40);
        m_spriteSheet->agregarAnimacion(QRect(0, 0, 128, 40), 4);   // Animacion 0: stand/idle
        m_spriteSheet->agregarAnimacion(QRect(0, 48, 256, 40), 8);  // Animacion 1: running
    } catch (const std::exception &ex) {
        qWarning() << "Excepcion en SpiderMan:" << ex.what();
        delete m_spriteSheet;
        m_spriteSheet = nullptr;
    }

    connect(m_timerAnimacion, &QTimer::timeout, this, &SpiderMan::avanzarAnimacion);
    m_timerAnimacion->start(90);
    avanzarAnimacion();
}

SpiderMan::~SpiderMan()
{
    delete m_spriteSheet;
    m_spriteSheet = nullptr;
}

void SpiderMan::actualizarLogica(double dt)
{
    if (!m_activa || dt <= 0.0) return;

    m_x += m_vx * dt;

    if (!m_enSuelo) {
        m_vy += m_gravedadBase * dt;
        m_y += m_vy * dt;
        if (m_coyoteFrames > 0) {
            --m_coyoteFrames;
        }
    } else {
        m_coyoteFrames = MAX_COYOTE_FRAMES;
    }
}

void SpiderMan::recibirDano(int cantidad)
{
    if (!m_activa || cantidad <= 0) return;

    EntidadBase::recibirDano(cantidad);
    if (!m_activa) {
        emit jugadorMurio();
    }
}

void SpiderMan::moverIzquierda()
{
    m_mirandoDerecha = false;
    m_vx = -m_velocidadBase;
}

void SpiderMan::moverDerecha()
{
    m_mirandoDerecha = true;
    m_vx = m_velocidadBase;
}

void SpiderMan::detenerHorizontal()
{
    m_vx = 0.0;
}

void SpiderMan::saltar()
{
    if (m_coyoteFrames <= 0) return;

    m_vy = m_impulsoSaltoBase;
    m_enSuelo = false;
    m_coyoteFrames = 0;
}

void SpiderMan::avanzarAnimacion()
{
    if (!m_spriteSheet) return;

    unsigned int anim = (qAbs(m_vx) > 0.1) ? 1u : 0u;
    QPixmap cuadro = m_spriteSheet->obtenerCuadroAnimado(anim);
    if (cuadro.isNull()) return;

    cuadro = limpiarFondoVerde(cuadro);
    if (!m_mirandoDerecha) {
        cuadro = cuadro.transformed(QTransform().scale(-1, 1));
    }
    m_frameActual = cuadro;
}

QPixmap SpiderMan::limpiarFondoVerde(const QPixmap &cuadro) const
{
    QImage img = cuadro.toImage().convertToFormat(QImage::Format_ARGB32);
    for (int y = 0; y < img.height(); ++y) {
        for (int x = 0; x < img.width(); ++x) {
            QColor c = img.pixelColor(x, y);
            if (c.green() > 170 && c.red() < 110 && c.blue() < 110) {
                img.setPixelColor(x, y, Qt::transparent);
            }
        }
    }
    return QPixmap::fromImage(img);
}
