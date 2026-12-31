// Тест панели Sharp LM64P83L (верхняя половина, 640x240). 42 BioTech, 30.12.2026
// Плата: ESP32 DevKit (ESP32-WROOM-32). В Arduino IDE: "ESP32 Dev Module".
//
// ВАЖНО: VEE (минус от БП) подавать ТОЛЬКО когда горит синий светодиод (GPIO2)
// и в мониторе порта (115200) написано "РАЗВЁРТКА ИДЁТ".
// Перед перезагрузкой, прошивкой или отключением USB сначала снять DISP и VEE.
//
// Выводы ESP32 -> HW-221 (3,3 -> 5 В) -> панель:
//   16 -> DU0 (8)   17 -> DU1 (9)   18 -> DU2 (10)  19 -> DU3 (11)
//   21 -> CP1 (2)   22 -> CP2 (3)   23 -> S (1)
// DISP (4): 10 кОм на землю; включается вручную перемычкой на +5 В.
// DL0-DL3 (12-15): на землю.
#include <Arduino.h>
#if !CONFIG_IDF_TARGET_ESP32
#error "Vybrana ne ta plata: Tools > Board > esp32 > ESP32 Dev Module (ne S2, S3, C3)"
#endif
#include "driver/gpio.h"
#include "esp_heap_caps.h"
#include "esp_rom_gpio.h"
#include "rom/lldesc.h"
#include "soc/dport_reg.h"
#include "soc/gpio_sig_map.h"
#include "soc/i2s_struct.h"
#include "lm64_frame.h"

static const int PINS[7] = {16, 17, 18, 19, 21, 22, 23};  // DU0..DU3, CP1, CP2, S
static const int LED = 2;
static const float TARGET_HZ = 80, MIN_HZ = 65, MAX_HZ = 100;

static lldesc_t *desc;
static int clkDiv = 12;

static bool allocFrame() {
  desc = (lldesc_t *)heap_caps_calloc(NBUF, sizeof(lldesc_t), MALLOC_CAP_DMA);
  if (!desc) return false;
  for (int b = 0; b < NBUF; b++) {
    uint8_t *p = (uint8_t *)heap_caps_malloc(BUFSZ, MALLOC_CAP_DMA);
    if (!p) return false;
    for (int l = 0; l < LINES_PER_BUF; l++) buildLine(p + l * LINE, b * LINES_PER_BUF + l);
    desc[b].size = BUFSZ;
    desc[b].length = BUFSZ;
    desc[b].buf = p;
    desc[b].owner = 1;
    desc[b].eof = (b == NBUF - 1);
    desc[b].qe.stqe_next = &desc[(b + 1) % NBUF];  // кольцо: DMA крутит кадр без участия процессора
  }
  return true;
}

static void startScan() {
  // Включаем I2S1 напрямую через регистры: одинаково работает в пакетах esp32 3.x и 4.x
  DPORT_SET_PERI_REG_MASK(DPORT_PERIP_CLK_EN_REG, DPORT_I2S1_CLK_EN);
  DPORT_SET_PERI_REG_MASK(DPORT_PERIP_RST_EN_REG, DPORT_I2S1_RST);
  DPORT_CLEAR_PERI_REG_MASK(DPORT_PERIP_RST_EN_REG, DPORT_I2S1_RST);
  for (int i = 0; i < 7; i++) {
    gpio_reset_pin((gpio_num_t)PINS[i]);
    gpio_set_direction((gpio_num_t)PINS[i], GPIO_MODE_OUTPUT);
    esp_rom_gpio_connect_out_signal(PINS[i], I2S1O_DATA_OUT0_IDX + i, false, false);
  }
  I2S1.conf.val = 0;
  I2S1.conf.tx_reset = 1;       I2S1.conf.tx_reset = 0;
  I2S1.conf.tx_fifo_reset = 1;  I2S1.conf.tx_fifo_reset = 0;
  I2S1.lc_conf.val = 0;
  I2S1.lc_conf.out_rst = 1;     I2S1.lc_conf.out_rst = 0;
  I2S1.lc_conf.ahbm_rst = 1;    I2S1.lc_conf.ahbm_rst = 0;

  I2S1.conf2.val = 0;
  I2S1.conf2.lcd_en = 1;
  I2S1.conf2.lcd_tx_wrx2_en = 1;          // 8-битный режим
  I2S1.sample_rate_conf.val = 0;
  I2S1.sample_rate_conf.tx_bits_mod = 8;
  I2S1.sample_rate_conf.tx_bck_div_num = 2;
  I2S1.clkm_conf.val = 0;                 // источник 160 МГц
  I2S1.clkm_conf.clkm_div_a = 1;
  I2S1.clkm_conf.clkm_div_b = 0;
  I2S1.clkm_conf.clkm_div_num = clkDiv;
  I2S1.fifo_conf.val = 0;
  I2S1.fifo_conf.tx_fifo_mod_force_en = 1;
  I2S1.fifo_conf.tx_fifo_mod = 1;
  I2S1.fifo_conf.tx_data_num = 32;
  I2S1.fifo_conf.dscr_en = 1;
  I2S1.conf1.val = 0;
  I2S1.conf1.tx_stop_en = 0;
  I2S1.conf1.tx_pcm_bypass = 1;
  I2S1.conf_chan.val = 0;
  I2S1.conf_chan.tx_chan_mod = 1;
  I2S1.timing.val = 0;

  I2S1.lc_conf.out_data_burst_en = 1;
  I2S1.lc_conf.outdscr_burst_en = 1;
  I2S1.out_link.addr = ((uint32_t)desc) & 0xFFFFF;
  I2S1.int_clr.val = 0xFFFFFFFF;
  I2S1.out_link.start = 1;
  delay(1);
  I2S1.conf.tx_start = 1;
}

// Частота кадров по флагу конца кадра DMA; 0 = развёртка стоит
static float measureHz(int frames) {
  uint32_t t0 = 0;
  for (int i = 0; i <= frames; i++) {
    I2S1.int_clr.val = I2S1.int_raw.val;
    uint32_t w = millis();
    while (!I2S1.int_raw.out_eof)
      if (millis() - w > 200) return 0;
    if (i == 0) t0 = micros();
  }
  return frames * 1e6f / (micros() - t0);
}

void setup() {
  pinMode(LED, OUTPUT);
  digitalWrite(LED, LOW);
  Serial.begin(115200);
  delay(300);
  Serial.println("\nТест LM64P83L. VEE пока НЕ подавать.");
  if (!allocFrame()) {
    Serial.println("ОШИБКА: не хватило памяти. VEE не подавать.");
    while (true) delay(1000);
  }
  startScan();
  // Подгоняем делитель под 80 Гц по фактическому измерению
  for (int i = 0; i < 3; i++) {
    float hz = measureHz(10);
    if (hz <= 0) break;
    int d = constrain((int)lroundf(clkDiv * hz / TARGET_HZ), 2, 255);
    if (d == clkDiv) break;
    clkDiv = d;
    I2S1.clkm_conf.clkm_div_num = clkDiv;
    delay(50);
  }
}

void loop() {
  float hz = measureHz(40);
  bool ok = hz >= MIN_HZ && hz <= MAX_HZ;
  digitalWrite(LED, ok);
  if (ok) Serial.printf("РАЗВЁРТКА ИДЁТ: %.1f Гц (делитель %d). Можно подавать VEE.\n", hz, clkDiv);
  else    Serial.printf("СТОП: частота %.1f Гц вне нормы. Снять DISP и VEE!\n", hz);
  delay(1500);
}
