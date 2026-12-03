#pragma once

#include "core/types/Telemetry.hh"

namespace vr::core
{
// Fills RobotState for the dashboard. Called a few times a second from the
// dashboard worker thread. Simulator-specific sources live with their
// simulator (e.g. simulators/gazebo_harmonic/gui/GazeboRobotTelemetrySource).
class RobotTelemetrySource
{
public:
    virtual ~RobotTelemetrySource() = default;
    virtual const char *Name() const = 0;
    virtual RobotState Read(double timeSeconds) = 0;
};

// Animated demo values so the dashboard can be seen and tuned in VR before a
// robot exists. Every value is invented; the dashboard marks it SAMPLE DATA.
class SampleRobotTelemetrySource : public RobotTelemetrySource
{
public:
    const char *Name() const override { return "sample"; }
    RobotState Read(double timeSeconds) override;
};

// Round-trip delay between the PC and the headset. WiVRn does not expose it
// to OpenXR applications, so the sample below is invented; a real probe can
// ping the headset or read WiVRn's statistics.
class NetworkLatencyProbe
{
public:
    virtual ~NetworkLatencyProbe() = default;
    virtual double LatencyMs(double timeSeconds) = 0;  // < 0 = unavailable
};

class SampleNetworkLatencyProbe : public NetworkLatencyProbe
{
public:
    double LatencyMs(double timeSeconds) override;
};
}
