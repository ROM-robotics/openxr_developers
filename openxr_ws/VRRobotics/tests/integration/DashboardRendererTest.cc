#include <cstdlib>
#include <iostream>

#include <QGuiApplication>
#include <QImage>

#include "core/visualization/dashboard/DashboardRenderer.hh"
#include "core/visualization/dashboard/RobotTelemetrySource.hh"
#include "simulators/gazebo_harmonic/gui/GazeboRobotTelemetrySource.hh"

using namespace vr::core;
using vr::gazebo::GazeboRobotTelemetrySource;

#define REQUIRE(condition)                                                    \
    do                                                                        \
    {                                                                         \
        if (!(condition))                                                     \
        {                                                                     \
            std::cerr << "Failed at line " << __LINE__ << ": " #condition     \
                      << '\n';                                                \
            return 1;                                                         \
        }                                                                     \
    } while (false)

namespace
{
// Counts pixels close to `color` inside a region of the image.
int CountColor(const QImage &image, const QRect &region, const QColor &color)
{
    int count = 0;
    for (int y = region.top(); y <= region.bottom(); ++y)
        for (int x = region.left(); x <= region.right(); ++x)
        {
            const QColor pixel = image.pixelColor(x, y);
            if (std::abs(pixel.red() - color.red()) < 12 &&
                std::abs(pixel.green() - color.green()) < 12 &&
                std::abs(pixel.blue() - color.blue()) < 12)
                ++count;
        }
    return count;
}

DashboardData SampleData(double t)
{
    SampleRobotTelemetrySource source;
    DashboardData data;
    data.robot = source.Read(t);
    data.timeSeconds = t;
    data.system.cpuPercent = 37.0;
    data.system.gpuPercent = 62.0;
    data.system.gpuMemUsedMb = 2048.0;
    data.system.gpuMemTotalMb = 12288.0;
    data.system.fps = 90.0;
    data.system.frameTimeMs = 7.8;
    data.system.budgetMs = 11.1;
    data.system.networkLatencyMs = 12.4;
    data.interactionMode = "NAVIGATE";
    return data;
}
}

int main(int argc, char **argv)
{
    qputenv("QT_QPA_PLATFORM", "offscreen");
    QGuiApplication app(argc, argv);
    DashboardRenderer renderer;

    const QColor kRed(248, 81, 73);
    const QColor kGreen(63, 185, 80);
    const QRect collisionPanel(30, 440, 290, 60);

    // t = 5 s: no collision, so the collision panel shows green CLEAR.
    const DashboardData clear = SampleData(5.0);
    REQUIRE(!clear.robot.collision.inCollision);
    const QImage clearImage = renderer.Render(clear);
    REQUIRE(clearImage.size() == QSize(DashboardRenderer::kWidth,
                                       DashboardRenderer::kHeight));
    REQUIRE(clearImage.pixelColor(2, 2).alpha() < 255);  // rounded corner
    REQUIRE(clearImage.pixelColor(500, 300).alpha() > 200);
    REQUIRE(CountColor(clearImage, collisionPanel, kGreen) > 100);
    REQUIRE(CountColor(clearImage, collisionPanel, kRed) == 0);

    // t = 18 s: the sample robot is colliding with the box, shown in red.
    const DashboardData hit = SampleData(18.0);
    REQUIRE(hit.robot.collision.inCollision);
    const QImage hitImage = renderer.Render(hit);
    REQUIRE(CountColor(hitImage, collisionPanel, kRed) > 100);

    // Without a robot the robot panels show "--" and no collision colours.
    DashboardData none = clear;
    none.robot = GazeboRobotTelemetrySource("robot").Read(0.0);
    REQUIRE(none.robot.origin == RobotState::Origin::None);
    const QImage noneImage = renderer.Render(none);
    REQUIRE(CountColor(noneImage, collisionPanel, kRed) == 0);
    REQUIRE(CountColor(noneImage, collisionPanel, kGreen) == 0);

    if (const char *dir = std::getenv("DASHBOARD_PNG_DIR"))
    {
        const QString base = QString::fromUtf8(dir);
        clearImage.save(base + "/dashboard_sample.png");
        hitImage.save(base + "/dashboard_collision.png");
        noneImage.save(base + "/dashboard_no_robot.png");
    }

    std::cout << "DashboardRenderer tests passed\n";
    return 0;
}
