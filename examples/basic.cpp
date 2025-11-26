#include "jscal/calibration.hpp"
#include <iostream>

int main() {
    jscal::JoystickCalibrator cal(2);
    auto status = cal.status();
    std::cout << "Starting step " << static_cast<int>(status.step) << "\n";

    // Right (X max)
    cal.accumulate({3600, 2048});
    cal.accumulate({3580, 2060});
    cal.commit_step();

    // Down (Y max)
    cal.accumulate({2050, 3600});
    cal.accumulate({2040, 3580});
    cal.commit_step();

    // Left (X min)
    cal.accumulate({520, 2050});
    cal.accumulate({500, 2040});
    cal.commit_step();

    // Up (Y min)
    cal.accumulate({2048, 520});
    cal.accumulate({2055, 500});
    cal.commit_step();

    // Center (average both axes)
    cal.accumulate({2048, 2048});
    cal.accumulate({2052, 2044});
    cal.commit_step();

    status = cal.status();
    std::cout << "Finished? " << status.finished << "\n";
    auto cals = cal.get_calibration();
    std::cout << "X min/center/max: " << cals[0].min << " / " << cals[0].center << " / " << cals[0].max << "\n";
    std::cout << "Y min/center/max: " << cals[1].min << " / " << cals[1].center << " / " << cals[1].max << "\n";
    return 0;
}
