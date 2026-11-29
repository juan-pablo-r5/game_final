#include "mainwindow.h"
#include "ui_mainwindow.h"

#include <QApplication>
#include <QCoreApplication>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QFont>
#include <QPainter>
#include <QRect>
#include <QtMath>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    resize(1280, 800);
    setWindowTitle("Spider-Man: Bogota en Llamas");
    setFocusPolicy(Qt::StrongFocus);

    if (ui->menubar) ui->menubar->hide();
    if (ui->statusbar) ui->statusbar->hide();

    inicializarSpriteSpider();
    cargarRecursosPantallas();
    construirInterfazPantallas();

    m_puntuacion = 0;
    m_puntuacionAntesNivel = 0;
    m_puntosUltimoNivel = 0;
    cambiarPantalla(PantallaJuego::MenuInicio);
    m_musicaMenu = new QMediaPlayer(this);
    m_audioMenu = new QAudioOutput(this);
    m_musicaMenu->setAudioOutput(m_audioMenu);
    m_musicaMenu->setSource(QUrl("qrc:/sounds/epic.mp3"));
    m_musicaMenu->setLoops(QMediaPlayer::Infinite);
    m_audioMenu->setVolume(0.55f);
    m_musicaMenu->play();

    connect(m_musicaMenu, &QMediaPlayer::errorOccurred,
            [](QMediaPlayer::Error error, const QString &msg) {
                qWarning() << "Error musica menu (epic.mp3):" << error << msg;
            });

    connect(&m_timer, &QTimer::timeout, this, &MainWindow::actualizarJuego);
    m_timer.start(16); // ~60 FPS
}

MainWindow::~MainWindow()
{
    detenerMusicaMenu();

    delete m_escenaActual;
    m_escenaActual = nullptr;

    delete m_spriteSpider;
    m_spriteSpider = nullptr;

    delete ui;

    detenerMusicaMenu();
}

QPixmap MainWindow::cargarImagenPantalla(const QString &rutaRecurso, const QString &nombreArchivo) const
{
    QPixmap pix;
    if (!rutaRecurso.isEmpty() && pix.load(rutaRecurso)) {
        return pix;
    }

    const QString baseDir = QCoreApplication::applicationDirPath();
    const QStringList candidatos = {
        QDir(baseDir).filePath(nombreArchivo),
        QDir(baseDir).filePath("assets/" + nombreArchivo),
        QDir(baseDir).filePath("../" + nombreArchivo),
        QDir(baseDir).filePath("../assets/" + nombreArchivo),
        QDir(baseDir).filePath("../../" + nombreArchivo),
        QDir(baseDir).filePath("../../assets/" + nombreArchivo),
        QDir(baseDir).filePath("../../../" + nombreArchivo),
        QDir(baseDir).filePath("../../../assets/" + nombreArchivo),
        QDir::current().filePath(nombreArchivo),
        QDir::current().filePath("assets/" + nombreArchivo)
    };

    for (const QString &ruta : candidatos) {
        const QString limpia = QDir::cleanPath(ruta);
        if (QFile::exists(limpia) && pix.load(limpia)) {
            return pix;
        }
    }

    return QPixmap();
}

void MainWindow::cargarRecursosPantallas()
{
    m_imgInicio = cargarImagenPantalla(":/sprites/assets/BogotaEnLlamas.jpg", "BogotaEnLlamas.jpg");
    if (m_imgInicio.isNull()) {
        m_imgInicio = cargarImagenPantalla(":/sprites/BogotaEnLlamas.jpg", "BogotaEnLlamas.jpg");
    }

    m_imgSeleccion = cargarImagenPantalla(":/sprites/assets/seleccion_nivel.jpg", "seleccion_nivel.jpg");
    if (m_imgSeleccion.isNull()) {
        m_imgSeleccion = cargarImagenPantalla(":/sprites/seleccion_nivel.jpg", "seleccion_nivel.jpg");
    }

    m_imgDerrota = cargarImagenPantalla(":/sprites/assets/perdiste.jpg", "perdiste.jpg");
    if (m_imgDerrota.isNull()) {
        m_imgDerrota = cargarImagenPantalla(":/sprites/perdiste.jpg", "perdiste.jpg");
    }

    m_imgVictoria = cargarImagenPantalla(":/sprites/assets/ganaste.jpg", "ganaste.jpg");
    if (m_imgVictoria.isNull()) {
        m_imgVictoria = cargarImagenPantalla(":/sprites/assets/ganaste.png", "ganaste.png");
    }
    if (m_imgVictoria.isNull()) {
        m_imgVictoria = cargarImagenPantalla(":/sprites/ganaste.jpg", "ganaste.jpg");
    }
}

void MainWindow::construirInterfazPantallas()
{
    m_capaUI = new QWidget(ui->centralwidget);
    m_capaUI->setGeometry(0, 0, width(), height());

    m_lblFondoPantalla = new QLabel(m_capaUI);
    m_lblFondoPantalla->setGeometry(0, 0, width(), height());
    m_lblFondoPantalla->setScaledContents(true);
    m_lblFondoPantalla->setStyleSheet("background-color: rgba(10, 14, 24, 225);");

    m_lblSubtitulo = new QLabel(m_capaUI);
    m_lblSubtitulo->setAlignment(Qt::AlignCenter);
    m_lblSubtitulo->setStyleSheet(
        "color: #FFDC6E; font-family: 'Courier New'; font-size: 16px; font-weight: bold; background: transparent;"
        );

    m_lblTitulo = new QLabel(m_capaUI);
    m_lblTitulo->setAlignment(Qt::AlignCenter);
    m_lblTitulo->setStyleSheet(
        "color: #FFFFFF; font-family: 'Courier New'; font-size: 40px; font-weight: bold; background: transparent;"
        );

    m_lblDetalle = new QLabel(m_capaUI);
    m_lblDetalle->setAlignment(Qt::AlignCenter);
    m_lblDetalle->setWordWrap(true);
    m_lblDetalle->setStyleSheet(
        "color: #F2EEDB; font-family: 'Courier New'; font-size: 15px; font-weight: bold;"
        "background-color: rgba(10, 14, 24, 190); border: 2px solid #647090; padding: 8px;"
        );

    const QString estiloBoton =
        "QPushButton {"
        "  background-color: rgba(22, 28, 45, 235);"
        "  color: #F5F5FA;"
        "  border: 2px solid #B8BED0;"
        "  font-family: 'Courier New';"
        "  font-size: 15px;"
        "  font-weight: bold;"
        "}"
        "QPushButton:hover, QPushButton:focus {"
        "  background-color: rgba(195, 32, 38, 245);"
        "  color: #FFF4CC;"
        "  border: 3px solid #FFE682;"
        "}";

    m_btnAccion1 = new QPushButton(m_capaUI);
    m_btnAccion2 = new QPushButton(m_capaUI);
    m_btnAccion3 = new QPushButton(m_capaUI);

    m_btnAccion1->setStyleSheet(estiloBoton);
    m_btnAccion2->setStyleSheet(estiloBoton);
    m_btnAccion3->setStyleSheet(estiloBoton);

    connect(m_btnAccion1, &QPushButton::clicked, this, [this]() {
        if (m_pantalla == PantallaJuego::MenuInicio) {
            m_puntuacion = 0;
            iniciarNivel(1);
        } else if (m_pantalla == PantallaJuego::SeleccionNivel) {
            m_puntuacion = 0;
            iniciarNivel(1);
        } else if (m_pantalla == PantallaJuego::Victoria) {
            if (m_nivelActual == 1) {
                iniciarNivel(2);
            } else {
                m_puntuacion = 0;
                iniciarNivel(1);
            }
        } else if (m_pantalla == PantallaJuego::Derrota) {
            m_puntuacion = m_puntuacionAntesNivel;
            iniciarNivel(m_nivelActual);
        }
    });

    connect(m_btnAccion2, &QPushButton::clicked, this, [this]() {
        if (m_pantalla == PantallaJuego::MenuInicio) {
            cambiarPantalla(PantallaJuego::SeleccionNivel);
        } else if (m_pantalla == PantallaJuego::SeleccionNivel) {
            m_puntuacion = 0;
            iniciarNivel(2);
        } else if (m_pantalla == PantallaJuego::Victoria) {
            if (m_nivelActual == 1) {
                m_puntuacion = m_puntuacionAntesNivel;
                iniciarNivel(1);
            } else {
                cambiarPantalla(PantallaJuego::MenuInicio);
            }
        } else if (m_pantalla == PantallaJuego::Derrota) {
            cambiarPantalla(PantallaJuego::MenuInicio);
        }
    });

    connect(m_btnAccion3, &QPushButton::clicked, this, [this]() {
        if (m_pantalla == PantallaJuego::MenuInicio) {
            QApplication::quit();
        } else {
            cambiarPantalla(PantallaJuego::MenuInicio);
        }
    });

    actualizarGeometriaPantallas();
}

void MainWindow::actualizarGeometriaPantallas()
{
    if (!m_capaUI) return;

    const int w = width();
    const int h = height();
    m_capaUI->setGeometry(0, 0, w, h);
    m_lblFondoPantalla->setGeometry(0, 0, w, h);

    if (m_pantalla == PantallaJuego::SeleccionNivel) {
        const int colW = 380;
        const int colX = w - colW - 150;
        m_lblSubtitulo->setGeometry(colX, 130, colW, 28);
        m_lblTitulo->setGeometry(colX, 162, colW, 48);
        m_lblDetalle->hide();

        m_btnAccion1->setGeometry(colX, 235, colW, 68);
        m_btnAccion2->setGeometry(colX, 320, colW, 68);
        m_btnAccion3->setGeometry(colX, h - 130, colW, 52);
        return;
    }

    if (m_pantalla == PantallaJuego::Victoria) {
        const int areaX = static_cast<int>(w * 0.34);
        const int areaW = w - areaX - 45;
        const int gap = 14;
        const int btnH = 52;
        const int yBotones = h - 105;

        m_lblSubtitulo->setGeometry(areaX, 36, areaW, 28);
        m_lblTitulo->setGeometry(areaX, 68, areaW, 56);
        m_lblDetalle->setGeometry(areaX, yBotones - 64, areaW, 48);

        if (m_nivelActual == 1) {
            const int btnW = (areaW - 2 * gap) / 3;
            m_btnAccion1->setGeometry(areaX, yBotones, btnW, btnH);
            m_btnAccion2->setGeometry(areaX + btnW + gap, yBotones, btnW, btnH);
            m_btnAccion3->setGeometry(areaX + 2 * (btnW + gap), yBotones, btnW, btnH);
        } else {
            const int btnW = (areaW - gap) / 2;
            m_btnAccion1->setGeometry(areaX, yBotones, btnW, btnH);
            m_btnAccion2->setGeometry(areaX + btnW + gap, yBotones, btnW, btnH);
        }
        return;
    }

    const int btnW = 340;
    const int btnH = 50;
    const int btnX = (w - btnW) / 2;

    if (m_pantalla == PantallaJuego::MenuInicio) {
        m_lblSubtitulo->setGeometry(0, 32, w, 28);
        m_lblTitulo->setGeometry(0, 62, w, 58);
        m_lblDetalle->hide();

        const int yBase = h - 235;
        m_btnAccion1->setGeometry(btnX, yBase, btnW, btnH);
        m_btnAccion2->setGeometry(btnX, yBase + 64, btnW, btnH);
        m_btnAccion3->setGeometry(btnX, yBase + 128, btnW, btnH);
        return;
    }

    // Derrota
    m_lblSubtitulo->setGeometry(0, 42, w, 28);
    m_lblTitulo->setGeometry(0, 74, w, 56);
    m_lblDetalle->setGeometry((w - 520) / 2, h - 315, 520, 64);

    const int yBase = h - 232;
    m_btnAccion1->setGeometry(btnX, yBase, btnW, btnH);
    m_btnAccion2->setGeometry(btnX, yBase + 62, btnW, btnH);
    m_btnAccion3->setGeometry(btnX, yBase + 124, btnW, btnH);
}

void MainWindow::cambiarPantalla(PantallaJuego nuevaPantalla)
{
    m_pantalla = nuevaPantalla;
    m_teclasActivas.clear();

    if (m_pantalla == PantallaJuego::Jugando) {
        detenerMusicaMenu();
        m_capaUI->hide();
        setFocus();
        update();
        return;
    }

    reproducirMusicaMenu();

    m_capaUI->show();
    m_capaUI->raise();
    actualizarGeometriaPantallas();

    if (m_pantalla == PantallaJuego::MenuInicio) {
        if (!m_imgInicio.isNull()) {
            m_lblFondoPantalla->setPixmap(m_imgInicio);
        } else {
            m_lblFondoPantalla->clear();
        }
        m_lblSubtitulo->setText("SPIDER-MAN  -  9 DE ABRIL DE 1948");
        m_lblSubtitulo->show();
        m_lblTitulo->setText("BOGOTA EN LLAMAS");
        m_lblTitulo->show();
        m_lblDetalle->hide();

        m_btnAccion1->setText("JUGAR");
        m_btnAccion2->setText("SELECCIONAR NIVEL");
        m_btnAccion3->setText("SALIR");
        m_btnAccion1->show();
        m_btnAccion2->show();
        m_btnAccion3->show();
        m_btnAccion1->setFocus();
    } else if (m_pantalla == PantallaJuego::SeleccionNivel) {
        if (!m_imgSeleccion.isNull()) {
            m_lblFondoPantalla->setPixmap(m_imgSeleccion);
        } else {
            m_lblFondoPantalla->clear();
        }
        m_lblSubtitulo->setText("MISIONES DISPONIBLES");
        m_lblSubtitulo->show();
        m_lblTitulo->setText("SELECCIONAR NIVEL");
        m_lblTitulo->show();
        m_lblDetalle->hide();

        m_btnAccion1->setText("NIVEL 1: EL BOGOTAZO");
        m_btnAccion2->setText("NIVEL 2: DEFENSA DEL PALACIO");
        m_btnAccion3->setText("VOLVER AL INICIO");
        m_btnAccion1->show();
        m_btnAccion2->show();
        m_btnAccion3->show();
        m_btnAccion1->setFocus();
    } else if (m_pantalla == PantallaJuego::Victoria) {
        if (!m_imgVictoria.isNull()) {
            m_lblFondoPantalla->setPixmap(m_imgVictoria);
            m_lblTitulo->hide();
        } else {
            m_lblFondoPantalla->clear();
            m_lblTitulo->setText("¡GANASTE!");
            m_lblTitulo->show();
        }
        m_lblSubtitulo->setText(
            m_nivelActual == 2 ? "CAMPAÑA COMPLETADA" : QString("NIVEL %1 COMPLETADO").arg(m_nivelActual)
            );
        m_lblSubtitulo->show();

        m_lblDetalle->setText(
            QString("PUNTOS NIVEL: +%1   |   TOTAL: %2")
                .arg(m_puntosUltimoNivel)
                .arg(m_puntuacion)
            );
        m_lblDetalle->show();

        if (m_nivelActual == 1) {
            m_btnAccion1->setText("SIGUIENTE NIVEL");
            m_btnAccion2->setText("REINTENTAR");
            m_btnAccion3->setText("MENU INICIO");
            m_btnAccion1->show();
            m_btnAccion2->show();
            m_btnAccion3->show();
        } else {
            m_btnAccion1->setText("VOLVER A JUGAR");
            m_btnAccion2->setText("MENU INICIO");
            m_btnAccion1->show();
            m_btnAccion2->show();
            m_btnAccion3->hide();
        }
        actualizarGeometriaPantallas();
        m_btnAccion1->setFocus();
    } else if (m_pantalla == PantallaJuego::Derrota) {
        if (!m_imgDerrota.isNull()) {
            m_lblFondoPantalla->setPixmap(m_imgDerrota);
            m_lblTitulo->hide();
        } else {
            m_lblFondoPantalla->clear();
            m_lblTitulo->setText("PERDISTE");
            m_lblTitulo->show();
        }
        m_lblSubtitulo->setText(QString("MISION FALLIDA  -  NIVEL %1").arg(m_nivelActual));
        m_lblSubtitulo->show();

        m_lblDetalle->setText(QString("PUNTUACION ACTUAL: %1").arg(m_puntuacion));
        m_lblDetalle->show();

        m_btnAccion1->setText("REINTENTAR NIVEL");
        m_btnAccion2->setText("VOLVER AL INICIO");
        m_btnAccion1->show();
        m_btnAccion2->show();
        m_btnAccion3->hide();
        m_btnAccion1->setFocus();
    }

    update();
}

void MainWindow::inicializarSpriteSpider()
{
    try {
        delete m_spriteSpider;
        m_spriteSpider = new SpriteSheet(":/sprites/spider.jpg", 2);
        m_spriteSpider->eliminarColorFondo();
        m_spriteSpider->configurarTamanoCuadro(24, 34);
        m_spriteSpider->agregarAnimacion(QRect(4, 14, 60, 36), 2, 25);
        m_spriteSpider->agregarAnimacion(QRect(4, 58, 240, 36), 8, 27);
    } catch (const std::exception &e) {
        qWarning() << "Error cargando sprite de Spider-Man:" << e.what();
        delete m_spriteSpider;
        m_spriteSpider = nullptr;
    }
}

void MainWindow::iniciarNivel(int numeroNivel)
{
    m_puntuacionAntesNivel = m_puntuacion;
    m_puntosUltimoNivel = 0;
    cargarNivel(numeroNivel);
    if (m_escenaActual) {
        cambiarPantalla(PantallaJuego::Jugando);
    }
}

void MainWindow::cargarNivel(int numeroNivel)
{
    delete m_escenaActual;
    m_escenaActual = nullptr;

    m_nivelActual = (numeroNivel == 2) ? 2 : 1;

    try {
        if (m_nivelActual == 2) {
            m_escenaActual = new EscenaNivel2();
        } else {
            m_escenaActual = new EscenaNivel1();
        }

        m_escenaActual->inicializar();
        if (m_spriteSpider) {
            m_escenaActual->asignarSpriteSpider(m_spriteSpider);
        }
    } catch (const std::exception &e) {
        qWarning() << "Error cargando nivel" << m_nivelActual << ":" << e.what();
        delete m_escenaActual;
        m_escenaActual = nullptr;
    }
}

void MainWindow::calcularTransformacionCamara(double &escala, int &anchoMundoVisible, int &offsetX) const
{
    if (!m_escenaActual) {
        escala = 1.0;
        anchoMundoVisible = width();
        offsetX = 0;
        return;
    }

    const QImage &visual = m_escenaActual->escenario().mapaVisual();
    if (visual.isNull() || visual.height() <= 0) {
        escala = 1.0;
        anchoMundoVisible = width();
        offsetX = 0;
        return;
    }

    escala = static_cast<double>(height()) / visual.height();
    anchoMundoVisible = qMin(visual.width(), static_cast<int>(width() / escala));
    const int anchoDestino = static_cast<int>(anchoMundoVisible * escala);
    offsetX = (width() - anchoDestino) / 2;
}

void MainWindow::actualizarJuego()
{
    if (m_pantalla != PantallaJuego::Jugando || !m_escenaActual) {
        return;
    }

    const double dt = 0.016;
    double escala = 1.0;
    int anchoMundoVisible = width();
    int offsetX = 0;
    calcularTransformacionCamara(escala, anchoMundoVisible, offsetX);

    m_escenaActual->actualizar(dt, m_teclasActivas, anchoMundoVisible, height());

    if (m_escenaActual->estado() == EstadoNivel::Victoria) {
        m_puntosUltimoNivel = m_escenaActual->puntosGanados();
        m_puntuacion += m_puntosUltimoNivel;
        cambiarPantalla(PantallaJuego::Victoria);
        return;
    }

    if (m_escenaActual->estado() == EstadoNivel::Derrota) {
        m_puntosUltimoNivel = 0;
        cambiarPantalla(PantallaJuego::Derrota);
        return;
    }

    update();
}

void MainWindow::resizeEvent(QResizeEvent *event)
{
    QMainWindow::resizeEvent(event);
    actualizarGeometriaPantallas();
}

void MainWindow::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);

    QPainter painter(this);
    painter.fillRect(rect(), Qt::black);

    if (m_pantalla != PantallaJuego::Jugando || !m_escenaActual) {
        return;
    }

    double escala = 1.0;
    int anchoMundoVisible = width();
    int offsetX = 0;
    calcularTransformacionCamara(escala, anchoMundoVisible, offsetX);

    m_escenaActual->dibujar(painter, escala, offsetX, anchoMundoVisible, height());
    m_escenaActual->dibujarHUD(painter, width(), height(), m_puntuacion);
}

void MainWindow::keyPressEvent(QKeyEvent *event)
{
    if (event->isAutoRepeat()) {
        return;
    }

    if (m_pantalla != PantallaJuego::Jugando) {
        if (event->key() == Qt::Key_Escape && m_pantalla != PantallaJuego::MenuInicio) {
            cambiarPantalla(PantallaJuego::MenuInicio);
        } else if (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter) {
            if (QPushButton *btnFoco = qobject_cast<QPushButton*>(focusWidget())) {
                btnFoco->click();
            }
        }
        QMainWindow::keyPressEvent(event);
        return;
    }

    if (event->key() == Qt::Key_Escape) {
        cambiarPantalla(PantallaJuego::MenuInicio);
        return;
    }

    if (event->key() == Qt::Key_1) {
        iniciarNivel(1);
        return;
    }

    if (event->key() == Qt::Key_2) {
        iniciarNivel(2);
        return;
    }

    m_teclasActivas.insert(event->key());
    QMainWindow::keyPressEvent(event);
}

void MainWindow::keyReleaseEvent(QKeyEvent *event)
{
    if (event->isAutoRepeat()) {
        return;
    }

    m_teclasActivas.remove(event->key());
    QMainWindow::keyReleaseEvent(event);
}
void MainWindow::detenerMusicaMenu()
{
    if (m_musicaMenu) {
        m_musicaMenu->stop();
    }
}

void MainWindow::reproducirMusicaMenu()
{
    if (m_musicaMenu && m_musicaMenu->playbackState() != QMediaPlayer::PlayingState) {
        m_musicaMenu->play();
    }
}
void MainWindow::mousePressEvent(QMouseEvent *event)
{
    if (m_pantalla != PantallaJuego::Jugando || event->button() != Qt::LeftButton || !m_escenaActual) {
        return;
    }

    const Escenario &esc = m_escenaActual->escenario();
    if (esc.mapaColision().isNull()) {
        return;
    }

    double escala = 1.0;
    int anchoMundoVisible = width();
    int offsetX = 0;
    calcularTransformacionCamara(escala, anchoMundoVisible, offsetX);

    const int mundoX = static_cast<int>((event->pos().x() - offsetX) / escala) + m_escenaActual->camaraX();
    const int mundoY = static_cast<int>(event->pos().y() / escala);

    const bool suelo = esc.esSuelo(mundoX, mundoY);
    const bool pared = esc.esPared(mundoX, mundoY);
    const QColor c = esc.mapaColision().pixelColor(mundoX, mundoY);

    qDebug() << "Nivel:" << m_nivelActual
             << "| Pos mundo (" << mundoX << "," << mundoY << ")"
             << "| RGBA(" << c.red() << "," << c.green() << "," << c.blue() << "," << c.alpha() << ")"
             << "| esSuelo:" << suelo
             << "| esPared:" << pared;
}
