#include "ClockView.h"

#include "AppConfig.h"
#include "StockService.h"

namespace paperdesk {
namespace {

constexpr int kStockMargin = 20;
constexpr int kStockStatusWidth = 256;
constexpr int kStockStatusTop = 12;
constexpr int kStockStatusHeight = 44;

void drawStockStatus(time_t now, int batteryPercent) {
  auto& screen = M5.Display;
  char timeLabel[8] = "--:--";
  struct tm localTime {};
  if (now >= kEarliestValidTime && localtime_r(&now, &localTime)) {
    strftime(timeLabel, sizeof(timeLabel), "%H:%M", &localTime);
  }
  char batteryLabel[8] = "--%";
  if (batteryPercent >= 0 && batteryPercent <= 100) {
    snprintf(batteryLabel, sizeof(batteryLabel), "%d%%", batteryPercent);
  }
  const String status = String(timeLabel) + "  ·  电量 " + batteryLabel;
  screen.setTextSize(1);
  screen.setTextColor(TFT_BLACK, TFT_WHITE);
  screen.setFont(&fonts::efontCN_24);
  screen.setTextDatum(textdatum_t::top_right);
  screen.drawString(status, screen.width() - kStockMargin, 23);
}

String formatQuoteTime(const StockService::Quote& quote) {
  const unsigned minuteOfDay = quote.lastMinute < StockService::kSessionMinutes
      ? 9 * 60 + 30 + quote.lastMinute
      : 13 * 60 + quote.lastMinute - StockService::kSessionMinutes;
  char text[24];
  snprintf(text, sizeof(text), "%02u-%02u  %02u:%02u",
           unsigned(quote.tradingDate / 100 % 100), unsigned(quote.tradingDate % 100),
           minuteOfDay / 60, minuteOfDay % 60);
  return text;
}

void drawStockChart(const StockService::Quote& quote, int left, int right, int yTop, int yBottom) {
  auto& screen = M5.Display;
  const int chartRight = right - 56;
  const int middle = (left + chartRight) / 2;
  float low = quote.prices[quote.lastMinute];
  float high = low;
  for (const float price : quote.prices) {
    if (price <= 0) continue;
    low = min(low, price);
    high = max(high, price);
  }
  if (quote.previousClose > 0) {
    const float deviation = max(high - quote.previousClose, quote.previousClose - low);
    low = quote.previousClose - deviation;
    high = quote.previousClose + deviation;
  }
  const float padding = max((high - low) * 0.06f, high * 0.001f);
  const float minPrice = max(0.0f, low - padding);
  const float maxPrice = high + padding;
  const int height = yBottom - yTop;
  const auto toY = [=](float price) {
    return yBottom - static_cast<int>((price - minPrice) / (maxPrice - minPrice) * height);
  };

  screen.setFont(&fonts::Font2);
  screen.setTextDatum(textdatum_t::middle_right);
  for (int i = 0; i <= 4; ++i) {
    const int y = yBottom - height * i / 4;
    for (int x = left; x <= chartRight; x += 8) screen.drawFastHLine(x, y, 3, TFT_LIGHTGREY);
    const float value = minPrice + (maxPrice - minPrice) * i / 4;
    screen.drawString(String(value, high >= 1000 ? 1 : 2), right, y);
  }
  for (int y = yTop; y <= yBottom; y += 8) screen.drawFastVLine(middle, y, 3, TFT_LIGHTGREY);

  int lastX = -1;
  int lastY = 0;
  for (size_t i = 0; i <= quote.lastMinute; ++i) {
    if (i == StockService::kSessionMinutes) lastX = -1;
    const float price = quote.prices[i];
    if (price <= 0) continue;
    const int x = left + (chartRight - left) * i / (StockService::kMinuteSlots - 1);
    const int y = toY(price);
    if (lastX >= 0) {
      screen.drawLine(lastX, lastY, x, y, TFT_BLACK);
      screen.drawLine(lastX, lastY + 1, x, y + 1, TFT_BLACK);
    }
    lastX = x;
    lastY = y;
  }
  screen.fillCircle(lastX, lastY, 3, TFT_BLACK);

  screen.setTextDatum(textdatum_t::top_left);
  screen.drawString("09:30", left, yBottom + 10);
  screen.setTextDatum(textdatum_t::top_center);
  screen.drawString("11:30 / 13:00", middle, yBottom + 10);
  screen.setTextDatum(textdatum_t::top_right);
  screen.drawString("15:00", chartRight, yBottom + 10);
}

}  // namespace

void ClockView::refreshStockStatus(time_t now, int batteryPercent) {
  auto& screen = M5.Display;
  const int left = screen.width() - kStockStatusWidth;
  screen.waitDisplay();
  screen.setEpdMode(m5gfx::epd_mode_t::epd_fastest);
  screen.startWrite();
  screen.fillRect(left, kStockStatusTop, kStockStatusWidth, kStockStatusHeight, TFT_WHITE);
  drawStockStatus(now, batteryPercent);
  screen.endWrite();
  // The PaperS3 panel tracks the rotated bounds of the pixels just drawn.
  screen.display();
}

void ClockView::showStocks(const StockService& stocks, time_t now, int batteryPercent) {
  beginFrame(false);
  auto& screen = M5.Display;
  constexpr int kGap = 16;
  constexpr int kCardTop = 68;
  constexpr int kInset = 18;
  const int cardWidth = (screen.width() - 2 * kStockMargin - kGap) / 2;
  const int cardBottom = screen.height() - kStockMargin;

  screen.setTextSize(1);
  screen.setFont(&fonts::efontCN_24_b);
  screen.setTextDatum(textdatum_t::top_left);
  screen.drawString("自选股票", kStockMargin, 23);
  drawStockStatus(now, batteryPercent);

  for (size_t slot = 0; slot < StockService::kSlots; ++slot) {
    const int cardLeft = kStockMargin + slot * (cardWidth + kGap);
    const int left = cardLeft + kInset;
    const int right = cardLeft + cardWidth - kInset;
    const int center = cardLeft + cardWidth / 2;
    const int middleY = (kCardTop + cardBottom) / 2;
    const auto& quote = stocks.quote(slot);
    screen.drawRoundRect(cardLeft, kCardTop, cardWidth, cardBottom - kCardTop, 15, TFT_BLACK);
    screen.setTextDatum(textdatum_t::top_left);
    screen.setFont(&fonts::efontCN_24_b);
    if (!quote.code[0]) {
      screen.drawString(slot == 0 ? "左侧股票" : "右侧股票", left, kCardTop + 20);
      screen.setFont(&fonts::efontCN_16);
      screen.setTextDatum(textdatum_t::middle_center);
      screen.drawString("在 Web 管理后台添加股票", center, middleY);
      continue;
    }

    if (screen.textWidth(quote.name) > right - left - 86) screen.setFont(&fonts::efontCN_16);
    screen.drawString(quote.name[0] ? quote.name : quote.code, left, kCardTop + 20);
    if (quote.name[0]) {
      screen.setTextDatum(textdatum_t::top_right);
      screen.setFont(&fonts::Font2);
      screen.drawString(quote.code, right, kCardTop + 26);
    }

    const auto status = stocks.status(slot);
    if (!quote.count) {
      screen.setFont(&fonts::efontCN_16);
      screen.setTextDatum(textdatum_t::middle_center);
      const char* message = "正在获取分时行情…";
      if (status == StockService::Status::kNetworkError) message = "行情连接失败，将自动重试";
      if (status == StockService::Status::kNoData) message = "接口暂无分时数据，请核对股票代码";
      screen.drawString(message, center, middleY);
      continue;
    }

    const float price = quote.prices[quote.lastMinute];
    String summary(price, 2);
    if (quote.previousClose > 0) {
      const float change = (price / quote.previousClose - 1.0f) * 100.0f;
      char changeText[20];
      snprintf(changeText, sizeof(changeText), "  %+.2f%%", change);
      summary += changeText;
    }
    screen.setTextDatum(textdatum_t::top_left);
    screen.setFont(&fonts::Font4);
    screen.drawString(summary, left, kCardTop + 60);
    screen.setTextDatum(textdatum_t::top_right);
    screen.setFont(&fonts::efontCN_16);
    String date = formatQuoteTime(quote);
    if (status != StockService::Status::kReady) date += "  缓存";
    screen.drawString(date, right, kCardTop + 69);
    drawStockChart(quote, left + 2, right, kCardTop + 127, cardBottom - 48);
  }
  endFrame();
}

}  // namespace paperdesk
