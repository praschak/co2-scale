#pragma once

#include <cmath>
#include <cstddef>
#include <cstdint>

namespace ScaleLogic {

constexpr int32_t kHx711Min = -8388608L;
constexpr int32_t kHx711Max = 8388607L;
constexpr float kNoBottleThresholdG = 500.0f;

enum class State {
  SensorError,
  Unstable,
  Uncalibrated,
  NoBottle,
  Valid,
};

struct Calibration {
  int32_t zeroRaw = 0;
  float countsPerG = 0.0f;
};

struct References {
  float emptyG = 0.0f;
  float fullG = 0.0f;
  bool estimated = true;
};

inline bool validRawSample(int32_t raw) {
  return raw > kHx711Min && raw < kHx711Max;
}

inline bool validCalibration(const Calibration& calibration) {
  return validRawSample(calibration.zeroRaw) &&
         std::isfinite(calibration.countsPerG) &&
         std::fabs(calibration.countsPerG) > 0.000001f &&
         std::fabs(calibration.countsPerG) < 1000000.0f;
}

inline bool validReferences(const References& references) {
  return std::isfinite(references.emptyG) && std::isfinite(references.fullG) &&
         references.emptyG >= 0.0f && references.fullG > references.emptyG &&
         references.fullG <= 20000.0f;
}

inline bool calibrationFactor(int32_t zeroRaw, int32_t referenceRaw,
                              float referenceG, int32_t spread,
                              float& countsPerG) {
  if (!std::isfinite(referenceG) || referenceG <= 0.0f || spread < 0) {
    return false;
  }
  const float delta = static_cast<float>(referenceRaw - zeroRaw);
  if (std::fabs(delta) <= 10.0f * static_cast<float>(spread)) {
    return false;
  }
  countsPerG = delta / referenceG;
  return std::isfinite(countsPerG) && std::fabs(countsPerG) > 0.000001f &&
         std::fabs(countsPerG) < 1000000.0f;
}

inline bool grossGrams(const Calibration& calibration, float raw,
                       float& grossG) {
  if (!validCalibration(calibration) || !std::isfinite(raw)) {
    return false;
  }
  grossG = (raw - static_cast<float>(calibration.zeroRaw)) /
           calibration.countsPerG;
  return std::isfinite(grossG);
}

inline bool estimatedReferences(float fullG, float nominalContentG,
                                References& references) {
  if (!std::isfinite(fullG) || !std::isfinite(nominalContentG) ||
      nominalContentG <= 0.0f || fullG <= nominalContentG) {
    return false;
  }
  const References candidate{fullG - nominalContentG, fullG, true};
  if (!validReferences(candidate)) {
    return false;
  }
  references = candidate;
  return true;
}

inline float remainingGrams(float grossG, const References& references) {
  const float capacity = references.fullG - references.emptyG;
  const float remaining = grossG - references.emptyG;
  if (remaining < 0.0f) {
    return 0.0f;
  }
  if (remaining > capacity) {
    return capacity;
  }
  return remaining;
}

inline int fillPercent(float grossG, const References& references) {
  return static_cast<int>(std::lround(
      100.0f * remainingGrams(grossG, references) /
      (references.fullG - references.emptyG)));
}

inline State stateFor(bool sensorOk, bool stable, bool hasMeasurement,
                      float raw, const Calibration& calibration,
                      const References& references) {
  if (!sensorOk) {
    return State::SensorError;
  }
  if (!stable || !hasMeasurement) {
    return State::Unstable;
  }
  float grossG = 0.0f;
  if (!grossGrams(calibration, raw, grossG)) {
    return State::Uncalibrated;
  }
  if (!validReferences(references)) {
    return State::Uncalibrated;
  }
  return grossG < kNoBottleThresholdG ? State::NoBottle : State::Valid;
}

template <std::size_t Size>
class RawWindow {
 public:
  void add(int32_t value) {
    values_[position_] = value;
    position_ = (position_ + 1) % Size;
    if (count_ < Size) {
      ++count_;
    }
  }

  void clear() {
    count_ = 0;
    position_ = 0;
  }

  bool full() const { return count_ == Size; }
  std::size_t count() const { return count_; }

  float median() const {
    if (count_ == 0) {
      return NAN;
    }
    float sorted[Size];
    for (std::size_t i = 0; i < count_; ++i) {
      sorted[i] = static_cast<float>(values_[i]);
    }
    for (std::size_t i = 1; i < count_; ++i) {
      const float value = sorted[i];
      std::size_t j = i;
      while (j > 0 && sorted[j - 1] > value) {
        sorted[j] = sorted[j - 1];
        --j;
      }
      sorted[j] = value;
    }
    if (count_ % 2 == 1) {
      return sorted[count_ / 2];
    }
    return (sorted[count_ / 2 - 1] + sorted[count_ / 2]) / 2.0f;
  }

  int32_t span() const {
    if (count_ == 0) {
      return 0;
    }
    int32_t minimum = values_[0];
    int32_t maximum = values_[0];
    for (std::size_t i = 1; i < count_; ++i) {
      if (values_[i] < minimum) {
        minimum = values_[i];
      }
      if (values_[i] > maximum) {
        maximum = values_[i];
      }
    }
    return maximum - minimum;
  }

 private:
  int32_t values_[Size] = {};
  std::size_t count_ = 0;
  std::size_t position_ = 0;
};

}  // namespace ScaleLogic
