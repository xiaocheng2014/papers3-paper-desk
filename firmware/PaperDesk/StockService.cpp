#include "StockService.h"

#include <HTTPClient.h>
#include <Preferences.h>
#include <StreamString.h>
#include <WiFiClientSecure.h>
#include <cJSON.h>

#include <cmath>
#include <cstring>
#include <memory>
#include <new>

namespace paperdesk {
namespace {

constexpr char kNamespace[] = "paperdesk_stock";
constexpr char kStorageKey[] = "quotes_v2";
constexpr char kLegacyStorageKey[] = "quotes_v1";
constexpr size_t kMaxResponseBytes = 16 * 1024;
constexpr uint32_t kCacheWriteIntervalMs = 15UL * 60UL * 1000UL;
constexpr uint32_t kRetryDelayMs = 1000;

struct LegacyQuote {
  char code[9];
  char name[49];
  uint32_t firstDate;
  uint32_t lastDate;
  uint8_t count;
  float bars[30][4];
};
static_assert(sizeof(LegacyQuote) == 552);

// GlobalSign Root R3, https://secure.globalsign.com/cacert/Root-R3.crt
constexpr char kMarketRootCa[] = R"PEM(-----BEGIN CERTIFICATE-----
MIIDXzCCAkegAwIBAgILBAAAAAABIVhTCKIwDQYJKoZIhvcNAQELBQAwTDEgMB4G
A1UECxMXR2xvYmFsU2lnbiBSb290IENBIC0gUjMxEzARBgNVBAoTCkdsb2JhbFNp
Z24xEzARBgNVBAMTCkdsb2JhbFNpZ24wHhcNMDkwMzE4MTAwMDAwWhcNMjkwMzE4
MTAwMDAwWjBMMSAwHgYDVQQLExdHbG9iYWxTaWduIFJvb3QgQ0EgLSBSMzETMBEG
A1UEChMKR2xvYmFsU2lnbjETMBEGA1UEAxMKR2xvYmFsU2lnbjCCASIwDQYJKoZI
hvcNAQEBBQADggEPADCCAQoCggEBAMwldpB5BngiFvXAg7aEyiie/QV2EcWtiHL8
RgJDx7KKnQRfJMsuS+FggkbhUqsMgUdwbN1k0ev1LKMPgj0MK66X17YUhhB5uzsT
gHeMCOFJ0mpiLx9e+pZo34knlTifBtc+ycsmWQ1z3rDI6SYOgxXG71uL0gRgykmm
KPZpO/bLyCiR5Z2KYVc3rHQU3HTgOu5yLy6c+9C7v/U9AOEGM+iCK65TpjoWc4zd
QQ4gOsC0p6Hpsk+QLjJg6VfLuQSSaGjlOCZgdbKfd/+RFO+uIEn8rUAVSNECMWEZ
XriX7613t2Saer9fwRPvm2L7DWzgVGkWqQPabumDk3F2xmmFghcCAwEAAaNCMEAw
DgYDVR0PAQH/BAQDAgEGMA8GA1UdEwEB/wQFMAMBAf8wHQYDVR0OBBYEFI/wS3+o
LkUkrk1Q+mOai97i3Ru8MA0GCSqGSIb3DQEBCwUAA4IBAQBLQNvAUKr+yAzv95ZU
RUm7lgAJQayzE4aGKAczymvmdLm6AC2upArT9fHxD4q/c2dKg8dEe3jgr25sbwMp
jjM5RcOO5LlXbKr8EpbsU8Yt5CRsuZRj+9xTaGdWPoO4zzUhw8lo/s7awlOqzJCK
6fBdRoyV3XpYKBovHd7NADdBj+1EbddTKJd+82cEHhXXipa0095MJ6RMG3NzdvQX
mcIfeg7jLQitChws/zyrVQ4PkX4268NXSb7hLi18YIvDQVETI53O9zJrlAGomecs
Mx86OyXShkDOOyyGeMlhLxS67ttVb9+E7gUJTb0o2HLO02JQZR7rkpeDMdmztcpH
WD9f
-----END CERTIFICATE-----
)PEM";

bool normalizeCode(String input, char (&code)[9]) {
  input.trim();
  input.toLowerCase();
  if (input.isEmpty()) return true;
  if (input.length() != 6 && input.length() != 8) return false;
  const char* digits = input.c_str() + input.length() - 6;
  const char* market = nullptr;
  if (digits[0] == '6') market = "sh";
  if (digits[0] == '0' || digits[0] == '3') market = "sz";
  if (!market || (input.length() == 8 && !input.startsWith(market))) return false;
  for (size_t i = 0; i < 6; ++i) {
    if (digits[i] < '0' || digits[i] > '9') return false;
  }
  memcpy(code, market, 2);
  memcpy(code + 2, digits, 7);
  return true;
}

class MarketResponse : public StreamString {
 public:
  size_t write(const uint8_t* data, size_t size) override {
    if (size > kMaxResponseBytes - length()) return 0;
    return StreamString::write(data, size);
  }
};

uint32_t parseDate(const char* value) {
  if (!value || strlen(value) != 8) return 0;
  uint32_t date = 0;
  for (size_t i = 0; i < 8; ++i) {
    if (value[i] < '0' || value[i] > '9') return 0;
    date = date * 10 + value[i] - '0';
  }
  const uint32_t month = date / 100 % 100;
  const uint32_t day = date % 100;
  return date >= 19900101 && month >= 1 && month <= 12 && day >= 1 && day <= 31 ? date : 0;
}

float parsePrice(const char* value, bool hasMoreFields = false) {
  if (!value || !*value) return 0;
  char* end = nullptr;
  const float price = strtof(value, &end);
  if ((*end != '\0' && !(hasMoreFields && *end == ' ')) ||
      !std::isfinite(price) || price <= 0 || price > 1000000) return 0;
  return price;
}

int minuteSlot(const char* row) {
  if (!row || strlen(row) < 6 || row[4] != ' ') return -1;
  for (int i = 0; i < 4; ++i) {
    if (row[i] < '0' || row[i] > '9') return -1;
  }
  const int hour = (row[0] - '0') * 10 + row[1] - '0';
  const int minute = (row[2] - '0') * 10 + row[3] - '0';
  if (minute >= 60) return -1;
  const int minutes = hour * 60 + minute;
  constexpr int kMorningOpen = 9 * 60 + 30;
  constexpr int kAfternoonOpen = 13 * 60;
  constexpr int kSessionLength = StockService::kSessionMinutes;
  if (minutes >= kMorningOpen && minutes < kMorningOpen + kSessionLength) {
    return minutes - kMorningOpen;
  }
  if (minutes >= kAfternoonOpen && minutes < kAfternoonOpen + kSessionLength) {
    return kSessionLength + minutes - kAfternoonOpen;
  }
  return -1;
}

bool parseQuote(const char* json, StockService::Quote& quote) {
  const std::unique_ptr<cJSON, decltype(&cJSON_Delete)> root(
      cJSON_ParseWithOpts(json, nullptr, true), cJSON_Delete);
  const auto* code = cJSON_GetObjectItemCaseSensitive(root.get(), "code");
  if (!cJSON_IsNumber(code) || code->valueint != 0) return false;
  const auto* data = cJSON_GetObjectItemCaseSensitive(root.get(), "data");
  const auto* stock = cJSON_GetObjectItemCaseSensitive(data, quote.code);
  const auto* series = cJSON_GetObjectItemCaseSensitive(stock, "data");
  quote.tradingDate = parseDate(cJSON_GetStringValue(cJSON_GetObjectItemCaseSensitive(series, "date")));
  const auto* rows = cJSON_GetObjectItemCaseSensitive(series, "data");
  if (!quote.tradingDate || !cJSON_IsArray(rows)) return false;

  const cJSON* item = nullptr;
  cJSON_ArrayForEach(item, rows) {
    // Each row starts with "HHMM price"; the remaining fields are volume and turnover.
    const char* row = cJSON_GetStringValue(item);
    const int slot = minuteSlot(row);
    if (slot < 0) continue;
    const float price = parsePrice(row + 5, true);
    if (price == 0) continue;
    if (!quote.prices[slot]) ++quote.count;
    quote.prices[slot] = price;
    if (slot > quote.lastMinute) quote.lastMinute = slot;
  }
  if (quote.count == 0) return false;

  const auto* quotes = cJSON_GetObjectItemCaseSensitive(stock, "qt");
  const auto* fields = cJSON_GetObjectItemCaseSensitive(quotes, quote.code);
  const char* name = cJSON_GetStringValue(cJSON_GetArrayItem(fields, 1));
  if (name && strlen(name) < sizeof(quote.name)) strlcpy(quote.name, name, sizeof(quote.name));
  quote.previousClose = parsePrice(cJSON_GetStringValue(cJSON_GetArrayItem(fields, 4)));
  return true;
}

StockService::Status fetchQuote(StockService::Quote& quote) {
  using Status = StockService::Status;
  WiFiClientSecure client;
  client.setCACert(kMarketRootCa);
  client.setHandshakeTimeout(6);
  HTTPClient http;
  http.setConnectTimeout(5000);
  http.setTimeout(5000);
  http.useHTTP10(true);
  const String url = String(F("https://web.ifzq.gtimg.cn/appstock/app/minute/query?code=")) + quote.code;
  if (!http.begin(client, url)) return Status::kNetworkError;
  const int httpStatus = http.GET();
  if (httpStatus != HTTP_CODE_OK) {
    char tlsMessage[100]{};
    const int tlsError = client.lastError(tlsMessage, sizeof(tlsMessage));
    Serial.printf("[stocks] %s: HTTP %d, TLS %d (%s)\n", quote.code, httpStatus, tlsError, tlsMessage);
    return Status::kNetworkError;
  }
  if (http.getSize() > static_cast<int>(kMaxResponseBytes)) {
    Serial.printf("[stocks] %s: response too large (%d bytes)\n", quote.code, http.getSize());
    return Status::kNoData;
  }
  MarketResponse response;
  const int bytes = http.writeToStream(&response);
  http.end();
  if (bytes <= 0) {
    Serial.printf("[stocks] %s: HTTP body read failed (%d)\n", quote.code, bytes);
    return Status::kNetworkError;
  }
  if (!parseQuote(response.c_str(), quote)) {
    Serial.printf("[stocks] %s: no minute series in %d response bytes\n", quote.code, bytes);
    return Status::kNoData;
  }
  return Status::kReady;
}

bool isOlder(const StockService::Quote& incoming, const StockService::Quote& current) {
  return incoming.tradingDate < current.tradingDate ||
         (incoming.tradingDate == current.tradingDate && incoming.lastMinute < current.lastMinute);
}

bool sameQuote(const StockService::Quote& a, const StockService::Quote& b) {
  return a.tradingDate == b.tradingDate && a.previousClose == b.previousClose &&
         strcmp(a.name, b.name) == 0 && memcmp(a.prices, b.prices, sizeof(a.prices)) == 0;
}

}  // namespace

void StockService::begin() {
  Preferences prefs;
  if (!prefs.begin(kNamespace, true)) return;
  if (prefs.isKey(kStorageKey) && prefs.getBytesLength(kStorageKey) == sizeof(quotes_) &&
      prefs.getBytes(kStorageKey, quotes_, sizeof(quotes_)) == sizeof(quotes_)) return;

  for (auto& quote : quotes_) quote = {};
  LegacyQuote legacy[kSlots]{};
  if (prefs.isKey(kLegacyStorageKey) && prefs.getBytesLength(kLegacyStorageKey) == sizeof(legacy) &&
      prefs.getBytes(kLegacyStorageKey, legacy, sizeof(legacy)) == sizeof(legacy)) {
    for (size_t slot = 0; slot < kSlots; ++slot) {
      memcpy(quotes_[slot].code, legacy[slot].code, sizeof(quotes_[slot].code));
      memcpy(quotes_[slot].name, legacy[slot].name, sizeof(quotes_[slot].name));
    }
  }
}

bool StockService::persist(const Quote (&quotes)[kSlots]) {
  Preferences prefs;
  return prefs.begin(kNamespace, false) &&
         prefs.putBytes(kStorageKey, quotes, sizeof(quotes)) == sizeof(quotes);
}

StockService::SaveResult StockService::saveSelection(const String& top, const String& bottom) {
  Quote next[kSlots]{};
  if (!normalizeCode(top, next[0].code) || !normalizeCode(bottom, next[1].code)) {
    return SaveResult::kInvalidCode;
  }
  if (next[0].code[0] && strcmp(next[0].code, next[1].code) == 0) {
    return SaveResult::kDuplicate;
  }
  if (strcmp(next[0].code, quotes_[0].code) == 0 &&
      strcmp(next[1].code, quotes_[1].code) == 0) return SaveResult::kOk;
  for (auto& slot : next) {
    for (const auto& previous : quotes_) {
      if (strcmp(slot.code, previous.code) == 0) slot = previous;
    }
  }
  if (!persist(next)) return SaveResult::kStorageError;
  memcpy(quotes_, next, sizeof(quotes_));
  lastCacheWriteMs_ = millis();
  cacheDirty_ = false;
  cacheWriteDue_ = false;
  stopRefresh();
  for (auto& status : statuses_) status = Status::kIdle;
  ++revision_;
  changed_ = true;
  return SaveResult::kOk;
}

void StockService::requestRefresh() {
  ++generation_;
  for (size_t slot = 0; slot < kSlots; ++slot) {
    pending_[slot] = quotes_[slot].code[0] != '\0';
    retryPending_[slot] = false;
  }
}

void StockService::stopRefresh(bool timedOut) {
  if (!refreshing()) return;
  ++generation_;
  for (size_t slot = 0; slot < kSlots; ++slot) {
    if (pending_[slot] && timedOut && statuses_[slot] != Status::kNetworkError) {
      statuses_[slot] = Status::kNetworkError;
      changed_ = true;
    }
    pending_[slot] = false;
  }
}

bool StockService::refreshing() const {
  return pending_[0] || pending_[1];
}

bool StockService::consumeChanged() {
  const bool changed = changed_;
  changed_ = false;
  return changed;
}

void StockService::fetchTask(void* arg) {
  {
    const std::unique_ptr<Job> job(static_cast<Job*>(arg));
    Result result{};
    result.generation = job->generation;
    result.slot = job->slot;
    strlcpy(result.quote.code, job->code, sizeof(result.quote.code));
    result.status = fetchQuote(result.quote);
    xQueueSend(job->queue, &result, 0);
  }
  vTaskDelete(nullptr);
}

void StockService::update(bool canFetch) {
  Result result{};
  if (results_ && xQueueReceive(results_, &result, 0) == pdTRUE) {
    inFlight_ = false;
    if (result.generation == generation_) {
      auto& current = quotes_[result.slot];
      if (result.status == Status::kReady && isOlder(result.quote, current)) {
        result.status = Status::kNoData;
      }
      if (result.status != Status::kReady && !retryPending_[result.slot]) {
        retryPending_[result.slot] = true;
        retryStartedMs_[result.slot] = millis();
        return;
      }
      pending_[result.slot] = false;
      const bool received = result.status == Status::kReady;
      if (received && !sameQuote(current, result.quote)) {
        if (current.tradingDate != result.quote.tradingDate ||
            (current.lastMinute < kMinuteSlots - 1 && result.quote.lastMinute == kMinuteSlots - 1)) {
          cacheWriteDue_ = true;
        }
        current = result.quote;
        cacheDirty_ = true;
        changed_ = true;
      }
      if (statuses_[result.slot] != result.status) {
        statuses_[result.slot] = result.status;
        changed_ = true;
      }
      Serial.printf("[stocks] %s: %u minute points%s\n", current.code,
                    result.quote.count, received ? "" : " (unavailable)");
    }
  }

  if (!refreshing() && cacheDirty_ &&
      (cacheWriteDue_ || millis() - lastCacheWriteMs_ >= kCacheWriteIntervalMs)) {
    lastCacheWriteMs_ = millis();
    cacheWriteDue_ = false;
    cacheDirty_ = !persist(quotes_);
    if (cacheDirty_) Serial.println("[stocks] could not persist quote cache");
  }

  if (!canFetch || inFlight_) return;
  for (size_t slot = 0; slot < kSlots; ++slot) {
    if (!pending_[slot]) continue;
    if (retryPending_[slot] && millis() - retryStartedMs_[slot] < kRetryDelayMs) continue;
    if (!results_) results_ = xQueueCreate(1, sizeof(Result));
    Job* job = results_ ? new (std::nothrow) Job{results_, generation_, slot, {}} : nullptr;
    if (job) {
      strlcpy(job->code, quotes_[slot].code, sizeof(job->code));
      if (xTaskCreate(fetchTask, "stock-fetch", 8192, job, 1, nullptr) == pdPASS) {
        inFlight_ = true;
        return;
      }
      delete job;
    }
    pending_[slot] = false;
    if (statuses_[slot] != Status::kNetworkError) {
      statuses_[slot] = Status::kNetworkError;
      changed_ = true;
    }
  }
}

}  // namespace paperdesk
