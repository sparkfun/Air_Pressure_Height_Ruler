// Sleeping and saving for the SparkFun Qwiic Micro (SAMD21).
// You shouldn't need to change anything in this tab.

#pragma once

// ---------- saving, in one 256 byte row of the chip's flash ----------
// Kept with the power off. Uploading the sketch again erases it.
__attribute__((aligned(256))) static const uint32_t savedRow[64] = {0};

static void flashCommand(uint32_t command) {
  NVMCTRL->CTRLA.reg = NVMCTRL_CTRLA_CMDEX_KEY | command;
  while (!NVMCTRL->INTFLAG.bit.READY) {
  }
}

void saveWords(uint32_t a, uint32_t b) {
  NVMCTRL->CTRLB.bit.MANW = 1;
  NVMCTRL->ADDR.reg = (uint32_t)savedRow / 2;
  flashCommand(NVMCTRL_CTRLA_CMD_ER);    // erase the row
  flashCommand(NVMCTRL_CTRLA_CMD_PBC);   // clear the page buffer
  volatile uint32_t *page = (volatile uint32_t *)savedRow;
  page[0] = 0x424D5035;                  // marks the row as ours
  page[1] = a;
  page[2] = b;
  page[3] = ~(a + b);                    // check value
  NVMCTRL->ADDR.reg = (uint32_t)savedRow / 2;
  flashCommand(NVMCTRL_CTRLA_CMD_WP);    // write the page
  flashCommand(NVMCTRL_CTRLA_CMD_INVALL);
}

bool loadWords(uint32_t &a, uint32_t &b) {
  // "volatile" makes the chip really look, since the row changes over time.
  const volatile uint32_t *row = savedRow;
  a = row[1];
  b = row[2];
  return row[0] == 0x424D5035 && row[3] == ~(a + b);
}

// ---------- USB ----------
static bool usbOff = false;

// A computer on the USB cable sends a numbered signal every millisecond.
bool computerConnected() {
  if (usbOff) return false;
  uint32_t before = USB->DEVICE.FNUM.bit.FNUM;
  delay(5);
  return USB->DEVICE.FNUM.bit.FNUM != before;
}

// ---------- sleep ----------
void RTC_Handler(void) {
  RTC->MODE0.INTFLAG.reg = RTC_MODE0_INTFLAG_CMP0;
}

static void clockSync() {
  while (RTC->MODE0.STATUS.bit.SYNCBUSY) {
  }
}

// Turn on a slow clock that wakes the chip once a second.
void sleepBegin() {
  USBDevice.detach();
  usbOff = true;

  PM->APBAMASK.reg |= PM_APBAMASK_RTC;
  GCLK->GENDIV.reg = GCLK_GENDIV_ID(2) | GCLK_GENDIV_DIV(4);
  while (GCLK->STATUS.bit.SYNCBUSY) {
  }
  GCLK->GENCTRL.reg = GCLK_GENCTRL_ID(2) | GCLK_GENCTRL_SRC_OSCULP32K |
                      GCLK_GENCTRL_DIVSEL | GCLK_GENCTRL_GENEN;
  while (GCLK->STATUS.bit.SYNCBUSY) {
  }
  GCLK->CLKCTRL.reg = GCLK_CLKCTRL_ID_RTC | GCLK_CLKCTRL_GEN_GCLK2 |
                      GCLK_CLKCTRL_CLKEN;
  while (GCLK->STATUS.bit.SYNCBUSY) {
  }

  RTC->MODE0.CTRL.reg = RTC_MODE0_CTRL_SWRST;
  while (RTC->MODE0.CTRL.bit.SWRST || RTC->MODE0.STATUS.bit.SYNCBUSY) {
  }
  RTC->MODE0.CTRL.reg = RTC_MODE0_CTRL_MODE_COUNT32 |
                        RTC_MODE0_CTRL_PRESCALER_DIV1 | RTC_MODE0_CTRL_MATCHCLR;
  clockSync();
  RTC->MODE0.COMP[0].reg = 1023;         // 1024 ticks is one second
  clockSync();
  RTC->MODE0.INTFLAG.reg = RTC_MODE0_INTFLAG_CMP0;
  RTC->MODE0.INTENSET.reg = RTC_MODE0_INTENSET_CMP0;
  NVIC_EnableIRQ(RTC_IRQn);
  RTC->MODE0.CTRL.reg |= RTC_MODE0_CTRL_ENABLE;
  clockSync();
}

// Deep sleep until the slow clock's next tick.
void sleepOneSecond() {
  NVMCTRL->CTRLB.bit.SLEEPPRM = NVMCTRL_CTRLB_SLEEPPRM_DISABLED_Val;
  SysTick->CTRL &= ~SysTick_CTRL_TICKINT_Msk;
  SCB->SCR |= SCB_SCR_SLEEPDEEP_Msk;
  __DSB();
  __WFI();
  SCB->SCR &= ~SCB_SCR_SLEEPDEEP_Msk;
  SysTick->CTRL |= SysTick_CTRL_TICKINT_Msk;
}

void sleepEnd() {
  RTC->MODE0.CTRL.reg &= ~RTC_MODE0_CTRL_ENABLE;
  clockSync();
  NVIC_DisableIRQ(RTC_IRQn);
  USBDevice.attach();
  usbOff = false;
}
