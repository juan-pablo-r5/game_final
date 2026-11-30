#ifndef SPIDERMAN_H
#define SPIDERMAN_H

#include "entidadbase.h"
#include "spritesheet.h"
#include <QObject>
#include <QPixmap>
#include <QRectF>
#include <QTimer>

class SpiderMan : public QObject, public EntidadBase
{
    Q_OBJECT

public:
    explicit SpiderMan(QObject *parent = nullptr);
    ~SpiderMan() override;

    void actualizarLogica(double dt) override;
    void recibirDano(int cantidad) override;

    // Controles y acciones
    void moverIzquierda();
    void moverDerecha();
    void detenerHorizontal();
    void saltar();

    QPixmap frameActual() const { return m_frameActual; }
    bool estaEnSuelo() const { return m_enSuelo; }

signals:
    void jugadorMurio();

private slots:
    void avanzarAnimacion();

private:
    SpriteSheet *m_spriteSheet;
    QTimer *m_timerAnimacion;
    QPixmap m_frameActual;

    bool m_mirandoDerecha;
    bool m_enSuelo;
    int m_coyoteFrames;
    static constexpr int MAX_COYOTE_FRAMES = 6;

    double m_velocidadBase;
    double m_gravedadBase;
    double m_impulsoSaltoBase;

    QPixmap limpiarFondoVerde(const QPixmap &cuadro) const;
};

#endif // SPIDERMAN_H
