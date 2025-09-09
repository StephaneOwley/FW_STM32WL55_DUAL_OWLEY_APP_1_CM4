/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    owley_state_ul_dl_msg.c
  * @author  Owley Team
  * @brief   Status of device and UL and DL msg setup
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2025 OWLEY
  *
  ******************************************************************************
  */
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include "stm32wlxx_hal.h"
#include "owley_state_ul_dl_msg.h"
#include "owley_msg_config.h"
#include "sys_app.h"

/***** STATE ******/
static owley_state_t g_st;

void Owley_State_Init(void)
{
  g_st.rescue_state 	= 0; // OFF
  g_st.cw_running 		= 0;
  g_st.scheme   		= 0;
  g_st.freq_hz   		= 868000;
  g_st.sigfox_id 		= 0x123456;
  g_st.lat_e24   		= (int32_t)OWLEY_GEO_NOFIX_24;
  g_st.lon_e24   		= (int32_t)OWLEY_GEO_NOFIX_24;
  g_st.batt_pct  		= 1;
}

owley_state_t* Owley_State(void) { return &g_st; }

sfx_error_t Owley_Compute_Frequency(void)
{
  sfx_u8 id_bytes[4] = {0};
  sfx_error_t err = OWLEY_API_get_device_id(id_bytes);   // buffer de 4 octets

  APP_PPRINTF("DevID: %02X %02X %02X %02X\r\n",
		  id_bytes[0], id_bytes[1], id_bytes[2], id_bytes[3]);

  APP_PPRINTF("Owley ID err=%d\r\n", (int)err);

  if (err != SFX_ERR_NONE) {
    return err;
  }

  uint32_t id = 0;
  // ID Sigfox: 4 octets MSB -> LSB (AN5480)
  id =
      ((uint32_t)id_bytes[3] << 24) |
      ((uint32_t)id_bytes[2] << 16) |
      ((uint32_t)id_bytes[1] << 8)  |
      ((uint32_t)id_bytes[0]);

  const uint32_t span   = (uint32_t)(OWLEY_MAX_FREQUENCY_HZ - OWLEY_MIN_FREQUENCY_HZ);
  const uint32_t nchan  = (span / (uint32_t)OWLEY_CHANNEL_WIDTH_HZ) + 1U;  // *** +1 ***
  const uint32_t channel= (id / 3U) % nchan;

  /*if (nchan == 0U) {
    return OWLEY_ERR_CALLBACK_FREQUENCY; // ou code d’erreur maison
  }*/

  uint32_t freq    = OWLEY_MIN_FREQUENCY_HZ + (channel * (uint32_t)OWLEY_CHANNEL_WIDTH_HZ);

  Owley_State()->freq_hz = freq;

  return SFX_ERR_NONE;
}

uint8_t Owley_Battery_ToPercent_mV(uint16_t mv)
{
  //if (mv <= OWLEY_BATT_MV_MIN) return 0;
  //if (mv >= OWLEY_BATT_MV_MAX) return 100;
  //uint32_t num = (uint32_t)(mv - OWLEY_BATT_MV_MIN) * 100U;
  //uint32_t den = (OWLEY_BATT_MV_MAX - OWLEY_BATT_MV_MIN);
  //return (uint8_t)(num / den);
  return (uint8_t)(1);
}

//int32_t Owley_Lat_ToE24(double lat_deg) { return (int32_t)(lat_deg * OWLEY_GEO_LAT_SCALE); }
int32_t Owley_Lat_ToE24(double lat_deg) { return (int32_t)(OWLEY_GEO_LAT_DEFAULT); }
//int32_t Owley_Lon_ToE24(double lon_deg) { return (int32_t)(OWLEY_GEO_LON_DEFAULT); }
int32_t Owley_Lon_ToE24(double lon_deg) { return (int32_t)(lon_deg * OWLEY_GEO_LON_SCALE); }

/****** UL ******/
static inline void pack_u24(uint8_t out[3], uint32_t v) {
  out[0] = (uint8_t)((v >> 16) & 0xFF);
  out[1] = (uint8_t)((v >> 8)  & 0xFF);
  out[2] = (uint8_t)(v & 0xFF);
}

static inline void pack_s24(uint8_t out[3], int32_t v) {
  uint32_t u = (uint32_t)(v & 0xFFFFFF);
  pack_u24(out, u);
}

int Owley_UL_Build_Periodic(uint8_t buf[12], const owley_state_t* st)
{
  buf[0] = OWLEY_MSG_TYPE_PERIODIC;
  pack_s24(&buf[1], st->lat_e24);
  pack_s24(&buf[4], st->lon_e24);
  buf[7] = st->batt_pct;

  uint8_t f[3]; pack_u24(f, st->freq_hz);
  buf[8]  = f[0]; buf[9]  = f[1]; buf[10] = f[2];

  uint8_t ost = 0;
  if (st->rescue_state) ost |= (1U << OWLEY_OST_RESCUE_BIT);
  ost |= ((st->scheme & 0x3U) << OWLEY_OST_SCHEME_SHIFT);
  buf[11] = ost;
  return 12;
}

int Owley_UL_Build_DnAck(uint8_t buf[1])
{
  buf[0] = OWLEY_MSG_TYPE_DN_ACK;
  return 1;
}

int Owley_UL_Build_RESCUE(uint8_t buf[5], uint8_t start, uint8_t scheme, uint32_t freq_hz)
{
  buf[0] = OWLEY_MSG_TYPE_RESCUE;
  buf[1] = (start ? 0x80 : 0x00) | (scheme & 0x07);

  uint8_t f[3]; pack_u24(f, freq_hz);
  buf[2] = f[0]; buf[3] = f[1]; buf[4] = f[2];
  return 5;
}


/***** DL *****/

owley_dl_cmd_t Owley_DL_Parse(const uint8_t *dl, uint8_t len)
{
  if (len < 2) return OWLEY_DL_NONE;
  const uint8_t b6 = dl[len-2];
  const uint8_t b7 = dl[len-1];
  if (b6==0xFF && b7==0x1A) return OWLEY_RESCUE_START;
  if (b6==0xFF && b7==0x1B) return OWLEY_RESCUE_STOP;
  return OWLEY_DL_NONE;
}

void Owley_DL_ApplyConfig(const uint8_t *dl, uint8_t len)
{
  (void)dl; (void)len;
  /* TODO: si tu définis un format DL de config, applique ici et persiste si besoin */
}

/***** RESCUE MODE MANAGEMENT *****/


