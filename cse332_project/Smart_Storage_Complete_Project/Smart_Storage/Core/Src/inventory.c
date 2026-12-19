/**
 * inventory.c - Inventory level logic with smoothing and hysteresis.
 */
#include "inventory.h"
#include "app_config.h"

static uint32_t        s_empty_mm;
static uint32_t        s_full_mm;
static uint32_t        s_filtered_x10;     /* smoothed percent x10 */
static uint8_t         s_has_value = 0;
static InventoryStatus s_status = INV_LOW;

void Inventory_Init(uint32_t empty_mm, uint32_t full_mm)
{
    s_empty_mm = empty_mm;
    s_full_mm  = full_mm;
    s_has_value = 0;
    s_status = INV_LOW;
}

uint8_t Inventory_CalcPercent(uint32_t distance_mm, uint32_t empty_mm, uint32_t full_mm)
{
    if (empty_mm <= full_mm) return 0;              /* bad calibration */
    if (distance_mm >= empty_mm) return 0;          /* emptier than empty */
    if (distance_mm <= full_mm)  return 100;        /* fuller than full */
    return (uint8_t)(((empty_mm - distance_mm) * 100U) / (empty_mm - full_mm));
}

static InventoryStatus status_with_hysteresis(uint8_t pct, InventoryStatus prev)
{
    /* Basic thresholds */
    InventoryStatus raw = (pct >= LEVEL_FULL_PCT) ? INV_FULL
                        : (pct <  LEVEL_LOW_PCT)  ? INV_LOW
                        : INV_MEDIUM;
    if (raw == prev) return prev;

    /* Only change state when we are clearly past the boundary */
    switch (prev) {
    case INV_LOW:
        return (pct >= LEVEL_LOW_PCT + LEVEL_HYSTERESIS) ? raw : prev;
    case INV_FULL:
        return (pct <  LEVEL_FULL_PCT - LEVEL_HYSTERESIS) ? raw : prev;
    case INV_MEDIUM:
    default:
        if (raw == INV_LOW)  return (pct < LEVEL_LOW_PCT - LEVEL_HYSTERESIS)   ? raw : prev;
        if (raw == INV_FULL) return (pct >= LEVEL_FULL_PCT + LEVEL_HYSTERESIS) ? raw : prev;
        return raw;
    }
}

void Inventory_Update(uint32_t distance_mm)
{
    uint32_t pct_x10 = (uint32_t)Inventory_CalcPercent(distance_mm, s_empty_mm, s_full_mm) * 10U;

    if (!s_has_value) {
        s_filtered_x10 = pct_x10;   /* first reading: take it directly */
        s_has_value = 1;
        uint8_t p = (uint8_t)(pct_x10 / 10U);
        s_status = (p >= LEVEL_FULL_PCT) ? INV_FULL : (p < LEVEL_LOW_PCT) ? INV_LOW : INV_MEDIUM;
        return;
    }

    /* Exponential moving average: new = 70% old + 30% reading */
    s_filtered_x10 = (s_filtered_x10 * 7U + pct_x10 * 3U) / 10U;
    s_status = status_with_hysteresis(Inventory_GetPercent(), s_status);
}

uint8_t Inventory_GetPercent(void)
{
    return (uint8_t)((s_filtered_x10 + 5U) / 10U);   /* rounded */
}

InventoryStatus Inventory_GetStatus(void)
{
    return s_status;
}

const char *Inventory_StatusText(InventoryStatus s)
{
    switch (s) {
    case INV_FULL:   return "FULL";
    case INV_MEDIUM: return "MEDIUM";
    default:         return "LOW";
    }
}
