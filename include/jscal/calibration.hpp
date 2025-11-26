// Lightweight joystick calibration helper for 12-bit ADC inputs.
#pragma once

#include <cstddef>
#include <cstdint>
#include <array>
#include <vector>

namespace jscal {

// Step the UI should guide the user through.
enum class Step {
    Right,   // Move X fully right
    Down,    // Move Y fully down
    Left,    // Move X fully left
    Up,      // Move Y fully up
    Center,  // Release and let the stick rest in center
    Done
};

// Per-axis calibration data (raw capture and derived scaling).
struct AxisCalibration {
    uint16_t min = 0;
    uint16_t center = 0;
    uint16_t max = 0;
    float scale_neg = 0.0f;  // multiplier for samples below center
    float scale_pos = 0.0f;  // multiplier for samples above center
};

// Progress information returned after each user action.
struct Status {
    std::size_t axis_index = 0;
    Step step = Step::Center;
    bool finished = false;
};

class JoystickCalibrator {
public:
    // Always two axes; axis_count is kept for future compatibility but must be 2.
    JoystickCalibrator(std::size_t axis_count = 2,
                       uint16_t adc_min = 0,
                       uint16_t adc_max = 4095);

    struct Sample {
        uint16_t x;
        uint16_t y;
    };

    // Simple path: capture one reading for both axes and advance the active step.
    Status record_sample(const Sample& sample);

    // Streaming path: accumulate many readings (e.g., while the user holds).
    void accumulate(const Sample& sample);
    Status commit_step();

    Status status() const;
    bool complete() const { return status_.finished; }

    // Get the captured calibration for both axes (raw ADC space).
    std::array<AxisCalibration, 2> get_calibration() const;

private:
    struct AxisCapture {
        uint16_t min = 0;
        uint16_t center = 0;
        uint16_t max = 0;
        bool has_min = false;
        bool has_center = false;
        bool has_max = false;
    };

    AxisCalibration compute(const AxisCapture& capture) const;
    void advance_step();

    struct PendingAggregate {
        uint64_t sum = 0;   // sum of samples
        uint32_t count = 0; // number of samples
        uint16_t min = 0xFFFF; // lowest observed
        uint16_t max = 0;      // highest observed
        void update(uint16_t v) {
            sum += v;
            count += 1;
            min = std::min(min, v);
            max = std::max(max, v);
        }
        void reset() {
            sum = 0;
            count = 0;
            min = 0xFFFF;
            max = 0;
        }
    };
    std::vector<PendingAggregate> pending_;

    uint16_t adc_min_;
    uint16_t adc_max_;
    Status status_{};
    std::vector<AxisCalibration> axes_;
    std::vector<AxisCapture> captures_;
};

}  // namespace jscal
