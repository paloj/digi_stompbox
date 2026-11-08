#include <Arduino.h>
#include "sample.h"
#include "rom_bootloader.h"

#ifndef AUDIO_START_LIVE
#define AUDIO_START_LIVE 0
#endif

namespace {
constexpr uint32_t triggerPin = PA1;
// Observed idle is LOW; test the tap's rising edge rather than its return edge.
constexpr bool activeLow = false; // Set true for an idle-HIGH module.
constexpr PinStatus triggerEdge = activeLow ? FALLING : RISING;
constexpr uint32_t threshold = 80; // ADC counts, about 64 mV at 3.3 V.
constexpr uint32_t cyclesPerUs = 168;
I2S_HandleTypeDef audio = {};
DMA_HandleTypeDef tx = {};
DMA_HandleTypeDef adcDma = {};
ADC_HandleTypeDef adc = {};
alignas(4) volatile uint16_t adcBuffer[256] = {};
bool adcDmaActive = false;
volatile uint32_t adcDmaBlocks = 0, adcDmaErrors = 0;
volatile bool adcFault = false;
uint32_t latestAdcValue = 2048, previousAdcIndex = 256;
uint16_t txBuffer[128] = {}; // Two halves, each 32 stereo frames.
volatile bool ready = false, waiting = false, pending = false, detected = false;
volatile uint32_t triggerCycles = 0, onsetCycles = 0;
volatile uint32_t position = audioFrames, dmaErrors = 0, ignored = 0, callbacks = 0;
volatile uint32_t watchdogIrqs = 0;
volatile uint32_t observedLow = 4095, observedHigh = 0, observedSamples = 0;
uint32_t adcOverruns = 0;
uint32_t baseline = 2048, completedAt = 0, successes = 0, timeouts = 0, softwareTests = 0;
bool softwareTrigger = false;
volatile bool liveMode = false, modeChanging = true, audioMuted = false;
volatile uint32_t nextSample = 0, pendingSample = 0, measuredSample = 0;
uint32_t playingSample = 0;
// SPSC queue: EXTI (or main with IRQs masked) produces, I2S ISR consumes.
constexpr uint32_t liveQueueSize = 8;
uint32_t liveQueue[liveQueueSize] = {};
volatile uint32_t liveWrite = 0, liveRead = 0, liveAccepted = 0, livePlayed = 0, liveOverflow = 0;
struct SampleStats { uint32_t count = 0, timeouts = 0; float sum = 0, low = 1e9f, high = 0; };
SampleStats sampleStats[2];
bool healthReset = true;

bool maintenanceCommand(int command) {
    if (command == '?') {
        Serial.println("DIGI_STOMPBOX_F405 BOOT_API=1");
        return true;
    }
    if (command == 'b') {
        modeChanging = true;
        ready = false;
        audioMuted = true;
        if (adc.Instance) __HAL_ADC_DISABLE_IT(&adc, ADC_IT_AWD | ADC_IT_OVR);
        delay(5); // Queue silence before resetting the hardware.
        requestRomBootloader();
    }
    return false;
}

void fatal(const char *message) {
    while (true) {
        if (Serial) Serial.println(message);
        while (Serial.available()) maintenanceCommand(Serial.read());
        delay(1000);
    }
}
void check(HAL_StatusTypeDef status, const char *message) {
    if (status != HAL_OK) fatal(message);
}
void adcFailure(HAL_StatusTypeDef status, unsigned sample) {
    Serial.print("ADC failure sample/status/state/error: "); Serial.print(sample);
    Serial.print('/'); Serial.print(static_cast<unsigned>(status));
    Serial.print('/'); Serial.print(HAL_ADC_GetState(&adc), HEX);
    Serial.print('/'); Serial.println(HAL_ADC_GetError(&adc), HEX);
    Serial.print("ADC SR/CR1/CR2/CCR RCC_APB2ENR: ");
    Serial.print(ADC1->SR, HEX); Serial.print('/');
    Serial.print(ADC1->CR1, HEX); Serial.print('/');
    Serial.print(ADC1->CR2, HEX); Serial.print('/');
    Serial.print(ADC->CCR, HEX); Serial.print(' ');
    Serial.println(RCC->APB2ENR, HEX);
    fatal("FATAL ADC conversion: send the diagnostic register line");
}
void trigger() {
    if (modeChanging) { ++ignored; return; }
    if (liveMode) {
        const uint32_t write = liveWrite;
        if (write - liveRead >= liveQueueSize) { ++liveOverflow; return; }
        liveQueue[write % liveQueueSize] = nextSample;
        nextSample ^= 1;
        __DMB();
        liveWrite = write + 1;
        ++liveAccepted;
        return;
    }
    if (!ready || waiting) { ++ignored; return; }
    ready = false;
    measuredSample = pendingSample = nextSample;
    nextSample ^= 1;
    triggerCycles = DWT->CYCCNT;
    observedLow = 4095; observedHigh = 0; observedSamples = 0;
    detected = false;
    waiting = true;
    __HAL_ADC_CLEAR_FLAG(&adc, ADC_FLAG_AWD);
    __HAL_ADC_ENABLE_IT(&adc, ADC_IT_AWD);
    pending = true;
}
void fill(unsigned offset) {
    ++callbacks;
    if (audioMuted) {
        for (unsigned i = 0; i < 64; ++i) txBuffer[offset + i] = 0;
        return;
    }
    if (liveMode && liveRead != liveWrite) {
        const uint32_t read = liveRead;
        __DMB();
        playingSample = liveQueue[read % liveQueueSize];
        __DMB();
        liveRead = read + 1;
        position = 0;
        ++livePlayed;
    } else if (pending) {
        playingSample = pendingSample;
        position = 0; pending = false;
    }
    for (unsigned frame = 0; frame < 32; ++frame) {
        const uint16_t value = position < audioFrames ? static_cast<uint16_t>(audioClips[playingSample].pcm[position++]) : 0;
        txBuffer[offset + frame * 2] = value;
        txBuffer[offset + frame * 2 + 1] = value;
    }
}
void initAudio() {
    RCC_PeriphCLKInitTypeDef clock = {};
    clock.PeriphClockSelection = RCC_PERIPHCLK_I2S;
    clock.PLLI2S.PLLI2SN = 384;
    clock.PLLI2S.PLLI2SR = 5; // 76.8 MHz / 25 / 64 = exactly 48 kHz nominal.
    check(HAL_RCCEx_PeriphCLKConfig(&clock), "FATAL I2S clock");
    __HAL_RCC_GPIOB_CLK_ENABLE();
    __HAL_RCC_SPI2_CLK_ENABLE();
    __HAL_RCC_DMA1_CLK_ENABLE();
    GPIO_InitTypeDef pins = {};
    pins.Pin = GPIO_PIN_12 | GPIO_PIN_13 | GPIO_PIN_15;
    pins.Mode = GPIO_MODE_AF_PP;
    pins.Pull = GPIO_NOPULL;
    pins.Speed = GPIO_SPEED_FREQ_HIGH;
    pins.Alternate = GPIO_AF5_SPI2;
    HAL_GPIO_Init(GPIOB, &pins);
    tx.Instance = DMA1_Stream4;
    tx.Init.Channel = DMA_CHANNEL_0;
    tx.Init.Direction = DMA_MEMORY_TO_PERIPH;
    tx.Init.PeriphInc = DMA_PINC_DISABLE;
    tx.Init.MemInc = DMA_MINC_ENABLE;
    tx.Init.PeriphDataAlignment = DMA_PDATAALIGN_HALFWORD;
    tx.Init.MemDataAlignment = DMA_MDATAALIGN_HALFWORD;
    tx.Init.Mode = DMA_CIRCULAR;
    tx.Init.Priority = DMA_PRIORITY_HIGH;
    tx.Init.FIFOMode = DMA_FIFOMODE_DISABLE;
    check(HAL_DMA_Init(&tx), "FATAL DMA init");
    audio.Instance = SPI2;
    audio.Init.Mode = I2S_MODE_MASTER_TX;
    audio.Init.Standard = I2S_STANDARD_PHILIPS;
    audio.Init.DataFormat = I2S_DATAFORMAT_16B_EXTENDED; // 16-bit data in 32-bit slots.
    audio.Init.MCLKOutput = I2S_MCLKOUTPUT_DISABLE;
    audio.Init.AudioFreq = I2S_AUDIOFREQ_48K;
    audio.Init.CPOL = I2S_CPOL_LOW;
    audio.Init.ClockSource = I2S_CLOCK_PLL;
    audio.Init.FullDuplexMode = I2S_FULLDUPLEXMODE_DISABLE;
    __HAL_LINKDMA(&audio, hdmatx, tx);
    check(HAL_I2S_Init(&audio), "FATAL I2S init");
    if ((SPI2->I2SPR & (SPI_I2SPR_I2SDIV | SPI_I2SPR_ODD)) != 0x10C)
        fatal("FATAL unexpected I2S divider (expected 48 kHz, 64 BCK/frame)");
    HAL_NVIC_SetPriority(DMA1_Stream4_IRQn, 2, 0);
    HAL_NVIC_EnableIRQ(DMA1_Stream4_IRQn);
    check(HAL_I2S_Transmit_DMA(&audio, txBuffer, 128), "FATAL I2S DMA start");
}
void initAdc() {
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_ADC1_CLK_ENABLE();
    GPIO_InitTypeDef pin = {};
    pin.Pin = GPIO_PIN_0; pin.Mode = GPIO_MODE_ANALOG; pin.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(GPIOA, &pin);
    adc.Instance = ADC1;
    adc.Init.ClockPrescaler = ADC_CLOCK_SYNC_PCLK_DIV4; // 21 MHz.
    adc.Init.Resolution = ADC_RESOLUTION_12B;
    // Baseline uses explicitly started single conversions. Do not leave a
    // free-running ADC unread during the startup delay / calibration delays.
    adc.Init.ContinuousConvMode = DISABLE;
    adc.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_NONE;
    adc.Init.ExternalTrigConv = ADC_SOFTWARE_START;
    adc.Init.DataAlign = ADC_DATAALIGN_RIGHT;
    adc.Init.NbrOfConversion = 1;
    adc.Init.EOCSelection = ADC_EOC_SINGLE_CONV;
    check(HAL_ADC_Init(&adc), "FATAL ADC init");
    ADC_ChannelConfTypeDef channel = {};
    channel.Channel = ADC_CHANNEL_0; channel.Rank = 1;
    channel.SamplingTime = ADC_SAMPLETIME_56CYCLES;
    check(HAL_ADC_ConfigChannel(&adc, &channel), "FATAL ADC channel");
}
void serviceAdc() {
    // DMA consumes every conversion; only observe its latest completed slot.
    // Never read DR here: that would race the DMA peripheral transfer.
    if (!adcDmaActive) return;
    const uint32_t remaining = __HAL_DMA_GET_COUNTER(&adcDma);
    const uint32_t index = (256 - remaining + 255) % 256;
    if (index != previousAdcIndex) {
        previousAdcIndex = index;
        const uint32_t value = adcBuffer[index];
        latestAdcValue = value;
        if (waiting) {
            if (value < observedLow) observedLow = value;
            if (value > observedHigh) observedHigh = value;
            ++observedSamples;
        }
    }
}
void startAdcDma() {
    __HAL_RCC_DMA2_CLK_ENABLE();
    adcDma.Instance = DMA2_Stream0;
    adcDma.Init.Channel = DMA_CHANNEL_0; // ADC1 on STM32F405.
    adcDma.Init.Direction = DMA_PERIPH_TO_MEMORY;
    adcDma.Init.PeriphInc = DMA_PINC_DISABLE;
    adcDma.Init.MemInc = DMA_MINC_ENABLE;
    adcDma.Init.PeriphDataAlignment = DMA_PDATAALIGN_HALFWORD;
    adcDma.Init.MemDataAlignment = DMA_MDATAALIGN_HALFWORD;
    adcDma.Init.Mode = DMA_CIRCULAR;
    adcDma.Init.Priority = DMA_PRIORITY_HIGH;
    adcDma.Init.FIFOMode = DMA_FIFOMODE_DISABLE;
    check(HAL_DMA_Init(&adcDma), "FATAL ADC DMA init");
    __HAL_LINKDMA(&adc, DMA_Handle, adcDma);
    HAL_NVIC_SetPriority(DMA2_Stream0_IRQn, 3, 0);
    HAL_NVIC_EnableIRQ(DMA2_Stream0_IRQn);
    check(HAL_ADC_Start_DMA(&adc, reinterpret_cast<uint32_t *>(const_cast<uint16_t *>(adcBuffer)), 256),
          "FATAL ADC DMA start");
    adcDmaActive = true;
    const uint32_t started = millis();
    while (__HAL_DMA_GET_COUNTER(&adcDma) == 256 && millis() - started < 10) {}
    if (__HAL_DMA_GET_COUNTER(&adcDma) == 256) fatal("FATAL ADC DMA has no conversions");
    Serial.println("PASS ADC circular DMA started");
}
void captureLevel(const char *label) {
    uint32_t low = 4095, high = 0, sum = 0;
    uint64_t squares = 0;
    constexpr unsigned count = 4096;
    const uint32_t started = micros();
    for (unsigned i = 0; i < count; ++i) {
        HAL_StatusTypeDef status = HAL_ADC_Start(&adc);
        if (status != HAL_OK) adcFailure(status, i);
        status = HAL_ADC_PollForConversion(&adc, 10);
        if (status != HAL_OK) adcFailure(status, i);
        const uint32_t value = HAL_ADC_GetValue(&adc);
        check(HAL_ADC_Stop(&adc), "FATAL ADC diagnostic stop");
        low = min(low, value); high = max(high, value); sum += value;
        squares += uint64_t(value) * value;
        delayMicroseconds(40);
    }
    const uint32_t duration = micros() - started;
    const double mean = double(sum) / count;
    const double variance = double(squares) / count - mean * mean;
    Serial.print(label); Serial.print(" mean/min/max/p2p/rms_ac_counts: ");
    Serial.print(mean, 1); Serial.print('/'); Serial.print(low); Serial.print('/');
    Serial.print(high); Serial.print('/'); Serial.print(high - low); Serial.print('/');
    Serial.print(sqrt(variance > 0 ? variance : 0), 1);
    Serial.print(" capture_us="); Serial.print(duration);
    Serial.print(" dma_errors="); Serial.println(dmaErrors);
}
[[noreturn]] void feedbackDiagnostics() {
    // Characterize the input without enabling trigger-based latency results.
    ready = false;
    audioMuted = false; // Also allow playback if reached during mode calibration.
    detachInterrupt(digitalPinToInterrupt(triggerPin));
    __HAL_ADC_DISABLE_IT(&adc, ADC_IT_AWD);
    HAL_NVIC_DisableIRQ(ADC_IRQn);
    if (adcDmaActive) {
        check(HAL_ADC_Stop_DMA(&adc), "FATAL ADC diagnostic DMA stop");
        adcDmaActive = false;
        HAL_NVIC_DisableIRQ(DMA2_Stream0_IRQn);
    }
    check(HAL_ADC_Stop(&adc), "FATAL ADC diagnostic mode stop");
    adc.Init.ContinuousConvMode = DISABLE;
    adc.Init.DMAContinuousRequests = DISABLE;
    check(HAL_ADC_Init(&adc), "FATAL ADC diagnostic mode init");
    Serial.println("FEEDBACK DIAGNOSTICS: latency DISARMED. d=idle capture; t=tone+quiet captures; reset=retry calibration");
    captureLevel("IDLE");
    while (true) {
        if (Serial.available()) {
            const int command = Serial.read();
            if (maintenanceCommand(command)) continue;
            if (command == 'd') captureLevel("IDLE");
            if (command == 't') {
                pendingSample = nextSample;
                nextSample ^= 1;
                Serial.print("DIAGNOSTIC sample="); Serial.println(audioClips[pendingSample].name);
                pending = true;
                delay(50);
                captureLevel("TONE");
                // Allow the complete sample and AC coupling to settle.
                delay((audioFrames * 1000UL + 47999) / 48000 + 300);
                captureLevel("AFTER");
                Serial.println("Diagnostics ready; d/t or reset.");
            }
        }
        delay(1);
    }
}
void calibrate() {
    uint32_t sum = 0, low = 4095, high = 0;
    for (unsigned i = 0; i < 256; ++i) {
        HAL_StatusTypeDef status = HAL_ADC_Start(&adc);
        if (status != HAL_OK) adcFailure(status, i);
        status = HAL_ADC_PollForConversion(&adc, 10);
        if (status != HAL_OK) adcFailure(status, i);
        const uint32_t value = HAL_ADC_GetValue(&adc);
        check(HAL_ADC_Stop(&adc), "FATAL ADC baseline stop");
        sum += value; low = min(low, value); high = max(high, value);
        delay(1);
    }
    baseline = sum / 256;
    Serial.print("ADC baseline/min/max: "); Serial.print(baseline);
    Serial.print('/'); Serial.print(low); Serial.print('/'); Serial.println(high);
    if (baseline < 1600 || baseline > 2500)
        fatal("FATAL feedback bias: expected about 1.65 V on A0, then reset");
    // Compare deviations from the baseline with the same one-sided distance
    // used by the watchdog, rather than an unrelated peak-to-peak limit.
    const uint32_t noisePeak = max(baseline - low, high - baseline);
    constexpr uint32_t noiseMargin = 24;
    static_assert(threshold > noiseMargin, "ADC threshold needs noise headroom");
    Serial.print("ADC noise_peak/threshold/headroom counts: ");
    Serial.print(noisePeak); Serial.print('/'); Serial.print(threshold);
    Serial.print('/'); Serial.println(noisePeak < threshold ? threshold - noisePeak : 0);
    if (noisePeak >= threshold - noiseMargin) {
        Serial.println("FAIL feedback noise: insufficient threshold headroom");
        feedbackDiagnostics();
    }
    if (noisePeak > 20)
        Serial.println("WARN feedback noise elevated: validate onset with scope; false detections remain possible");
    ADC_AnalogWDGConfTypeDef watchdog = {};
    watchdog.WatchdogMode = ADC_ANALOGWATCHDOG_SINGLE_REG;
    watchdog.HighThreshold = baseline + threshold;
    watchdog.LowThreshold = baseline - threshold;
    watchdog.Channel = ADC_CHANNEL_0;
    watchdog.ITMode = DISABLE;
    check(HAL_ADC_AnalogWDGConfig(&adc, &watchdog), "FATAL ADC watchdog");
    adc.Init.ContinuousConvMode = ENABLE;
    adc.Init.DMAContinuousRequests = ENABLE;
    check(HAL_ADC_Init(&adc), "FATAL ADC continuous init");
    // Reapply watchdog after reinitialization, then verify the first actual
    // continuous conversion rather than relying on HAL_ADC_Start's return.
    check(HAL_ADC_AnalogWDGConfig(&adc, &watchdog), "FATAL ADC watchdog continuous");
    HAL_NVIC_SetPriority(ADC_IRQn, 0, 0);
    HAL_NVIC_EnableIRQ(ADC_IRQn);
    startAdcDma();
    // Prove ADC -> watchdog flag -> NVIC -> our ISR works without needing
    // any audio. The measured baseline is >1600, so HTR=0 must trip.
    const uint32_t before = watchdogIrqs;
    ADC1->HTR = 0;
    ADC1->LTR = 0;
    __HAL_ADC_CLEAR_FLAG(&adc, ADC_FLAG_AWD | ADC_FLAG_OVR);
    __HAL_ADC_ENABLE_IT(&adc, ADC_IT_AWD);
    const uint32_t started = millis();
    while (watchdogIrqs == before && millis() - started < 10) serviceAdc();
    __HAL_ADC_DISABLE_IT(&adc, ADC_IT_AWD);
    ADC1->HTR = baseline + threshold;
    ADC1->LTR = baseline - threshold;
    __HAL_ADC_CLEAR_FLAG(&adc, ADC_FLAG_AWD | ADC_FLAG_OVR);
    Serial.println(watchdogIrqs != before ? "PASS ADC watchdog IRQ self-test" :
                   "FAIL ADC watchdog IRQ self-test: timeout results are not valid latency measurements");
}
void selectMode(bool playLive) {
    noInterrupts();
    modeChanging = true;
    ready = waiting = pending = detected = false;
    audioMuted = true;
    position = audioFrames;
    liveRead = liveWrite = 0;
    nextSample = 0;
    interrupts();
    if (adc.Instance) {
        __HAL_ADC_DISABLE_IT(&adc, ADC_IT_AWD | ADC_IT_OVR);
        HAL_NVIC_DisableIRQ(ADC_IRQn);
        if (adcDmaActive) {
            check(HAL_ADC_Stop_DMA(&adc), "FATAL mode switch ADC stop");
            adcDmaActive = false;
        }
        HAL_NVIC_DisableIRQ(DMA2_Stream0_IRQn);
    }
    delay(5); // Drain the already queued I2S frames; stream stays running.
    adcFault = false;
    adcDmaErrors = adcOverruns = 0;
    previousAdcIndex = 256;
    successes = timeouts = softwareTests = 0;
    ignored = liveAccepted = livePlayed = liveOverflow = 0;
    for (auto &stats : sampleStats) stats = SampleStats{};
    softwareTrigger = false;
    liveMode = playLive;
    if (!playLive) {
        // Quiet output while measuring the bias. Mode transitions may pause;
        // live hits themselves never wait for this calibration.
        delay(300);
        adc = {};
        initAdc();
        calibrate();
    }
    healthReset = true;
    noInterrupts();
    audioMuted = false;
    ready = true;
    modeChanging = false;
    interrupts();
    Serial.println(playLive ? "MODE=LIVE: alternating kick/snare, retrigger enabled, ADC measurement OFF" :
                              "MODE=LATENCY: alternating kick/snare, separate statistics, wait for READY");
    Serial.println("Keys: p=live, m=latency, t=hit, d=diagnostics, b=ROM DFU, ?=device identity");
    Serial.println("READY next=kick1.wav");
}
}

extern "C" void DMA1_Stream4_IRQHandler() { HAL_DMA_IRQHandler(&tx); }
extern "C" void DMA2_Stream0_IRQHandler() { HAL_DMA_IRQHandler(&adcDma); }
extern "C" void HAL_ADC_ConvHalfCpltCallback(ADC_HandleTypeDef *) { ++adcDmaBlocks; }
extern "C" void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef *) { ++adcDmaBlocks; }
extern "C" void HAL_ADC_ErrorCallback(ADC_HandleTypeDef *) { ++adcDmaErrors; adcFault = true; }
extern "C" void HAL_I2S_TxHalfCpltCallback(I2S_HandleTypeDef *) { fill(0); }
extern "C" void HAL_I2S_TxCpltCallback(I2S_HandleTypeDef *) { fill(64); }
extern "C" void HAL_I2S_ErrorCallback(I2S_HandleTypeDef *) { ++dmaErrors; }
extern "C" void ADC_IRQHandler() {
    if (__HAL_ADC_GET_FLAG(&adc, ADC_FLAG_OVR) && __HAL_ADC_GET_IT_SOURCE(&adc, ADC_IT_OVR)) {
        ++adcOverruns;
        adcFault = true;
        __HAL_ADC_DISABLE_IT(&adc, ADC_IT_OVR | ADC_IT_AWD);
        __HAL_ADC_CLEAR_FLAG(&adc, ADC_FLAG_OVR | ADC_FLAG_AWD);
        return;
    }
    if (__HAL_ADC_GET_FLAG(&adc, ADC_FLAG_AWD) && __HAL_ADC_GET_IT_SOURCE(&adc, ADC_IT_AWD)) {
        const uint32_t timestamp = DWT->CYCCNT;
        ++watchdogIrqs;
        __HAL_ADC_DISABLE_IT(&adc, ADC_IT_AWD);
        __HAL_ADC_CLEAR_FLAG(&adc, ADC_FLAG_AWD);
        if (waiting) { onsetCycles = timestamp; __DMB(); detected = true; }
    }
}

void setup() {
    Serial.begin(115200);
    if (!AUDIO_START_LIVE) while (!Serial) delay(10);
    Serial.println("WeAct audio latency v12 (USB-command ROM DFU): PCM5102A, ADC A0, DO A1");
    for (const auto &clip : audioClips) {
        Serial.print("Sample: "); Serial.print(clip.name);
        Serial.print(" frames="); Serial.print(audioFrames);
        Serial.print(" rate=48000 gain="); Serial.println(clip.gain, 6);
        Serial.print("Source SHA256: "); Serial.println(clip.hash);
    }
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
    pinMode(triggerPin, activeLow ? INPUT_PULLUP : INPUT_PULLDOWN);
    Serial.print("DO trigger="); Serial.print(activeLow ? "FALLING" : "RISING");
    Serial.print(" expected_idle="); Serial.print(activeLow ? "HIGH" : "LOW");
    Serial.print(" current="); Serial.println(digitalRead(triggerPin) == HIGH ? "HIGH" : "LOW");
    initAudio();
    if (!AUDIO_START_LIVE) delay(1500); // Initial bias settling.
    Serial.print("I2SPR=0x"); Serial.println(SPI2->I2SPR, HEX);
    attachInterrupt(digitalPinToInterrupt(triggerPin), trigger, triggerEdge);
    HAL_NVIC_SetPriority(EXTI1_IRQn, 1, 0);
    selectMode(AUDIO_START_LIVE != 0);
}

void loop() {
    if (!liveMode && adcFault) fatal("FATAL ADC DMA/overrun fault: latency invalid; reset");
    serviceAdc();
    if (!waiting && Serial.available()) {
        const int command = Serial.read();
        maintenanceCommand(command);
        if (command == 'p') selectMode(true);
        if (command == 'm') selectMode(false);
        if (command == 'd' && !liveMode && ready) feedbackDiagnostics();
        if (command == 't') {
            noInterrupts();
            if (ready) { softwareTrigger = !liveMode; trigger(); }
            interrupts();
        }
    }
    if (waiting && (detected || DWT->CYCCNT - triggerCycles > 100000UL * cyclesPerUs)) {
        const uint32_t status = ADC1->SR, cr1 = ADC1->CR1, cr2 = ADC1->CR2;
        __HAL_ADC_DISABLE_IT(&adc, ADC_IT_AWD);
        const bool found = detected;
        const uint32_t elapsed = onsetCycles - triggerCycles;
        waiting = false;
        completedAt = millis();
        Serial.print(softwareTrigger ? "SOFTWARE " : "PIEZO ");
        Serial.print("sample="); Serial.print(audioClips[measuredSample].name); Serial.print(' ');
        const bool manual = softwareTrigger;
        softwareTrigger = false;
        if (found) {
            const float us = elapsed / float(cyclesPerUs);
            Serial.print("threshold_latency_us="); Serial.print(us, 2);
            if (!manual) {
                ++successes;
                auto &stats = sampleStats[measuredSample];
                ++stats.count; stats.sum += us;
                stats.low = min(stats.low, us); stats.high = max(stats.high, us);
                Serial.print(" piezo_count="); Serial.print(successes);
                Serial.print(" sample_count="); Serial.print(stats.count);
                Serial.print(" min/mean/max_us="); Serial.print(stats.low, 2);
                Serial.print('/'); Serial.print(stats.sum / stats.count, 2);
                Serial.print('/'); Serial.print(stats.high, 2);
            } else { ++softwareTests; Serial.print(" excluded_from_piezo_stats"); }
            Serial.println();
        } else {
            ++timeouts; Serial.println("TIMEOUT: no ADC onset within 100 ms");
            ++sampleStats[measuredSample].timeouts;
            Serial.print("ADC observed samples/min/max: "); Serial.print(observedSamples);
            Serial.print('/'); Serial.print(observedLow); Serial.print('/'); Serial.println(observedHigh);
            Serial.print("ADC window low/high: "); Serial.print(ADC1->LTR);
            Serial.print('/'); Serial.println(ADC1->HTR);
            Serial.print("ADC SR/CR1/CR2(hex): "); Serial.print(status, HEX);
            Serial.print('/'); Serial.print(cr1, HEX); Serial.print('/'); Serial.println(cr2, HEX);
            Serial.print("ADC watchdog_irqs/overruns: "); Serial.print(watchdogIrqs);
            Serial.print('/'); Serial.println(adcOverruns);
            Serial.print("ADC DMA remaining/blocks/errors: "); Serial.print(__HAL_DMA_GET_COUNTER(&adcDma));
            Serial.print('/'); Serial.print(adcDmaBlocks); Serial.print('/'); Serial.println(adcDmaErrors);
        }
        Serial.print("timeouts/dma_errors/ignored_edges: "); Serial.print(timeouts);
        Serial.print('/'); Serial.print(dmaErrors); Serial.print('/'); Serial.println(ignored);
        Serial.print("sample_timeouts="); Serial.println(sampleStats[measuredSample].timeouts);
    }
    if (!liveMode && !ready && !waiting && millis() - completedAt >= 3000) {
        // Require return to quiet bias; never arm on an ongoing waveform.
        const uint32_t value = latestAdcValue;
        const bool doHigh = digitalRead(triggerPin) == HIGH;
        const bool triggerIdle = doHigh == activeLow;
        const bool feedbackQuiet = value > baseline - 40 && value < baseline + 40;
        const bool audioDone = position >= audioFrames && !pending;
        if (triggerIdle && feedbackQuiet && audioDone) {
            ready = true;
            Serial.print("READY next="); Serial.println(audioClips[nextSample].name);
        } else {
            static uint32_t lastRearmReport = 0;
            if (millis() - lastRearmReport >= 1000) {
                lastRearmReport = millis();
                Serial.print("WAIT_REARM DO="); Serial.print(doHigh ? "HIGH" : "LOW");
                Serial.print(" expected_idle="); Serial.print(activeLow ? "HIGH" : "LOW");
                Serial.print(" A0="); Serial.print(value);
                Serial.print(" baseline="); Serial.print(baseline);
                Serial.print(" quiet="); Serial.print(feedbackQuiet ? "yes" : "no");
                Serial.print(" audio_done="); Serial.println(audioDone ? "yes" : "no");
            }
        }
    }
    static uint32_t lastHealth = 0, previousCallbacks = 0, previousAdcBlocks = 0;
    static bool healthStarted = false;
    if (!healthStarted || healthReset) {
        // setup() already spent >1 s settling/calibrating before ADC DMA
        // started. Measure progress over a full interval from this point.
        lastHealth = millis();
        previousCallbacks = callbacks;
        previousAdcBlocks = adcDmaBlocks;
        healthStarted = true;
        healthReset = false;
    }
    if (!waiting && millis() - lastHealth > 1000) {
        lastHealth = millis();
        if (dmaErrors || callbacks == previousCallbacks) fatal("FATAL audio DMA stopped/error; reset");
        if (adcDmaActive && adcDmaBlocks == previousAdcBlocks) {
            Serial.print("ADC stalled: NDTR/SR/CR1/CR2/DMA_CR/DMA_LISR(hex): ");
            Serial.print(__HAL_DMA_GET_COUNTER(&adcDma), HEX); Serial.print('/');
            Serial.print(ADC1->SR, HEX); Serial.print('/'); Serial.print(ADC1->CR1, HEX);
            Serial.print('/'); Serial.print(ADC1->CR2, HEX); Serial.print('/');
            Serial.print(adcDma.Instance->CR, HEX); Serial.print('/'); Serial.println(DMA2->LISR, HEX);
            fatal("FATAL ADC DMA stopped over full 1 s interval; reset");
        }
        previousCallbacks = callbacks;
        previousAdcBlocks = adcDmaBlocks;
    }
    static uint32_t lastLiveReport = 0, reportedLiveHits = 0;
    if (liveMode && Serial && millis() - lastLiveReport >= 1000 && livePlayed != reportedLiveHits) {
        lastLiveReport = millis(); reportedLiveHits = livePlayed;
        Serial.print("LIVE accepted/started/queue_overflow: "); Serial.print(liveAccepted);
        Serial.print('/'); Serial.print(livePlayed); Serial.print('/'); Serial.print(liveOverflow);
        Serial.print(" next="); Serial.println(audioClips[nextSample].name);
    }
}
