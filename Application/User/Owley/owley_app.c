/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    owley_app.c
  * @author  Owley Team
  * @brief   provides code for the application of the Owley Middleware
  ******************************************************************************
  * @attention
  *
  * Copyright (c) Owley.
  * All rights reserved.
  *
  ******************************************************************************
  */
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/

#include "st_sigfox_api.h"
#include "owley_app.h"
#include "app_version.h"
#include "radio.h"
#include "sys_conf.h"
#include "sgfx_eeprom_if.h"
#include "sys_app.h"
#include "stm32_seq.h"
#include "utilities_def.h"
#include "owley_command.h"
#include "owley_mbwrapper.h"
#include "owley_info.h"
#include "mbmuxif_sys.h"

/* USER CODE BEGIN Includes */
#include "stm32_timer.h"     // Timer Server (UTIL_TIMER_*)
#include "owley_msg_config.h"
#include "owley_state_ul_dl_msg.h"
/* USER CODE END Includes */

/* Exported variables ---------------------------------------------------------*/

/* USER CODE BEGIN ExpV */

/* USER CODE END ExpV */

/* External variables ---------------------------------------------------------*/
extern RadioEvents_t RfApiRadioEvents;

/* pratique : */
#ifndef TASK_BIT
#define TASK_BIT(id)   (1U << (id))
#endif

/* USER CODE BEGIN EV */

/* USER CODE END EV */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
static OwleyCallback_t OwleyCallbacks = { SYS_GetBatteryLevel,GetTemperatureLevel};

sfx_bool	want_ul_immediate;                    // bool global (sfx_bool)
sfx_bool	want_ul_dl_flag;    // mémorise si DL ou non

/* USER CODE BEGIN PV */
static UTIL_TIMER_Object_t TxTimer;
/* Protos */
static void OwleyTxTask(void);

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
/**
  * @brief  It calls OWLEY_API_open()
  * @param  Config
  * @retval Status
  */
static sfx_error_t st_owley_open(sfx_rc_enum_t sfx_rc);

/**
  * @brief  It schedules the Virtual Com task
  * @param  None
  * @retval None
  */
static void CmdProcessNotify(void);

static void OnTxTimerEvt(void *arg);

/* Protos timers */

/* ---- Timers -> post tasks ---- */

/* envoi Sigfox (UL + demande DL si activée) */
sfx_error_t Owley_Sigfox_Send(const uint8_t *data, uint8_t sz, sfx_bool dl_flag);
static void Owley_Task_SendPeriodic(sfx_bool dl_flag);


/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Exported functions --------------------------------------------------------*/

void Owley_Init(void)
{
  E2P_RestoreFs(); // erreur dans le code ST
  sfx_rc_enum_t sfx_rc = SFX_RC1;
  sfx_error_t error = 0;
  OwleyInfo_t *SigfoxRegionInfo;

  /* USER CODE BEGIN Sigfox_Init_0 */
  FEAT_INFO_Param_t *p_cm0plus_specific_features_info;
  uint32_t feature_version = 0UL;
  /* USER CODE END Sigfox_Init_0 */
  CMD_Init(CmdProcessNotify);

  /* USER CODE BEGIN Sigfox_Init_1 */

  /* Get CM4 Sigfox APP version*/
  APP_LOG(TS_OFF, VLEVEL_M, "M4_APP_VERSION:      V%X.%X.%X\r\n",
          (uint8_t)(APP_VERSION_MAIN),
          (uint8_t)(APP_VERSION_SUB1),
          (uint8_t)(APP_VERSION_SUB2));

  /* Get CM0 Sigfox APP version*/
  p_cm0plus_specific_features_info = MBMUXIF_SystemGetFeatCapabInfoPtr(FEAT_INFO_SYSTEM_ID);
  feature_version = p_cm0plus_specific_features_info->Feat_Info_Feature_Version;
  APP_LOG(TS_OFF, VLEVEL_M, "M0PLUS_APP_VERSION:  V%X.%X.%X\r\n",
          (uint8_t)(feature_version >> 24),
          (uint8_t)(feature_version >> 16),
          (uint8_t)(feature_version >> 8));

  /* Get MW Sigfox info */
  p_cm0plus_specific_features_info = MBMUXIF_SystemGetFeatCapabInfoPtr(FEAT_INFO_OWLEY_ID);
  feature_version = p_cm0plus_specific_features_info->Feat_Info_Feature_Version;
  APP_LOG(TS_OFF, VLEVEL_M, "MW_OWLEY_VERSION:   V%X.%X.%X\r\n",
          (uint8_t)(feature_version >> 24),
          (uint8_t)(feature_version >> 16),
          (uint8_t)(feature_version >> 8));

  /* Get MW SubGhz_Phy info */
  p_cm0plus_specific_features_info = MBMUXIF_SystemGetFeatCapabInfoPtr(FEAT_INFO_RADIO_ID);
  feature_version = p_cm0plus_specific_features_info->Feat_Info_Feature_Version;
  APP_LOG(TS_OFF, VLEVEL_M, "MW_RADIO_VERSION:    V%X.%X.%X\r\n",
          (uint8_t)(feature_version >> 24),
          (uint8_t)(feature_version >> 16),
          (uint8_t)(feature_version >> 8));

  APP_PPRINTF("ATtention command interface\n\r");

  /* USER CODE END Sigfox_Init_1 */

  sfx_rc = E2P_Read_Rc();

  /*Open Sigfox library */
  error = st_owley_open(sfx_rc);

  /* Init OwleyInfo capabilities table (redundant: Cm0 is supposed to have done it already) */
  OwleyInfo_Init();

  SigfoxRegionInfo = OwleyInfo_GetPtr();
  if (SigfoxRegionInfo->Region == 0)
  {
    APP_PRINTF("error: At least one region shall be defined : RC1 to RC7 \n\r");
    while (1) {} /* At least one region shall be defined */
  }

  /* Register GetBatteryLevel and GetTemperatureLevel functions */
  Owley_Register(&OwleyCallbacks);
  /* USER CODE BEGIN Sigfox_Init_ErrorCheck */
  if (1U == E2P_Read_AtEcho())
  {
    if (error == SFX_ERR_NONE)
    {
      APP_PPRINTF("\r\n\n\rOWLEY APPLICATION READY\n\r\n\r");
    }
    else
    {
      APP_PPRINTF("\r\n\n\rOWLEY APPLICATION ERROR: 0x%04X\n\r\n\r", error);
    }
  }
  /* USER CODE END Sigfox_Init_ErrorCheck */
  (void)error;

  /* Register Virtual-Com task then radio goes in Sleep/Stop mode waiting an AT cmd */
  UTIL_SEQ_RegTask(1 << CFG_SEQ_Task_Vcom, UTIL_SEQ_RFU, CMD_Process);

  /* USER CODE BEGIN Sigfox_Init_2 */
  /* Etat */
  Owley_State_Init();
  // Variables pour UL immédiat
  want_ul_immediate = 1;                    // Envoi immédiat
  want_ul_dl_flag  = OWLEY_REQUEST_DL;
  //
  error = Owley_Compute_Frequency();
  //
  UTIL_SEQ_RegTask(TASK_BIT(CFG_SEQ_Task_OwleyTx), UTIL_SEQ_RFU, OwleyTxTask);
  UTIL_TIMER_Create(&TxTimer, 0, UTIL_TIMER_ONESHOT, OnTxTimerEvt, NULL);
  UTIL_TIMER_SetPeriod(&TxTimer, OWLEY_UL_PERIOD_MS);
  /* Démarrer le cycle */
  UTIL_TIMER_Start(&TxTimer);
  /*premier envoi immédiat*/
  UTIL_SEQ_SetTask(TASK_BIT(CFG_SEQ_Task_OwleyTx), CFG_SEQ_Prio_0);
  /* USER CODE END Sigfox_Init_2 */
}
/* USER CODE BEGIN EF */

/* USER CODE END EF */

/* Private Functions Definition -----------------------------------------------*/
static sfx_error_t st_owley_open(sfx_rc_enum_t sfx_rc)
{
  /* USER CODE BEGIN st_owley_open_1 */

  /* USER CODE END st_owley_open_1 */
  sfx_u32 config_words[3] = {0};

  E2P_Read_ConfigWords(sfx_rc, config_words);

  sfx_error_t error = SFX_ERR_NONE;

  /*record RCZ*/
  switch (sfx_rc)
  {
    case SFX_RC1:
    {
      sfx_rc_t SgfxRc = RC1;
      error = OWLEY_API_open(&SgfxRc);

      break;
    }
    case SFX_RC2:
    {
      sfx_rc_t SgfxRc = RC2;

      error = OWLEY_API_open(&SgfxRc);

      if (error == SFX_ERR_NONE)
      {
        error = OWLEY_API_set_std_config(config_words, RC2_SET_STD_TIMER_ENABLE);
      }

      break;
    }
    case SFX_RC3A:
    {
      sfx_rc_t SgfxRc = RC3A;

      error = OWLEY_API_open(&SgfxRc);

      if (error == SFX_ERR_NONE)
      {
        error = OWLEY_API_set_std_config(config_words, NA);
      }
      break;
    }
    case SFX_RC3C:
    {
      sfx_rc_t SgfxRc = RC3C;

      error = OWLEY_API_open(&SgfxRc);

      if (error == SFX_ERR_NONE)
      {
        error = OWLEY_API_set_std_config(config_words, NA);
      }
      break;
    }
    case SFX_RC4:
    {
      sfx_rc_t SgfxRc = RC4;

      error = OWLEY_API_open(&SgfxRc);

      if (error == SFX_ERR_NONE)
      {
        error = OWLEY_API_set_std_config(config_words, RC4_SET_STD_TIMER_ENABLE);
      }
      break;
    }
    case SFX_RC5:
    {
      sfx_rc_t SgfxRc = RC5;

      error = OWLEY_API_open(&SgfxRc);

      if (error == SFX_ERR_NONE)
      {
        error = OWLEY_API_set_std_config(config_words, NA);
      }
      break;
    }
    case SFX_RC6:
    {
      sfx_rc_t SgfxRc = RC6;
      error = OWLEY_API_open(&SgfxRc);
      break;
    }
    case SFX_RC7:
    {
      sfx_rc_t SgfxRc = RC7;
      error = OWLEY_API_open(&SgfxRc);
      break;
    }
    /* USER CODE BEGIN st_owley_open_case */

    /* USER CODE END st_owley_open_case */
    default:
    {
      error = SFX_ERR_API_OPEN;
      break;
    }
  }

  return error;
  /* USER CODE BEGIN st_owley_open_2 */

  /* USER CODE END st_owley_open_2 */
}

/* La tâche exécutée par le sequencer */
static void OwleyTxTask(void)
{
  // sfx_error_t error = SFX_ERR_NONE;
  //
  if (Owley_State()->rescue_state){
	  APP_PPRINTF("*** STOP RESCUE  ***\r\n");
	  sfx_error_t error_cw = OWLEY_API_stop_continuous_transmission();
	  APP_PPRINTF("*** CW STOP: ERROR ***%d \r\n", error_cw);
	  //CW_StartIfRequested();
  }
  /* Envoi périodique toutes les 5 min, avec demande de DL */
  APP_PPRINTF("*** BOUCLE RUNNIG ***\r\n");
  //CW_StopIfRunning();
  Owley_Task_SendPeriodic(OWLEY_REQUEST_DL);
  // si on est en mode rescue, on (re)démarre le CW après l’UL */
  if (Owley_State()->rescue_state){
	  APP_PPRINTF("*** CW RUNNING : EMISSION ***\r\n");
	  sfx_error_t error_cw = OWLEY_API_start_loc_transmission(Owley_State()->freq_hz, /*CW*/ 15);
	  APP_PPRINTF("*** CW RUNNING : ERROR ***%d \r\n", error_cw);
  }
  //
  UTIL_TIMER_Start(&TxTimer);

}

/* Callback du timer -> poste la tâche */
static void OnTxTimerEvt(void *arg)
{
  UTIL_SEQ_SetTask(1 << CFG_SEQ_Task_OwleyTx, CFG_SEQ_Prio_0);
}

static void Owley_Task_SendPeriodic(sfx_bool dl_flag)
{
  //
  uint8_t frame[12];
  int sz = Owley_UL_Build_Periodic(frame, Owley_State());

  /* Affichage immédiat avec APP_PRINTF */
  APP_PPRINTF("UL: PAYLOAD=\r\n");
  for (int i = 0; i < sz; i++) {
	  APP_PPRINTF("%02X", frame[i]);
    if (i + 1 < sz) APP_PPRINTF(" ");
  }
  APP_PPRINTF("\r\n");

  Owley_Sigfox_Send(frame, (uint8_t)sz, dl_flag);

}

sfx_error_t Owley_Sigfox_Send(const uint8_t *data, uint8_t sz, sfx_bool dl_flag)
{

  sfx_u8 dl[8] = {0};
  const sfx_u8  tx_mode = 0;
  APP_PPRINTF("**** OWLEY SIGFOX SEND ***** \r\n");

  sfx_error_t err = OWLEY_API_send_frame((sfx_u8*)data,
                                         (sfx_u8)sz,
                                         dl,
                                         tx_mode,
                                         dl_flag);

  /* Si on a demandé un DL et que l’envoi s’est bien passé,on transmet le buffer DL à la couche appli. */
  if (err == SFX_ERR_NONE) {
      APP_PPRINTF("\r\nMESSAGE ENVOYE OK\n\r");
  } else {
      APP_PPRINTF("\r\nERREUR envoi : 0x%04X\n\r", err);
  }
  if ((dl_flag == (sfx_bool)1) && (err == SFX_ERR_NONE)) {
      /* Affichage du DL */
      APP_PPRINTF("Downlink reçu : ");
      for (int i = 0; i < sizeof(dl); i++) {
          APP_PPRINTF("%02X ", dl[i]);
      	  }
      APP_PPRINTF("\r\n");
      // Changement de conf ?
            switch (Owley_DL_Parse(dl, sizeof(dl))) {
              case OWLEY_RESCUE_START:
                if (!Owley_State()->rescue_state) {
                Owley_State()->rescue_state = 1;
                // Conf précédente n'est pas mode rescue. on envoie ACK car la conf a changé
              	APP_PPRINTF("Changement de conf RESCUE %d\r\n", Owley_State()->rescue_state);
              	UTIL_SEQ_SetTask(TASK_BIT(CFG_SEQ_Task_OwleyTx), CFG_SEQ_Prio_0);
                }
                break;
              case OWLEY_RESCUE_STOP:
                if (Owley_State()->rescue_state) {
                  Owley_State()->rescue_state = 0;
                  // Conf précédente n'est pas mode rescue. on envoie ACK car la conf a changé
                  APP_PPRINTF("Changement de conf RESCUE %d\r\n", Owley_State()->rescue_state);
                  UTIL_SEQ_SetTask(TASK_BIT(CFG_SEQ_Task_OwleyTx), CFG_SEQ_Prio_0);
                }
                break;
              default: break;
            }
  }
  return err;
}

static void CmdProcessNotify(void)
{
  /* USER CODE BEGIN CmdProcessNotify_1 */

  /* USER CODE END CmdProcessNotify_1 */
  UTIL_SEQ_SetTask(1 << CFG_SEQ_Task_Vcom, CFG_SEQ_Prio_0);
  /* USER CODE BEGIN CmdProcessNotify_2 */

  /* USER CODE END CmdProcessNotify_2 */
}

/* USER CODE BEGIN PrFD */

/* USER CODE END PrFD */
