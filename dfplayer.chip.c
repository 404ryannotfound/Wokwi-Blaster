#include "wokwi-api.h"
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

typedef struct {
  uart_dev_t uart;
  pin_t busy_pin;
  timer_t play_timer;
  uint8_t buf[10];
  uint8_t idx;
} chip_state_t;

static void send_ack(uart_dev_t uart, uint8_t cmd, uint16_t param) {
  uint8_t resp[10] = {0x7E, 0xFF, 0x06, cmd, 0x00, (param >> 8) & 0xFF, param & 0xFF, 0, 0, 0xEF};
  uint16_t sum = 0;
  for (int i = 1; i < 7; i++) sum += resp[i];
  uint16_t chk = 0 - sum;
  resp[7] = (chk >> 8) & 0xFF;
  resp[8] = chk & 0xFF;
  uart_write(uart, resp, 10);
}

static void on_play_done(void *user_data) {
  chip_state_t *chip = (chip_state_t*)user_data;
  pin_write(chip->busy_pin, HIGH); // HIGH = idle on DFPlayer
}

static void on_uart_rx(void *user_data, uint8_t byte) {
  chip_state_t *chip = (chip_state_t*)user_data;
  if (chip->idx == 0 && byte != 0x7E) return;
  chip->buf[chip->idx++] = byte;

  if (chip->idx == 10) {
    chip->idx = 0;
    uint8_t cmd = chip->buf[3];
    printf("[DFPlayer] Received command: 0x%02X\n", cmd);
    uint8_t ack = chip->buf[4];
    uint16_t param = (chip->buf[5] << 8) | chip->buf[6];

    if (cmd == 0x3F) { // Init query
      send_ack(chip->uart, 0x3F, 0x0002); // Report SD card online
    } else if (cmd == 0x03 || cmd == 0x12) { // Play track
      printf("[DFPlayer] PLAYING BLASTER SOUND -> Track %04d.mp3\n", param);
      pin_write(chip->busy_pin, LOW); // LOW = playing
      timer_start(chip->play_timer, 500000, false); // Simulate 0.5s sound
      if (ack) send_ack(chip->uart, 0x41, 0);
    } else if (cmd == 0x06) { // Volume
      printf("[DFPlayer] Volume set to %d\n", param);
      if (ack) send_ack(chip->uart, 0x41, 0);
    } else if (ack) {
      send_ack(chip->uart, 0x41, 0);
    }
  }
}

void chip_init(void) {
  setvbuf(stdout, NULL, _IOLBF, 1024);
  chip_state_t *chip = malloc(sizeof(chip_state_t));
  printf("[DFPlayer] Custom chip loaded!\n");
  chip->idx = 0;
  chip->busy_pin = pin_init("BUSY", OUTPUT_HIGH);

  const timer_config_t t_cfg = { .callback = on_play_done, .user_data = chip };
  chip->play_timer = timer_init(&t_cfg);

  const uart_config_t u_cfg = {
  .tx = pin_init("TX", INPUT_PULLUP),
  .rx = pin_init("RX", INPUT),
    .baud_rate = 9600,
    .rx_data = on_uart_rx,
    .user_data = chip,
  };
  chip->uart = uart_init(&u_cfg);
}
