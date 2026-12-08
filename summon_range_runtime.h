#pragma once

// Experimental, session-only reconstruction for Model Y Legacy / Body+Chassis.
static portMUX_TYPE summonRangeMux = portMUX_INITIALIZER_UNLOCKED;
struct SummonRangeRuntime {
  bool enabled = false;
  bool carValid = false;
  bool stockValid = false;
  uint8_t car[8] = {};
  uint8_t stock[8] = {};
  uint32_t carMs = 0, stockMs = 0, lastAttemptMs = 0;
  uint32_t rxEchoOk = 0, backupOk = 0;
  uint32_t rxCar = 0, rxStock = 0, txOk = 0, txFail = 0;
};
static SummonRangeRuntime summonRange;

static bool summonRangeSupported() {
  return activeVehicleProfile == VEHICLE_MODEL_Y_LEGACY &&
      activeVehicleTopology == VEHICLE_TOPOLOGY_STANDARD_BODY_CHASSIS &&
      !vehicleProfileSetupMode && !vehicleProfileNvsError;
}
// Caller holds the TX barrier during recovery.
static void summonRangeResetLocked() {
  portENTER_CRITICAL(&summonRangeMux);
  summonRange.enabled = false;
  summonRange.carValid = summonRange.stockValid = false;
  summonRange.carMs = summonRange.stockMs = summonRange.lastAttemptMs = 0;
  portEXIT_CRITICAL(&summonRangeMux);
}
static bool summonRangeSetEnabled(bool enabled) {
  if (!canTxBarrierMutex || xSemaphoreTake(canTxBarrierMutex, portMAX_DELAY) != pdTRUE) return false;
  const bool allowed = !enabled || summonRangeSupported();
  if (allowed) {
    portENTER_CRITICAL(&summonRangeMux);
    summonRange.enabled = enabled;
    summonRange.carValid = summonRange.stockValid = false;
    summonRange.carMs = summonRange.stockMs = summonRange.lastAttemptMs = 0;
    portEXIT_CRITICAL(&summonRangeMux);
  }
  xSemaphoreGive(canTxBarrierMutex);
  return allowed;
}
static void summonRangeTransmit(bool backup);
static void summonRangeObserve(const twai_message_t &frame, uint32_t receivedMs) {
  if (!summonRangeSupported() || frame.extd || frame.rtr || frame.data_length_code != 8u ||
      (frame.identifier != 0x309u && frame.identifier != 0x3DBu)) return;
  bool echo = false;
  portENTER_CRITICAL(&summonRangeMux);
  if (summonRange.enabled) {
    if (frame.identifier == 0x309u) {
      memcpy(summonRange.car, frame.data, 8); summonRange.carMs = receivedMs;
      summonRange.carValid = true; ++summonRange.rxCar;
    } else {
      memcpy(summonRange.stock, frame.data, 8); summonRange.stockMs = receivedMs;
      summonRange.stockValid = true; ++summonRange.rxStock; echo = true;
    }
  }
  portEXIT_CRITICAL(&summonRangeMux);
  if (echo) summonRangeTransmit(false);
}
// Called under the TX barrier, ensuring disable and recovery cancel enqueue.
static bool summonRangeValidate(twai_message_t *frame, void *) {
  const uint32_t now = (uint32_t)millis();
  if (!frame || !summonRangeSupported() || canUsbTxHeld() || !twaiNonSummonAdmissionOpen()) return false;
  portENTER_CRITICAL(&summonRangeMux);
  const bool ready = summonRange.enabled && summonRange.carValid && summonRange.stockValid &&
      summonRange.carMs != 0 && summonRange.stockMs != 0 &&
      (uint32_t)(now - summonRange.carMs) <= 3000u &&
      (uint32_t)(now - summonRange.stockMs) <= 5000u;
  if (ready) {
    memcpy(frame->data, summonRange.stock, 8);
    memcpy(frame->data, summonRange.car, 7);
    frame->data[7] = (uint8_t)((summonRange.stock[7] & 0xFEu) | (summonRange.car[7] & 1u));
  }
  portEXIT_CRITICAL(&summonRangeMux);
  return ready;
}
static void summonRangeTransmit(bool backup) {
  if (!summonRangeSupported()) return;
  const uint32_t now = (uint32_t)millis();
  twai_message_t frame = {};
  bool due = false;
  portENTER_CRITICAL(&summonRangeMux);
  if (summonRange.enabled && summonRange.stockValid && summonRange.carValid &&
      summonRange.stockMs && summonRange.carMs &&
      (uint32_t)(now - summonRange.stockMs) <= (backup ? 500u : 300u) &&
      (uint32_t)(now - summonRange.carMs) <= 3000u &&
      (!backup || ((uint32_t)(now - summonRange.stockMs) >= 300u &&
      (uint32_t)(now - summonRange.lastAttemptMs) >= 100u))) {
    summonRange.lastAttemptMs = now;
    frame.identifier = 0x3DBu; frame.data_length_code = 8u;
    memcpy(frame.data, summonRange.stock, 8); due = true;
  }
  portEXIT_CRITICAL(&summonRangeMux);
  if (!due) return;
  const esp_err_t err = canTxTwaiTransmitValidated(&frame, canTxEpochSnapshot(),
      CAN_TX_FRESH_VH, summonRangeValidate, nullptr);
  portENTER_CRITICAL(&summonRangeMux);
  if (err == ESP_OK) { ++summonRange.txOk; if (backup) ++summonRange.backupOk; else ++summonRange.rxEchoOk; }
  else ++summonRange.txFail;
  portEXIT_CRITICAL(&summonRangeMux);
}
static void summonRangeTick() { summonRangeTransmit(true); }
