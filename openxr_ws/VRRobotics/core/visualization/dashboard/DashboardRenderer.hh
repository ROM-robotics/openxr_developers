#pragma once

#include <QImage>

#include "core/types/Telemetry.hh"

namespace vr::core
{
// Draws the dashboard into an RGBA image. The image is later shown as an
// OpenXR quad layer, so it is drawn at its final pixel size and stays crisp.
class DashboardRenderer
{
public:
    static constexpr int kWidth = 1024;
    static constexpr int kHeight = 640;

    // Format_RGBA8888, semi-transparent background.
    QImage Render(const DashboardData &data) const;
};
}
