#include <Arduino.h>
#include <esp_display_panel.hpp>
#include <Preferences.h>
#include <lvgl.h>
#include "lvgl_v8_port.h"
#include "ui.h"
#include "screens.h"
#include "actions.h"
#include "esp_heap_caps.h"
#include "esp_task_wdt.h"

lv_event_t g_eez_event;
bool g_eez_event_is_available = false;

using namespace esp_panel::drivers;
using namespace esp_panel::board;

// Serial communication protocol constants
#define SERIAL_HEADER_AUTOMOTIVE  0xAA
#define SERIAL_HEADER_BMS        0xBB
#define SERIAL_BAUD_RATE         115200
#define SERIAL_BUFFER_SIZE       256

// Serial data structures (must match SAM)
typedef struct {
  bool reverse;
  bool forward;
  bool abblendlicht;
  bool vollicht;
  bool nebelHinten;
  bool indicatorLeft;
  bool indicatorRight;
  bool bremsfluid;
  bool handbremse;
  bool lightOn;           // Running lights ON signal (IO41)
  float speed_kmh;
  uint16_t rpm;
  uint32_t timestamp;
} automotive_data_t;

typedef struct {
  float current;         // Current in Amperes (+ charging, - discharging)
  float totalVoltage;    // Total pack voltage
  float soc;             // State of charge percentage (0-100)
  float minVoltage;      // Minimum cell voltage
  float maxVoltage;      // Maximum cell voltage
  float minTemp;         // Minimum temperature
  float maxTemp;         // Maximum temperature
  uint32_t timestamp;    // Timestamp
  bool dataValid;        // Data validity flag
} bms_data_t;

// Serial communication variables
automotive_data_t receivedAutomotiveData;
bms_data_t receivedBMSData;
bool newAutomotiveDataReceived = false;
bool newBMSDataReceived = false;
uint32_t lastAutomotiveDataTime = 0;
uint32_t lastBMSDataTime = 0;
uint32_t dataTimeoutMs = 2000; // 2000ms timeout for automotive data
uint32_t bmsTimeoutMs = 10000;  // 10 second timeout for BMS data before showing "No BMS"

// Serial parsing variables
uint8_t serialBuffer[SERIAL_BUFFER_SIZE];
size_t bufferIndex = 0;
enum ParseState {
  WAITING_FOR_HEADER,
  READING_LENGTH,
  READING_DATA,
  READING_CHECKSUM
};
ParseState parseState = WAITING_FOR_HEADER;
uint8_t expectedHeader = 0;
uint8_t expectedLength = 0;
uint8_t dataIndex = 0;
uint8_t expectedChecksum = 0;

// Vehicle data variables
float speed_kmh = 0.0;           // Current speed in km/h
float odo_km = 0.0;              // Odometer reading in km
float trip_km = 0.0;             // Trip meter in km
float voltage_v = 12.4;          // Battery voltage in V
float current_a = 0.0;           // Current consumption in A
int soc_percent = 85;            // State of charge in %
int gear = 0;                    // Current gear (0=P, 1=R, 2=N, 3=D)

// BMS specific variables
float min_cell_voltage = 0.0;    // Minimum cell voltage
float max_cell_voltage = 0.0;    // Maximum cell voltage
float min_temp = 0.0;            // Minimum temperature
float max_temp = 0.0;            // Maximum temperature
bool bms_connected = false;      // BMS connection status
float discharge_ah = 0.0;        // Discharge amp-hours (calculated from SOC)

// Lighting states
bool highbeam_on = false;
bool lowbeam_on = false;
bool drl_on = false;
bool fog_front_on = false;
bool fog_rear_on = false;
bool park_lights_on = false;
bool reverse_light_on = false;
bool rear_light_on = false;
bool indicator_left_on = false;
bool indicator_right_on = false;
bool brake_on = false;
bool handbrake_on = false;

// Startup icon test
bool startup_icons_active = true;
uint32_t startup_time = 0;
const uint32_t STARTUP_ICON_DURATION = 2000; // 2 seconds

// Current tracking for graph (last 60 seconds)
#define CURRENT_HISTORY_SIZE 60
float current_history[CURRENT_HISTORY_SIZE];
int current_history_index = 0;
unsigned long last_current_update = 0;

// Timing variables
unsigned long last_update = 0;
unsigned long last_odo_save = 0;
const unsigned long UPDATE_INTERVAL = 100;  // Update display every 100ms
const unsigned long ODO_SAVE_INTERVAL = 5000; // Save odo/trip every 5 seconds if changed

// Flash storage
Preferences preferences;
float last_saved_odo = 0.0;
float last_saved_trip = 0.0;

// Gear names
const char* gear_names[] = {"D", "N", "R"};

// Stability monitoring variables
uint32_t lastMemoryCheck = 0;
uint32_t displayUpdateErrors = 0;
bool systemHealthy = true;

// Function declarations
void updateDisplay();
void updateCurrentGraph();
void updateLightingStates();
void saveToFlash();
void loadFromFlash();
void resetTrip();
void showAllIconsStartup();
void hideAllIcons();
void processAutomotiveData();
void processBMSData();
void processSerialData();
uint8_t calculateChecksum(const uint8_t* data, size_t length);
void resetSerialParser();
void checkMemoryHealth();
void checkSystemHealth();

void action_set_global_eez_event(lv_event_t* event) {
    g_eez_event = *event;
    g_eez_event_is_available = true;
}

// Calculate simple checksum for data integrity
uint8_t calculateChecksum(const uint8_t* data, size_t length) {
  uint8_t checksum = 0;
  for (size_t i = 0; i < length; i++) {
    checksum ^= data[i];  // XOR checksum
  }
  return checksum;
}

// Reset serial parser to initial state
void resetSerialParser() {
  parseState = WAITING_FOR_HEADER;
  bufferIndex = 0;
  dataIndex = 0;
  expectedHeader = 0;
  expectedLength = 0;
  expectedChecksum = 0;
}

// Process incoming serial data with robust packet parsing
void processSerialData() {
  uint32_t serialStartTime = millis();
  int bytesProcessed = 0;
  
  while (Serial.available() && bytesProcessed < 128) { // Limit bytes per cycle
    uint8_t receivedByte = Serial.read();
    bytesProcessed++;
    
    switch (parseState) {
      case WAITING_FOR_HEADER:
        if (receivedByte == SERIAL_HEADER_AUTOMOTIVE || receivedByte == SERIAL_HEADER_BMS) {
          expectedHeader = receivedByte;
          parseState = READING_LENGTH;
          bufferIndex = 0;
          dataIndex = 0;
        }
        break;
        
      case READING_LENGTH:
        expectedLength = receivedByte;
        if (expectedLength > 0 && expectedLength <= SERIAL_BUFFER_SIZE - 10) {
          parseState = READING_DATA;
        } else {
          resetSerialParser();
        }
        break;
        
      case READING_DATA:
        serialBuffer[dataIndex++] = receivedByte;
        if (dataIndex >= expectedLength) {
          parseState = READING_CHECKSUM;
        }
        break;
        
      case READING_CHECKSUM:
        {
          uint8_t calculatedChecksum = calculateChecksum(serialBuffer, expectedLength);
          if (calculatedChecksum == receivedByte) {
            // Valid packet received, process it
            if (expectedHeader == SERIAL_HEADER_AUTOMOTIVE && expectedLength == sizeof(automotive_data_t)) {
              memcpy(&receivedAutomotiveData, serialBuffer, sizeof(automotive_data_t));
              newAutomotiveDataReceived = true;
              lastAutomotiveDataTime = millis();
            } else if (expectedHeader == SERIAL_HEADER_BMS && expectedLength == sizeof(bms_data_t)) {
              memcpy(&receivedBMSData, serialBuffer, sizeof(bms_data_t));
              newBMSDataReceived = true;
              lastBMSDataTime = millis();
              bms_connected = true;
            }
          } else {
            // Checksum mismatch
            static uint32_t lastChecksumError = 0;
            if (millis() - lastChecksumError > 1000) {
              Serial.printf("Serial checksum error: expected 0x%02X, got 0x%02X\n", calculatedChecksum, receivedByte);
              lastChecksumError = millis();
            }
          }
          resetSerialParser();
        }
        break;
    }
    
    // Prevent serial processing from taking too long
    if (millis() - serialStartTime > 20) break;
  }
}

// Simplified memory health check
void checkMemoryHealth() {
    if (millis() - lastMemoryCheck > 30000) { // Every 30 seconds
        size_t freeHeap = esp_get_free_heap_size();
        size_t minFreeHeap = esp_get_minimum_free_heap_size();
        
        Serial.printf("MEMORY: Free=%zu, MinFree=%zu\n", freeHeap, minFreeHeap);
        
        // Emergency restart only if critically low
        if (freeHeap < 20000) {
            Serial.println("CRITICAL: Memory exhausted - restarting in 5s...");
            delay(5000);
            ESP.restart();
        }
        
        lastMemoryCheck = millis();
    }
}

// System health monitoring - non-intrusive
void checkSystemHealth() {
    static uint32_t lastHealthCheck = 0;
    
    if (millis() - lastHealthCheck > 60000) { // Every minute
        // Check if we've had too many display errors
        if (displayUpdateErrors > 10) {
            Serial.println("WARNING: Multiple display errors detected");
            displayUpdateErrors = 0; // Reset counter
        }
        
        // Check communication timeouts
        uint32_t autoAge = millis() - lastAutomotiveDataTime;
        uint32_t bmsAge = millis() - lastBMSDataTime;
        
        if (autoAge > 10000) {
            Serial.println("WARNING: Long automotive data timeout");
        }
        
        if (bmsAge > 30000) {
            Serial.println("WARNING: Long BMS data timeout");
        }
        
        lastHealthCheck = millis();
    }
}

void setup() {
    Serial.begin(SERIAL_BAUD_RATE);
    delay(2000); // Longer startup delay
    
    Serial.println("Display READY - Enhanced Stability Version");
    
    // Configure watchdog with longer timeout
    esp_task_wdt_config_t wdt_config = {
        .timeout_ms = 60000,        // 60 second timeout (longer for stability)
        .idle_core_mask = (1 << portNUM_PROCESSORS) - 1,
        .trigger_panic = false      // Don't panic, just restart
    };
    esp_task_wdt_init(&wdt_config);    
    esp_task_wdt_add(NULL);
    
    // Initialize preferences early
    preferences.begin("speedometer", false);
    loadFromFlash();
    
    // Initialize arrays safely
    memset(current_history, 0, sizeof(current_history));
    resetSerialParser();
    
    // Display initialization - KEEP IT SIMPLE
    Serial.println("Initializing display...");
    
    Board *board = new Board();
    if (!board) {
        Serial.println("ERROR: Failed to create board object!");
        ESP.restart();
    }
    
    board->init();

    // MINIMAL buffer configuration - avoid the changes that caused scrolling
#if LVGL_PORT_AVOID_TEARING_MODE
    auto lcd = board->getLCD();
    if (lcd) {
        // KEEP ORIGINAL BUFFER CONFIGURATION - don't change to double buffering
        lcd->configFrameBufferNumber(LVGL_PORT_DISP_BUFFER_NUM);
        
#if ESP_PANEL_DRIVERS_BUS_ENABLE_RGB && CONFIG_IDF_TARGET_ESP32S3
        auto lcd_bus = lcd->getBus();
        if (lcd_bus && lcd_bus->getBasicAttributes().type == ESP_PANEL_BUS_TYPE_RGB) {
            // KEEP ORIGINAL BOUNCE BUFFER SIZE
            static_cast<BusRGB *>(lcd_bus)->configRGB_BounceBufferSize(lcd->getFrameWidth() * 10);
        }
#endif
    }
#endif

    if (!board->begin()) {
        Serial.println("ERROR: Board initialization failed!");
        delay(5000);
        ESP.restart();
    }

    // LVGL initialization - SIMPLE and SAFE
    lvgl_port_init(board->getLCD(), board->getTouch());

    // NO MUTEX OR CRITICAL SECTIONS in LVGL calls
    lvgl_port_lock(-1);
    lv_init();
    lvgl_port_unlock();
   
    ui_init();
    
    // Show startup icons - DIRECT CALL, no protection
    showAllIconsStartup();
    startup_time = millis();

    last_update = millis();
    last_current_update = millis();
    
    Serial.println("Display initialized successfully");
    Serial.println("Setup complete - monitoring enabled");
}

void loop() {
    // Feed watchdog
    esp_task_wdt_reset();
    
    unsigned long current_time = millis();
    
    // Health checks - non-intrusive
    checkMemoryHealth();
    checkSystemHealth();
    
    // Process serial data with time limit
    processSerialData();
    
    // Handle startup icon display
    if (startup_icons_active && (current_time - startup_time >= STARTUP_ICON_DURATION)) {
        startup_icons_active = false;
        hideAllIcons(); // DIRECT CALL - no protection
        Serial.println("Startup icon display finished");
    }
    
    // Process received data
    if (newAutomotiveDataReceived) {
        processAutomotiveData();
        newAutomotiveDataReceived = false;
    }
    
    if (newBMSDataReceived) {
        processBMSData();
        newBMSDataReceived = false;
    }
    
    // Check for timeouts
    if (millis() - lastAutomotiveDataTime > dataTimeoutMs && lastAutomotiveDataTime > 0) {
        speed_kmh = 0.0;
    }
    
    if (current_time - lastBMSDataTime > bmsTimeoutMs && lastBMSDataTime > 0) {
        bms_connected = false;
    }
    
    // SIMPLE display updates - NO MUTEX, NO CRITICAL SECTIONS
    if(current_time - last_update >= UPDATE_INTERVAL) {
        try {
            updateDisplay();
            updateCurrentGraph();
            
            if (!startup_icons_active) {
                updateLightingStates();
            }
        } catch (...) {
            displayUpdateErrors++;
            Serial.println("WARNING: Display update error caught");
        }
        
        // Update odometer
        float time_delta_hours = (current_time - last_update) / 3600000.0;
        float distance_delta = speed_kmh * time_delta_hours;
        odo_km += distance_delta;
        trip_km += distance_delta;
        
        last_update = current_time;
    }
    
    // Save to flash periodically
    if(current_time - last_odo_save >= ODO_SAVE_INTERVAL) {
        if(abs(odo_km - last_saved_odo) >= 1.0 || abs(trip_km - last_saved_trip) >= 1.0) {
            saveToFlash();
        }
        last_odo_save = current_time;
    }
    
    // LVGL task handler - with simple timeout check
    uint32_t lvglStart = millis();
    lv_task_handler();
    if (millis() - lvglStart > 50) {
        Serial.println("WARNING: LVGL handler slow");
    }
    
    ui_tick();
    
    // Handle events
    if(g_eez_event_is_available) {
        lv_obj_t *obj = lv_event_get_target(&g_eez_event);
        g_eez_event_is_available = false;
        if(obj == objects.btn_rst){
            resetTrip();
        }
    }
    
    delay(5);
}

// Rest of the functions remain the same as your original code...
void processAutomotiveData() {
    speed_kmh = receivedAutomotiveData.speed_kmh;
    
    lowbeam_on = receivedAutomotiveData.abblendlicht;
    highbeam_on = receivedAutomotiveData.vollicht;
    fog_rear_on = receivedAutomotiveData.nebelHinten;
    indicator_left_on = receivedAutomotiveData.indicatorLeft;
    indicator_right_on = receivedAutomotiveData.indicatorRight;
    brake_on = receivedAutomotiveData.bremsfluid;
    handbrake_on = receivedAutomotiveData.handbremse;
    reverse_light_on = receivedAutomotiveData.reverse;
    
    drl_on = !receivedAutomotiveData.lightOn;
    
    if (receivedAutomotiveData.reverse) {
        gear = 2; // R
    } else if (receivedAutomotiveData.forward) {
        gear = 0; // D
    } else {
        gear = 1; // N
    }
}

void processBMSData() {
    if (!receivedBMSData.dataValid) return;
    
    current_a = receivedBMSData.current;
    voltage_v = receivedBMSData.totalVoltage;
    soc_percent = (int)receivedBMSData.soc;
    min_cell_voltage = receivedBMSData.minVoltage;
    max_cell_voltage = receivedBMSData.maxVoltage;
    min_temp = receivedBMSData.minTemp;
    max_temp = receivedBMSData.maxTemp;
    
    discharge_ah = 160.0 * (100.0 - receivedBMSData.soc) / 100.0;
    
    static uint32_t lastBMSDebug = 0;
    if (millis() - lastBMSDebug > 5000) {
        Serial.printf("BMS: Current=%.1fA, Voltage=%.1fV, SOC=%d%%, Connected=%s\n",
                     current_a, voltage_v, soc_percent, bms_connected ? "YES" : "NO");
        lastBMSDebug = millis();
    }
}

// All your other functions (showAllIconsStartup, hideAllIcons, updateDisplay, etc.) 
// remain exactly the same as in your working version...

void showAllIconsStartup() {
    // Show all lighting icons for startup test
    lv_obj_clear_flag(objects.img_reverselight, LV_OBJ_FLAG_HIDDEN);
    lv_obj_clear_flag(objects.img_icon_drl, LV_OBJ_FLAG_HIDDEN);
    lv_obj_clear_flag(objects.img_drl, LV_OBJ_FLAG_HIDDEN);
    lv_obj_clear_flag(objects.img_icon_highbeam, LV_OBJ_FLAG_HIDDEN);
    lv_obj_clear_flag(objects.img_highbeam, LV_OBJ_FLAG_HIDDEN);
    lv_obj_clear_flag(objects.img_icon_light, LV_OBJ_FLAG_HIDDEN);
    lv_obj_clear_flag(objects.img_lowbeam, LV_OBJ_FLAG_HIDDEN);
    lv_obj_clear_flag(objects.img_icon_fog_rear, LV_OBJ_FLAG_HIDDEN);
    lv_obj_clear_flag(objects.img_fogrear, LV_OBJ_FLAG_HIDDEN);
    lv_obj_clear_flag(objects.img_icon_park, LV_OBJ_FLAG_HIDDEN);  // Parking brake
    lv_obj_clear_flag(objects.img_rearlight, LV_OBJ_FLAG_HIDDEN);
    lv_obj_clear_flag(objects.img_icon_ind_left, LV_OBJ_FLAG_HIDDEN);
    lv_obj_clear_flag(objects.img_icon_ind_right, LV_OBJ_FLAG_HIDDEN);
    lv_obj_clear_flag(objects.img_icon_break, LV_OBJ_FLAG_HIDDEN);
    lv_obj_clear_flag(objects.img_icon_bat, LV_OBJ_FLAG_HIDDEN);  // Battery warning
    
    Serial.println("All icons visible for startup test");
}

void hideAllIcons() {
    // Hide all lighting icons after startup
    lv_obj_add_flag(objects.img_reverselight, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(objects.img_icon_drl, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(objects.img_drl, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(objects.img_icon_highbeam, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(objects.img_highbeam, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(objects.img_icon_light, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(objects.img_lowbeam, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(objects.img_icon_fog_rear, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(objects.img_fogrear, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(objects.img_icon_park, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(objects.img_rearlight, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(objects.img_icon_ind_left, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(objects.img_icon_ind_right, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(objects.img_icon_break, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(objects.img_icon_bat, LV_OBJ_FLAG_HIDDEN);  // Battery warning
}

void updateDisplay() {
    char buffer[32];
    
    // Update speed - use speed_kmh variable set by processAutomotiveData
    snprintf(buffer, sizeof(buffer), "%.0f", speed_kmh);
    lv_label_set_text(objects.lbl_speed, buffer);
    
    // Update odometer with km unit
    snprintf(buffer, sizeof(buffer), "%.1f km", odo_km);
    lv_label_set_text(objects.lbl_odo, buffer);
    
    // Update trip with km unit
    snprintf(buffer, sizeof(buffer), "%.1f km", trip_km);
    lv_label_set_text(objects.lbl_trip, buffer);
    
    // Update voltage with V unit - use BMS data if available
    snprintf(buffer, sizeof(buffer), "%.1f V", voltage_v);
    lv_label_set_text(objects.lbl_volt, buffer);
    
    // Update current with A unit - use BMS data if available
    snprintf(buffer, sizeof(buffer), "%.1f A", current_a);
    lv_label_set_text(objects.lbl_curr, buffer);
    
    // Update SOC label - show SOC percentage instead of amp-hours for now
    if (soc_percent > 0) {  // ← Simple check statt bms_connected
        snprintf(buffer, sizeof(buffer), "%d%%", soc_percent);
        lv_label_set_text(objects.lbl_soc, buffer);
    } else {
        lv_label_set_text(objects.lbl_soc, "No BMS");
    }
    
    // Update SOC bar - use BMS data if available
    lv_bar_set_value(objects.bar_soc, soc_percent, LV_ANIM_ON);
    
    // Update voltage min/max if we have valid data
    if (min_cell_voltage > 0 && max_cell_voltage > 0) {  // ← Simple validity check
        snprintf(buffer, sizeof(buffer), "%.2f-%.2fV", min_cell_voltage, max_cell_voltage);
        lv_label_set_text(objects.lbl_volt_min_max, buffer);
    } else {
        lv_label_set_text(objects.lbl_volt_min_max, "No BMS");
    }
    
    // Update temperature min/max if we have valid data
    if (min_temp > -100 && max_temp > -100) {  // ← Reasonable temp range check
        snprintf(buffer, sizeof(buffer), "%.0f-%.0f°C", min_temp, max_temp);
        lv_label_set_text(objects.lbl_temp_min_max, buffer);
    } else {
        lv_label_set_text(objects.lbl_temp_min_max, "No BMS");
    }
    
    // Update gear
    if(gear >= 0 && gear < 3) {
        lv_label_set_text(objects.lbl_gear, gear_names[gear]);
    }
}

void updateCurrentGraph() {
    unsigned long current_time = millis();
    
    // Update current history every second
    if(current_time - last_current_update >= 1000) {
        // Use BMS current if available, otherwise use simulated/fallback current
        float current_to_plot = current_a;
        
        // Store in history array
        current_history[current_history_index] = current_to_plot;
        current_history_index = (current_history_index + 1) % CURRENT_HISTORY_SIZE;
        last_current_update = current_time;
        
        // Update the chart with new current data
        lv_chart_series_t* series = lv_chart_get_series_next(objects.cht_pwusage, NULL);
        if(series != NULL) {
            // For your system: negative current = discharge (0 to -650A)
            // Convert to positive values for chart display (0-650 range)
            // Scale down for chart resolution: divide by 10 (0-65 chart range)
            int32_t chart_value;
            
            if (current_to_plot <= 0) {
                // Discharge current (negative values): convert to positive for chart
                chart_value = (int32_t)(abs(current_to_plot) / 10.0);
            } else {
                // Charging current (positive values): show as small positive values
                chart_value = (int32_t)(current_to_plot / 10.0);
            }
            
            // Clamp to reasonable chart range (0-65 for 0-650A discharge)
            if (chart_value > 65) chart_value = 65;
            if (chart_value < 0) chart_value = 0;
            
            lv_chart_set_next_value(objects.cht_pwusage, series, chart_value);
        }
        
        // Debug output occasionally
        static uint32_t lastChartDebug = 0;
        if (current_time - lastChartDebug > 10000) { // Every 10 seconds
            Serial.printf("Chart update: Current=%.1fA (%s), Chart value=%d, BMS connected=%s\n", 
                         abs(current_to_plot), current_to_plot <= 0 ? "Discharge" : "Charge",
                         (int)(abs(current_to_plot) / 10.0), bms_connected ? "Yes" : "No");
            lastChartDebug = current_time;
        }
    }
}

void updateLightingStates() {
    // Skip during startup
    if (startup_icons_active) {
        return;
    }
    
    // Battery warning logic - ThunderSky Winston TSWB-LYP100AHA specific
    bool battery_warning = false;
    if (bms_connected) {
        // Temperature warning at 80°C (5°C below 85°C max working temp)
        bool temp_high_warning = (max_temp > 80.0);
        bool temp_low_warning = (min_temp < -30.0); // 5°C above -35°C min working temp
        
        // Voltage warnings based on actual ThunderSky specifications
        bool voltage_damage_high = (max_cell_voltage > 4.2);  // Above damage threshold
        bool voltage_damage_low = (min_cell_voltage < 2.5);   // Below damage threshold
        bool voltage_work_high = (max_cell_voltage > 4.0);    // Above working range max
        bool voltage_work_low = (min_cell_voltage < 2.8);     // Below working range min (80% DOD)
        
        // Warning for any dangerous condition
        battery_warning = temp_high_warning || temp_low_warning || 
                         voltage_damage_high || voltage_damage_low ||
                         voltage_work_high || voltage_work_low;
        
        // Debug output for warnings
        static uint32_t lastWarningDebug = 0;
        if (battery_warning && millis() - lastWarningDebug > 5000) {
            Serial.printf("BATTERY WARNING - ThunderSky Winston TSWB-LYP100AHA:\n");
            Serial.printf("  Temp: %.1f°C (working: -35°C to +85°C)\n", max_temp);
            Serial.printf("  Cell Voltages: %.3f-%.3fV\n", min_cell_voltage, max_cell_voltage);
            Serial.printf("  Working range: 2.8-4.0V | Damage limits: 2.5-4.2V\n");
            
            if (temp_high_warning) Serial.println("  -> HIGH TEMPERATURE WARNING!");
            if (temp_low_warning) Serial.println("  -> LOW TEMPERATURE WARNING!");
            if (voltage_damage_high) Serial.println("  -> CRITICAL: OVERVOLTAGE - CELL DAMAGE RISK!");
            if (voltage_damage_low) Serial.println("  -> CRITICAL: UNDERVOLTAGE - CELL DAMAGE RISK!");
            if (voltage_work_high && !voltage_damage_high) Serial.println("  -> WARNING: Above working voltage range");
            if (voltage_work_low && !voltage_damage_low) Serial.println("  -> WARNING: Below 80% DOD - consider charging");
            
            lastWarningDebug = millis();
        }
    }
    
    // Update battery warning icon
    if(battery_warning) {
        lv_obj_clear_flag(objects.img_icon_bat, LV_OBJ_FLAG_HIDDEN);
    } else {
        lv_obj_add_flag(objects.img_icon_bat, LV_OBJ_FLAG_HIDDEN);
    }
    
    // Reverse light - on when gear is R or reverse signal
    bool reverse_should_be_on = reverse_light_on || (gear == 2);
    if(reverse_should_be_on) {
        lv_obj_clear_flag(objects.img_reverselight, LV_OBJ_FLAG_HIDDEN);
    } else {
        lv_obj_add_flag(objects.img_reverselight, LV_OBJ_FLAG_HIDDEN);
    }
    
    // Lighting hierarchy logic:
    // 1. Check if any light input is active
    bool any_light_active = lowbeam_on || highbeam_on || receivedAutomotiveData.lightOn;
    
    // 2. DRL mode: No light inputs active
    if (!any_light_active) {
        // Show DRL icon and DRL light
        lv_obj_clear_flag(objects.img_icon_drl, LV_OBJ_FLAG_HIDDEN);
        lv_obj_clear_flag(objects.img_drl, LV_OBJ_FLAG_HIDDEN);
        // Hide other light icons and lights
        lv_obj_add_flag(objects.img_icon_light, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(objects.img_icon_lowbeam, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(objects.img_icon_highbeam, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(objects.img_lowbeam, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(objects.img_highbeam, LV_OBJ_FLAG_HIDDEN);
    }
    // 3. Vollicht (high beam) active
    else if (highbeam_on) {
        // Show highbeam icon and light
        lv_obj_clear_flag(objects.img_icon_highbeam, LV_OBJ_FLAG_HIDDEN);
        lv_obj_clear_flag(objects.img_highbeam, LV_OBJ_FLAG_HIDDEN);
        // Hide other icons and lights
        lv_obj_add_flag(objects.img_icon_drl, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(objects.img_drl, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(objects.img_icon_light, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(objects.img_icon_lowbeam, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(objects.img_lowbeam, LV_OBJ_FLAG_HIDDEN);
    }
    // 4. Abblendlicht (low beam) active
    else if (lowbeam_on) {
        // Show lowbeam icon and light
        lv_obj_clear_flag(objects.img_icon_lowbeam, LV_OBJ_FLAG_HIDDEN);
        lv_obj_clear_flag(objects.img_lowbeam, LV_OBJ_FLAG_HIDDEN);
        // Hide other icons and lights
        lv_obj_add_flag(objects.img_icon_drl, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(objects.img_drl, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(objects.img_icon_light, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(objects.img_icon_highbeam, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(objects.img_highbeam, LV_OBJ_FLAG_HIDDEN);
    }
    // 5. Light ON mode (lightOn signal active but no Abblendlicht/Vollicht)
    else if (receivedAutomotiveData.lightOn) {
        // Show light icon, lowbeam light, and DRL light
        lv_obj_clear_flag(objects.img_icon_light, LV_OBJ_FLAG_HIDDEN);
        lv_obj_clear_flag(objects.img_lowbeam, LV_OBJ_FLAG_HIDDEN);  // Turn on lowbeam light
        lv_obj_clear_flag(objects.img_drl, LV_OBJ_FLAG_HIDDEN);      // Turn on DRL light
        // Hide other icons
        lv_obj_add_flag(objects.img_icon_drl, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(objects.img_icon_lowbeam, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(objects.img_icon_highbeam, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(objects.img_highbeam, LV_OBJ_FLAG_HIDDEN);
    }
    
    // Rear lights - active for any light mode EXCEPT DRL
    bool rear_lights_should_be_on = any_light_active;
    if(rear_lights_should_be_on) {
        lv_obj_clear_flag(objects.img_rearlight, LV_OBJ_FLAG_HIDDEN);
    } else {
        lv_obj_add_flag(objects.img_rearlight, LV_OBJ_FLAG_HIDDEN);
    }
    
    // Update rear fog lights - both icon and image
    if(fog_rear_on) {
        lv_obj_clear_flag(objects.img_icon_fog_rear, LV_OBJ_FLAG_HIDDEN);
        lv_obj_clear_flag(objects.img_fogrear, LV_OBJ_FLAG_HIDDEN);
    } else {
        lv_obj_add_flag(objects.img_icon_fog_rear, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(objects.img_fogrear, LV_OBJ_FLAG_HIDDEN);
    }
    
    // Update parking brake (handbrake)
    if(handbrake_on) {
        lv_obj_clear_flag(objects.img_icon_park, LV_OBJ_FLAG_HIDDEN);
    } else {
        lv_obj_add_flag(objects.img_icon_park, LV_OBJ_FLAG_HIDDEN);
    }
    
    // Update indicators
    if(indicator_left_on) {
        lv_obj_clear_flag(objects.img_icon_ind_left, LV_OBJ_FLAG_HIDDEN);
    } else {
        lv_obj_add_flag(objects.img_icon_ind_left, LV_OBJ_FLAG_HIDDEN);
    }
    
    if(indicator_right_on) {
        lv_obj_clear_flag(objects.img_icon_ind_right, LV_OBJ_FLAG_HIDDEN);
    } else {
        lv_obj_add_flag(objects.img_icon_ind_right, LV_OBJ_FLAG_HIDDEN);
    }
    
    // Update brake fluid warning
    if(brake_on) {
        lv_obj_clear_flag(objects.img_icon_break, LV_OBJ_FLAG_HIDDEN);
    } else {
        lv_obj_add_flag(objects.img_icon_break, LV_OBJ_FLAG_HIDDEN);
    }
}

void saveToFlash() {
    preferences.putFloat("odo_km", odo_km);
    preferences.putFloat("trip_km", trip_km);
    last_saved_odo = odo_km;
    last_saved_trip = trip_km;
    Serial.println("Saved to flash: ODO=" + String(odo_km) + "km, TRIP=" + String(trip_km) + "km");
}

void loadFromFlash() {
    odo_km = preferences.getFloat("odo_km", 0.0);
    trip_km = preferences.getFloat("trip_km", 0.0);
    last_saved_odo = odo_km;
    last_saved_trip = trip_km;
    Serial.println("Loaded from flash: ODO=" + String(odo_km) + "km, TRIP=" + String(trip_km) + "km");
}

void resetTrip() {
    trip_km = 0.0;
    saveToFlash();
    Serial.println("Trip reset");
}