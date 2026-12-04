#pragma once

#include <cmath>

// Iris fits each input's scale to the recorded minimum and maximum. Tiny
// differences from sensor noise must not become a full-scale gesture.
// Keep raw recordings unchanged; use the same projection for training/play.
class IrisMotionInputs {
public:
  static constexpr int count = 4;
  // Acceleration components are in g; activity is gyro magnitude / 5 rad/s.
  // Thus 0.05 means 0.05 g on tilt or 0.25 rad/s on rotation activity.
  static constexpr float minimumSpan = 0.05f;

  void fit(const float (*poses)[count], int poseCount) {
    for (int axis = 0; axis < count; ++axis) {
      low_[axis] = high_[axis] = poseCount > 0 ? poses[0][axis] : 0.0f;
      for (int pose = 1; pose < poseCount; ++pose) {
        low_[axis] = fminf(low_[axis], poses[pose][axis]);
        high_[axis] = fmaxf(high_[axis], poses[pose][axis]);
      }
      enabled_[axis] = high_[axis] - low_[axis] >= minimumSpan;
    }
  }

  void project(const float *raw, float *input) const {
    for (int axis = 0; axis < count; ++axis) {
      input[axis] = enabled_[axis]
        ? fminf(high_[axis], fmaxf(low_[axis], raw[axis])) : 0.0f;
    }
  }

  bool enabled(int axis) const { return enabled_[axis]; }

private:
  float low_[count]{};
  float high_[count]{};
  bool enabled_[count]{};
};
