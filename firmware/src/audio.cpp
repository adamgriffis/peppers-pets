// Sound: the ES8311 codec (set up over the touch panel's I2C bus) and the FM8002E speaker amp,
// fed over I2S. One voice: the crunch clip from the emulator, pitched per prey like the web version.
#include <Arduino.h>
#include <driver/i2s.h>
#define LGFX_USE_V1
#include <LovyanGFX.hpp>
#include "config.h"
#include "audio.h"
#include "crunch_pcm.h"

#define I2S_PORT I2S_NUM_0
#define ES8311_ADDR 0x18
#define BLOCK 256

bool soundOn = true;
float volume = 1;  // master level, set with + and - over serial (saved)
static bool ready = false;
static void renderHowl();
static void renderTones();
static TaskHandle_t task = nullptr;
// The voice. Written by the main loop, read by the audio task; a new crunch replaces the old one.
static const int16_t* volatile vClip = CRUNCH_PCM;
static volatile int vLen = CRUNCH_LEN;
static volatile float vRate = 1, vGain = 0;
static volatile uint32_t vStartMs = 0;
static volatile bool vNew = false;

static bool es(uint8_t reg, uint8_t val) {
  return (bool)lgfx::i2c::writeRegister8(TOUCH_I2C_PORT, ES8311_ADDR, reg, val, 0, 100000);
}

static bool codecInit() {
  // Slave mode, MCLK from the MCLK pin at 256 x fs, 16-bit I2S, DAC to the output driver.
  bool ok = es(0x00, 0x1F);
  delay(20);
  ok &= es(0x00, 0x00);
  ok &= es(0x01, 0x30); ok &= es(0x02, 0x00); ok &= es(0x03, 0x10); ok &= es(0x16, 0x24);
  ok &= es(0x04, 0x10); ok &= es(0x05, 0x00); ok &= es(0x0B, 0x00); ok &= es(0x0C, 0x00);
  ok &= es(0x10, 0x1F); ok &= es(0x11, 0x7F);
  ok &= es(0x00, 0x80);  // power on, slave
  ok &= es(0x01, 0x3F);  // all clocks on, MCLK from the pin
  ok &= es(0x06, 0x03); ok &= es(0x07, 0x00); ok &= es(0x08, 0xFF);
  ok &= es(0x09, 0x0C);  // serial data in: I2S, 16-bit
  ok &= es(0x0A, 0x0C);  // serial data out: I2S, 16-bit
  ok &= es(0x0D, 0x01);  // analog power up
  ok &= es(0x0E, 0x02);
  ok &= es(0x12, 0x00);  // DAC power up
  ok &= es(0x13, 0x10);  // output driver on
  ok &= es(0x1C, 0x6A);
  ok &= es(0x37, 0x08);  // bypass the DAC equalizer
  ok &= es(0x32, AUDIO_CODEC_VOLUME);  // DAC volume, 0xBF = 0 dB
  ok &= es(0x31, 0x00);  // unmute
  return ok;
}

static void audioTask(void*) {
  static int16_t out[BLOCK * 2];
  float pos = 0, rate = 1, gain = 0; bool playing = false; uint32_t startMs = 0;
  const int16_t* clip = CRUNCH_PCM; int len = CRUNCH_LEN;
  for (;;) {
    if (!playing && !vNew) { ulTaskNotifyTake(pdTRUE, portMAX_DELAY); continue; }
    if (vNew) { vNew = false; clip = vClip; len = vLen; rate = vRate; gain = vGain; startMs = vStartMs; pos = 0; playing = true; }
    if ((int32_t)(millis() - startMs) < 0) { vTaskDelay(1); continue; }
    for (int i = 0; i < BLOCK; i++) {
      float v = 0;
      if (playing) {
        int k = (int)pos; float f = pos - k;
        if (k + 1 < len) v = (clip[k] * (1 - f) + clip[k + 1] * f) * gain * volume;
        else playing = false;
        pos += rate;
      }
      int16_t s = (int16_t)constrain(v, -32767.f, 32767.f);
      out[2 * i] = s; out[2 * i + 1] = s;
    }
    size_t w;
    i2s_write(I2S_PORT, out, sizeof out, &w, portMAX_DELAY);
    if (!playing) {  // flush a block of silence so the clip's tail is not left looping in DMA
      memset(out, 0, sizeof out);
      i2s_write(I2S_PORT, out, sizeof out, &w, portMAX_DELAY);
    }
  }
}

void audioInit() {
  pinMode(PIN_AUDIO_EN, OUTPUT);
  digitalWrite(PIN_AUDIO_EN, HIGH);  // amp off while the codec starts (active low)

  i2s_config_t cfg = {};
  cfg.mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_TX);
  cfg.sample_rate = CRUNCH_RATE;
  cfg.bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT;
  cfg.channel_format = I2S_CHANNEL_FMT_RIGHT_LEFT;
  cfg.communication_format = I2S_COMM_FORMAT_STAND_I2S;
  cfg.intr_alloc_flags = 0;
  cfg.dma_buf_count = 4;
  cfg.dma_buf_len = BLOCK;
  cfg.use_apll = false;
  cfg.tx_desc_auto_clear = true;
  cfg.fixed_mclk = CRUNCH_RATE * 256;
  cfg.mclk_multiple = I2S_MCLK_MULTIPLE_256;
  if (i2s_driver_install(I2S_PORT, &cfg, 0, nullptr) != ESP_OK) { Serial.println("Audio: I2S install failed"); return; }
  i2s_pin_config_t pins = {};
  pins.mck_io_num = PIN_I2S_MCLK;
  pins.bck_io_num = PIN_I2S_BCLK;
  pins.ws_io_num = PIN_I2S_LRCK;
  pins.data_out_num = PIN_I2S_DOUT;
  pins.data_in_num = I2S_PIN_NO_CHANGE;
  i2s_set_pin(I2S_PORT, &pins);
  i2s_zero_dma_buffer(I2S_PORT);
  delay(10);  // MCLK running before the codec is set up

  bool ok = codecInit();
  Serial.printf("Audio: ES8311 %s\n", ok ? "ready" : "did not answer on I2C");
  digitalWrite(PIN_AUDIO_EN, LOW);  // amp on
  renderHowl();
  renderTones();
  xTaskCreatePinnedToCore(audioTask, "audio", 4096, nullptr, 3, &task, 0);
  ready = true;
}

void crunch(float size, float delaySec) {
  if (!ready || !soundOn) return;
  // As in the emulator: bigger prey plays lower and a little louder, with some random variation.
  vRate = (1.25f - size * .4f) * (.94f + random(0, 1000) / 1000.f * .12f);
  vGain = AUDIO_CRUNCH_GAIN * (.6f + .4f * min(1.f, size)) * (.85f + random(0, 1000) / 1000.f * .3f);
  vClip = CRUNCH_PCM; vLen = CRUNCH_LEN;
  vStartMs = millis() + (uint32_t)(delaySec * 1000);
  vNew = true;
  xTaskNotifyGive(task);
}


// ---------- howl: the emulator's playHowl() synth, rendered once into PSRAM ----------
// Triangle + detuned sawtooth (560 -> 880 -> 640 Hz) with growing vibrato and a little noise,
// through a 1100 Hz band-pass and a 2600 Hz low-pass, under a rise / hold / fade envelope.
static int16_t* howlPcm = nullptr;
static int howlLen = 0;
struct Biquad {
  float b0, b1, b2, a1, a2, x1 = 0, x2 = 0, y1 = 0, y2 = 0;
  float run(float x) { float y = b0 * x + b1 * x1 + b2 * x2 - a1 * y1 - a2 * y2; x2 = x1; x1 = x; y2 = y1; y1 = y; return y; }
};
static Biquad makeBiquad(bool band, float f0, float q, float fs) {  // RBJ cookbook
  float w = 2 * PI * f0 / fs, al = sinf(w) / (2 * q), cw = cosf(w), a0 = 1 + al; Biquad b;
  if (band) { b.b0 = al / a0; b.b1 = 0; b.b2 = -al / a0; }
  else { b.b0 = (1 - cw) / 2 / a0; b.b1 = (1 - cw) / a0; b.b2 = b.b0; }
  b.a1 = -2 * cw / a0; b.a2 = (1 - al) / a0; return b;
}
static void renderHowl() {
  const float fs = CRUNCH_RATE, d = 1.9f;
  howlLen = (int)(fs * (d + .05f));
  howlPcm = (int16_t*)heap_caps_malloc(howlLen * 2, MALLOC_CAP_SPIRAM);
  if (!howlPcm) return;
  Biquad bp = makeBiquad(true, 1100, 1.4f, fs), lp = makeBiquad(false, 2600, .707f, fs);
  float ph1 = 0, ph2 = 0, det = powf(2, 7 / 1200.f);
  for (int i = 0; i < howlLen; i++) {
    float t = i / fs, f;
    if (t < .38f) f = 560 * powf(880 / 560.f, t / .38f);
    else if (t < 1.05f) f = 880;
    else f = 880 * powf(640 / 880.f, min(1.f, (t - 1.05f) / (d - 1.05f)));
    f += sinf(2 * PI * 5.2f * t) * 14 * min(1.f, t / .7f);  // vibrato, in Hz
    ph1 += f / fs; ph1 -= floorf(ph1); ph2 += f * det / fs; ph2 -= floorf(ph2);
    float tri = 4 * fabsf(ph1 - .5f) - 1, saw = 2 * ph2 - 1;
    float x = tri + .25f * saw + (random(-1000, 1000) / 1000.f) * .05f;
    float y = lp.run(bp.run(x)), env;
    if (t < .18f) env = .16f * t / .18f;
    else if (t < d - .6f) env = .16f;
    else env = .16f * powf(.001f / .16f, min(1.f, (t - (d - .6f)) / .6f));
    howlPcm[i] = (int16_t)constrain(y * env * 32767 * AUDIO_HOWL_GAIN, -32767.f, 32767.f);
  }
}

// ---------- alarm beeps and the love-note chime, rendered once into PSRAM ----------
static int16_t *alarmPcm = nullptr, *chimePcm = nullptr;
static int alarmLen = 0, chimeLen = 0;
// a soft sine tone with a quick attack and an exponential fade, added into buf
static void tone(int16_t* buf, int len, float at, float dur, float hz, float amp) {
  const float fs = CRUNCH_RATE; int a = (int)(at * fs), n = (int)(dur * fs);
  for (int i = 0; i < n && a + i < len; i++) {
    float t = i / fs, env = min(1.f, t / .006f) * expf(-t * 5 / dur);
    float v = sinf(2 * PI * hz * t) + .3f * sinf(4 * PI * hz * t);  // a little second harmonic: brighter, carries better
    buf[a + i] = (int16_t)constrain(buf[a + i] + v * env * amp * 32767, -32767.f, 32767.f);
  }
}
static void renderTones() {
  const float fs = CRUNCH_RATE;
  alarmLen = (int)(fs * 1.6f);  // four quick beeps, then a gap: the alarm repeats this
  alarmPcm = (int16_t*)heap_caps_calloc(alarmLen, 2, MALLOC_CAP_SPIRAM);
  if (alarmPcm) for (int i = 0; i < 4; i++) tone(alarmPcm, alarmLen, i * .2f, .12f, 1760, AUDIO_ALARM_GAIN);
  chimeLen = (int)(fs * 1.2f);  // three rising bell notes (C, E, G)
  chimePcm = (int16_t*)heap_caps_calloc(chimeLen, 2, MALLOC_CAP_SPIRAM);
  if (chimePcm) { tone(chimePcm, chimeLen, 0, .6f, 1047, .22f); tone(chimePcm, chimeLen, .16f, .6f, 1319, .22f); tone(chimePcm, chimeLen, .32f, .8f, 1568, .22f); }
}
static void playClip(const int16_t* pcm, int len) {
  if (!ready || !soundOn || !pcm) return;
  vClip = pcm; vLen = len; vRate = 1; vGain = 1; vStartMs = millis(); vNew = true;
  xTaskNotifyGive(task);
}
void playAlarm() { playClip(alarmPcm, alarmLen); }
void playChime() { playClip(chimePcm, chimeLen); }

void playHowl() {
  if (!ready || !soundOn || !howlPcm) return;
  vClip = howlPcm; vLen = howlLen; vRate = 1; vGain = 1;
  vStartMs = millis() + 450;  // the emulator starts the howl 0.45 s after the pose
  vNew = true;
  xTaskNotifyGive(task);
}