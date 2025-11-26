// Implementation of the lightweight joystick calibration helper.
#include "jscal/calibration.hpp"

#include <algorithm>
#include <stdexcept>

namespace jscal {

namespace {
float clampf(float v, float lo, float hi) {
    return std::max(lo, std::min(hi, v));
}
}  // namespace

JoystickCalibrator::JoystickCalibrator(std::size_t axis_count,
                                       uint16_t adc_min,
                                       uint16_t adc_max)
    : adc_min_(adc_min),
      adc_max_(adc_max),
      axes_(axis_count),
      captures_(axis_count),
      pending_(axis_count) {
    if (axis_count != 2) {
        throw std::invalid_argument("JoystickCalibrator expects 2 axes");
    }
    status_.axis_index = 0;
    status_.step = Step::Right;
    status_.finished = false;
}

Status JoystickCalibrator::record_sample(const Sample& sample) {
    accumulate(sample);
    return commit_step();
}

void JoystickCalibrator::accumulate(const Sample& sample) {
    if (status_.finished) return;
    pending_[0].update(sample.x);
    pending_[1].update(sample.y);
}

Status JoystickCalibrator::commit_step() {
    if (status_.finished) {
        return status_;
    }
    if (pending_[0].count == 0 && pending_[1].count == 0) {
        return status_; // nothing to do
    }

    // Steps: Right (X max), Down (Y max), Left (X min), Up (Y min), Center (both centers)
    switch (status_.step) {
        case Step::Right: {
            AxisCapture& cap = captures_[0];
            cap.max = pending_[0].max;
            cap.has_max = true;
            break;
        }
        case Step::Down: {
            AxisCapture& cap = captures_[1];
            cap.max = pending_[1].max;
            cap.has_max = true;
            break;
        }
        case Step::Left: {
            AxisCapture& cap = captures_[0];
            cap.min = pending_[0].min;
            cap.has_min = true;
            break;
        }
        case Step::Up: {
            AxisCapture& cap = captures_[1];
            cap.min = pending_[1].min;
            cap.has_min = true;
            break;
        }
        case Step::Center: {
            AxisCapture& capX = captures_[0];
            AxisCapture& capY = captures_[1];
            if (pending_[0].count > 0) {
                capX.center = static_cast<uint16_t>(pending_[0].sum / pending_[0].count);
                capX.has_center = true;
            }
            if (pending_[1].count > 0) {
                capY.center = static_cast<uint16_t>(pending_[1].sum / pending_[1].count);
                capY.has_center = true;
            }
            axes_[0] = compute(capX);
            axes_[1] = compute(capY);
            break;
        }
        case Step::Done:
            return status_;
    }

    // reset pending aggregates
    for (auto& p : pending_) p.reset();
    advance_step();
    return status_;
}

Status JoystickCalibrator::status() const { return status_; }

std::array<AxisCalibration, 2> JoystickCalibrator::get_calibration() const {
    if (axes_.size() != 2) {
        throw std::logic_error("calibration expects exactly two axes");
    }
    return {axes_[0], axes_[1]};
}

AxisCalibration JoystickCalibrator::compute(
    const AxisCapture& capture) const {
    AxisCalibration out{};
    out.min = capture.has_min ? capture.min : adc_min_;
    out.center = capture.has_center ? capture.center : (adc_max_ + adc_min_) / 2;
    out.max = capture.has_max ? capture.max : adc_max_;

    const float below = static_cast<float>(out.center) -
                        static_cast<float>(out.min);
    const float above = static_cast<float>(out.max) -
                        static_cast<float>(out.center);

    out.scale_neg = (below > 0.0f) ? (-1.0f / below) : 0.0f;
    out.scale_pos = (above > 0.0f) ? (1.0f / above) : 0.0f;
    return out;
}

void JoystickCalibrator::advance_step() {
    if (status_.step == Step::Done) {
        return;
    }

    switch (status_.step) {
        case Step::Right:
            status_.step = Step::Down;
            break;
        case Step::Down:
            status_.step = Step::Left;
            break;
        case Step::Left:
            status_.step = Step::Up;
            break;
        case Step::Up:
            status_.step = Step::Center;
            break;
        case Step::Center:
            status_.step = Step::Done;
            status_.finished = true;
            break;
        case Step::Done:
            break;
    }
}

}  // namespace jscal
