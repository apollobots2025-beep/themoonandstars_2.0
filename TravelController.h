#pragma once
#include <QObject>
#include <QTimer>
#include <QString>
#include <QVector3D>

class TravelController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QVector3D position READ position NOTIFY positionChanged)
    Q_PROPERTY(double speed READ speed NOTIFY speedChanged)
    Q_PROPERTY(QString velocityMode READ velocityMode WRITE setVelocityMode NOTIFY velocityModeChanged)
    Q_PROPERTY(QVector3D velocity READ velocity NOTIFY speedChanged)
    Q_PROPERTY(float yaw READ yaw NOTIFY orientationChanged)
    Q_PROPERTY(float pitch READ pitch NOTIFY orientationChanged)
    Q_PROPERTY(bool active READ active WRITE setActive NOTIFY activeChanged)

public:
    explicit TravelController(QObject *parent = nullptr);
    ~TravelController();

    QVector3D position() const { return m_position; }
    double speed() const { return m_velocity.length(); }
    QString velocityMode() const { return m_velocityMode; }
    QVector3D velocity() const { return m_velocity; }
    float yaw() const { return m_yaw; }
    float pitch() const { return m_pitch; }
    bool active() const { return m_active; }

    void setActive(bool active);
    void setMovementInput(bool forward, bool back, bool left, bool right, bool up, bool down);
    Q_INVOKABLE void setVelocityMode(const QString &mode);
    Q_INVOKABLE void brake();

    Q_INVOKABLE void reset(const QVector3D &position);
    Q_INVOKABLE void setMouseLookDelta(float dx, float dy);

signals:
    void positionChanged();
    void speedChanged();
    void velocityModeChanged();
    void orientationChanged();
    void activeChanged();

private slots:
    void tick();

private:
    void updateMotion();

    QVector3D m_position {0, 0, 80};
    QVector3D m_velocity {0, 0, 0};
    QString m_velocityMode = "normal";
    float m_yaw = 0.0f;
    float m_pitch = 0.0f;
    bool m_active = false;
    bool m_forward = false;
    bool m_back = false;
    bool m_left = false;
    bool m_right = false;
    bool m_up = false;
    bool m_down = false;
    QTimer m_timer;
};
