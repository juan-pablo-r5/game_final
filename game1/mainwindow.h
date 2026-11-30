#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include "escenabase.h"
#include "escenanivel1.h"
#include "escenanivel2.h"
#include "spritesheet.h"

#include <QKeyEvent>
#include <QLabel>
#include <QMainWindow>
#include <QMouseEvent>
#include <QPixmap>
#include <QPushButton>
#include <QResizeEvent>
#include <QSet>
#include <QTimer>
#include <QWidget>


QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

protected:
    void paintEvent(QPaintEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void keyReleaseEvent(QKeyEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;

private slots:
    void actualizarJuego();
public slots:
    void detenerMusicaMenu();
    void reproducirMusicaMenu();

private:
    enum class PantallaJuego {
        MenuInicio,
        SeleccionNivel,
        Jugando,
        Victoria,
        Derrota
    };

    void inicializarSpriteSpider();
    void cargarRecursosPantallas();
    QPixmap cargarImagenPantalla(const QString &rutaRecurso, const QString &nombreArchivo) const;

    void construirInterfazPantallas();
    void actualizarGeometriaPantallas();
    void cambiarPantalla(PantallaJuego nuevaPantalla);

    void iniciarNivel(int numeroNivel);
    void cargarNivel(int numeroNivel);
    void calcularTransformacionCamara(double &escala, int &anchoMundoVisible, int &offsetX) const;

    Ui::MainWindow *ui;
    QTimer m_timer;
    QSet<int> m_teclasActivas;

    EscenaBase *m_escenaActual = nullptr;
    SpriteSheet *m_spriteSpider = nullptr;

    PantallaJuego m_pantalla = PantallaJuego::MenuInicio;

    QPixmap m_imgInicio;
    QPixmap m_imgSeleccion;
    QPixmap m_imgVictoria;
    QPixmap m_imgDerrota;

    QWidget *m_capaUI = nullptr;
    QLabel *m_lblFondoPantalla = nullptr;
    QLabel *m_lblSubtitulo = nullptr;
    QLabel *m_lblTitulo = nullptr;
    QLabel *m_lblDetalle = nullptr;

    QPushButton *m_btnAccion1 = nullptr;
    QPushButton *m_btnAccion2 = nullptr;
    QPushButton *m_btnAccion3 = nullptr;
    QMediaPlayer *m_musicaMenu = nullptr;
    QAudioOutput *m_audioMenu = nullptr;

    int m_nivelActual = 1;
    int m_puntuacion = 0;
    int m_puntuacionAntesNivel = 0;
    int m_puntosUltimoNivel = 0;
};

#endif // MAINWINDOW_H
