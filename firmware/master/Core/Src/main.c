/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2025 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "nrf24l01.h"
#include "str_queue.h"
#include "str_parser.h"
#include "esp8266_command.h"
#include "esp8266_logic.h"
#include "esp8266_signal.h"
#include "esp8266_signal_queue.h"
#include "webpage.h"
#include <ctype.h>
#include "protocol.h"
#include "i2c_lcd.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */
typedef enum {
    NO_REQUEST = -1,
    WEBPAGE = 0,
    FAVICON,
    FARM_HANDSHAKE,
    FETCH,
}esp_req_data;

typedef enum {
    NO_REQ_FROM_SERVER = -1,
    START_PUMP = 0,
    STOP_PUMP,
    GET_DATA,
}server_req;

typedef enum{
    operation_fail = 0,
    operation_success,
    operation_no_response,
    operation_timeout,
}operation_result;
/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
I2C_HandleTypeDef hi2c1;

SPI_HandleTypeDef hspi1;

TIM_HandleTypeDef htim2;
TIM_HandleTypeDef htim3;

UART_HandleTypeDef huart1;
DMA_HandleTypeDef hdma_usart1_rx;

/* USER CODE BEGIN PV */

uint8_t uart_rx_buffer[UART_RX_BUFFER_SIZE];
uint8_t busy_flag;
uint16_t uart_rx_data_length;
string_queue uart_str_queue;
string_queue cmd_q;
char main_buffer[UART_RX_BUFFER_SIZE];
char lines[MAX_LINES][MAX_LINE_LEN];
esp8266_signal_queue esp8266_sig_queue;
char link_id[2];
esp_req_data requested_data = 0;
nrf24l01_device radio_master;
master_packet m_pkt;
slave_packet s_pkt;
volatile uint8_t tx_data_sent = 0;
volatile uint8_t max_retrasmitted = 0;
uint8_t tx_payload[MASTER_PACKET_SIZE] = {0};
uint8_t rx_payload[SLAVE_PACKET_SIZE] = {0};
uint8_t tcp_payload[SLAVE_PACKET_SIZE] = {0};
uint8_t connected_to_server = 0;
uint8_t refresh = 0;
I2C_LCD_HandleTypeDef lcd1602= {
        .hi2c = &hi2c1,
        .address = 0x27  << 1,
};
server_req request_from_server = NO_REQ_FROM_SERVER;

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_DMA_Init(void);
static void MX_SPI1_Init(void);
static void MX_TIM2_Init(void);
static void MX_USART1_UART_Init(void);
static void MX_I2C1_Init(void);
static void MX_TIM3_Init(void);
/* USER CODE BEGIN PFP */
int parseWifiCredentials(const char* input, char* ssid_buf, char* pass_buf, int buf_size);
int parseServerInfo(const char* input, char* ip_buf, int ip_buf_size, char* port_buf, int port_buf_size);
operation_result send_get_status_request();
operation_result send_motor_request(motor_param param);
operation_result send_measure_request();

operation_result send_get_status_request(){
  max_retrasmitted = 0;
  assemble_master_packet(&m_pkt, get_status, 0);
  serialize_master_packet(&m_pkt, tx_payload);
  nrf24l01_write_tx_payload(&radio_master, tx_payload, MASTER_PACKET_SIZE);
  nrf24l01_transmit(&radio_master);
  while (max_retrasmitted==0 && tx_data_sent == 0);
  return max_retrasmitted?operation_success:operation_fail;
}

operation_result send_motor_request(motor_param param){
  max_retrasmitted = 0;

  /* send motor request to slave */
  assemble_master_packet(&m_pkt, motor, param);
  serialize_master_packet(&m_pkt, tx_payload);
  nrf24l01_write_tx_payload(&radio_master, tx_payload, MASTER_PACKET_SIZE);
  nrf24l01_transmit(&radio_master);
  HAL_Delay(100);

  /* wait for slave process the request */
  /* 10 second timeout */
  uint32_t timeout = 100;
  do {
    /* the slave didn't reponse, cancel the request => operation fail to execute */
    if (max_retrasmitted){
      s_pkt.status = error;
      return operation_no_response;
    }

    /* the slave couldn't handle the request in time => operation fail to execute */
    if (timeout == 0){
      s_pkt.status = error;
      return operation_timeout;
    }

    send_get_status_request();
    HAL_Delay(100);
    timeout -= 1;
  }
  while (s_pkt.status == processing);

  /* return the operation result */
  return (s_pkt.status == success)?operation_success:operation_fail;
}

operation_result send_measure_request(){
  max_retrasmitted = 0;

  /* send motor request to slave */
  assemble_master_packet(&m_pkt, measure, 0);
  serialize_master_packet(&m_pkt, tx_payload);
  nrf24l01_write_tx_payload(&radio_master, tx_payload, MASTER_PACKET_SIZE);
  nrf24l01_transmit(&radio_master);
  HAL_Delay(100);

  /* wait for slave process the request */
  /* 1 second timeout */
  uint32_t timeout = 10;
  do {
    /* the slave didn't reponse, cancel the request => operation fail to execute */
    if (max_retrasmitted){
      s_pkt.status = error;
      return operation_no_response;
    }

    /* the slave couldn't handle the request in time => operation fail to execute */
    if (timeout == 0){
      s_pkt.status = error;
      return operation_timeout;
    }

    send_get_status_request();
    HAL_Delay(100);
    timeout -= 1;
  }
  while (s_pkt.status == processing);


  /* return the operation result */
  return (s_pkt.status == success)?operation_success:operation_fail;
}

void float_to_string(float v, char *buf) {
  int int_part = (int)v;
  int frac = (int)((v - int_part) * 100); // 2 decimal places
  if (frac < 0) frac = -frac;
  sprintf(buf, "%d.%02d", int_part, frac);
}

void lcd_show_info(){
  lcd_clear(&lcd1602);
  static char temp_str[5];
  static char humid_str[5];
  static char moist_str[5];
  static char p_on[] = "ON ";
  static char p_off[] =  "OFF";

  float_to_string(s_pkt.temperature, temp_str);
  float_to_string(s_pkt.humidity, humid_str);
  float_to_string(s_pkt.moisture, moist_str);

  lcd_gotoxy(&lcd1602, 0 ,0);
  lcd_puts(&lcd1602, "T: ");
  lcd_gotoxy(&lcd1602, 9, 0);
  lcd_puts(&lcd1602, "H: ");
  lcd_gotoxy(&lcd1602, 0 ,1);
  lcd_puts(&lcd1602, "M: ");
  lcd_gotoxy(&lcd1602, 9, 1);
  lcd_puts(&lcd1602, "P: ");

  lcd_gotoxy(&lcd1602, 2, 0);
  lcd_puts(&lcd1602, temp_str);
  lcd_gotoxy(&lcd1602, 11, 0);
  lcd_puts(&lcd1602, humid_str);
  lcd_gotoxy(&lcd1602, 2, 1);
  lcd_puts(&lcd1602, moist_str);
  lcd_gotoxy(&lcd1602, 11, 1);
  lcd_puts(&lcd1602, s_pkt.motor_status?p_on:p_off);
}

void lcd_show_processing(){
  lcd_clear(&lcd1602);
  lcd_gotoxy(&lcd1602, 0, 0);
  lcd_puts(&lcd1602, "Proccessing...");
}

void lcd_show_no_response(){
  lcd_clear(&lcd1602);
  lcd_gotoxy(&lcd1602, 0, 0);
  lcd_puts(&lcd1602, "No response");
  lcd_gotoxy(&lcd1602, 0, 1);
  lcd_puts(&lcd1602, "from slave");
}

void lcd_show_error(){
  lcd_clear(&lcd1602);
  lcd_gotoxy(&lcd1602, 0, 0);
  lcd_puts(&lcd1602, "Error!");
};

void lcd_show_timeout(){
  lcd_clear(&lcd1602);
  lcd_gotoxy(&lcd1602, 0, 0);
  lcd_puts(&lcd1602, "Timeout!");
}

void lcd_show_operation_result(operation_result op_r){
  switch (op_r) {
    case operation_fail:
      lcd_show_error();
      break;
    case operation_success:
      lcd_show_info();
      break;
    case operation_timeout:
      lcd_show_timeout();
      break;
    case operation_no_response:
      lcd_show_no_response();
      break;
    default:
      break;
      return;
  }
}
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_DMA_Init();
  MX_SPI1_Init();
  MX_TIM2_Init();
  MX_USART1_UART_Init();
  MX_I2C1_Init();
  MX_TIM3_Init();
  /* USER CODE BEGIN 2 */

  HAL_Delay(2000);

  /* lcd1602 initializing sequence */
  lcd_init(&lcd1602);
  lcd_clear(&lcd1602);

  /* nrf24l01 initializing sequence */
  radio_master = nrf24l01_get_default_config();
  radio_master.spi = &hspi1;
  radio_master.ce_port = GPIOA;
  radio_master.ce_pin = GPIO_PIN_2;
  radio_master.csn_port = GPIOA;
  radio_master.csn_pin = GPIO_PIN_4;
  radio_master.irq_port = GPIOA;
  radio_master.irq_pin = GPIO_PIN_3;
  radio_master.timer = &htim2;
  radio_master.primary_rx = 0;
  radio_master.auto_retransmit_delay = nrf24l01_auto_retransmit_delay_4000us;
  radio_master.auto_retransmit_count = nrf24l01_auto_retransmit_count_15;
  radio_master.data_pipe[0].nrf24l01_data_pipe_payload_width = SLAVE_PACKET_SIZE;
  nrf24l01_init(&radio_master);
  nrf24l01_power_up(&radio_master);
  nrf24l01_activate_extra_features(&radio_master);
  nrf24l01_payload_with_ack(&radio_master , 1);
  nrf24l01_dynamic_payload_length(&radio_master, 1);
  nrf24l01_data_pipe_dynamic_payload_length(&radio_master, 0, 1);
  nrf24l01_flush_rx(&radio_master);
  nrf24l01_flush_tx(&radio_master);
  nrf24l01_clear_interrupt_flag(&radio_master, nrf24l01_maximum_retransmitted);
  nrf24l01_clear_interrupt_flag(&radio_master, nrf24l01_irq_rx_data_ready);
  nrf24l01_clear_interrupt_flag(&radio_master, nrf24l01_irq_tx_data_sent);

  /* reset uart buffer and main buffer */
  memset(uart_rx_buffer, 0 , UART_RX_BUFFER_SIZE);
  memset(main_buffer, 0, UART_RX_BUFFER_SIZE);

  /* init uart str queue and cmd str queue */
  string_queue_init(&uart_str_queue, STRING_QUEUE_SIZE);
  string_queue_init(&cmd_q, STRING_QUEUE_SIZE);
  esp8266_signal_queue_init(&esp8266_sig_queue, 100);
  esp8266_init(&huart1);

  /* esp initializing sequence */
  esp8266_at(&cmd_q);
  esp8266_at_cipmux(&cmd_q, 1);
  esp8266_at_cwmode(&cmd_q, "3");
  esp8266_at_cipserver(&cmd_q, 1, 80);

  /* start receiving data from uart */
  HAL_UARTEx_ReceiveToIdle_DMA(&huart1, uart_rx_buffer, UART_RX_BUFFER_SIZE);

  HAL_TIM_Base_Start_IT(&htim3);

  HAL_GPIO_WritePin(LED_GPIO_Port, LED_Pin, GPIO_PIN_RESET); // turn on led indicates initialization is done.

  /* debug */
//  int status = send_measure_request();
//  status = send_get_status_request();
  /* debug */

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
    while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */

    /*--------------------------ESP POILING SEQUENCE--------------------------*/
    if (uart_str_queue.is_empty != 1){

      /*-------------------------CRITICAL SECTION------------------------------*/
      CLEAR_BIT(USART1->CR1, USART_CR1_IDLEIE);
      string_queue_read(&uart_str_queue, main_buffer);
      SET_BIT(USART1->CR1, USART_CR1_IDLEIE);
      /*-------------------------CRITICAL SECTION------------------------------*/

      /* string parser */
      int count = split_lines(main_buffer, lines);
      for (int i = 0 ;i < count;i ++){
        esp8266_signal esp8266Signal = parse_line(lines[i]);
        esp8266_signal_queue_add(&esp8266_sig_queue, &esp8266Signal);
        esp8266_signal_free(&esp8266Signal);
      }

      /* logic processing */
      while (!esp8266_signal_queue_is_empty(&esp8266_sig_queue)){
        process_esp8266_signal(&esp8266_sig_queue);
      }
    }

    /* call this function in the main loop to be able to send commands */
    esp8266_command_polling(&cmd_q, &busy_flag);
    /*--------------------------ESP POLLING SEQUENCE--------------------------*/

    /*--------------------------NRF24L01 POLLING SEQUENCE---------------------*/
    if (request_from_server != NO_REQ_FROM_SERVER){
      lcd_show_processing();
      switch (request_from_server) {
        case START_PUMP:{
          operation_result op_r = send_motor_request(motor_on);
          lcd_show_operation_result(op_r);
          // send op_r to server over tcp
          if (connected_to_server){
            serialize_slave_packet(&s_pkt, tcp_payload);
            esp8266_at_cipsend(&cmd_q, "4", SLAVE_PACKET_SIZE);
          }
          break;
        }
        case STOP_PUMP:{
          operation_result op_r = send_motor_request(motor_off);
          lcd_show_operation_result(op_r);
          // send op_r to server over tcp
          if (connected_to_server){
            serialize_slave_packet(&s_pkt, tcp_payload);
            esp8266_at_cipsend(&cmd_q, "4", SLAVE_PACKET_SIZE);
          }
          break;
        }
        case GET_DATA:{
          lcd_show_operation_result(send_measure_request());
          if (connected_to_server){
            serialize_slave_packet(&s_pkt, tcp_payload);
            esp8266_at_cipsend(&cmd_q, "4", SLAVE_PACKET_SIZE);
          }
          break;
        }
        default:
          break;
      }
      request_from_server = NO_REQ_FROM_SERVER;
    }

    /* refresh sensor data every 1 sec */
    if (refresh){
      lcd_show_operation_result(send_measure_request());
      refresh = 0;
    }
  }
    /*--------------------------NRF24L01 POLLING SEQUENCE---------------------*/

  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.HSEPredivValue = RCC_HSE_PREDIV_DIV1;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL9;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief I2C1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_I2C1_Init(void)
{

  /* USER CODE BEGIN I2C1_Init 0 */

  /* USER CODE END I2C1_Init 0 */

  /* USER CODE BEGIN I2C1_Init 1 */

  /* USER CODE END I2C1_Init 1 */
  hi2c1.Instance = I2C1;
  hi2c1.Init.ClockSpeed = 100000;
  hi2c1.Init.DutyCycle = I2C_DUTYCYCLE_2;
  hi2c1.Init.OwnAddress1 = 0;
  hi2c1.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
  hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
  hi2c1.Init.OwnAddress2 = 0;
  hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
  hi2c1.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
  if (HAL_I2C_Init(&hi2c1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN I2C1_Init 2 */

  /* USER CODE END I2C1_Init 2 */

}

/**
  * @brief SPI1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_SPI1_Init(void)
{

  /* USER CODE BEGIN SPI1_Init 0 */

  /* USER CODE END SPI1_Init 0 */

  /* USER CODE BEGIN SPI1_Init 1 */

  /* USER CODE END SPI1_Init 1 */
  /* SPI1 parameter configuration*/
  hspi1.Instance = SPI1;
  hspi1.Init.Mode = SPI_MODE_MASTER;
  hspi1.Init.Direction = SPI_DIRECTION_2LINES;
  hspi1.Init.DataSize = SPI_DATASIZE_8BIT;
  hspi1.Init.CLKPolarity = SPI_POLARITY_LOW;
  hspi1.Init.CLKPhase = SPI_PHASE_1EDGE;
  hspi1.Init.NSS = SPI_NSS_SOFT;
  hspi1.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_16;
  hspi1.Init.FirstBit = SPI_FIRSTBIT_MSB;
  hspi1.Init.TIMode = SPI_TIMODE_DISABLE;
  hspi1.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;
  hspi1.Init.CRCPolynomial = 10;
  if (HAL_SPI_Init(&hspi1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN SPI1_Init 2 */

  /* USER CODE END SPI1_Init 2 */

}

/**
  * @brief TIM2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM2_Init(void)
{

  /* USER CODE BEGIN TIM2_Init 0 */

  /* USER CODE END TIM2_Init 0 */

  TIM_ClockConfigTypeDef sClockSourceConfig = {0};
  TIM_MasterConfigTypeDef sMasterConfig = {0};

  /* USER CODE BEGIN TIM2_Init 1 */

  /* USER CODE END TIM2_Init 1 */
  htim2.Instance = TIM2;
  htim2.Init.Prescaler = 71;
  htim2.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim2.Init.Period = 65535;
  htim2.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim2.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_Base_Init(&htim2) != HAL_OK)
  {
    Error_Handler();
  }
  sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
  if (HAL_TIM_ConfigClockSource(&htim2, &sClockSourceConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim2, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM2_Init 2 */

  /* USER CODE END TIM2_Init 2 */

}

/**
  * @brief TIM3 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM3_Init(void)
{

  /* USER CODE BEGIN TIM3_Init 0 */

  /* USER CODE END TIM3_Init 0 */

  TIM_ClockConfigTypeDef sClockSourceConfig = {0};
  TIM_MasterConfigTypeDef sMasterConfig = {0};

  /* USER CODE BEGIN TIM3_Init 1 */

  /* USER CODE END TIM3_Init 1 */
  htim3.Instance = TIM3;
  htim3.Init.Prescaler = 62499;
  htim3.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim3.Init.Period = 1151;
  htim3.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim3.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_Base_Init(&htim3) != HAL_OK)
  {
    Error_Handler();
  }
  sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
  if (HAL_TIM_ConfigClockSource(&htim3, &sClockSourceConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim3, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM3_Init 2 */

  /* USER CODE END TIM3_Init 2 */

}

/**
  * @brief USART1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART1_UART_Init(void)
{

  /* USER CODE BEGIN USART1_Init 0 */

  /* USER CODE END USART1_Init 0 */

  /* USER CODE BEGIN USART1_Init 1 */

  /* USER CODE END USART1_Init 1 */
  huart1.Instance = USART1;
  huart1.Init.BaudRate = 115200;
  huart1.Init.WordLength = UART_WORDLENGTH_8B;
  huart1.Init.StopBits = UART_STOPBITS_1;
  huart1.Init.Parity = UART_PARITY_NONE;
  huart1.Init.Mode = UART_MODE_TX_RX;
  huart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart1.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART1_Init 2 */

  /* USER CODE END USART1_Init 2 */

}

/**
  * Enable DMA controller clock
  */
static void MX_DMA_Init(void)
{

  /* DMA controller clock enable */
  __HAL_RCC_DMA1_CLK_ENABLE();

  /* DMA interrupt init */
  /* DMA1_Channel5_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(DMA1_Channel5_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(DMA1_Channel5_IRQn);

}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  /* USER CODE BEGIN MX_GPIO_Init_1 */

  /* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOD_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(LED_GPIO_Port, LED_Pin, GPIO_PIN_SET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOA, NRF24L01_CE_Pin|NRF24L01_CSN_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin : LED_Pin */
  GPIO_InitStruct.Pin = LED_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(LED_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pins : BUTTON_LEFT_Pin BUTTON_RIGHT_Pin NRF24L01_IRQ_Pin */
  GPIO_InitStruct.Pin = BUTTON_LEFT_Pin|BUTTON_RIGHT_Pin|NRF24L01_IRQ_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_FALLING;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pins : NRF24L01_CE_Pin NRF24L01_CSN_Pin */
  GPIO_InitStruct.Pin = NRF24L01_CE_Pin|NRF24L01_CSN_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /* EXTI interrupt init*/
  HAL_NVIC_SetPriority(EXTI0_IRQn, 1, 0);
  HAL_NVIC_EnableIRQ(EXTI0_IRQn);

  HAL_NVIC_SetPriority(EXTI1_IRQn, 1, 0);
  HAL_NVIC_EnableIRQ(EXTI1_IRQn);

  HAL_NVIC_SetPriority(EXTI3_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(EXTI3_IRQn);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */
void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef *huart, uint16_t Size)
{
// Check if the event is from the UART connected to the ESP-01
  if (huart->Instance == USART1)
  {
    // 1. Get the actual length of the received data
    uart_rx_data_length = Size;

    // 2. Copy the received data to a processing buffer
    // (This step is important because the RxBuffer is immediately re-armed for DMA)
    if (uart_str_queue.is_full == 0){
      string_queue_add(&uart_str_queue, (char*)uart_rx_buffer);
    }

    // 3. Reset the temporary uart rx buffer
    memset(uart_rx_buffer, 0 , uart_rx_data_length);

    // 5. RE-ARM the DMA for the next reception
    // This is mandatory in Normal DMA mode after an IDLE event to listen for the next string.
    if (HAL_UARTEx_ReceiveToIdle_DMA(&huart1, uart_rx_buffer, UART_RX_BUFFER_SIZE) != HAL_OK)
    {
      // Handle error
    }
  }
}

void handle_at_response_ok(esp8266_signal * sig){
  busy_flag = 0;
}

void handle_at_response_error(esp8266_signal * sig){
  busy_flag = 0;
  requested_data = NO_REQUEST;
}

void handle_at_response_send_ok(esp8266_signal * sig) {
  busy_flag = 0;
}

void handle_esp_report_ipd_packet(esp8266_signal * sig) {
  if (strstr(sig->parameters.array[2], "GET / HTTP/1.1") != 0){
    esp8266_at_cipsend(&cmd_q, sig->parameters.array[0], strlen(http_header) + CONFIG_PAGE_SIZE);
    strcpy(link_id, sig->parameters.array[0]) ;
    requested_data = WEBPAGE;
  }
  else if (strstr(sig->parameters.array[2], "GET /favicon.ico HTTP/1.1") != 0){
    esp8266_at_cipsend(&cmd_q, sig->parameters.array[0], strlen(http_header) + FAVICON_SIZE);
    strcpy(link_id, sig->parameters.array[0]) ;
    requested_data = FAVICON;
  }
  else if (strstr(sig->parameters.array[2], "SSID") != 0){
    char ssid[30] = {0};
    char password[30] = {0};
    if (parseWifiCredentials(sig->parameters.array[2], ssid, password, 30)){
      esp8266_at_cwjap(&cmd_q, ssid, password);
    }
  }
  else if (strstr(sig->parameters.array[2], "SERVER") != 0){
    char server[30] = {0};
    char port[10] = {0};
    if (parseServerInfo(sig->parameters.array[2], server, 30, port, 10)){
      esp8266_at_cipstart(&cmd_q, "4", "TCP", server, port);
      esp8266_at_cipsend(&cmd_q, "4", strlen("FARM CONNECT"));
      requested_data = FARM_HANDSHAKE;
      connected_to_server = 1;
    }
  }
  else if (strstr(sig->parameters.array[2], "START PUMP") != 0){
    // todo: handle this request from server
    request_from_server = START_PUMP;
    requested_data = FETCH;
  }
  else if (strstr(sig->parameters.array[2], "STOP PUMP") != 0){
    // todo: handle this request from server
    request_from_server = STOP_PUMP;
    requested_data = FETCH;
  }
  else if (strstr(sig->parameters.array[2], "FETCH") != 0){
    // todo: handle this request from server
    request_from_server = GET_DATA;
    requested_data = FETCH;
  }
}

void handle_esp_report_waiting_data(esp8266_signal * sig) {
  switch (requested_data) {
    case WEBPAGE:
      HAL_UART_Transmit(esp8266_uart, (uint8_t *)http_header, strlen(http_header), 1000);
      HAL_UART_Transmit(esp8266_uart, config_page, CONFIG_PAGE_SIZE, 1000);
      busy_flag = 1;
      esp8266_at_cipclose(&cmd_q, link_id) ;
      break;
    case FAVICON:
      HAL_UART_Transmit(esp8266_uart, (uint8_t *)http_header, strlen(http_header), 1000);
      HAL_UART_Transmit(esp8266_uart, favicon, FAVICON_SIZE, 1000);
      busy_flag = 1;
      esp8266_at_cipclose(&cmd_q, link_id) ;
      break;
    case FARM_HANDSHAKE:
      HAL_UART_Transmit(esp8266_uart, (uint8_t *)"FARM CONNECT", strlen("FARM CONNECT"), 1000)  ;
      busy_flag = 1;
      break;
    case FETCH:
      HAL_UART_Transmit(esp8266_uart, tcp_payload, SLAVE_PACKET_SIZE, 1000);
      busy_flag = 1;
      break;
    default:
      return;
  }
  requested_data = NO_REQUEST;
}

void handle_esp_report_other(esp8266_signal * sig){
  if (strstr(sig->parameters.array[0], "SSID") != 0)  {
    char ssid[30] = {0};
    char password[30] = {0};
    if (parseWifiCredentials(sig->parameters.array[0], ssid, password, 30)){
      esp8266_at_cwjap(&cmd_q, ssid, password);
    }
  }
  else if (strstr(sig->parameters.array[0], "SERVER") != 0){
    char server[30] = {0};
    char port[10] = {0};
    if (parseServerInfo(sig->parameters.array[0], server, 30, port, 10)){
      esp8266_at_cipstart(&cmd_q, "4", "TCP", server, port);
      esp8266_at_cipsend(&cmd_q, "4", strlen("FARM CONNECT"));
      requested_data = FARM_HANDSHAKE;
      connected_to_server = 1;
    }
  }
}

int parseWifiCredentials(const char* input, char* ssid_buf, char* pass_buf, int buf_size) {
  // Clear output buffers
  memset(ssid_buf, 0, buf_size);
  memset(pass_buf, 0, buf_size);

  // 1. Find the start of the SSID value
  // We look for the key "SSID:"
  const char* ssid_key = "SSID:";
  const char* p_ssid_start = strstr(input, ssid_key);

  if (p_ssid_start == NULL) {
    return 0; // SSID key not found
  }

  // Move the pointer past the key to the beginning of the actual SSID value
  p_ssid_start += strlen(ssid_key);

  // 2. Find the end of the SSID value (the semicolon)
  const char* p_ssid_end = strchr(p_ssid_start, ';');

  if (p_ssid_end == NULL) {
    return 0; // Delimiter not found
  }

  // 3. Calculate SSID length and copy it
  int ssid_len = p_ssid_end - p_ssid_start;
  if (ssid_len >= buf_size) {
    return 0; // Buffer overflow prevention
  }

  // Copy the SSID value into the buffer
  strncpy(ssid_buf, p_ssid_start, ssid_len);
  ssid_buf[ssid_len] = '\0'; // Ensure the string is null-terminated

  // 4. Find the start of the PASSWORD value
  // We look for the key "PASSWORD:"
  const char* pass_key = "PASSWORD:";

  // We search from p_ssid_end to ensure we are looking *after* the SSID part
  const char* p_pass_start = strstr(p_ssid_end, pass_key);

  if (p_pass_start == NULL) {
    return 0; // PASSWORD key not found
  }

  // Move the pointer past the key to the beginning of the actual password value
  p_pass_start += strlen(pass_key);

  // 5. Calculate PASSWORD length and copy it
  // The password value is assumed to go to the end of the string
  int pass_len = strlen(p_pass_start);
  if (pass_len >= buf_size) {
    return 0; // Buffer overflow prevention
  }

  // Copy the password value into the buffer
  // strcpy is safe here because we've checked the length
  strcpy(pass_buf, p_pass_start);
  // strcpy already includes the null-terminator

  return 1; // Success
}

int parseServerInfo(const char* input, char* ip_buf, int ip_buf_size, char* port_buf, int port_buf_size) {
  // Initialize outputs
  memset(ip_buf, 0, ip_buf_size);
  memset(port_buf, 0, port_buf_size);

  // --- 1. Extract SERVER IP ---
  const char* server_key = "SERVER:";
  const char* p_ip_start = strstr(input, server_key);

  if (p_ip_start == NULL) {
    return 0; // SERVER key not found
  }

  // Move past "SERVER:"
  p_ip_start += strlen(server_key);

  // Skip any potential leading whitespace before the IP
  while (*p_ip_start == ' ') p_ip_start++;

  // Find the delimiter (semicolon) ending the IP
  const char* p_ip_end = strchr(p_ip_start, ';');
  if (p_ip_end == NULL) {
    return 0; // Delimiter missing
  }

  // Calculate length and Copy IP
  int ip_len = p_ip_end - p_ip_start;
  if (ip_len >= ip_buf_size) {
    return 0; // Buffer too small
  }
  strncpy(ip_buf, p_ip_start, ip_len);
  ip_buf[ip_len] = '\0'; // Null-terminate

  // --- 2. Extract PORT ---
  const char* port_key = "PORT:";
  // Search for PORT key starting from where the IP ended
  const char* p_port_start = strstr(p_ip_end, port_key);

  if (p_port_start == NULL) {
    return 0; // PORT key not found
  }

  // Move past "PORT:"
  p_port_start += strlen(port_key);

  // Skip leading whitespace for port
  while (*p_port_start == ' ') p_port_start++;

  // Find the end of the numeric port value
  const char* p_port_end = p_port_start;
  while (isdigit((unsigned char)*p_port_end)) {
    p_port_end++;
  }

  int port_len = p_port_end - p_port_start;
  if (port_len >= port_buf_size) {
    return 0; // Port buffer too small
  }

  strncpy(port_buf, p_port_start, port_len);
  port_buf[port_len] = '\0';

  return 1; // Success
}

void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin){
  if (GPIO_Pin == NRF24L01_IRQ_Pin) {
    static uint8_t status = 0;
    nrf24l01_read_register(&radio_master, STATUS, &status, 1);
    if (READ_BIT(status, MAX_RT)){
      nrf24l01_clear_interrupt_flag(&radio_master, nrf24l01_maximum_retransmitted);
      // handler maximum retransmitted case here
      max_retrasmitted = 1;
    }
    if (READ_BIT(status, RX_DR)){
      nrf24l01_clear_interrupt_flag(&radio_master, nrf24l01_irq_rx_data_ready);
      nrf24l01_read_rx_payload(&radio_master, rx_payload, SLAVE_PACKET_SIZE);
      deserialize_slave_packet(&s_pkt, rx_payload);
    }
    if (READ_BIT(status, TX_DS)){
      nrf24l01_clear_interrupt_flag(&radio_master, nrf24l01_irq_tx_data_sent);
      // handler tx data sent case here
      tx_data_sent = 1;
    }
  }
  else if (GPIO_Pin == BUTTON_ON_Pin){
    request_from_server = START_PUMP;
  }
  else if (GPIO_Pin == BUTTON_OFF_Pin){
    request_from_server = STOP_PUMP;
  }
}

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim){
  if (htim->Instance == htim3.Instance){
    refresh = 1;
    /* debug */
//    HAL_TIM_Base_Stop_IT(&htim3);
    /* debug */
  }
}

/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
