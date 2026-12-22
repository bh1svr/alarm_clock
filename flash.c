#include "flash.h"

#define ALARM_BACKUP_FLASH_ADDR    (0x000FE000U)

static flash_config_t g_flashConfig;
struct alarm_storage
{
    uint8_t hour;
    uint8_t min;
};

void restore_alarm(uint8_t *hour, uint8_t *min)
{
    struct alarm_storage *data = (struct alarm_storage *)ALARM_BACKUP_FLASH_ADDR;
    if (data->hour < 24)
    {
        *hour = data->hour;
    }
    else
    {
        *hour = 6;
    }
    if (data->min < 60)
    {
        *min = data->min;
    }
    else
    {
        *min = 30;
    }
}


// 1. 初始化 Flash
status_t Init_Flash_Storage(void)
{
    // 直接调用 static inline 的 FLASH_Init (通过 ROM API 指针执行)
    return FLASH_Init(&g_flashConfig);
}

status_t Save_data_To_Flash(uint8_t *sram_buffer, uint32_t length)
{
    status_t status;
    if (g_flashConfig.PFlashSectorSize == 0)
    {
        status = Init_Flash_Storage();
        if (status != kStatus_FLASH_Success)
        {
            return status;
        }
    }
    
    // A. 关中断保护 (ROM API 执行 Flash 擦写时禁止被打断)
    uint32_t primask = DisableGlobalIRQ();

    // B. 擦除 Flash 扇区
    // 注意：MCXA ROM API 擦除函数名为 FLASH_EraseSector
    // 密钥固定使用 kFLASH_ApiEraseKey
    status = FLASH_EraseSector(&g_flashConfig,
                               (uint32_t)ALARM_BACKUP_FLASH_ADDR,
                               g_flashConfig.PFlashSectorSize,
                               kFLASH_ApiEraseKey);

    if (status != kStatus_FLASH_Success) 
    {
        EnableGlobalIRQ(primask);
        return status;
    }

    // C. 写入 Flash
    // ROM API 提供了 FLASH_ProgramPage 或 FLASH_ProgramPhrase
    // 按 16 字节 / Page 对齐处理长度
    uint32_t program_length = (length + 15U) & ~15U;

    status = FLASH_ProgramPage(&g_flashConfig,
                               (uint32_t)ALARM_BACKUP_FLASH_ADDR,
                               sram_buffer,
                               program_length);

    // D. 恢复中断
    EnableGlobalIRQ(primask);

    if (status != kStatus_FLASH_Success)
    {
        return status;
    }

    return kStatus_FLASH_Success;
}

