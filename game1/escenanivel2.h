#ifndef ESCENANIVEL2_H
#define ESCENANIVEL2_H

#include "escenabase.h"
#include "spritesheet.h"
#include "fisicas.h"
#include "entidadbase.h"
#include <QMediaPlayer>
#include <QAudioOutput>
#include <QPixmap>
#include <QVector>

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
    enum class EstadoAgente {
        Patrulla,
        PerseguirSpider
    };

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

    struct EnemigoAgente : public EntidadBase
    {
        EnemigoAgente()
            : EntidadBase(200.0, 50.0, 1.0, 2)
        {
        }

        void actualizarLogica(double dt) override
        {
            if (tiempoRespawn > 0.0) {
                tiempoRespawn = qMax(0.0, tiempoRespawn - dt);
            }
            if (tiempoRalentizado > 0.0) {
                tiempoRalentizado = qMax(0.0, tiempoRalentizado - dt);
            }
        }

        void recibirDano(int cantidad) override
        {
            EntidadBase::recibirDano(cantidad);
            golpesRecibidos += cantidad;
            if (!m_activa) {
                tiempoRespawn = 3.0;
            }
        }
        void reiniciarVida(int vida = 2)
        {
            m_vida = vida;
            m_activa = (m_vida > 0);
        }

        int ancho = 36;
        int alto = 54;
        int golpesRecibidos = 0;
        double tiempoRalentizado = 0.0;
        bool enSuelo = false;
        bool mirandoIzquierda = true;
        int dirPatrulla = -1;
        double tiempoRespawn = 0.0;
        QPixmap frame;
        EstadoAgente estado = EstadoAgente::Patrulla;

        // Memoria persistente de aprendizaje entre reapariciones
        int vecesImpactadoHistorial = 0;
        int vecesEliminadoHistorial = 0;
        double bonusVelocidadAprendida = 0.0;
        double bonusAlertaAprendido = 0.0;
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

    // 4 fases explicitas del agente autonomo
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
