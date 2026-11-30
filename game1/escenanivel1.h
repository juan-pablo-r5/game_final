#ifndef ESCENANIVEL1_H
#define ESCENANIVEL1_H

#include "escenabase.h"
#include "entidadbase.h"
#include "FisicasParametrizables.h"
#include "spritesheet.h"
#include <QAudioOutput>
#include <QMediaPlayer>
#include <QPixmap>
#include <QVector>

class Ciudadano : public EntidadBase
{
public:
    Ciudadano()
        : EntidadBase(0.0, 60.0, 1.0, 1)
    {
    }

    void actualizarLogica(double dt) override
    {
        if (!m_activa) return;
        m_tiempoAnim += dt;
    }

    int tipoSprite() const { return m_tipoSprite; }
    int ancho() const { return m_ancho; }
    int alto() const { return m_alto; }
    int dirPatrulla() const { return m_dirPatrulla; }
    double velocidadX() const { return m_velocidadX; }
    double velocidadY() const { return m_velocidadY; }
    bool estaEnSuelo() const { return m_enSuelo; }
    double tiempoAnim() const { return m_tiempoAnim; }
    int indiceFrame() const { return m_indiceFrame; }
    const QPixmap& frame() const { return m_frame; }

    void setTipoSprite(int tipo) { m_tipoSprite = tipo; }
    void setTamano(int ancho, int alto) { m_ancho = ancho; m_alto = alto; }
    void setDirPatrulla(int dir) { m_dirPatrulla = dir; }
    void invertirPatrulla() { m_dirPatrulla *= -1; }
    void setVelocidadX(double vx) { m_velocidadX = vx; }
    void setVelocidadY(double vy) { m_velocidadY = vy; }
    double& velocidadYRef() { return m_velocidadY; }
    void setEnSuelo(bool enSuelo) { m_enSuelo = enSuelo; }
    void setTiempoAnim(double t) { m_tiempoAnim = t; }
    void setIndiceFrame(int idx) { m_indiceFrame = idx; }
    void setFrame(const QPixmap &pix) { m_frame = pix; }

private:
    int m_tipoSprite = 0;
    int m_ancho = 35;
    int m_alto = 50;
    int m_dirPatrulla = 1;
    double m_velocidadX = 55.0;
    double m_velocidadY = 0.0;
    bool m_enSuelo = false;
    double m_tiempoAnim = 0.0;
    int m_indiceFrame = 0;
    QPixmap m_frame;
};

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

    double m_tiempoRestante = 180.0;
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
