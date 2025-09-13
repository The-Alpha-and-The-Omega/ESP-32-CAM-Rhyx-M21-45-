#include "esp_camera.h"
#include <WiFi.h>

// ===========================
// Enter your AP credentials
// ===========================
const char *ssid = "*********";       // Your WiFi SSID (ESP32 AP Network)
const char *password = "********";  // Your WiFi Password for ESP32 AP

// Make sure the camera model is defined
#define CAMERA_MODEL_AI_THINKER // Define the camera model

#include "camera_pins.h"  // Ensure this includes the correct pin definitions

void startCameraServer();
void setupLedFlash(int pin);

void setup() {
  Serial.begin(115200);
  Serial.setDebugOutput(true);
  Serial.println();

  camera_config_t config;
  config.ledc_channel = LEDC_CHANNEL_0;
  config.ledc_timer = LEDC_TIMER_0;
  config.pin_d0 = Y2_GPIO_NUM;
  config.pin_d1 = Y3_GPIO_NUM;
  config.pin_d2 = Y4_GPIO_NUM;
  config.pin_d3 = Y5_GPIO_NUM;
  config.pin_d4 = Y6_GPIO_NUM;
  config.pin_d5 = Y7_GPIO_NUM;
  config.pin_d6 = Y8_GPIO_NUM;
  config.pin_d7 = Y9_GPIO_NUM;
  config.pin_xclk = XCLK_GPIO_NUM;
  config.pin_pclk = PCLK_GPIO_NUM;
  config.pin_vsync = VSYNC_GPIO_NUM;
  config.pin_href = HREF_GPIO_NUM;
  config.pin_sccb_sda = SIOD_GPIO_NUM;
  config.pin_sccb_scl = SIOC_GPIO_NUM;
  config.pin_pwdn = PWDN_GPIO_NUM;
  config.pin_reset = RESET_GPIO_NUM;
  config.xclk_freq_hz = 20000000;  // Increase camera clock speed (10MHz → 20MHz)
  config.frame_size = FRAMESIZE_QVGA;  // 320x240 (Maximum FPS)
  config.pixel_format = PIXFORMAT_RGB565;  // RGB format for streaming
  config.grab_mode = CAMERA_GRAB_LATEST;  // Always get the latest frame
  config.fb_location = CAMERA_FB_IN_PSRAM;
  config.jpeg_quality = 30;  // Higher compression = Higher FPS (Best: 20-30)
  config.fb_count = 1;  // Reduce buffering for real-time speed

  // Check if PSRAM is available
  if (config.pixel_format == PIXFORMAT_RGB565) {
    if (psramFound()) {
      config.jpeg_quality = 20;  // Higher quality if PSRAM is available
      config.fb_count = 2;  // Enable double buffering if PSRAM is found
      config.grab_mode = CAMERA_GRAB_LATEST;
    } else {
      // Reduce frame size when PSRAM is not available
      config.frame_size = FRAMESIZE_QVGA;
      config.fb_location = CAMERA_FB_IN_DRAM;
    }
  }

  // Initialize camera
  esp_err_t err = esp_camera_init(&config);
  if (err != ESP_OK) {
    Serial.printf("Camera init failed with error 0x%x", err);
    return;
  }

  sensor_t *s = esp_camera_sensor_get();
  
  // Optimize Camera Settings for Higher FPS & Quality
  s->set_framesize(s, FRAMESIZE_QVGA);  // 320x240 (Max FPS)
  s->set_quality(s, 30);  // Higher compression for better FPS
  s->set_hmirror(s, 0);  // No horizontal mirroring (faster processing)
  s->set_vflip(s, 0);    // No vertical flipping (faster processing)
  s->set_denoise(s, 0);  // Disable noise reduction for real-time speed
  s->set_brightness(s, 1);  // Increase brightness slightly (-2 to 2)
  s->set_contrast(s, 2);    // Improve contrast (-2 to 2)
  s->set_saturation(s, 2);  // Increase saturation (-2 to 2)
  s->set_sharpness(s, 2);   // Sharpen image (-2 to 2)
  s->set_gainceiling(s, (gainceiling_t)6);  // Increase light sensitivity

  WiFi.setSleep(false);  // Prevent WiFi from slowing down
  WiFi.softAPConfig(IPAddress(192,168,4,1), IPAddress(192,168,4,1), IPAddress(255,255,255,0)); // Stable AP settings

  // Start ESP32-CAM as Access Point (AP mode)
  Serial.print("Starting WiFi Access Point: ");
  WiFi.softAP(ssid, password);  // Start WiFi AP

  Serial.println("WiFi Access Point Started");
  Serial.print("IP Address: ");
  Serial.println(WiFi.softAPIP());  // Print AP IP Address (Usually 192.168.4.1)

  // Start Camera Server
  startCameraServer();

  Serial.print("Camera Ready! Use 'http://");
  Serial.print(WiFi.softAPIP());
  Serial.println("' to connect");
}

void loop() {
  delay(10000);  // Main loop does nothing; everything runs in the web server
}

