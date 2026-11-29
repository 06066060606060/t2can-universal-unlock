#line 1 "C:\\Users\\xmick\\Desktop\\T2CAN-Universal-v3.30.3-LP_YL0\\T2CAN-Universal-v3.30.4-LP_YL\\build_variants\\20261129-174740-3e26c33c\\work\\T2CAN-Universal-v3.30.4-LP_YL\\dashboard_language.h"
#pragma once

// The web task owns this preference and serves the selected dashboard.
static uint8_t dashboardLanguage = 0u;

static const char *dashboardLanguageCode() {
  return dashboardLanguage == 2u ? "zh-TW" : dashboardLanguage == 1u ? "zh-CN" : "en";
}

static void dashboardLanguageLoad() {
  CheckedPreferences prefs;
  dashboardLanguage = 0u;
  if (!prefs.begin("features", true)) return;
  const uint8_t stored = prefs.getUChar("uiLanguage", 0u);
  if (prefs.ok() && stored <= 2u) dashboardLanguage = stored;
}

static bool dashboardLanguageSave(uint8_t language) {
  Preferences prefs;
  if (language > 2u || !prefs.begin("features", false)) return false;
  const bool saved = prefs.putUChar("uiLanguage", language) == sizeof(uint8_t) &&
                     prefs.getUChar("uiLanguage", 255u) == language;
  prefs.end();
  if (saved) dashboardLanguage = language;
  return saved;
}

static void httpDashboardLanguageStats() {
  String json;
  JsonWriterArduino writer(json);
  writer.boolean("ok", true);
  writer.string("language", dashboardLanguageCode());
  writer.finish();
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", json);
}

static void httpDashboardLanguageUpdate() {
  if (!server.hasArg("language")) {
    server.send(400, "application/json", "{\"error\":\"missing-language\"}");
    return;
  }
  const String language = server.arg("language");
  if (language != "en" && language != "zh-CN" && language != "zh-TW") {
    server.send(400, "application/json", "{\"error\":\"invalid-language\"}");
    return;
  }
  if (!dashboardLanguageSave(language == "zh-TW" ? 2u : language == "zh-CN" ? 1u : 0u)) {
    server.send(503, "application/json", "{\"error\":\"language-save-failed\"}");
    return;
  }
  httpDashboardLanguageStats();
}
