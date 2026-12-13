/**
 * inventory.h - Converts ultrasonic distance into a fill percentage/status.
 *
 * Storage % = (Empty - Measured) / (Empty - Full) x 100, clamped to 0..100
 */
#ifndef INVENTORY_H
#define INVENTORY_H

#include <stdint.h>

typedef enum {
    INV_LOW = 0,
    INV_MEDIUM,
    INV_FULL
} InventoryStatus;

void            Inventory_Init(uint32_t empty_mm, uint32_t full_mm);
void            Inventory_Update(uint32_t distance_mm);
uint8_t         Inventory_GetPercent(void);
InventoryStatus Inventory_GetStatus(void);
const char     *Inventory_StatusText(InventoryStatus s);

/* Pure calculation, useful for testing on a PC */
uint8_t         Inventory_CalcPercent(uint32_t distance_mm, uint32_t empty_mm, uint32_t full_mm);

#endif /* INVENTORY_H */
