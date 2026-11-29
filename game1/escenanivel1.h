#ifndef ESCENANIVEL1_H
#define ESCENANIVEL1_H

#include "escenabase.h"
#include "entidadbase.h"
#include "fisicas.h"
#include "spritesheet.h"
#include <QPixmap>
#include <QVector>
#include <QMediaPlayer>
#include <QAudioOutput>

class EscenaNivel1 : public EscenaBase
{
public:
    EscenaNivel1() = default;
    ~EscenaNivel1() override;

    void inicializar() override;
    void actualizar(double dt, const QSet<int> &teclasActivas, int anchoMundoVisible, int altoVentana) override;
    void dibujar(QPainter &painter, double escala, int offsetX, int anchoMundoVisible, int altoVentana) override;
    void dibujarHUD(QPainter &painter, int anchoVentana, int altoVentana, int puntuacionTotal) const override;

    bool tieneScrollHorizontal() const override { return true; }
    QPointF posicionInicialSpider() const override { return QPointF(100.0, 50.0); }
    QString nombreNivel() const override { return "Nivel 1: El Bogotazo"; }

private:
    struct Ciudadano : public EntidadBase
    {
        Ciudadano()
            : EntidadBase(0.0, 60.0, 1.0, 1)
        {
        }

        void actualizarLogica(double dt) override
        {
            tiempoAnim += dt;
        }

        int tipoSprite = 0;
        int ancho = 35;
        int alto = 50;
        int dirPatrulla = 1;
        double velocidadX = 55.0;
        double velocidadY = 0.0;
        bool enSuelo = false;
        double tiempoAnim = 0.0;
        int indiceFrame = 0;
        QPixmap frame;
    };

    struct ZonaLlama
    {
        double x = 0.0;
        double y = 0.0;
        int ancho = 56;
        int alto = 38;
        double cooldown = 0.0;
    };

    void inicializarSpritesCiudadanos();
    void inicializarCiudadanos();
    void inicializarSpritesLlamas();
    void inicializarLlamas();

    void actualizarCiudadanos(double dt);
    void actualizarLlamas(double dt);

    void dibujarCiudadanos(QPainter &painter, double escala, int offsetX) const;
    void dibujarLlamas(QPainter &painter, double escala, int offsetX) const;

    double m_tiempoRestante = 180.0; // 3 minutos
    int m_ciudadanosRescatados = 0;

    double m_tiempoRalentizado = 0.0;
    double m_tiempoAnimLlama = 0.0;
    int m_indiceFrameLlama = 0;

    QVector<SpriteSheet*> m_sheetsCiudadanos;
    QVector<QVector<QPixmap>> m_framesCiudadanos;
    QVector<Ciudadano> m_ciudadanos;

    QVector<QPixmap> m_framesLlama;
    QVector<ZonaLlama> m_llamas;

    QMediaPlayer *m_musicaNivel1 = nullptr;
    QAudioOutput *m_audioNivel1 = nullptr;
};

#endif // ESCENANIVEL1_H
