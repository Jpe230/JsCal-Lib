# JsCal-Lib

Lightweight joystick calibration helper for 12-bit ADC values (0-4095). It exposes a small C++ API plus C bindings so SDL + Borealis applications can guide the player through center/min/max captures and apply the resulting scaling.

## Concepts
- **State machine:** Fixed flow for two axes: `Right (X max) -> Down (Y max) -> Left (X min) -> Up (Y min) -> Center (both axes) -> Done`. The UI shows prompts in that order and calls `record_sample`/`commit_step` when the user confirms.
- **Calibration math:** Raw values are mapped to `[-1, 1]` using a piecewise linear curve around the captured center: values above center use `scale_pos`, values below center use `scale_neg`.
- **Common structs:** `AxisCalibration` holds raw min/center/max and the derived scales. `Status` reports the active step and whether calibration is finished.

## Building
```
cmake -S . -B build
cmake --build build
```
`JSCAL_BUILD_EXAMPLES=ON` builds the sample in `examples/basic.cpp`.

## Usage
```cpp
#include "jscal/calibration.hpp"

jscal::JoystickCalibrator cal(2); // two axes

auto s = cal.status(); // Step::Right to start
// Stream samples for each prompt; commit once per step
cal.accumulate({x_right_adc1, y_idle});
cal.accumulate({x_right_adc2, y_idle});
cal.commit_step(); // Right -> X max

cal.accumulate({x_idle, y_down1});
cal.accumulate({x_idle, y_down2});
cal.commit_step(); // Down -> Y max

cal.accumulate({x_left1, y_idle});
cal.accumulate({x_left2, y_idle});
cal.commit_step(); // Left -> X min

cal.accumulate({x_idle, y_up1});
cal.accumulate({x_idle, y_up2});
cal.commit_step(); // Up -> Y min

cal.accumulate({x_center1, y_center1});
cal.accumulate({x_center2, y_center2});
cal.commit_step(); // Center -> both centers

float normalizedX = cal.apply(0, current_x_adc); // [-1, 1] X
float normalizedY = cal.apply(1, current_y_adc); // [-1, 1] Y
auto both = cal.get_calibration();               // both axes in ADC space
```

