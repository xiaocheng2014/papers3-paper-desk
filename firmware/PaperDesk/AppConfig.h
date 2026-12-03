#pragma once

#include <Arduino.h>
#include <time.h>

namespace paperdesk {

inline constexpr char kProductName[] = "PaperDesk";
inline constexpr char kHostname[] = "paperdesk";
inline constexpr char kPreferencesNamespace[] = "paperdesk";
inline constexpr char kAdminPassword[] = "xiaocheng2014";
inline constexpr char kTimeZone[] = "CST-8";
inline constexpr char kNtpServer1[] = "ntp.aliyun.com";
inline constexpr char kNtpServer2[] = "ntp1.aliyun.com";
inline constexpr char kNtpServer3[] = "pool.ntp.org";
inline constexpr time_t kEarliestValidTime = 1704067200;  // 2024-01-01 UTC
inline constexpr size_t kUnlockPinLength = 4;

inline constexpr uint32_t kWifiConnectTimeoutMs = 8000;
inline constexpr uint32_t kPortalShutdownDelayMs = 8000;
inline constexpr uint32_t kClockRefreshMs = 60000;
inline constexpr uint32_t kClockWeatherRefreshMs = 5UL * 60UL * 1000UL;
inline constexpr uint32_t kClockNtpRefreshMs = 60UL * 60UL * 1000UL;
inline constexpr uint32_t kClockNetworkTimeoutMs = 45000;
inline constexpr uint32_t kStockRefreshMs = 60000;
inline constexpr uint32_t kStockNetworkTimeoutMs = 45000;
inline constexpr uint32_t kWifiResetHoldMs = 5000;
inline constexpr uint16_t kQualityRefreshMinutes = 30;

}  // namespace paperdesk
