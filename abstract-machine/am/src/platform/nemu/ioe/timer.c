#include <am.h>
#include <nemu.h>
#include </home/yangmeng/ysyx-workbench/abstract-machine/am/src/riscv/riscv.h>

void __am_timer_init() {
}

void __am_timer_uptime(AM_TIMER_UPTIME_T *uptime) {
	uint32_t clk[2];
  clk[1] = inl(RTC_ADDR + 4);
  clk[0] = inl(RTC_ADDR);
  uint64_t clktotal = ((uint64_t)clk[1] << 32) | clk[0];
  uptime->us = clktotal;
}

void __am_timer_rtc(AM_TIMER_RTC_T *rtc) {
  rtc->second = 0;
  rtc->minute = 0;
  rtc->hour   = 0;
  rtc->day    = 0;
  rtc->month  = 0;
  rtc->year   = 1900;
}
