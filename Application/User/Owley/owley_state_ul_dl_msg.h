/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    owley_state_ul_dl_msg.h
  * @author  Owley Team
  * @brief   Header for owley_state_ul_dl_msg.c
  ******************************************************************************
  * @attention
  *
  * Copyright (c) owley
  *
  ******************************************************************************
  */
#pragma once
#include <stdint.h>
#include "sigfox_types.h"
#include "owley_mbwrapper.h"

/* State */
typedef struct {
  uint8_t  rescue_state;    /* 0/1 */
  uint8_t  cw_running;   /* 1 si un CW est actuellement actif */
  uint8_t  scheme;       /* 0..3 */
  uint32_t freq_hz;      /* Hz */
  uint32_t sigfox_id;    /* pour calcul freq */
  int32_t  lat_e24;      /* int24 étendu (°*scale) */
  int32_t  lon_e24;      /* int24 étendu (°*scale) */
  uint8_t  batt_pct;     /* 0..100 */
} owley_state_t;

void           Owley_State_Init(void);
owley_state_t* Owley_State(void);

/* Helpers */
sfx_error_t Owley_Compute_Frequency(void);
uint8_t  Owley_Battery_ToPercent_mV(uint16_t mv);
int32_t  Owley_Lat_ToE24(double lat_deg);
int32_t  Owley_Lon_ToE24(double lon_deg);

/* UL */
int  Owley_UL_Build_Periodic(uint8_t buf[12], const owley_state_t* st);
int  Owley_UL_Build_DnAck(uint8_t buf[1]);
int  Owley_UL_Build_Rescue(uint8_t buf[5], uint8_t start, uint8_t scheme, uint32_t freq_hz);


/* DL */
typedef enum { OWLEY_DL_NONE=0, OWLEY_RESCUE_START, OWLEY_RESCUE_STOP } owley_dl_cmd_t;


/* Parse commandes DL:
   ... FF 1A -> START
   ... FF 1B -> STOP */
owley_dl_cmd_t Owley_DL_Parse(const uint8_t *dl, uint8_t len);

/* (optionnel) parse de paramètres de config via DL – stub à compléter si besoin */
void Owley_DL_ApplyConfig(const uint8_t *dl, uint8_t len);

/* OWLEY RESCUE */
