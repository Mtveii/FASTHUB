#pragma once

#include <QString>

namespace fasthub::ui::tokens {

// Spacing scale
constexpr const char *kSpace1 = "4px";
constexpr const char *kSpace2 = "8px";
constexpr const char *kSpace3 = "12px";
constexpr const char *kSpace4 = "16px";
constexpr const char *kSpace5 = "24px";
constexpr const char *kSpace6 = "32px";

// Numeric mirrors for QLayout APIs (setContentsMargins/setSpacing take ints).
constexpr int kSpace1Px = 4;
constexpr int kSpace2Px = 8;
constexpr int kSpace3Px = 12;
constexpr int kSpace4Px = 16;
constexpr int kSpace5Px = 24;
constexpr int kSpace6Px = 32;

// Radius scale
constexpr const char *kRadiusXs = "4px";
constexpr const char *kRadiusSm = "6px";
constexpr const char *kRadiusMd = "8px";
constexpr const char *kRadiusLg = "12px";
constexpr const char *kRadiusFull = "9999px";

// Motion scale
constexpr int kDurationFast = 120;
constexpr int kDurationBase = 180;
constexpr int kDurationSlow = 280;

} // namespace fasthub::ui::tokens
