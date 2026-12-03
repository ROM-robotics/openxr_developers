#pragma once

#include <array>
#include <optional>
#include <string>

#include <gz/math/Pose3.hh>

#include "core/grasping/ObjectTransform.hh"

// Which hand holds which object. A model can be held by one hand only, so the
// two controllers never fight over the same object.
namespace vr::core
{
class ObjectGrab
{
public:
    // Starts a grab. Refused (false) when the other hand already holds the
    // model or this hand is already holding something.
    bool Begin(unsigned int hand, const std::string &model,
               const gz::math::Pose3d &grip, const gz::math::Pose3d &object)
    {
        if (hand > 1 || model.empty() || holds_[hand] || HolderOf(model) >= 0)
            return false;
        holds_[hand] = Hold{model, ObjectTransform::Offset(grip, object),
                            grip};
        return true;
    }

    // Where the held model should be for the current grip pose.
    std::optional<gz::math::Pose3d> Target(
        unsigned int hand, const gz::math::Pose3d &grip) const
    {
        if (hand > 1 || !holds_[hand])
            return std::nullopt;
        return ObjectTransform::Apply(grip, holds_[hand]->offset);
    }

    // True once the hand has moved away from where it grabbed.
    bool Moved(unsigned int hand, const gz::math::Pose3d &grip) const
    {
        return hand <= 1 && holds_[hand] &&
               ObjectTransform::Moved(holds_[hand]->startGrip, grip);
    }

    void End(unsigned int hand)
    {
        if (hand <= 1)
            holds_[hand].reset();
    }
    void Clear() { holds_ = {}; }

    bool Holding(unsigned int hand) const { return hand <= 1 && holds_[hand]; }
    const std::string &Model(unsigned int hand) const
    {
        static const std::string none;
        return Holding(hand) ? holds_[hand]->model : none;
    }
    // Hand holding the model, or -1.
    int HolderOf(const std::string &model) const
    {
        for (unsigned int i = 0; i < 2; ++i)
        {
            if (holds_[i] && holds_[i]->model == model)
                return static_cast<int>(i);
        }
        return -1;
    }

private:
    struct Hold
    {
        std::string model;
        gz::math::Pose3d offset;
        gz::math::Pose3d startGrip;
    };
    std::array<std::optional<Hold>, 2> holds_;
};
}
