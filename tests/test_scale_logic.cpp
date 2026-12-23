#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>

#include "ScaleLogic.h"

using ScaleLogic::Calibration;
using ScaleLogic::RawWindow;
using ScaleLogic::References;
using ScaleLogic::State;

void check(bool condition, const char* message) {
  if (!condition) {
    std::cerr << message << '\n';
    std::exit(1);
  }
}

void near(float actual, float expected, float tolerance, const char* message) {
  check(std::fabs(actual - expected) <= tolerance, message);
}

void testBothSigns() {
  for (float direction : {1.0f, -1.0f}) {
    float factor = 0.0f;
    check(ScaleLogic::calibrationFactor(-1000, -1000 + direction * 200000,
                                       2000.0f, 2, factor),
          "calibration factor rejected");
    near(factor, direction * 100.0f, 0.0001f, "wrong signed factor");
    Calibration calibration{-1000, factor};
    float gross = 0.0f;
    check(ScaleLogic::grossGrams(calibration,
                                -1000 + direction * 123450, gross),
          "gross conversion rejected");
    near(gross, 1234.5f, 0.01f, "wrong signed conversion");
  }
}

void testCalibrationValidation() {
  float factor = 1.0f;
  check(!ScaleLogic::calibrationFactor(0, 100, 0.0f, 0, factor),
        "zero reference mass accepted");
  check(!ScaleLogic::calibrationFactor(0, 100, -1.0f, 0, factor),
        "negative reference mass accepted");
  check(!ScaleLogic::calibrationFactor(0, 19, 1000.0f, 2, factor),
        "weak signal accepted");
  check(!ScaleLogic::validRawSample(ScaleLogic::kHx711Min),
        "negative saturation accepted");
  check(!ScaleLogic::validRawSample(ScaleLogic::kHx711Max),
        "positive saturation accepted");
  check(ScaleLogic::validRawSample(0), "valid raw sample rejected");
  check(!ScaleLogic::validCalibration({ScaleLogic::kHx711Min, 100.0f}),
        "saturated zero accepted");
  check(!ScaleLogic::validCalibration({0, 0.0f}), "zero factor accepted");
  check(!ScaleLogic::validCalibration(
            {0, std::numeric_limits<float>::infinity()}),
        "infinite factor accepted");
}

void testFillLevel() {
  const References references{5900.0f, 8000.0f, true};
  near(ScaleLogic::remainingGrams(6636.0f, references), 736.0f, 0.001f,
       "wrong remaining mass");
  check(ScaleLogic::fillPercent(6636.0f, references) == 35,
        "35 percent case failed");
  check(ScaleLogic::fillPercent(6950.0f, references) == 50,
        "50 percent case failed");
  check(ScaleLogic::fillPercent(5000.0f, references) == 0,
        "lower clamp failed");
  check(ScaleLogic::fillPercent(9000.0f, references) == 100,
        "upper clamp failed");
  check(!ScaleLogic::validReferences({8000.0f, 5900.0f, false}),
        "reversed references accepted");
  check(!ScaleLogic::validReferences({-1.0f, 8000.0f, false}),
        "negative reference accepted");
  check(!ScaleLogic::validReferences(
            {5900.0f, std::numeric_limits<float>::quiet_NaN(), false}),
        "NaN reference accepted");
}

void testStates() {
  const Calibration calibration{-448332, 104.050251f};
  const References references{5900.0f, 8000.0f, true};
  check(ScaleLogic::stateFor(false, true, true, 1000.0f, calibration,
                             references) == State::SensorError,
        "sensor error priority failed");
  check(ScaleLogic::stateFor(true, false, true, 1000.0f, calibration,
                             references) == State::Unstable,
        "unstable state failed");
  check(ScaleLogic::stateFor(true, true, false, 1000.0f, calibration,
                             references) == State::Unstable,
        "missing measurement state failed");
  check(ScaleLogic::stateFor(true, true, true, 1000.0f, {0, 0}, references) ==
            State::Uncalibrated,
        "uncalibrated state failed");
  check(ScaleLogic::stateFor(true, true, true, 1000.0f, calibration,
                             {0, 0, true}) == State::Uncalibrated,
        "missing references state failed");
  check(ScaleLogic::stateFor(true, true, true, 0.0f, {0, 100.0f},
                             references) == State::NoBottle,
        "removed bottle state failed");
  check(ScaleLogic::stateFor(true, true, true, 1000.0f, {0, 1.0f},
                             references) == State::Valid,
        "valid state failed");
}

void testBottleReplacement() {
  References references{};
  check(ScaleLogic::estimatedReferences(7000.0f, 2000.0f, references),
        "full bottle references rejected");
  near(references.emptyG, 5000.0f, 0.001f, "wrong estimated empty mass");
  near(references.fullG, 7000.0f, 0.001f, "wrong full mass");
  check(references.estimated, "estimated reference flag missing");
  check(!ScaleLogic::estimatedReferences(1500.0f, 2000.0f, references),
        "implausible full bottle accepted");
  check(!ScaleLogic::estimatedReferences(
            std::numeric_limits<float>::quiet_NaN(), 2000.0f, references),
        "NaN full bottle accepted");
}

void testRawWindow() {
  RawWindow<5> window;
  check(window.count() == 0 && window.span() == 0, "empty window failed");
  for (int32_t value : {12, -4, 30, 7, 19}) {
    window.add(value);
  }
  check(window.full(), "window did not fill");
  near(window.median(), 12.0f, 0.0f, "wrong median");
  check(window.span() == 34, "wrong span");
  window.add(40);
  near(window.median(), 19.0f, 0.0f, "ring overwrite failed");
  check(window.span() == 44, "ring span failed");
  window.clear();
  check(window.count() == 0 && !window.full(), "window clear failed");
}

int main() {
  testBothSigns();
  testCalibrationValidation();
  testFillLevel();
  testStates();
  testBottleReplacement();
  testRawWindow();
  std::cout << "ScaleLogic: 6 test groups passed\n";
}
