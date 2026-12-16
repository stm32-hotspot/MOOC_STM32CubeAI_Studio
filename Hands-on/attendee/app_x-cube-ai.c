
/**
  ******************************************************************************
  * @file    app_x-cube-ai.c
  * @author  X-CUBE-AI C code generator
  * @brief   AI program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */

  /**
    * Description
    * v1.0: Minimum template to show how to use the Embedded Client API ST-AI 
    *
        */

#ifdef __cplusplus
 extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/

#if defined ( __ICCARM__ )
#define AI_RAM   _Pragma("location=\"AI_RAM\"")
#elif defined ( __CC_ARM ) || ( __GNUC__ )
#define AI_RAM   __attribute__((section(".AI_RAM")))
#endif

/* System headers */
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <inttypes.h>
#include <string.h>
#include "app_x-cube-ai.h"
#include "bsp_ai.h"

#include "stai.h"



/* USER CODE BEGIN includes */

#include "iks4a1_motion_sensors.h"
#include "iks4a1_motion_sensors_ex.h"

/* USER CODE END includes */

/* IO buffers ----------------------------------------------------------------*/


/* Input defs ----------------------------------------------------------------*/
#include "aiTestUtility.h"
/**
STAI_ALIGNED(32) static uint8_t data_in_1[STAI_NETWORK_IN_1_SIZE_BYTES];

// Array to store the data of the input tensor
stai_ptr data_ins[] = {
  data_in_1
}; 
*/

volatile uint32_t sensorDataReady;  /* sensor EXTI callback flag */

/* Output defs ----------------------------------------------------------------*/

/**
STAI_ALIGNED(32) 
static uint8_t data_out_1[STAI_NETWORK_OUT_1_SIZE_BYTES];

// c-array to store the data of the output tensor
stai_ptr data_outs[] = {
  data_out_1
}; 
*/




/* Global byte buffer to save instantiated C-model network context */
STAI_NETWORK_CONTEXT_DECLARE(network_context, STAI_NETWORK_CONTEXT_SIZE)

/* Activations buffers -------------------------------------------------------*/
STAI_ALIGNED(32) 
AI_RAM 
static uint8_t RAM[STAI_NETWORK_ACTIVATION_1_SIZE_BYTES];


/* Global c-array to handle the activations buffer */
stai_ptr data_activations[] = { RAM };

STAI_ALIGNED(32) static uint8_t states_1[4];
stai_ptr data_states[] = {
    states_1
};




/* Entry points --------------------------------------------------------------*/

/* Array of pointer to manage the model's input/output tensors */
static stai_size in_length, out_length;
static stai_ptr stai_input[STAI_NETWORK_IN_NUM];
static stai_ptr stai_output[STAI_NETWORK_OUT_NUM];


/* 
 * Bootstrap
 */
int aiInit(void) {
  stai_return_code ret_code;
  
  /* 1: Initialize runtime library */
  ret_code = stai_runtime_init();
  
  /* 2: Initialize network model context */
  ret_code = user_stai_network_init(network_context);
  /* 3: Set network activations buffers */
  ret_code = stai_network_set_activations(network_context, data_activations, STAI_NETWORK_ACTIVATIONS_NUM);
  

  /* 4: Update the AI input/output buffers */
  /** Set network input/output buffers 
    * If the model uses no-inputs-allocation or no-outputs-allocation, the addresses of the input/output buffers
    * must be set before running the inference.
    * See https://stedgeai-dc.com/assets/embedded-docs/embedded_client_stai_api.html#ref_api_set_io
    * for more details
    */

  // current model uses allocate-inputs, use this part to overwrite the addresses of the input buffers
  /**
  ret_code = stai_network_set_inputs(network_context, data_ins, STAI_NETWORK_IN_NUM);
   */
  // current model uses allocate-outputs, use this part to overwrite the addresses of the output buffers
  /** 
  ret_code = stai_network_set_outputs(network_context, data_outs, STAI_NETWORK_OUT_NUM);
   */

  ret_code = stai_network_get_inputs(network_context, stai_input, &in_length);
  
  ret_code = stai_network_get_outputs(network_context, stai_output, &out_length);
  
  return ret_code;
}

int aiDeinit(void) {
  stai_return_code ret_code;

  /* 1: Deinitialize network model context */
  ret_code = stai_network_deinit(network_context);
  
  /* 2: Deinitialize runtime library */
  ret_code = stai_runtime_deinit();

  return ret_code;
}

/* 
 * Run inference
 */
stai_return_code aiRun()
{

  stai_return_code ret_code;

  /* Perform the inference */
  ret_code = stai_network_run(network_context, STAI_MODE_SYNC);
  if (ret_code != STAI_SUCCESS)
  {
      ret_code = stai_network_get_error(network_context);
      LC_PRINT("Inference failed with error code %s\r\n", stai_get_return_code_name(ret_code));
  };
  /* End of inference */

  return ret_code;
}


int acquire_and_process_data()
{
  /* USER CODE BEGIN acquire_and_process_data */

  uint32_t i=0;
  IKS4A1_MOTION_SENSOR_Axes_t axes;
  float *buf_in = (float *)stai_input[0];
  const float scale = 1.0f / 4000.0f;

  while (i + 2 < STAI_NETWORK_IN_1_SIZE)
  {
    if (sensorDataReady != RESET)
    {
      sensorDataReady = RESET;

      IKS4A1_MOTION_SENSOR_GetAxes(IKS4A1_LSM6DSV16X_0,MOTION_ACCELERO,&axes);

      buf_in[i]     = (float)axes.x * scale;  /* Preprocessing -> [-1,1] normalization, Acc FS = 4000 mg */
      buf_in[i + 1] = (float)axes.y * scale;
      buf_in[i + 2] = (float)axes.z * scale;
      i += 3;
      //LC_PRINT("%d\t%d\t%d\r\n",(int)axes.x,(int)axes.y,(int)axes.z);
    }
  }


  return 0;

  /* USER CODE END acquire_and_process_data */
}


int post_process()
{

  float *out = (float *)stai_output[0];
  const char* activities[STAI_NETWORK_OUT_1_SIZE] = { "stationary", "walking", "running" };

  /* Print out class probability */
  LC_PRINT("\r\nC1: %.2f\tC2: %.2f\tC3: %.2f\r\n\n", (float)out[0], (float)out[1], (float)out[2]);

  /* argmax */
  float max_value = out[0];
  uint32_t max_index = 0;
  for (uint32_t i = 1; i < STAI_NETWORK_OUT_1_SIZE; i++)
  {
	if (out[i] > max_value)
	{
	  max_value = out[i];
	  max_index = i;
	}
  }

  /* Print out class name */
  LC_PRINT("%s\r\n", activities[max_index]);

  HAL_GPIO_WritePin(GPIOA,GPIO_PIN_5,GPIO_PIN_SET);
  HAL_Delay(100);
  HAL_GPIO_WritePin(GPIOA,GPIO_PIN_5,GPIO_PIN_RESET);

  return 0;
  /* USER CODE END post_process */
}



/* 
 * Example of main loop function
 */
void main_loop() {
  /* USER CODE BEGIN main_loop */
  while (1) {
    /* 1 - Acquire, pre-process and fill the input buffers */
    acquire_and_process_data();

    /* 2 - Call inference engine */
    aiRun();

    /* 3 - Post-process the predictions */
    post_process();
  }
  /* USER CODE END main_loop */
}


void MEMS_Init(void)
{
  IKS4A1_MOTION_SENSOR_AxesRaw_t axes;

  IKS4A1_MOTION_SENSOR_Init(IKS4A1_LSM6DSV16X_0,MOTION_ACCELERO|MOTION_GYRO);
  IKS4A1_MOTION_SENSOR_DRDY_Enable_Interrupt(IKS4A1_LSM6DSV16X_0,MOTION_ACCELERO,IKS4A1_MOTION_SENSOR_INT1_PIN);
  IKS4A1_MOTION_SENSOR_SetOutputDataRate(IKS4A1_LSM6DSV16X_0,MOTION_ACCELERO|MOTION_GYRO,30.0f);  /* 30 Hz */
  IKS4A1_MOTION_SENSOR_SetFullScale(IKS4A1_LSM6DSV16X_0,MOTION_ACCELERO,4);  /* [-4g; +4g] */
  IKS4A1_MOTION_SENSOR_GetAxesRaw(IKS4A1_LSM6DSV16X_0,MOTION_ACCELERO,&axes);
}

void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{

  switch (GPIO_Pin)
  {
    case GPIO_PIN_4:
	  sensorDataReady = SET;
	  break;
	default:
	  break;
  }
}


/* Entry points --------------------------------------------------------------*/


void STM32CubeAI_Studio_AI_Init(void)
{
    MX_UARTx_Init();
    aiInit();  
    /* USER CODE BEGIN init */
    MEMS_Init();
    /* USER CODE END init */
}

void STM32CubeAI_Studio_AI_Process(void)
{
    main_loop();
} 

void STM32CubeAI_Studio_AI_Deinit(void)
{
    aiDeinit();
} 





#ifdef __cplusplus
}
#endif
