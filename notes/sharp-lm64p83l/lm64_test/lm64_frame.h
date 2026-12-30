// Генерация кадра развёртки для верхней половины Sharp LM64P83L (640x240).
// Без зависимостей от ESP32: эту же функцию проверяет тест на ПК.
#pragma once
#include <stdint.h>

// Биты байта, который I2S выдаёт на 8 выводов за один отсчёт
enum { B_D0 = 0x01, B_D1 = 0x02, B_D2 = 0x04, B_D3 = 0x08, B_CP1 = 0x10, B_CP2 = 0x20, B_S = 0x40 };

static const int W = 640, H = 240;
static const int TAIL = 8;                       // хвост строки: защёлка CP1
static const int LINE = W / 4 * 2 + TAIL;        // отсчётов (байт) на строку = 328
static const int LINES_PER_BUF = 12;             // 12*328 = 3936 байт, не больше 4092 на дескриптор DMA
static const int NBUF = H / LINES_PER_BUF;       // 20
static const int BUFSZ = LINES_PER_BUF * LINE;

// Порядок: левая точка четвёрки на DU3. Если мелкие полосы на экране «перепутаны», поставить 0.
#ifndef DU3_LEFT
#define DU3_LEFT 1
#endif

// Тестовая картинка: 1 = точка включена
static inline bool testPixel(int x, int y) {
  if (x < 2 || x >= W - 2 || y < 2 || y >= H - 2) return true;     // рамка
  if (x < 320) return ((x / 40) + (y / 40)) & 1;                   // слева шахматное поле
  if (y < 60)  return x & 1;                                       // справа полосы: 1 точка
  if (y < 120) return (x >> 1) & 1;                                //                2 точки
  if (y < 180) return (x >> 2) & 1;                                //                4 точки
  return (x - 320) < (y - 180) * 5;                                // треугольник: видно зеркальность
}

// I2S в 8-битном параллельном режиме меняет местами половины 32-битного слова
static inline int hw(int i) { return i ^ 2; }

static void buildLine(uint8_t *out, int y) {
  int n = 0;
  for (int x = 0; x < W; x += 4) {
    uint8_t d = 0;
    for (int k = 0; k < 4; k++)
      if (testPixel(x + k, y)) d |= 1 << (DU3_LEFT ? 3 - k : k);
    out[hw(n++)] = d | B_CP2;      // CP2 высокий, данные уже стоят
    out[hw(n++)] = d;              // спад CP2: панель читает; данные ещё держатся
  }
  uint8_t s = (y == 0) ? B_S : 0;  // S держим вокруг спада CP1 первой строки
  const uint8_t tail[TAIL] = {0, s, (uint8_t)(s | B_CP1), (uint8_t)(s | B_CP1), s, s, 0, 0};
  for (int i = 0; i < TAIL; i++) out[hw(n++)] = tail[i];
}
