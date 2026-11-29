#include "FisicasParametrizables.h"
#include <QtMath>

void FisicasParametrizables::avanzarMovimientoParabolico(double &x, double &y,
                                                         double &vx, double &vy,
                                                         double gravedad, double dt)
{
    if (dt <= 0.0) return;

    vy += gravedad * dt;
    x += vx * dt;
    y += vy * dt;
}

void FisicasParametrizables::aplicarFriccionLineal(double &velocidad,
                                                   double coeficienteFriccion,
                                                   double dt,
                                                   double umbralMinimo)
{
    if (dt <= 0.0 || coeficienteFriccion <= 0.0) return;
    if (qAbs(velocidad) <= umbralMinimo) {
        velocidad = 0.0;
        return;
    }

    const double signo = (velocidad > 0.0) ? 1.0 : -1.0;
    const double magnitud = qAbs(velocidad);
    const double reduccion = coeficienteFriccion * dt;
    const double nuevaMagnitud = qMax(0.0, magnitud - reduccion);

    velocidad = (nuevaMagnitud <= umbralMinimo) ? 0.0 : (nuevaMagnitud * signo);
}

double FisicasParametrizables::calcularVelocidadRalentizada(double velocidadBase,
                                                            double factorVelocidad,
                                                            double velocidadActual,
                                                            double suavizado,
                                                            double dt)
{
    if (dt <= 0.0) return velocidadActual;

    const double velocidadObjetivo = velocidadBase * qBound(0.0, factorVelocidad, 1.5);
    if (suavizado <= 0.0) {
        return velocidadObjetivo;
    }

    const double alpha = qBound(0.0, suavizado * dt, 1.0);
    return velocidadActual + (velocidadObjetivo - velocidadActual) * alpha;
}

QPointF FisicasParametrizables::calcularImpulsoOndaChoque(const QPointF &centroExplosion,
                                                          const QPointF &posicionObjeto,
                                                          double radioMaximo,
                                                          double intensidadMaxima,
                                                          double masaObjeto)
{
    if (radioMaximo <= 0.0 || masaObjeto <= 0.0) {
        return QPointF(0.0, 0.0);
    }

    double dx = posicionObjeto.x() - centroExplosion.x();
    double dy = posicionObjeto.y() - centroExplosion.y();
    double distancia = qSqrt(dx * dx + dy * dy);

    if (distancia >= radioMaximo) {
        return QPointF(0.0, 0.0);
    }

    // Atenuacion lineal suave segun cercania al epicentro
    double factor = (radioMaximo - distancia) / radioMaximo;
    double nx = (distancia > 1e-5) ? (dx / distancia) : 0.0;
    double ny = (distancia > 1e-5) ? (dy / distancia) : -1.0;

    double magnitudImpulso = (intensidadMaxima * factor) / masaObjeto;
    return QPointF(nx * magnitudImpulso, ny * magnitudImpulso);
}
