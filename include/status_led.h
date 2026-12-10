#pragma once
/**
 * @file status_led.h
 * @brief LED κατάστασης: αναβοσβήνει όσο κινείται, αναμμένο όταν είναι ανοιχτή.
 */

namespace status_led {

void begin();
void update(bool moving, bool open);

}  // namespace status_led
