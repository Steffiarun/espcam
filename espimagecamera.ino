#include "esp_camera.h"
#include "FS.h"
#include "SD_MMC.h"

// ===== BUTTON =====
const int buttonPin = 3;

// ===== CAMERA PINS (AI THINKER) =====
#define PWDN_GPIO_NUM  32
#define RESET_GPIO_NUM -1
#define XCLK_GPIO_NUM  0
#define SIOD_GPIO_NUM  26
#define SIOC_GPIO_NUM  27
#define Y9_GPIO_NUM    35
#define Y8_GPIO_NUM    34
#define Y7_GPIO_NUM    39
#define Y6_GPIO_NUM    36
#define Y5_GPIO_NUM    21
#define Y4_GPIO_NUM    19
#define Y3_GPIO_NUM    18
#define Y2_GPIO_NUM    5
#define VSYNC_GPIO_NUM 25
#define HREF_GPIO_NUM  23
#define PCLK_GPIO_NUM  22

// ===== SETUP =====
void setup() {
  Serial.begin(115200);
  pinMode(buttonPin, INPUT_PULLUP);

  camera_config_t config;
  config.ledc_channel = LEDC_CHANNEL_0;
  config.ledc_timer   = LEDC_TIMER_0;
  config.pin_d0       = Y2_GPIO_NUM;
  config.pin_d1       = Y3_GPIO_NUM;
  config.pin_d2       = Y4_GPIO_NUM;
  config.pin_d3       = Y5_GPIO_NUM;
  config.pin_d4       = Y6_GPIO_NUM;
  config.pin_d5       = Y7_GPIO_NUM;
  config.pin_d6       = Y8_GPIO_NUM;
  config.pin_d7       = Y9_GPIO_NUM;
  config.pin_xclk     = XCLK_GPIO_NUM;
  config.pin_pclk     = PCLK_GPIO_NUM;
  config.pin_vsync    = VSYNC_GPIO_NUM;
  config.pin_href     = HREF_GPIO_NUM;
  config.pin_sccb_sda = SIOD_GPIO_NUM;
  config.pin_sccb_scl = SIOC_GPIO_NUM;
  config.pin_pwdn     = PWDN_GPIO_NUM;
  config.pin_reset   = RESET_GPIO_NUM;
  config.xclk_freq_hz = 20000000;
  config.pixel_format = PIXFORMAT_JPEG;

  // CLEAR PHOTO SETTINGS
  config.frame_size   = FRAMESIZE_VGA;   // 640x480
  config.jpeg_quality = 8;               // sharp image
  config.fb_count     = 1;

  // Init camera
  if (esp_camera_init(&config) != ESP_OK) {
    Serial.println("Camera init failed");
    return;
  }

  //  SENSOR TUNING (IMPORTANT)
  sensor_t * s = esp_camera_sensor_get();
  s->set_brightness(s, 0);
  s->set_contrast(s, 1);
  s->set_saturation(s, 0);
  s->set_sharpness(s, 2);
  s->set_denoise(s, 1);

  // Init SD card
  if (!SD_MMC.begin()) {
    Serial.println("SD Card Mount Failed");
    return;
  }

  Serial.println("Camera ready. Press button to take photo.");
}

// ===== LOOP =====
bool lastButtonState = HIGH;
unsigned long lastPressTime = 0;

void loop() {
  bool buttonState = digitalRead(buttonPin);

  if (lastButtonState == HIGH && buttonState == LOW) {
    if (millis() - lastPressTime > 300) {
      take_photo();
      lastPressTime = millis();
    }
  }
  lastButtonState = buttonState;
}

// ===== TAKE PHOTO =====
void take_photo() {
  camera_fb_t * fb = esp_camera_fb_get();
  if (!fb) {
    Serial.println("Camera capture failed");
    return;
  }

  String path = getNextPhotoName();
  File file = SD_MMC.open(path.c_str(), FILE_WRITE);
  if (!file) {
    Serial.println("SD error → rebooting");
  delay(1000);
  ESP.restart();
    Serial.println("Failed to open file");
  } else {
    file.write(fb->buf, fb->len);
    file.close();
    Serial.println("Saved: " + path);
  }
  

  esp_camera_fb_return(fb);
}

// ===== FILE NAME =====
String getNextPhotoName() {
  int index = 0;
  while (true) {
    String path = "/photo_" + String(index) + ".jpg";
    if (!SD_MMC.exists(path)) return path;
    index++;
  }
}
