#include <Arduino.h>
#include <WiFi.h>
#include <WiFiUdp.h>
#include <U8g2lib.h>
#include <cstring>

const char* WIFI_SSID = "test123";
const char* WIFI_PASS = "12345678";
constexpr uint16_t UDP_PORT = 5005;

U8G2_ST7565_ERC12864_F_6800 u8g2(
  U8G2_R0,
  /* d0= */ 13, /* d1= */ 14, /* d2= */ 27, /* d3= */ 26,
  /* d4= */ 25, /* d5= */ 33, /* d6= */ 32, /* d7= */ 23,
  /* enable= */ 17,
  /* cs= */ 5,
  /* dc (RS)= */ 16,
  /* reset= */ 19
);

struct TelemetrySample {
  uint16_t seq;
  uint16_t cpu_x10; 
  uint16_t ram_x10; 
};

static QueueHandle_t g_telemetry_q = nullptr;
static WiFiUDP g_udp;

static volatile uint32_t g_rx_ok = 0;
static volatile uint32_t g_rx_crc_err = 0;
static volatile uint32_t g_rx_lost = 0;
static volatile uint32_t g_last_rx_ms = 0;

uint16_t crc16_ccitt(const uint8_t* data, size_t len) {
  uint16_t crc = 0xFFFFU;
  for (size_t i = 0; i < len; ++i) {
    crc ^= static_cast<uint16_t>(data[i]) << 8;
    for (int b = 0; b < 8; ++b) {
      crc = (crc & 0x8000U) ? static_cast<uint16_t>((crc << 1) ^ 0x1021U)
                            : static_cast<uint16_t>(crc << 1);
    }
  }
  return crc;
}

void netRxTask(void* param) {
  (void)param;
  uint8_t pkt[32];
  bool has_prev_seq = false;
  uint16_t prev_seq = 0;

  g_udp.begin(UDP_PORT);

  for (;;) {
    int packetSize = g_udp.parsePacket();
    if (packetSize == 10) {
      int len = g_udp.read(pkt, sizeof(pkt));
      if (len == 10 && pkt[0] == 0xA5 && pkt[1] == 0x5A) {
        const uint16_t rx_crc = static_cast<uint16_t>(pkt[8]) | (static_cast<uint16_t>(pkt[9]) << 8);
        if (crc16_ccitt(&pkt[2], 6) == rx_crc) {
          TelemetrySample sample{};
          sample.seq     = static_cast<uint16_t>(pkt[2]) | (static_cast<uint16_t>(pkt[3]) << 8);
          sample.cpu_x10 = static_cast<uint16_t>(pkt[4]) | (static_cast<uint16_t>(pkt[5]) << 8);
          sample.ram_x10 = static_cast<uint16_t>(pkt[6]) | (static_cast<uint16_t>(pkt[7]) << 8);

          if (has_prev_seq && static_cast<uint16_t>(sample.seq - prev_seq) > 1) {
            g_rx_lost += static_cast<uint16_t>(sample.seq - prev_seq - 1);
          }
          prev_seq = sample.seq;
          has_prev_seq = true;

          g_rx_ok++;
          g_last_rx_ms = millis();
          xQueueSend(g_telemetry_q, &sample, 0);
        } else {
          g_rx_crc_err++;
        }
      }
    }
    vTaskDelay(pdMS_TO_TICKS(5));
  }
}

void displayTask(void* param) {
  (void)param;
  constexpr size_t kHistLen = 116;
  uint8_t cpu_hist[kHistLen] = {0}; 
  TelemetrySample latest{0, 0, 0};

  for (;;) {
    TelemetrySample s{};
    while (xQueueReceive(g_telemetry_q, &s, 0) == pdTRUE) {
      latest = s;
      std::memmove(cpu_hist, cpu_hist + 1, kHistLen - 1);
      uint16_t pct = latest.cpu_x10 / 10;
      cpu_hist[kHistLen - 1] = (pct > 100) ? 100 : static_cast<uint8_t>(pct);
    }

    const bool link_active = (g_rx_ok > 0) && ((millis() - g_last_rx_ms) < 2000);
    const bool high_cpu = link_active && (latest.cpu_x10 >= 850); 

    u8g2.clearBuffer();
    u8g2.setFont(u8g2_font_5x7_tr);

    // 1. Bara de sus: RSSI + pachete RX/LOSS
    char topBar[36];
    snprintf(topBar, sizeof(topBar), "%ddBm RX:%lu L:%lu",
             WiFi.RSSI(),
             static_cast<unsigned long>(g_rx_ok),
             static_cast<unsigned long>(g_rx_lost));
    u8g2.drawStr(2, 7, topBar);
    u8g2.drawHLine(0, 9, 128);

    // 2. Valori live CPU și RAM
    char metrics[36];
    if (link_active) {
      snprintf(metrics, sizeof(metrics), "CPU:%u.%u%%  RAM:%u.%u%%",
               latest.cpu_x10 / 10, latest.cpu_x10 % 10,
               latest.ram_x10 / 10, latest.ram_x10 % 10);
    } else {
      snprintf(metrics, sizeof(metrics), "WAIT UDP :%u (%s)",
               UDP_PORT, WiFi.localIP().toString().c_str());
    }
    u8g2.drawStr(2, 18, metrics);

    u8g2.drawFrame(4, 21, 120, 34);
    for (size_t i = 1; i < kHistLen; ++i) {
      const int y0 = 53 - (cpu_hist[i - 1] * 30) / 100;
      const int y1 = 53 - (cpu_hist[i] * 30) / 100;
      u8g2.drawLine(5 + static_cast<int>(i), y0, 6 + static_cast<int>(i), y1);
    }

    if (high_cpu) {
      u8g2.drawBox(0, 56, 128, 8);
      u8g2.setDrawColor(0);
      u8g2.drawStr(14, 63, "! HIGH CPU LOAD >= 85% !");
      u8g2.setDrawColor(1);
    } else {
      char bot[36];
      snprintf(bot, sizeof(bot), "IP:%s CRCerr:%lu",
               WiFi.localIP().toString().c_str(),
               static_cast<unsigned long>(g_rx_crc_err));
      u8g2.drawStr(2, 63, bot);
    }

    u8g2.sendBuffer();
    vTaskDelay(pdMS_TO_TICKS(50)); // ~20 FPS
  }
}

void setup() {
  Serial.begin(115200);
  u8g2.begin();
  u8g2.setContrast(120);

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  while (WiFi.status() != WL_CONNECTED) {
    delay(300);
  }
  Serial.print("ESP32 IP: ");
  Serial.println(WiFi.localIP());

  g_telemetry_q = xQueueCreate(16, sizeof(TelemetrySample));

  xTaskCreatePinnedToCore(netRxTask,   "NetRx",   4096, nullptr, 2, nullptr, 0); // Core 0
  xTaskCreatePinnedToCore(displayTask, "Display", 4096, nullptr, 1, nullptr, 1); // Core 1
}

void loop() {
  // Task-ul loop() implicit nu mai este necesar
  vTaskDelete(nullptr);
}
