#pragma once

#include <Arduino.h>
#include <freertos/queue.h>

namespace paperdesk {

class StockService {
 public:
  static constexpr size_t kSlots = 2;
  static constexpr size_t kSessionMinutes = 121;
  static constexpr size_t kMinuteSlots = 2 * kSessionMinutes;

  struct Quote {
    char code[9];
    char name[49];
    uint32_t tradingDate;
    float previousClose;
    uint16_t lastMinute;
    uint16_t count;
    float prices[kMinuteSlots];
  };

  enum class Status : uint8_t { kIdle, kReady, kNetworkError, kNoData };
  enum class SaveResult : uint8_t { kOk, kInvalidCode, kDuplicate, kStorageError };

  void begin();
  SaveResult saveSelection(const String& top, const String& bottom);
  uint32_t revision() const { return revision_; }
  bool hasSelection() const { return quotes_[0].code[0] || quotes_[1].code[0]; }
  const Quote& quote(size_t slot) const { return quotes_[slot]; }
  Status status(size_t slot) const { return statuses_[slot]; }

  void requestRefresh();
  void stopRefresh(bool timedOut = false);
  void update(bool canFetch);
  bool refreshing() const;
  bool consumeChanged();

 private:
  struct Job {
    QueueHandle_t queue;
    uint32_t generation;
    size_t slot;
    char code[9];
  };

  struct Result {
    uint32_t generation;
    size_t slot;
    Quote quote;
    Status status;
  };

  static void fetchTask(void* arg);
  static bool persist(const Quote (&quotes)[kSlots]);

  Quote quotes_[kSlots]{};
  Status statuses_[kSlots]{};
  bool pending_[kSlots]{};
  bool retryPending_[kSlots]{};
  uint32_t retryStartedMs_[kSlots]{};
  QueueHandle_t results_ = nullptr;
  uint32_t generation_ = 0;
  uint32_t revision_ = 0;
  uint32_t lastCacheWriteMs_ = 0;
  bool inFlight_ = false;
  bool changed_ = false;
  bool cacheDirty_ = false;
  bool cacheWriteDue_ = false;
};

}  // namespace paperdesk
