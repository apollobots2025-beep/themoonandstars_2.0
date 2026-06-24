#include "TravelController.h"
#include <QtMath>

TravelController::TravelController(QObject *parent)
    : QObject(parent)
{
    connect(&m_timer, &QTimer::timeout, this, &TravelController::tick);
    m_timer.start(16);
}

TravelController::~TravelController() = default;

void TravelController::setActive(bool active)
{
    if (m_active != active) {
        m_active = active;
        emit activeChanged();
    }
}

void TravelController::setMovementInput(bool forward, bool back, bool left, bool right, bool up, bool down)
{
    m_forward = forward;
    m_back = back;
    m_left = left;
    m_right = right;
    m_up = up;
    m_down = down;
}

void TravelController::reset(const QVector3D &position)
{
    m_position = position;
    m_velocity = QVector3D();
    emit positionChanged();
    emit speedChanged();
}

void TravelController::setMouseLookDelta(float dx, float dy)
{
    m_yaw -= dx * 0.25f;
    m_pitch = qBound(-89.0f, m_pitch - dy * 0.25f, 89.0f);
    emit orientationChanged();
}

void TravelController::tick()
{
    if (!m_active)
        return;
    updateMotion();
}

void TravelController::setVelocityMode(const QString &mode)
{
    const QString normalized = (mode == "boost" || mode == "hyperboost") ? mode : "normal";
    if (m_velocityMode != normalized) { m_velocityMode = normalized; emit velocityModeChanged(); }
}

void TravelController::brake()
{
    m_velocity *= 0.15f;
    emit speedChanged();
}

void TravelController::updateMotion()
{
    const float dt = 0.016f;
    const float yawRad = qDegreesToRadians(m_yaw);
    const float pitchRad = qDegreesToRadians(m_pitch);
    const QVector3D forward(qSin(yawRad) * qCos(pitchRad), qSin(pitchRad), -qCos(yawRad) * qCos(pitchRad));
    const QVector3D right = QVector3D::crossProduct(forward, QVector3D(0, 1, 0)).normalized();
    QVector3D thrust;
    if (m_forward) thrust += forward;
    if (m_back) thrust -= forward;
    if (m_right) thrust += right;
    if (m_left) thrust -= right;
    if (m_up) thrust += QVector3D(0, 1, 0);
    if (m_down) thrust -= QVector3D(0, 1, 0);
    double acceleration = 42.0;
    if (m_velocityMode == "boost") acceleration = 420.0;
    if (m_velocityMode == "hyperboost") acceleration = 4200.0;
    if (!thrust.isNull())
        m_velocity += thrust.normalized() * float(acceleration * dt);
    else
        m_velocity *= 0.9995f; // tiny damping only to avoid denormals; no artificial speed cap
    m_position += m_velocity * dt;
    emit positionChanged();
    emit speedChanged();
}
