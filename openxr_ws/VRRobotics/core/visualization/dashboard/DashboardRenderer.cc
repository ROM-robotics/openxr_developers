#include "core/visualization/dashboard/DashboardRenderer.hh"

#include <algorithm>
#include <cmath>

#include <QFont>
#include <QPainter>
#include <QString>

namespace vr::core
{
namespace
{
const QColor kBackground(13, 17, 23, 232);
const QColor kPanel(22, 27, 34, 245);
const QColor kText(230, 237, 243);
const QColor kDim(139, 148, 158);
const QColor kTrack(48, 54, 61);
const QColor kGreen(63, 185, 80);
const QColor kAmber(210, 153, 34);
const QColor kRed(248, 81, 73);
const QColor kBlue(88, 166, 255);

constexpr double kPi = 3.14159265358979;

QColor Level(double fraction)
{
    return fraction < 0.6 ? kGreen : (fraction < 0.85 ? kAmber : kRed);
}

struct Painter
{
    QPainter &p;

    void Font(int pixels, bool bold = false)
    {
        QFont font;
        font.setPixelSize(pixels);
        font.setBold(bold);
        p.setFont(font);
    }

    void Text(const QRectF &rect, const QString &text, const QColor &color,
              Qt::Alignment align = Qt::AlignLeft | Qt::AlignVCenter)
    {
        p.setPen(color);
        p.drawText(rect, static_cast<int>(align), text);
    }

    QRectF Panel(const QRectF &rect, const QString &title)
    {
        p.setPen(Qt::NoPen);
        p.setBrush(kPanel);
        p.drawRoundedRect(rect, 8, 8);
        Font(15, true);
        Text(QRectF(rect.x() + 14, rect.y() + 6, rect.width() - 28, 26), title,
             kDim);
        return QRectF(rect.x() + 14, rect.y() + 36, rect.width() - 28,
                      rect.height() - 44);
    }

    void Bar(const QRectF &rect, double fraction, const QColor &color)
    {
        fraction = std::clamp(fraction, 0.0, 1.0);
        p.setPen(Qt::NoPen);
        p.setBrush(kTrack);
        p.drawRoundedRect(rect, rect.height() / 2, rect.height() / 2);
        if (fraction > 0.0)
        {
            p.setBrush(color);
            p.drawRoundedRect(QRectF(rect.x(), rect.y(),
                                     std::max(rect.height(),
                                              rect.width() * fraction),
                                     rect.height()),
                              rect.height() / 2, rect.height() / 2);
        }
    }

    // A bar for a value inside [min, max]; the fill grows from the middle.
    void CenteredBar(const QRectF &rect, double fraction, const QColor &color)
    {
        fraction = std::clamp(fraction, 0.0, 1.0);
        p.setPen(Qt::NoPen);
        p.setBrush(kTrack);
        p.drawRoundedRect(rect, rect.height() / 2, rect.height() / 2);
        const double mid = rect.x() + rect.width() / 2;
        const double at = rect.x() + rect.width() * fraction;
        p.setBrush(color);
        p.drawRect(QRectF(std::min(mid, at), rect.y() + 2,
                          std::abs(at - mid), rect.height() - 4));
        p.setBrush(kText);
        p.drawRect(QRectF(mid - 1, rect.y(), 2, rect.height()));
    }

    // "label ........ value" on one row.
    void Row(const QRectF &area, int index, int rowHeight, const QString &label,
             const QString &value, const QColor &valueColor = kText)
    {
        const QRectF row(area.x(), area.y() + index * rowHeight, area.width(),
                         rowHeight);
        Font(17);
        Text(row, label, kDim);
        Font(18, true);
        Text(row, value, valueColor, Qt::AlignRight | Qt::AlignVCenter);
    }
};

QString Number(double value, int decimals = 2)
{
    return QString::number(value, 'f', decimals);
}

double Speed(const Vec3 &v)
{
    return std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
}

QString Na(double value, const QString &suffix, int decimals = 0)
{
    return value < 0.0 ? QString("n/a") : Number(value, decimals) + suffix;
}
}

QImage DashboardRenderer::Render(const DashboardData &data) const
{
    QImage image(kWidth, kHeight, QImage::Format_RGBA8888);
    image.fill(Qt::transparent);
    QPainter painter(&image);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setRenderHint(QPainter::TextAntialiasing);
    Painter g{painter};
    const RobotState &robot = data.robot;
    const SystemState &sys = data.system;
    const bool hasRobot = robot.origin != RobotState::Origin::None;

    painter.setPen(Qt::NoPen);
    painter.setBrush(kBackground);
    painter.drawRoundedRect(QRectF(0, 0, kWidth, kHeight), 18, 18);

    // Header.
    g.Font(28, true);
    g.Text(QRectF(24, 8, 360, 48), "ROBOT DASHBOARD", kText);
    QString tag = "NO ROBOT";
    QColor tagColor = kRed;
    if (robot.origin == RobotState::Origin::Sample)
    {
        tag = "SAMPLE DATA";
        tagColor = kAmber;
    }
    else if (robot.origin == RobotState::Origin::Live)
    {
        tag = "LIVE";
        tagColor = kGreen;
    }
    painter.setBrush(tagColor);
    painter.drawRoundedRect(QRectF(390, 14, 170, 34), 17, 17);
    g.Font(16, true);
    g.Text(QRectF(390, 14, 170, 34), tag, QColor(13, 17, 23), Qt::AlignCenter);
    // Interaction mode indicator.
    if (!data.interactionMode.empty())
    {
        painter.setBrush(kBlue);
        painter.drawRoundedRect(QRectF(575, 14, 200, 34), 17, 17);
        g.Font(16, true);
        g.Text(QRectF(575, 14, 200, 34),
               "MODE " + QString::fromStdString(data.interactionMode),
               QColor(13, 17, 23), Qt::AlignCenter);
    }
    g.Font(17);
    g.Text(QRectF(785, 8, 215, 48),
           (hasRobot ? QString::fromStdString(robot.name) : QString("--")) +
               "   t = " + Number(data.timeSeconds, 0) + " s",
           kDim, Qt::AlignRight | Qt::AlignVCenter);

    const double colWidth = 320;
    const double colX[3] = {16, 352, 688};
    const double top = 64;

    // Column 1: position, velocity, collision.
    {
        QRectF a = g.Panel(QRectF(colX[0], top, colWidth, 140), "POSITION");
        const QString none = "--";
        g.Row(a, 0, 28, "X", hasRobot ? Number(robot.position.x) + " m" : none);
        g.Row(a, 1, 28, "Y", hasRobot ? Number(robot.position.y) + " m" : none);
        g.Row(a, 2, 28, "Z", hasRobot ? Number(robot.position.z) + " m" : none);

        a = g.Panel(QRectF(colX[0], top + 152, colWidth, 200), "VELOCITY");
        g.Row(a, 0, 28, "Linear",
              hasRobot ? Number(Speed(robot.linearVelocity)) + " m/s" : none,
              kBlue);
        g.Row(a, 1, 26, "  x / y",
              hasRobot ? Number(robot.linearVelocity.x, 1) + " / " +
                             Number(robot.linearVelocity.y, 1)
                       : none);
        g.Row(a, 3, 28, "Angular",
              hasRobot ? Number(Speed(robot.angularVelocity)) + " rad/s" : none,
              kBlue);
        g.Row(a, 4, 26, "  z",
              hasRobot ? Number(robot.angularVelocity.z, 2) : none);

        const bool hit = hasRobot && robot.collision.inCollision;
        a = g.Panel(QRectF(colX[0], top + 364, colWidth, 148), "COLLISION");
        g.Font(32, true);
        g.Text(QRectF(a.x(), a.y(), a.width(), 46),
               !hasRobot ? "--" : (hit ? "COLLISION" : "CLEAR"),
               !hasRobot ? kDim : (hit ? kRed : kGreen));
        g.Font(16);
        QString contacts;
        if (hit)
            for (const auto &name : robot.collision.contacts)
                contacts += QString::fromStdString(name) + "  ";
        g.Text(QRectF(a.x(), a.y() + 48, a.width(), 28), contacts, kText);
    }

    // Column 2: joints and motors.
    {
        QRectF a = g.Panel(QRectF(colX[1], top, colWidth, 300), "JOINT ANGLES");
        const int rows = std::min<int>(robot.joints.size(), 6);
        for (int i = 0; i < rows; ++i)
        {
            const JointState &joint = robot.joints[i];
            const double y = a.y() + i * 41;
            g.Font(15);
            g.Text(QRectF(a.x(), y, 200, 20),
                   QString::fromStdString(joint.name), kDim);
            g.Font(16, true);
            g.Text(QRectF(a.x(), y, a.width(), 20),
                   Number(joint.angleRad * 180.0 / kPi, 1) + QChar(0x00B0),
                   kText, Qt::AlignRight | Qt::AlignVCenter);
            const double span = joint.maxRad - joint.minRad;
            const double fraction =
                span > 0.0 ? (joint.angleRad - joint.minRad) / span : 0.5;
            g.CenteredBar(QRectF(a.x(), y + 22, a.width(), 10), fraction,
                          kBlue);
        }
        if (rows == 0)
        {
            g.Font(18);
            g.Text(a, "--", kDim, Qt::AlignCenter);
        }

        a = g.Panel(QRectF(colX[1], top + 312, colWidth, 200),
                    "MOTOR TEMPERATURE");
        const int motors = std::min<int>(robot.motors.size(), 4);
        for (int i = 0; i < motors; ++i)
        {
            const MotorState &motor = robot.motors[i];
            const double y = a.y() + i * 38;
            const double fraction = motor.temperatureC / 100.0;
            g.Font(15);
            g.Text(QRectF(a.x(), y, 170, 20),
                   QString::fromStdString(motor.name), kDim);
            g.Font(16, true);
            g.Text(QRectF(a.x(), y, a.width(), 20),
                   Number(motor.temperatureC, 1) + QChar(0x00B0) + "C",
                   Level(fraction), Qt::AlignRight | Qt::AlignVCenter);
            g.Bar(QRectF(a.x(), y + 22, a.width(), 9), fraction,
                  Level(fraction));
        }
        if (motors == 0)
        {
            g.Font(18);
            g.Text(a, "--", kDim, Qt::AlignCenter);
        }
    }

    // Column 3: battery and system.
    {
        QRectF a = g.Panel(QRectF(colX[2], top, colWidth, 168), "BATTERY");
        const double percent = robot.battery.percent;
        const QColor batteryColor = !hasRobot ? kDim
            : (percent > 40 ? kGreen : (percent > 20 ? kAmber : kRed));
        g.Font(40, true);
        g.Text(QRectF(a.x(), a.y(), 160, 54),
               hasRobot ? Number(percent, 0) + " %" : "--", batteryColor);
        if (hasRobot && robot.battery.charging)
        {
            g.Font(16, true);
            g.Text(QRectF(a.x() + 150, a.y(), a.width() - 150, 54), "CHARGING",
                   kGreen, Qt::AlignRight | Qt::AlignVCenter);
        }
        g.Bar(QRectF(a.x(), a.y() + 58, a.width(), 14),
              hasRobot ? percent / 100.0 : 0.0, batteryColor);
        g.Row(a, 3, 24, "Voltage",
              hasRobot ? Number(robot.battery.voltage, 1) + " V" : "--");
        g.Row(a, 4, 24, "Current",
              hasRobot ? Number(robot.battery.currentA, 1) + " A" : "--");

        a = g.Panel(QRectF(colX[2], top + 180, colWidth, 332), "SYSTEM");
        const auto usage = [&](int index, const QString &label, double value)
        {
            const double y = a.y() + index * 40;
            g.Font(15);
            g.Text(QRectF(a.x(), y, 120, 20), label, kDim);
            g.Font(16, true);
            g.Text(QRectF(a.x(), y, a.width(), 20), Na(value, " %"),
                   value < 0.0 ? kDim : Level(value / 100.0),
                   Qt::AlignRight | Qt::AlignVCenter);
            g.Bar(QRectF(a.x(), y + 22, a.width(), 9),
                  value < 0.0 ? 0.0 : value / 100.0, Level(value / 100.0));
        };
        usage(0, "CPU", sys.cpuPercent);
        usage(1, "GPU", sys.gpuPercent);
        if (sys.gpuMemTotalMb > 0.0)
            g.Row(a, 3, 26, "VRAM",
                  Number(sys.gpuMemUsedMb / 1024.0, 1) + " / " +
                      Number(sys.gpuMemTotalMb / 1024.0, 1) + " GB");

        const double fraction =
            sys.budgetMs > 0.0 ? sys.frameTimeMs / sys.budgetMs : 0.0;
        g.Font(15);
        g.Text(QRectF(a.x(), a.y() + 134, 120, 20), "FPS", kDim);
        g.Font(32, true);
        g.Text(QRectF(a.x(), a.y() + 128, a.width(), 40),
               Number(sys.fps, 0),
               sys.fps >= 0.9 * (sys.budgetMs > 0 ? 1000.0 / sys.budgetMs : 90.0)
                   ? kGreen : kAmber,
               Qt::AlignRight | Qt::AlignVCenter);
        g.Row(a, 7, 24, "Frame time",
              Number(sys.frameTimeMs, 1) + " / " + Number(sys.budgetMs, 1) +
                  " ms");
        g.Bar(QRectF(a.x(), a.y() + 198, a.width(), 9), fraction,
              Level(fraction));
        g.Row(a, 9, 24, "Network latency", Na(sys.networkLatencyMs, " ms", 1),
              sys.networkLatencyMs < 0 ? kDim
                  : Level(sys.networkLatencyMs / 50.0));
    }
    painter.end();
    return image;
}
}
