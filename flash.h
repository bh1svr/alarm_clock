#ifndef FLASH_H
#define FLASH_H
#include "fsl_common.h"
#include "fsl_romapi.h"
#include <stdint.h>
status_t Save_data_To_Flash(uint8_t *sram_buffer, uint32_t length);
void restore_alarm(uint8_t *hour, uint8_t *min);
#endif
