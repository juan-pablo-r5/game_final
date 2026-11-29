#ifndef SPIDERMAN_H
#define SPIDERMAN_H

#include "entidadbase.h"
#include "spritesheet.h"
#include <QAudioOutput>
#include <QGraphicsPixmapItem>
#include <QGraphicsRectItem>
#include <QMediaPlayer>
#include <QObject>
#include <QTimer>

class SpiderMan : public QObject, public QGraphicsPixmapItem, public EntidadBase
{
    Q_OBJECT

public:
    explicit SpiderMan(QGraphicsItem *parent = nullptr);
    ~SpiderMan() override;

    void actualizarLogica(double dt) override;
    void recibirDano(int cantidad) override;

    // Controles y acciones
    void moverIzquierda();
    void moverDerecha();
    void detenerHorizontal();
    void saltar();
    void reproducirSonidoRed();

    QRectF getHitboxEscena() const;
    void actualizarFisicaPlataformas();

signals:
    void jugadorMurio();

private slots:
    void avanzarAnimacion();

private:
    SpriteSheet *m_spriteSheet;
    QGraphicsRectItem *m_hitbox;
    QTimer *m_timerAnimacion;

    QMediaPlayer *m_sonidoAccion;
    QAudioOutput *m_salidaAudio;

    bool m_mirandoDerecha;
    bool m_enSuelo;
    int m_coyoteFrames;
    static constexpr int MAX_COYOTE_FRAMES = 6;

    double m_velocidadBase;
    double m_gravedadBase;
    double m_impulsoSaltoBase;

    void sincronizarPosicionGrafica();
    QPixmap limpiarFondoVerde(const QPixmap &cuadro) const;
};

#endif // SPIDERMAN_H
