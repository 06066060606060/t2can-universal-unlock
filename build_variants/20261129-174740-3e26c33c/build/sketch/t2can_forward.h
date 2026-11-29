#line 1 "C:\\Users\\xmick\\Desktop\\T2CAN-Universal-v3.30.3-LP_YL0\\T2CAN-Universal-v3.30.4-LP_YL\\build_variants\\20261129-174740-3e26c33c\\work\\T2CAN-Universal-v3.30.4-LP_YL\\t2can_forward.h"
#pragma once

// Explicit prototypes for functions implemented in included module headers.
// This removes dependence on Arduino's .ino auto-prototype generator.
struct NagConfig;
struct NagContext;
struct S3xyCommandRequest;
struct R79RuntimeStatus;

static inline uint16_t nagModeCNextRawPure(uint16_t previousRaw, uint16_t &seed);
static inline void canTxBarrierMarkFreshPure(CanTxBarrierState &state, uint8_t busBit);
static inline bool canTxBarrierAllowsPure(const CanTxBarrierState &state, uint32_t expectedEpoch);
static inline void canRxObserve(uint8_t bus, uint32_t frameNow);
static inline uint32_t canRxTotal();
static const char *s3xyStateName(uint8_t st);
static const char *s3xyActionCode(uint8_t action);
static const char *s3xyActionLabel(uint8_t action);
static const char *s3xyLogTypeName(uint8_t t);
static void s3xyLogPush(uint8_t type, const char *detail, const uint8_t *data, size_t len, int16_t rssi, int8_t slot);
static void s3xyBytesToHex(const uint8_t *data, size_t len, char *out, size_t outLen);
static uint8_t s3xyHexNibble(char c);
static size_t s3xyHexToBytes(const char *src, uint8_t *out, size_t outMax);
static bool s3xyPeerIdEquals(const uint8_t *a, size_t aLen, const uint8_t *b, size_t bLen);
static void s3xySetAutoTrace(const String &detail);
static String s3xyJsonEscape(const char *src);
static bool s3xyAddressEquals(const char *a, const char *b);
static int s3xyFindSlotByAddress(const char *address);
static int s3xyFindSlotByPeerId(const uint8_t *peerId, size_t peerIdLen);
static bool s3xyHasEligibleSavedIdentity();
static bool s3xyIdentityCandidateCoolingDown(const char *address);
static void s3xyRejectIdentityCandidate(const char *address);
static int s3xyLocalBondCount();
static int s3xyFindFreeSlot();
static uint8_t s3xyRegisteredCount();
static uint8_t s3xyConnectedCount();
static bool s3xySlotIsUsed(int slot);
static void s3xyDefaultName(uint8_t slot, char *out, size_t outLen);
static void s3xyRegistrySaveSlot(uint8_t slot);
static void s3xyRegistryClearSlotRuntime(uint8_t slot, bool keepClient);
static void s3xyAutoLoadConfig();
static void s3xyAutoSetEnabled(bool enabled, bool persist);
static bool s3xyBluetoothMasterPersist(bool enabled);
static bool s3xyBluetoothMasterIsEnabled();
static bool s3xyRuntimeStopIsPending();
static bool s3xyMapperTaskIsRunning();
static bool s3xyWaitForRuntimeStopped(uint32_t timeoutMs);
static void s3xyRuntimeRearmAutoReconnect();
static void s3xyRequestRuntimeStop();
static void s3xyRuntimeShutdown();
static void s3xySetSlotError(uint8_t slot, const char *msg);
static void s3xyRunMappedAction(uint8_t slot, uint8_t action, const char *gesture);
static int s3xyFindToken2(const uint8_t *data, size_t len, uint8_t a, uint8_t b);
static int s3xyFindToken3(const uint8_t *data, size_t len, uint8_t a, uint8_t b, uint8_t c1, uint8_t c2);
static void s3xyNotifyCallbackForSlot(uint8_t slot, BLERemoteCharacteristic *chr, uint8_t *data, size_t len, bool isNotify);
static void s3xyNotifyCallbackSlot0(BLERemoteCharacteristic *chr, uint8_t *data, size_t len, bool isNotify);
static void s3xyNotifyCallbackSlot1(BLERemoteCharacteristic *chr, uint8_t *data, size_t len, bool isNotify);
static void s3xyNotifyCallbackSlot2(BLERemoteCharacteristic *chr, uint8_t *data, size_t len, bool isNotify);
static void (*s3xyNotifyCallbackForSlotIndex(uint8_t slot))(BLERemoteCharacteristic*, uint8_t*, size_t, bool);
static bool s3xyIsRegisteredAddress(const char *address);
static void s3xyDiscoveryAdd(const char *address, const char *name, int16_t rssi);
static bool s3xyMapperInit();
static void s3xyClearTarget();
static void s3xyResetLinkRuntime(uint8_t slot, uint8_t stateAfter);
static void s3xyDisconnectFailedLink(uint8_t slot, uint8_t stateAfter);
static bool s3xyScanTarget(const char *address, uint8_t seconds, int8_t slot);
static bool s3xyScanRegisteredWake(uint8_t seconds, int8_t &foundSlot);
static void s3xyDiscoveryScan();
static int s3xyProbeTargetIdentity();
static bool s3xyWriteHandshake(uint8_t slot);
static bool s3xyEnsureClient(uint8_t slot);
static bool s3xyConnectSlot(uint8_t slot);
static void s3xyBestEffortRemoteUnpair(uint8_t slot);
static void s3xyBestEffortRemoveBond(const char *address);
static bool s3xyPairAddress(const char *address);
static void s3xyForgetSlot(uint8_t slot);
static uint16_t s3xyRemoveAllLocalBonds();
static void s3xyResetAllBluetoothData();
static bool s3xyQueueCommand(uint8_t type, int8_t slot, const char *address);
static bool s3xyTakeCommand(S3xyCommandRequest &out);
static int s3xyFindDueAutoSlot(uint32_t now);
static void s3xyRunAutoAttempt(uint8_t triggerSlot);
static void s3xyMapperTask(void *arg);
static String s3xyStatsToJson();
static void csvEscapeField(const char *src, char *dst, size_t dstLen);
static void s3xyClearLog();
static inline uint32_t bootCaptureNowMs();
static void bootCaptureMarkOnce(volatile uint32_t *slot);
static void bootCaptureObservePartyFrame(uint16_t id, uint8_t dlc, const uint8_t *data);
static void bootCaptureObserveVhFrame(uint32_t id, uint8_t dlc);
static int8_t bootCaptureHardStart(uint8_t reason);
static void bootCaptureHardFinish(int8_t idx, bool success);
static const char* resetReasonName(esp_reset_reason_t r);
static uint32_t canTxEpochSnapshot();
static void canTxMarkFresh(uint8_t busBit);
static esp_err_t canTxTwaiTransmitTagged(const twai_message_t *msg,
                                         uint32_t expectedEpoch,
                                         uint8_t traceSource);
static esp_err_t canTxTwaiTransmitWithMaskTagged(
    const twai_message_t *msg, uint32_t expectedEpoch,
    uint8_t requiredFreshMask, uint8_t traceSource);
static uint32_t canTxCancellationGenerationSnapshot(
    const volatile uint32_t *generation);
static void canTxCancellationGenerationAdvance(
    volatile uint32_t *generation);
static esp_err_t canTxTwaiTransmitWithMaskTaggedGuarded(
    const twai_message_t *msg, uint32_t expectedEpoch,
    uint8_t requiredFreshMask, uint8_t traceSource,
    const volatile uint32_t *generation, uint32_t expectedGeneration);
static esp_err_t canTxTwaiTransmit(const twai_message_t *msg, uint32_t expectedEpoch);
static esp_err_t canTxTwaiTransmitValidated(
    twai_message_t *msg, uint32_t expectedEpoch, uint8_t requiredFreshMask,
    bool (*validate)(twai_message_t *, void *), void *context);
static bool canTxMcpSendTagged(const struct can_frame *msg,
                               uint32_t expectedEpoch, uint8_t traceSource,
                               MCP2515::ERROR &errOut,
                               McpTxResultReason *reasonOut = nullptr);
static bool canTxMcpSendTaggedGuarded(
    const struct can_frame *msg, uint32_t expectedEpoch, uint8_t traceSource,
    const volatile uint32_t *generation, uint32_t expectedGeneration,
    MCP2515::ERROR &errOut, McpTxResultReason *reasonOut = nullptr);
static bool canTxMcpSend(const struct can_frame *msg, uint32_t expectedEpoch, MCP2515::ERROR &errOut,
                         McpTxResultReason *reasonOut = nullptr);
static void nagClampTorque(uint8_t& b2, uint8_t& b3);
static void nagCfgSetCommonDefaults(NagConfig& c);
static void nagCfgDefaultsModeA(NagConfig& c);
static void nagCfgDefaultsModeB(NagConfig& c);
static void nagCfgDefaultsModeC(NagConfig& c);
static void nagCfgDefaultsModeH(NagConfig& c);
static void nagCfgClampAll(NagConfig& c);
static bool nagCfgApplyActiveProfilePolicy(NagConfig& c, bool disableIfFallback);
static void nagCfgLoad();
static bool nagCfgSave();
static bool nagDecideInjection(uint8_t dlc, uint8_t& out_b2, uint8_t& out_b3, bool& out_setHo);
static void nagExactEchoReset();
static void nagHumanRuntimeReset(bool reseed);
static uint8_t nagHumanVariantSnapshot();
static void nagHumanRuntimeSetVariant(uint8_t variant);
static ModeHBaseStepResultPure nagHumanRuntimeStep(uint32_t nowMs, uint16_t sourceRaw,
                                                    bool runAllowed, bool speedValid,
                                                    bool speedFresh, uint16_t speedRaw);
static void nagHumanRuntimeApTransition(bool apActive, bool wasApActive);
static void nagUpdateApState(const uint8_t* data, uint8_t dlc);
static void nagUpdateSteering(const uint8_t* data, uint8_t dlc);
static void nagProcessMcpFrame(const struct can_frame& rxf);
static inline uint8_t readMuxID(const uint8_t *data);

enum T2CanBusId : uint8_t {
  T2CAN_BUS_PARTY = 0,
  T2CAN_BUS_VH = 1
};
static inline bool getBit(const uint8_t *data, int bit);
static inline void setBit(uint8_t *data, int bit, bool val);
static const char* r79RuntimeStateName(uint8_t state);
static const char* r79GearName(uint8_t raw);
static void r79LabObserve3fdMux1(const uint8_t *data, uint8_t dlc);
static void r79LabRecordTxResult(bool ok, const twai_message_t &out, uint8_t txKind);
static inline uint8_t readVehicleGear(const uint8_t *data);
static inline int gearState(uint8_t gear);
static inline uint8_t readDASState4(const uint8_t *data);
static inline uint8_t readDASAutoLaneChangeState(const uint8_t *data);
static bool autoBlinkerNOAGateOpen(uint32_t now, uint32_t* ageOut);
static bool autoBlinkerALCAllowsDirection(uint8_t reqDir, uint32_t now, uint8_t *alcOut);
static void ulcSnoozeSetResult(const char *text, uint8_t dir, bool accepted);
static bool ulcSnoozeRequestActive(uint32_t now);
static void ulcSnoozeFinishRequest();
static void handleS3xySingleAction();
static bool researchCaptureInit();
static const char *researchCaptureLabelSlotName(uint8_t slot);
static bool researchCaptureRequest(uint8_t labelSlot);
static bool researchCaptureSetMode(uint8_t mode);
static void researchCaptureObserveParty(uint16_t id, uint8_t dlc, const uint8_t *data);
static void researchCaptureObserveVh(uint16_t id, uint8_t dlc, const uint8_t *data);
static void researchCaptureObserveTxVh(uint16_t id, uint8_t dlc, const uint8_t *data, bool txOk);
static void researchCaptureTick(uint32_t now);
static void researchCaptureReset();
static String researchCaptureStatsToJson();
static bool httpRequireLab();
static void httpResearchCaptureStats();
static void httpResearchCaptureStart();
static void httpResearchCaptureLabels();
static void httpResearchCaptureReset();
static void httpResearchCaptureCsv();
static const char *pedalMapName(uint8_t v);
static const char *alcStateName(uint8_t v);
static const char* twaiStateName(int state);
static SummonRoutePure activeSummonRoute();
static void refreshSummonState();
static bool summonLoadSheddingActive();
static bool twaiReadQueueStatus(twai_status_info_t *out);
static bool twaiNonSummonAdmissionOpen();
static bool manualDrivingGateOpen(uint32_t now);
static uint8_t ui334Checksum(const uint8_t *data);
static bool apDriveProfileGateOpen();
static void requestPedalMapToggleFromButton();
static void requestPedalMapPerformanceFromButton();
static bool requestPedalMapMode(uint8_t targetRaw, const char *sourceLabel);
static bool pedalMapTransmitImmediateFromCache(uint8_t targetRaw);
static void pedalMapClearSessionOnParkTransition(int previousGearState, int currentGearState);
static bool setTlsscEnabled(bool enabled, bool persist);
static bool setAutoBlinkerEnabled(bool enabled, bool persist);
static void toggleTlsscEnabledFromButton();
static void toggleAutoBlinkerEnabledFromButton();
static void togglePreheatEnabledFromButton();
static uint8_t canPhysicalFreshMaskNow(uint32_t now);
static bool requestTurnSignalPulseFromButton(uint8_t dir, bool apLaneChange = false);
static void handlePedalMap334OnCanB(const twai_message_t &src);
static void handlePedalMap334OnCanA(const struct can_frame &src);
static String pedalMapStatsJson();
static void httpPedalMapStats();
static void httpPedalMapSet();
static void httpUlcUpdate();
static void httpAutoLaneChangeLabUpdate();
static esp_err_t canTxTwaiTransmitWithMask(const twai_message_t *msg, uint32_t expectedEpoch, uint8_t requiredFreshMask);
static inline uint32_t readBitsLE(const uint8_t *data, int startBit, int len);
static inline void writeBitsLE(uint8_t *data, int startBit, int len, uint32_t value);
static inline uint8_t leftStalkChecksum(const uint8_t frame[4], uint8_t counter);
static inline uint8_t dirToTurn(uint8_t dir);
static void handle249OnCanB(const uint8_t *data, uint8_t dlc);
static void handle249OnCanA(const uint8_t *data, uint8_t dlc);
static void handle3C2OnCanA(const struct can_frame &incoming);
static void handleDriverWindowLab3C2CanB(const twai_message_t &incoming);
static void driverWindowLabResetRuntime();
static void driverWindowLabResetRuntimeUnderTxBarrier();
static void driverWindowLabServiceTick();
static bool r79FreshGearRawLocked(uint32_t now, uint8_t &rawOut);
static void tsl9InputObserveCanA(const struct can_frame &incoming);
static void tsl9InputObserveCanB(const twai_message_t &incoming);
static void tsl9InputServiceCanA();
static void tsl9InputServiceCanB();
static void tsl9InputRequestCancel(Tsl9InputFailurePure reason,
                                   bool invalidateTemplates = false);
static void tsl9InputHardResetAfterQuiesce(bool resetCounters = false);
static void tsl9InputResetCounters();
static bool tsl9InputQuiesceForConfig();
static void handle102LaneChangeCancel(const uint8_t *data, uint8_t dlc);
static void sendStalkFrameCanB(uint8_t turn, uint32_t txEpoch, bool directUser);
static void sendStalkFrameCanA(uint8_t turn, uint32_t txEpoch, bool directUser);
static void evaluateAutoBlinker();
static void blinkATxTick();
static bool nagApInjectionGateOpen();
static void nagApGateSnapshot(bool &validOut, bool &activeOut);
static void handle280(const uint8_t *data);
static void handle390(const uint8_t *data);
static void handle921(const uint8_t *data, uint8_t dlc);
static void handle1016(const uint8_t *data, uint8_t dlc);
static bool ulcNoConfirmEnabledSnapshot();
static bool ulcNoConfirmGateOpen();
static bool lab3f8AutosteerGateOpen(uint32_t now);
static bool lab3f8AnyOverrideSelected();
static void injectDriverAssistControl(const twai_message_t &src);
static bool injectUlcSnooze3fdMux1(const twai_message_t &src);
static void doInjectTlsscRestore(const twai_message_t &src);
static R79RuntimeStatus r79RuntimeStatusSnapshot(uint32_t now);
static bool r79LabTransmitShadow(const uint8_t *stock, uint32_t now, uint8_t txKind);
static void r79LabRetryTick();
static void injectTLSSC(const twai_message_t &src);
static void featureCfgLoad();
static bool featureCfgSave();
static bool isaSuppressionControlSnapshot();
static void isaSuppressionControlSnapshot(bool &enabledOut,
                                          uint32_t &generationOut);
static void summonCfgLoad();
static bool summonCfgSave();
static bool ulcCfgLoadAndMigrate();
static bool ulcCfgSave();
static bool autoLaneChangeLabCfgLoadAndMigrate();
static bool autoLaneChangeLabCfgSave();
static void countryOverrideCfgLoad();
static void r79CfgLoad();
static bool r79CfgSave();
static String nagCfgToJson();
static String nagStatsToJson();
static String summonStatsToJson();
static String blinkAStatsToJson();
static String dasTelemetryStatsToJson();
static String ulcStatsToJson();
static String systemStatsToJson();
static const char* bootCaptureHardReasonName(uint8_t reason);
static void bootCaptureAppendEvent(String &out, const char *event, uint32_t t, const String &detail);
static String bootCaptureToCsv();
static void httpBootCaptureCsv();
static void httpS3xyStats();
static int s3xyHttpSlotArg();
static bool httpS3xyRequireBluetooth();
static void httpS3xyBluetoothEnable();
static void httpS3xyBluetoothDisable();
static void httpS3xyResetAllBluetooth();
static void httpS3xyScan();
static void httpS3xyPair();
static void httpS3xyDeviceConnect();
static void httpS3xyDeviceDisconnect();
static void httpS3xyDeviceForget();
static void httpS3xyDeviceHandshake();
static void httpS3xyDeviceRename();
static void httpS3xyDeviceAction();
static void httpS3xyDeviceAuto();
static void httpS3xyAutoEnable();
static void httpS3xyAutoDisable();
static void httpS3xyClear();
static void httpS3xyLogCsv();
static void httpOtaUpload();
static void httpOtaFinish();
static void httpSystemStats();
static void httpCanHardReinit();
static void httpRebootT2Can();
static void httpRoot();
static void httpNagConfig();
static void httpNagStats();
static void httpNagSetMode();
static void httpNagUpdate();
static void httpNagReset();
static void httpSummonStats();
static void httpSummonTlsscEnable();
static void httpSummonTlsscDisable();
static void httpDasTelemetryStats();
static void httpUlcStats();
static void httpAutoLaneChangeLabStats();
static void httpBlinkAStats();
static void httpBlinkAEnable();
static void httpBlinkADisable();
static void httpBlinkADelay();
static bool resetRuntimeStats();
static void httpResetRuntimeStats();
static void webTask(void *arg);
static void invalidateCanTxStateForCanARecovery();
static void invalidateCanTxStateForCanBRecovery();
static void invalidateCanTxStateForFullRecovery();
static bool mcpInitChecked();
static bool mcpReinit();
static void canTaskMcp(void* arg);
static void canTaskTwai(void* arg);
static inline bool recoveryFresh(uint32_t now, uint32_t ts, uint32_t timeoutMs);
static void requestCanSubsystemRestart(uint8_t reason, uint8_t diagReason);
static bool recoveryMcpColdInit();
static bool recoveryTwaiInstallFresh();
static bool recoveryTwaiFullReinit();
static void recoveryStopCanTasks();
static bool recoveryStartCanTasks();
static bool recoveryHardReinitialize(uint8_t reason, uint8_t diagReason);
static void canSupervisorTask(void* arg);

static bool prepareCanForMaintenance();
static void restartT2CanSafely();

static inline bool continuousApOwnsInputRoute(ContApRoute route);

static inline bool continuousApValidateNagCanA(struct can_frame *out,void *arg);
static inline bool continuousApValidateNagCanB(twai_message_t *out,void *arg);
