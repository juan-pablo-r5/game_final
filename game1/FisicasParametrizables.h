#ifndef FISICASPARAMETRIZABLES_H
#define FISICASPARAMETRIZABLES_H

#include <QPointF>

class FisicasParametrizables
{
public:
    static void avanzarMovimientoParabolico(double &x, double &y,
                                            double &vx, double &vy,
                                            double gravedad, double dt);


    static void aplicarFriccionLineal(double &velocidad,
                                      double coeficienteFriccion,
                                      double dt,
                                      double umbralMinimo = 1.0);

    static double calcularVelocidadRalentizada(double velocidadBase,
                                               double factorVelocidad,
                                               double velocidadActual,
                                               double suavizado,
                                               double dt);

    static QPointF calcularImpulsoOndaChoque(const QPointF &centroExplosion,
                                             const QPointF &posicionObjeto,
                                             double radioMaximo,
                                             double intensidadMaxima,
                                             double masaObjeto);
};

#endif // FISICASPARAMETRIZABLES_H
