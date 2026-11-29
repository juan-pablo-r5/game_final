#ifndef ESCENANIVEL2_H
#define ESCENANIVEL2_H

#include "escenabase.h"
#include "entidadbase.h"
#include "FisicasParametrizables.h"
#include "spritesheet.h"
#include <QAudioOutput>
#include <QMediaPlayer>
#include <QPixmap>
#include <QRectF>
#include <QVector>
#include <QtGlobal>

enum class EstadoAgente {
    Patrulla,
    PerseguirSpider
};

class EnemigoAgente : public EntidadBase
{
public:
    EnemigoAgente()
        : EntidadBase(200.0, 50.0, 1.0, 2)
    {
    }

    void actualizarLogica(double dt) override
    {
        if (m_tiempoRespawn > 0.0) {
            m_tiempoRespawn = qMax(0.0, m_tiempoRespawn - dt);
        }
        if (m_tiempoRalentizado > 0.0) {
            m_tiempoRalentizado = qMax(0.0, m_tiempoRalentizado - dt);
        }
    }

    void recibirDano(int cantidad) override
    {
        EntidadBase::recibirDano(cantidad);
        m_golpesRecibidos += cantidad;
        if (!m_activa) {
            m_tiempoRespawn = 3.0;
        }
    }

    void reiniciarVida(int vida = 2)
    {
        m_vida = vida;
        m_activa = (m_vida > 0);
    }

    int ancho() const { return m_ancho; }
    int alto() const { return m_alto; }
    int golpesRecibidos() const { return m_golpesRecibidos; }
    double tiempoRalentizado() const { return m_tiempoRalentizado; }
    bool estaEnSuelo() const { return m_enSuelo; }
    bool mirandoIzquierda() const { return m_mirandoIzquierda; }
    int dirPatrulla() const { return m_dirPatrulla; }
    double tiempoRespawn() const { return m_tiempoRespawn; }
    const QPixmap& frame() const { return m_frame; }
    EstadoAgente estado() const { return m_estado; }
    int vecesImpactadoHistorial() const { return m_vecesImpactadoHistorial; }
    int vecesEliminadoHistorial() const { return m_vecesEliminadoHistorial; }
    double bonusVelocidadAprendida() const { return m_bonusVelocidadAprendida; }
    double bonusAlertaAprendido() const { return m_bonusAlertaAprendido; }

    void setTamano(int ancho, int alto) { m_ancho = ancho; m_alto = alto; }
    void setGolpesRecibidos(int golpes) { m_golpesRecibidos = golpes; }
    void setTiempoRalentizado(double t) { m_tiempoRalentizado = t; }
    void setEnSuelo(bool enSuelo) { m_enSuelo = enSuelo; }
    void setMirandoIzquierda(bool izq) { m_mirandoIzquierda = izq; }
    void setDirPatrulla(int dir) { m_dirPatrulla = dir; }
    void invertirPatrulla() { m_dirPatrulla *= -1; }
    void setTiempoRespawn(double t) { m_tiempoRespawn = t; }
    void setFrame(const QPixmap &pix) { m_frame = pix; }
    void setEstado(EstadoAgente est) { m_estado = est; }
    void registrarImpactoHistorial() { ++m_vecesImpactadoHistorial; }
    void registrarEliminacionHistorial() { ++m_vecesEliminadoHistorial; }
    void setBonusVelocidadAprendida(double b) { m_bonusVelocidadAprendida = b; }
    void setBonusAlertaAprendido(double b) { m_bonusAlertaAprendido = b; }

private:
    int m_ancho = 36;
    int m_alto = 54;
    int m_golpesRecibidos = 0;
    double m_tiempoRalentizado = 0.0;
    bool m_enSuelo = false;
    bool m_mirandoIzquierda = true;
    int m_dirPatrulla = -1;
    double m_tiempoRespawn = 0.0;
    QPixmap m_frame;
    EstadoAgente m_estado = EstadoAgente::Patrulla;

    int m_vecesImpactadoHistorial = 0;
    int m_vecesEliminadoHistorial = 0;
    double m_bonusVelocidadAprendida = 0.0;
    double m_bonusAlertaAprendido = 0.0;
};

class EscenaNivel2 : public EscenaBase
{
public:
    EscenaNivel2() = default;
    ~EscenaNivel2() override;

    void inicializar() override;
    void actualizar(double dt, const QSet<int> &teclasActivas, int anchoMundoVisible, int altoVentana) override;
    void dibujar(QPainter &painter, double escala, int offsetX, int anchoMundoVisible, int altoVentana) override;
    void dibujarHUD(QPainter &painter, int anchoVentana, int altoVentana, int puntuacionTotal) const override;

    bool tieneScrollHorizontal() const override { return false; }
    QPointF posicionInicialSpider() const override;
    QString nombreNivel() const override { return "Nivel 2: Defensa del Palacio"; }

private:
    struct PercepcionAgente {
        double distanciaSpider = 0.0;
        bool spiderEnRango = false;
        bool spiderAsuIzquierda = false;
        bool estaRalentizado = false;
        bool cercaDelPalacio = false;
        bool colisionaConSpider = false;
        bool enBordeIzquierdo = false;
        bool enBordeDerecho = false;
    };

    struct TelaranaProyectil {
        double x = 0.0;
        double y = 0.0;
        double vx = 0.0;
        double vy = 0.0;
        int ancho = 20;
        int alto = 20;
        double tiempoVida = 1.25;
        bool activa = true;
    };

    void inicializarSpriteTelarana();
    void inicializarEnemigos(int cantidadTotal);
    void spawnEnemigo(int indice, double posXInicial);
    void gestionarOleadasEnemigos(double dt);
    void dispararTelarana();
    void actualizarTelaranas(double dt);
    void actualizarEnemigos(double dt);

    // 4 fases del agente autonomo
    PercepcionAgente percibirAgente(const EnemigoAgente &e, const QRectF &rectSpider, double radioAlertaEfectivo) const;
    void razonarAgente(int idx, EnemigoAgente &e, const PercepcionAgente &percepcion, double dt, double &dirXSalida, double &velSalida);
    void actuarAgente(int idx, EnemigoAgente &e, const PercepcionAgente &percepcion, const QRectF &rectSpider, double dirX, double velDeseada, double dt);
    void aprenderAgente(EnemigoAgente &e, bool fueImpactado, bool fueEliminado);

    void dibujarTelaranas(QPainter &painter, double escala, int offsetX) const;
    void dibujarEnemigos(QPainter &painter, double escala, int offsetX, int altoVentana) const;

    double m_tiempoRestante = 90.0;
    int m_integridadPalacio = 100;
    int m_vidasSpider = 3;
    double m_invencibilidadSpider = 0.0;
    double m_cooldownDanoPalacio = 0.0;
    double m_cooldownDisparo = 0.0;
    double m_cooldownSpawnExtra = 0.0;
    QPixmap m_spriteBaseEnemigo;

    QPixmap m_spriteTelarana;
    bool m_tieneSpriteTelaranaValido = false;
    QVector<TelaranaProyectil> m_telaranas;

    SpriteSheet *m_spriteEnemigo = nullptr;
    QVector<EnemigoAgente> m_enemigos;
    int m_maxEnemigosActivos = 2;
    QMediaPlayer *m_sonidoAtaque = nullptr;
    QAudioOutput *m_audioAtaque = nullptr;
};

#endif // ESCENANIVEL2_H
