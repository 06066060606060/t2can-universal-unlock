#line 1 "C:\\Users\\xmick\\Desktop\\T2CAN-Universal-v3.30.3-LP_YL0\\T2CAN-Universal-v3.30.4-LP_YL\\build_variants\\20261129-174740-3e26c33c\\work\\T2CAN-Universal-v3.30.4-LP_YL\\vehicle_profile.h"
#pragma once
#include <stdint.h>
#include "ulc_compositor_pure.h"
#include "tsl9_hands_on_0x399_pure.h"

enum VehicleProfileId : uint8_t {
  VEHICLE_PROFILE_NONE = 0,
  VEHICLE_MODEL_YL = 1,
  VEHICLE_MODEL_Y_JUNIPER = 2,
  VEHICLE_MODEL_Y_LEGACY = 3,
  VEHICLE_MODEL_3_HIGHLAND = 4,
  VEHICLE_MODEL_3_LEGACY = 5,
  VEHICLE_MODEL_S_2017 = 6
};

// Shared wiring only; Model S has separate message IDs and stalk encoding.
static inline bool vehicleProfileUsesYlTopology(uint8_t id) {
  return id == VEHICLE_MODEL_YL || id == VEHICLE_MODEL_S_2017;
}

// Model S 2017: legacy STW_ACTN_RQ layout, physical ID 0x045 on CAN A.
// CRC matches all 15 distinct idle payloads in log-model s2.csv.
static inline uint8_t modelS2017StalkCrc(const uint8_t *data) {
  uint8_t crc = 0xFFu;
  for (uint8_t i = 0; i < 7; ++i) {
    crc ^= data[i];
    for (uint8_t bit = 0; bit < 8; ++bit)
      crc = (uint8_t)((crc << 1) ^ ((crc & 0x80u) ? 0x1Du : 0u));
  }
  return crc ^ 0xFFu;
}

static inline bool modelS2017StalkPrepare(const uint8_t *stock, uint8_t dlc,
                                         uint8_t counter, uint8_t direction,
                                         uint8_t *out) {
  if (!stock || !out || dlc != 8u || direction > 2u ||
      modelS2017StalkCrc(stock) != stock[7]) return false;
  for (uint8_t i = 0; i < 8; ++i) out[i] = stock[i];
  out[2] = (uint8_t)((out[2] & 0xFCu) | direction);
  out[6] = (uint8_t)((out[6] & 0x0Fu) | ((counter & 0x0Fu) << 4));
  out[7] = modelS2017StalkCrc(out);
  return true;
}

// Model S/X right wheel observed in hw2.5.csv: A 0x045 / B 0x238, DLC 8.
// Signed four-bit scroll delta at bits42..45: +1 = 0x04, -1 = 0x3C in byte5.
// Preserve each bus's own stock context; counter bits52..55, CRC in byte7.
static inline uint8_t modelSRightScrollCrc(const uint8_t *data) {
  return modelS2017StalkCrc(data);
}
static inline bool modelSRightScrollPrepare(const uint8_t *stock, uint8_t dlc,
                                            uint8_t counter, int8_t tick,
                                            uint8_t *out) {
  if (!stock || !out || dlc != 8u || (tick != 1 && tick != -1) ||
      modelSRightScrollCrc(stock) != stock[7]) return false;
  for (uint8_t i = 0; i < 8u; ++i) out[i] = stock[i];
  out[5] = (uint8_t)((out[5] & 0xC3u) | (tick > 0 ? 0x04u : 0x3Cu));
  out[6] = (uint8_t)((out[6] & 0x0Fu) | ((counter & 0x0Fu) << 4));
  out[7] = modelSRightScrollCrc(out);
  return true;
}

enum VehicleCanTopology : uint8_t {
  VEHICLE_TOPOLOGY_NONE = 0,
  VEHICLE_TOPOLOGY_YL_PARTY_VH = 1,
  VEHICLE_TOPOLOGY_STANDARD_BODY_CHASSIS = 2,
  VEHICLE_TOPOLOGY_STANDARD_PARTY_CHASSIS = 3
};

enum TurnSignalVariant : uint8_t {
  TURN_SIGNAL_UNSET = 0,
  TURN_SIGNAL_STALK = 1,
  TURN_SIGNAL_STALKLESS = 2
};

struct VehicleProfileSpec {
  VehicleProfileId id;
  const char *name;
  VehicleCanTopology defaultTopology;
  TurnSignalVariant defaultTurn;
  bool tlsscRestoreSupported;
};

static inline const VehicleProfileSpec *vehicleProfileSpec(uint8_t id) {
  static const VehicleProfileSpec specs[] = {
    {VEHICLE_MODEL_S_2017, "Model S/X MCU2 HW3", VEHICLE_TOPOLOGY_YL_PARTY_VH, TURN_SIGNAL_STALK, true},
    {VEHICLE_MODEL_YL, "Model Y/YL 2026", VEHICLE_TOPOLOGY_YL_PARTY_VH, TURN_SIGNAL_STALK, true},
    {VEHICLE_MODEL_Y_JUNIPER, "Model Y Juniper", VEHICLE_TOPOLOGY_STANDARD_BODY_CHASSIS, TURN_SIGNAL_STALK, true},
    {VEHICLE_MODEL_Y_LEGACY, "Model Y Legacy", VEHICLE_TOPOLOGY_STANDARD_BODY_CHASSIS, TURN_SIGNAL_STALK, true},
    {VEHICLE_MODEL_3_HIGHLAND, "Model 3 Highland", VEHICLE_TOPOLOGY_STANDARD_BODY_CHASSIS, TURN_SIGNAL_UNSET, true},
    {VEHICLE_MODEL_3_LEGACY, "Model 3 Legacy", VEHICLE_TOPOLOGY_STANDARD_BODY_CHASSIS, TURN_SIGNAL_STALK, true}
  };
  for (const auto &s : specs) if ((uint8_t)s.id == id) return &s;
  return nullptr;
}

static inline bool vehicleProfileValid(uint8_t id) {
  return vehicleProfileSpec(id) != nullptr;
}

static inline VehicleCanTopology vehicleProfileDefaultTopology(uint8_t id) {
  const VehicleProfileSpec *s = vehicleProfileSpec(id);
  return s ? s->defaultTopology : VEHICLE_TOPOLOGY_NONE;
}

static inline bool vehicleProfileTopologyValid(uint8_t id, uint8_t topology) {
  if (!vehicleProfileValid(id)) return false;
  if (vehicleProfileUsesYlTopology(id))
    return topology == VEHICLE_TOPOLOGY_YL_PARTY_VH;
  return topology == VEHICLE_TOPOLOGY_STANDARD_BODY_CHASSIS ||
         topology == VEHICLE_TOPOLOGY_STANDARD_PARTY_CHASSIS;
}

// Compatibility helper: this is the legacy/default topology for a model, not
// the selected runtime topology. Runtime code should use activeVehicleTopology.

static inline TurnSignalVariant vehicleProfileDefaultTurn(uint8_t id) {
  const VehicleProfileSpec *s = vehicleProfileSpec(id);
  return s ? s->defaultTurn : TURN_SIGNAL_UNSET;
}

static inline bool vehicleProfileCanAIsParty(uint8_t id, uint8_t topology) {
  return vehicleProfileTopologyValid(id, topology) &&
         (topology == VEHICLE_TOPOLOGY_YL_PARTY_VH ||
          topology == VEHICLE_TOPOLOGY_STANDARD_PARTY_CHASSIS);
}

static inline bool vehicleProfileCanAIsBody(uint8_t id, uint8_t topology) {
  return vehicleProfileTopologyValid(id, topology) &&
         topology == VEHICLE_TOPOLOGY_STANDARD_BODY_CHASSIS;
}

static inline bool vehicleProfileCanBIsChassis(uint8_t id, uint8_t topology) {
  return vehicleProfileTopologyValid(id, topology) &&
         (topology == VEHICLE_TOPOLOGY_STANDARD_BODY_CHASSIS ||
          topology == VEHICLE_TOPOLOGY_STANDARD_PARTY_CHASSIS);
}

static inline bool vehicleProfileTsl9InputSupported(uint8_t id, uint8_t topology) {
  return vehicleProfileTopologyValid(id, topology) &&
         (vehicleProfileUsesYlTopology(id) || vehicleProfileCanBIsChassis(id, topology));
}

// Standard Body+Chassis profiles use the Body CAN scroll control. Model YL
// and Standard Party+Chassis retain their existing CAN B routes.
static inline bool vehicleProfileTsl9InputOnBodyCanA(uint8_t id,
                                                     uint8_t topology) {
  return vehicleProfileCanAIsBody(id, topology);
}

static inline bool vehicleProfileNagTorqueSupported(uint8_t id, uint8_t topology) {
  return vehicleProfileCanAIsParty(id, topology);
}

// ISA owns a fixed DAS_status route independent of Nag method and Legacy route.
// YL uses Party CAN A; every valid Standard topology exposes Chassis CAN B.
static inline bool vehicleProfileIsaSuppressionSupported(uint8_t id,
                                                          uint8_t topology) {
  return vehicleProfileTopologyValid(id, topology);
}

static inline bool vehicleProfileNagTsl9Supported(uint8_t id, uint8_t topology) {
  if (!vehicleProfileTopologyValid(id, topology)) return false;
  return vehicleProfileUsesYlTopology(id) || vehicleProfileCanAIsBody(id, topology);
}

// Only pre-refresh Legacy 3/Y uses the gateway-translated DAS_status 0x39B
// TSL9 route on Body CAN A. YL, Juniper, and Highland retain their proven
// 0x399 transports.
// An explicit Legacy-user selection; no automatic FSD/HW classification.
static inline bool vehicleProfileR79Hw3Supported(uint8_t id, uint8_t topology) {
  return vehicleProfileTopologyValid(id, topology) &&
         (id == VEHICLE_MODEL_Y_LEGACY || id == VEHICLE_MODEL_3_LEGACY);
}

static inline bool vehicleProfileLegacyTsl9RouteSelectable(
    uint8_t id, uint8_t topology) {
  return vehicleProfileCanAIsBody(id, topology) &&
         (id == VEHICLE_MODEL_Y_LEGACY || id == VEHICLE_MODEL_3_LEGACY);
}

static inline bool vehicleProfileNagTsl9OnBody39B(
    uint8_t id, uint8_t topology, uint8_t legacyRoute) {
  return vehicleProfileLegacyTsl9RouteSelectable(id, topology) &&
      tsl9LegacyRouteSanitizePure(legacyRoute) ==
          TSL9_LEGACY_ROUTE_BODY_39B_PURE;
}

// Compatibility/default policy for older pure callers.
static inline bool vehicleProfileNagTsl9OnBody39B(uint8_t id,
                                                   uint8_t topology) {
  return vehicleProfileNagTsl9OnBody39B(
      id, topology, TSL9_LEGACY_ROUTE_DEFAULT_PURE);
}

static inline bool vehicleProfileNagSupported(uint8_t id, uint8_t topology) {
  return vehicleProfileNagTorqueSupported(id, topology) ||
         vehicleProfileNagTsl9Supported(id, topology);
}

static inline bool vehicleProfileAdvancedEapSupported(uint8_t id, uint8_t topology) {
  if (!vehicleProfileTopologyValid(id, topology)) return false;
  // YL keeps its existing Party+VH split-bus implementation. Standard 3/Y
  // requires Body CAN on CAN A for Advanced EAP/Auto Blinker.
  return vehicleProfileUsesYlTopology(id) || topology == VEHICLE_TOPOLOGY_STANDARD_BODY_CHASSIS;
}

static inline bool vehicleProfileEuUnlockSupported(uint8_t id, uint8_t topology) {
  // Current Universal v3.2 hotfix EU Unlock/Summon-R79 path is available on the
  // supported YL Party+VH layout and on both Standard 3/Y Chassis layouts.
  return vehicleProfileTopologyValid(id, topology);
}

// LAB 0x3FD mux1 bit43 DMS/NAG experiment rides the same CAN-B 0x3FD/R79
// transport as EU Unlock. Therefore it is supported on every currently valid
// Universal profile/topology that has that route: Model Y L, Model Y Juniper,
// Model Y Legacy, Model 3 Highland, and Model 3 Legacy.
static inline bool vehicleProfileDmsNagSupported(uint8_t id, uint8_t topology) {
  return vehicleProfileEuUnlockSupported(id, topology);
}

static inline bool vehicleProfileBodyControlsSupported(uint8_t id, uint8_t topology) {
  return vehicleProfileTopologyValid(id, topology) &&
         topology == VEHICLE_TOPOLOGY_STANDARD_BODY_CHASSIS;
}

// 0x334 UI_powertrainControl / UI_pedalMap routing. Model Y L exposes the
// validated frame on VH CAN (CAN B). Standard Model 3/Y exposes the same
// pedal-map field on Vehicle/Body CAN, so it is available only when CAN A is
// wired as Body. Party+Chassis intentionally has no Body 0x334 path.
static inline bool vehicleProfilePedalMapSupported(uint8_t id, uint8_t topology) {
  if (!vehicleProfileTopologyValid(id, topology)) return false;
  if (vehicleProfileUsesYlTopology(id)) return topology == VEHICLE_TOPOLOGY_YL_PARTY_VH;
  return topology == VEHICLE_TOPOLOGY_STANDARD_BODY_CHASSIS;
}

// AP Drive Profile uses the same supported 0x334 route as PedalMap. YL/VH is
// real-car validated; Standard Model 3/Y Body+Chassis uses the Body 0x334 path.
// Party+Chassis has no Body 0x334 route and remains blocked.
static inline bool vehicleProfileApDriveProfileSupported(uint8_t id, uint8_t topology) {
  return vehicleProfilePedalMapSupported(id, topology);
}

// ---------------------------------------------------------------------------
// Vehicle/Body (VH) bus resolver.
//
// Imported 3/Y + YL protocol; Model S/X is intentionally excluded.
// This bus carries every frame the battery-preheat feature needs:
//   0x082 UI_tripPlanning   (RX source frame / TX target)
//   0x212 BMS_status        (bmsSeen, precondition flags)
//   0x241 VCFRONT_coolant   (battery coolant flow + flow reason)
//   0x252 BMS_powerAvailable(max stationary heat power)
//   0x2E1 VCFRONT_status    (isActiveHeatingBattery, mux 0)
//   0x332 BattBrickMinMax   (pack temperature min/max, mux 0)
//
// BODY == VEHICLE == VH: one bus, three names. PARTY is a different bus and
// never carries these frames. The physical channel therefore depends on the
// topology:
//   STANDARD_BODY_CHASSIS  -> Vehicle/Body is CAN A   (MCP2515)
//   YL_PARTY_VH            -> Vehicle/Body is CAN B   (TWAI, exposed as VH)
//   STANDARD_PARTY_CHASSIS -> no Vehicle/Body path at all
//
// This is exactly the 0x334 pedal-map requirement, so it is reused rather than
// duplicated: PedalMap is the existing feature that already encodes "is the
// Vehicle/Body bus reachable, and on which channel".
static inline bool vehicleProfileVehicleBusSupported(uint8_t id, uint8_t topology) {
  return id != VEHICLE_MODEL_S_2017 && vehicleProfilePedalMapSupported(id, topology);
}

static inline bool vehicleProfileVehicleBusOnCanA(uint8_t id, uint8_t topology) {
  return vehicleProfileTopologyValid(id, topology) &&
         topology == VEHICLE_TOPOLOGY_STANDARD_BODY_CHASSIS;
}

static inline bool vehicleProfileVehicleBusOnCanB(uint8_t id, uint8_t topology) {
  return vehicleProfileTopologyValid(id, topology) &&
         id == VEHICLE_MODEL_YL && topology == VEHICLE_TOPOLOGY_YL_PARTY_VH;
}

// Battery preheat needs the Vehicle/Body bus for both its RX source frame and
// its TX path, so it is gated exactly like PedalMap: unavailable on
// Party+Chassis, which has no Vehicle/Body path.
static inline bool vehicleProfilePreheatSupported(uint8_t id, uint8_t topology) {
  return vehicleProfileVehicleBusSupported(id, topology);
}

// Experimental 0x3F8 UI_ulcStalkConfirm override is supported on every valid
// Universal dual-CAN topology. Model YL keeps its fixed validated route; every
// other Model 3/Y profile can select physical CAN A or CAN B in LAB, default B.
static inline bool vehicleProfileUlcNoConfirmSupported(uint8_t id, uint8_t topology) {
  return ulcNoConfirmSupportedPure(vehicleProfileTopologyValid(id, topology));
}


// On Standard Party+Chassis, NAG injection is on CAN A but the AP gate is
// supplied by Chassis CAN B (0x399/921). A CAN B recovery therefore must
// invalidate the latched NAG AP authorization before TX can resume.
static inline bool vehicleProfileNagGateDependsOnCanB(uint8_t id, uint8_t topology) {
  return vehicleProfileNagSupported(id, topology) &&
         vehicleProfileCanBIsChassis(id, topology);
}

static inline bool vehicleProfileTlsscRestoreSupported(uint8_t id) {
  const VehicleProfileSpec *s = vehicleProfileSpec(id);
  return s && s->tlsscRestoreSupported;
}

// Banned Car is intentionally hidden/blocked on Model Y L in v3.2 hotfix.
// Keep this separate from TLSSC Restore capability so it can be re-enabled
// deliberately later without weakening the current backend guard.
static inline bool vehicleProfileBannedCarSupported(uint8_t id) {
  return !vehicleProfileUsesYlTopology(id) && vehicleProfileTlsscRestoreSupported(id);
}

static inline bool vehicleProfileTurnValid(uint8_t id, uint8_t topology, uint8_t turn) {
  if (!vehicleProfileTopologyValid(id, topology)) return false;
  if (topology == VEHICLE_TOPOLOGY_STANDARD_PARTY_CHASSIS)
    return turn == TURN_SIGNAL_UNSET;
  if (id == VEHICLE_MODEL_3_HIGHLAND)
    return turn == TURN_SIGNAL_STALK || turn == TURN_SIGNAL_STALKLESS;
  return turn == TURN_SIGNAL_STALK;
}

static inline TurnSignalVariant vehicleProfileResolvedTurn(uint8_t id, uint8_t topology, uint8_t storedTurn) {
  if (!vehicleProfileTopologyValid(id, topology)) return TURN_SIGNAL_UNSET;
  if (topology == VEHICLE_TOPOLOGY_STANDARD_PARTY_CHASSIS) return TURN_SIGNAL_UNSET;
  if (id == VEHICLE_MODEL_3_HIGHLAND)
    return vehicleProfileTurnValid(id, topology, storedTurn) ? (TurnSignalVariant)storedTurn : TURN_SIGNAL_UNSET;
  return TURN_SIGNAL_STALK;
}

static inline const char *vehicleProfileName(uint8_t id) {
  const VehicleProfileSpec *s = vehicleProfileSpec(id);
  return s ? s->name : "UNSET";
}


static inline const char *vehicleProfileTopologyName(uint8_t topology) {
  switch (topology) {
    case VEHICLE_TOPOLOGY_YL_PARTY_VH: return "PARTY + VH";
    case VEHICLE_TOPOLOGY_STANDARD_BODY_CHASSIS: return "BODY + CHASSIS";
    case VEHICLE_TOPOLOGY_STANDARD_PARTY_CHASSIS: return "PARTY + CHASSIS";
    default: return "DISABLED";
  }
}

static inline const char *vehicleProfileCanAName(uint8_t id, uint8_t topology) {
  if (!vehicleProfileTopologyValid(id, topology)) return "DISABLED";
  return vehicleProfileCanAIsParty(id, topology) ? "PARTY" : "BODY";
}

static inline const char *vehicleProfileCanBName(uint8_t id, uint8_t topology) {
  if (!vehicleProfileTopologyValid(id, topology)) return "DISABLED";
  return topology == VEHICLE_TOPOLOGY_YL_PARTY_VH ? "VH" : "CHASSIS";
}

static inline const char *turnSignalVariantName(uint8_t turn) {
  switch (turn) {
    case TURN_SIGNAL_STALK: return "STALK";
    case TURN_SIGNAL_STALKLESS: return "STALKLESS";
    default: return "N/A";
  }
}

#ifdef ARDUINO
#include "nvs_checked.h"
static constexpr const char *VEHICLE_PROFILE_NAMESPACE = "v3profile";
static constexpr const char *VEHICLE_PROFILE_KEY = "profile";
static constexpr const char *VEHICLE_TOPOLOGY_KEY = "topology";
static constexpr const char *VEHICLE_TURN_KEY = "turn";
static constexpr const char *VEHICLE_UNIVERSAL_INIT_KEY = "univInit";
static constexpr const char *VEHICLE_MIGRATION_NOTICE_KEY = "migNotice";

static volatile uint8_t activeVehicleProfile = VEHICLE_PROFILE_NONE;
static volatile uint8_t activeVehicleTopology = VEHICLE_TOPOLOGY_NONE;
static volatile uint8_t activeTurnSignalVariant = TURN_SIGNAL_UNSET;
static volatile bool vehicleProfileSetupMode = true;
static volatile bool vehicleProfileMigrationNotice = false;
static volatile bool vehicleProfileNvsError = false;

static inline bool activeProfileIsYl() {
  return activeVehicleProfile == VEHICLE_MODEL_YL;
}

static inline bool activeProfileIsModelS2017() {
  return activeVehicleProfile == VEHICLE_MODEL_S_2017;
}
static inline bool activeProfileUsesYlTopology() {
  return vehicleProfileUsesYlTopology(activeVehicleProfile);
}
static inline uint16_t activeAutopilotControlId() {
  return activeProfileIsModelS2017() ? 0x3EEu : 0x3FDu;
}

static inline bool activeCanAIsParty() {
  return vehicleProfileCanAIsParty(activeVehicleProfile, activeVehicleTopology);
}

static inline bool activeCanAIsBody() {
  return vehicleProfileCanAIsBody(activeVehicleProfile, activeVehicleTopology);
}

static inline bool activeCanBIsChassis() {
  return vehicleProfileCanBIsChassis(activeVehicleProfile, activeVehicleTopology);
}

static inline bool activeProfileTsl9InputSupported() {
  return vehicleProfileTsl9InputSupported(
      activeVehicleProfile, activeVehicleTopology);
}

static inline bool activeProfileTsl9InputOnBodyCanA() {
  return vehicleProfileTsl9InputOnBodyCanA(
      activeVehicleProfile, activeVehicleTopology);
}


static inline bool activeProfileNagSupported() {
  return vehicleProfileNagSupported(activeVehicleProfile, activeVehicleTopology);
}

static inline bool activeProfileNagTorqueSupported() {
  return vehicleProfileNagTorqueSupported(
      activeVehicleProfile, activeVehicleTopology);
}

static inline bool activeProfileIsaSuppressionSupported() {
  return vehicleProfileIsaSuppressionSupported(
      activeVehicleProfile, activeVehicleTopology);
}

static inline bool activeProfileNagTsl9Supported() {
  return vehicleProfileNagTsl9Supported(
      activeVehicleProfile, activeVehicleTopology);
}

static inline bool activeProfileNagTsl9OnBody39B() {
  return vehicleProfileNagTsl9OnBody39B(
      activeVehicleProfile, activeVehicleTopology);
}

static inline bool activeProfileAdvancedEapSupported() {
  return vehicleProfileAdvancedEapSupported(activeVehicleProfile, activeVehicleTopology);
}

static inline bool activeProfileBodyControlsSupported() {
  return vehicleProfileBodyControlsSupported(activeVehicleProfile, activeVehicleTopology);
}

static inline bool activeProfilePedalMapSupported() {
  return vehicleProfilePedalMapSupported(activeVehicleProfile, activeVehicleTopology);
}

static inline bool activeProfilePreheatSupported() {
  return vehicleProfilePreheatSupported(activeVehicleProfile, activeVehicleTopology);
}

static inline bool activeProfileVehicleBusOnCanA() {
  return vehicleProfileVehicleBusOnCanA(activeVehicleProfile, activeVehicleTopology);
}

static inline bool activeProfileVehicleBusOnCanB() {
  return vehicleProfileVehicleBusOnCanB(activeVehicleProfile, activeVehicleTopology);
}

static inline bool activeProfileApDriveProfileSupported() {
  return vehicleProfileApDriveProfileSupported(activeVehicleProfile, activeVehicleTopology);
}

static inline bool activeProfileUlcNoConfirmSupported() {
  return vehicleProfileUlcNoConfirmSupported(activeVehicleProfile, activeVehicleTopology);
}

static inline bool activeProfileNagGateDependsOnCanB() {
  return vehicleProfileNagGateDependsOnCanB(activeVehicleProfile, activeVehicleTopology);
}

static inline bool activeProfileR79Hw3Supported() {
  return vehicleProfileR79Hw3Supported(activeVehicleProfile, activeVehicleTopology);
}

static inline bool activeProfileEuUnlockSupported() {
  return vehicleProfileEuUnlockSupported(activeVehicleProfile, activeVehicleTopology);
}

static inline bool activeProfileDmsNagSupported() {
  return vehicleProfileDmsNagSupported(activeVehicleProfile, activeVehicleTopology);
}

static inline bool activeProfileTlsscRestoreSupported() {
  return vehicleProfileTlsscRestoreSupported(activeVehicleProfile);
}

static inline bool activeProfileBannedCarSupported() {
  return vehicleProfileBannedCarSupported(activeVehicleProfile);
}

static inline const char *activeProfileCanAName() {
  return vehicleProfileCanAName(activeVehicleProfile, activeVehicleTopology);
}

static inline const char *activeProfileCanBName() {
  return vehicleProfileCanBName(activeVehicleProfile, activeVehicleTopology);
}

static bool vehicleProfileWriteBootstrapMarker(bool migrationNotice) {
  Preferences p;
  if (!p.begin(VEHICLE_PROFILE_NAMESPACE, false)) return false;
  const bool ok1 = p.putBool(VEHICLE_UNIVERSAL_INIT_KEY, true) > 0;
  const bool ok2 = p.putBool(VEHICLE_MIGRATION_NOTICE_KEY, migrationNotice) > 0;
  p.end();
  return ok1 && ok2;
}

static bool vehicleProfileLoadFromNvs() {
  CheckedPreferences p;
  if (!p.begin(VEHICLE_PROFILE_NAMESPACE, true)) return false;
  const uint8_t id = p.getUChar(VEHICLE_PROFILE_KEY, VEHICLE_PROFILE_NONE);
  const uint8_t topologyStored = p.getUChar(VEHICLE_TOPOLOGY_KEY, VEHICLE_TOPOLOGY_NONE);
  const uint8_t turnStored = p.getUChar(VEHICLE_TURN_KEY, TURN_SIGNAL_UNSET);
  const bool initialized = p.getBool(VEHICLE_UNIVERSAL_INIT_KEY, false);
  const bool notice = p.getBool(VEHICLE_MIGRATION_NOTICE_KEY, false);
  const bool readOk = p.ok();
  p.end();

  if (!readOk) return false;
  vehicleProfileMigrationNotice = notice;
  if (!initialized || !vehicleProfileValid(id)) return false;

  // v3.0 compatibility: previously configured profiles have no topology key.
  // Resolve those to the exact topology v3.0 used before this feature.
  const uint8_t topology = topologyStored == VEHICLE_TOPOLOGY_NONE
                         ? (uint8_t)vehicleProfileDefaultTopology(id)
                         : topologyStored;
  if (!vehicleProfileTopologyValid(id, topology)) return false;

  const TurnSignalVariant resolved = vehicleProfileResolvedTurn(id, topology, turnStored);
  if (!vehicleProfileTurnValid(id, topology, resolved)) return false;

  activeVehicleProfile = id;
  activeVehicleTopology = topology;
  activeTurnSignalVariant = resolved;
  vehicleProfileSetupMode = false;
  return true;
}

static bool vehicleProfileSave(uint8_t id, uint8_t topology, uint8_t requestedTurn) {
  if (!vehicleProfileTopologyValid(id, topology)) return false;
  const TurnSignalVariant turn = vehicleProfileResolvedTurn(id, topology, requestedTurn);
  if (!vehicleProfileTurnValid(id, topology, turn)) return false;

  Preferences p;
  if (!p.begin(VEHICLE_PROFILE_NAMESPACE, false)) return false;
  const bool ok1 = p.putBool(VEHICLE_UNIVERSAL_INIT_KEY, true) > 0;
  const bool ok2 = p.putUChar(VEHICLE_PROFILE_KEY, id) > 0;
  const bool ok3 = p.putUChar(VEHICLE_TOPOLOGY_KEY, topology) > 0;
  const bool ok4 = p.putUChar(VEHICLE_TURN_KEY, (uint8_t)turn) > 0;
  const bool ok5 = p.putBool(VEHICLE_MIGRATION_NOTICE_KEY, false) > 0;
  p.end();
  return ok1 && ok2 && ok3 && ok4 && ok5;
}

#endif
