/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    owley_msg_config.h
  * @author  Owley Team
  * @brief   Owley messages configuration 
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2025 owley.
  * All rights reserved.
  *
  *
  ******************************************************************************
  */
#pragma once
#include <stdint.h>

/* -- Sigfox UL cadence -- */
#define OWLEY_UL_PERIOD_MS                 (300000U)   // 5 min
#define OWLEY_INTERFRAME_MS                (2000U)     // spacing min entre deux UL (si tu enchaînes DA puis DF)

/* -- Types de messages UL -- */
#define OWLEY_MSG_TYPE_PERIODIC            0x02        // “02 | LAT | LON | %Bat | FREQ | OST”
#define OWLEY_MSG_TYPE_DN_ACK              0xDA        // “DA”
#define OWLEY_MSG_TYPE_RESCUE              0xDF        // “DF | PAT | FRQ | FRQ | FRQ”

/* -- Encodage LAT/LON 24 bits signés -- */
#define OWLEY_GEO_LAT_SCALE                92000       // Lat = (int24 / 92000)
#define OWLEY_GEO_LON_SCALE                46000       // Lon = (int24 / 46000)
#define OWLEY_GEO_NOFIX_24                 800000      // 0x0C35 00
#define OWLEY_GEO_LAT_DEFAULT              800001      // TEST
#define OWLEY_GEO_LON_DEFAULT              800001      // TEST


/* -- Batterie -> % (adapter min/max si tu veux une échelle différente) -- */
#define OWLEY_BATT_MV_MIN                  3000U
#define OWLEY_BATT_MV_MAX                  4200U

/* -- Fréquence Owley (en Hz) -- */
#define OWLEY_MIN_FREQUENCY_HZ             868000000U    // TODO: Pour RC1. A adapter en fonction du RC....
#define OWLEY_MAX_FREQUENCY_HZ             870000000U    // TODO: Pour RC1. A adapter en fonction du RC....
#define OWLEY_CHANNEL_WIDTH_HZ             3000U         //

/* -- OST (octet 11) : bits */
#define OWLEY_OST_RESCUE_BIT               7             // 1=ON, 0=OFF
#define OWLEY_OST_SCHEME_SHIFT             4             // bits [5:4] = scheme (0..3)
#define OWLEY_OST_SCHEME_MASK              (0x3U << OWLEY_OST_SCHEME_SHIFT)
#define OWLEY_OST_SCHEME                   1

/* -- Demande systématique de DL -- */
#define OWLEY_REQUEST_DL            1
#define OWLEY_REQUEST_NODL            0

