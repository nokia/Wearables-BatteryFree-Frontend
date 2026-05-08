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
#include "digits.h"
/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define RTC_ADDR 0xD2
#define RTC_WHOAMI 0x28

#define NFC_ADDR 0xA6
#define NFC_WHOAMI 0x00

#define IMU_ADDR 0b11010110
#define IMU_WHOAMI 0x0F

#define LCD_CS_GPIO_Port GPIOA
#define LCD_CS_Pin       GPIO_PIN_3

#define LCD_WIDTH  128
#define LCD_HEIGHT 128

#define RTC_SECONDS                 0x01
#define RTC_SECONDS_ALARM           0x09
#define RTC_MINUTES					0x02
#define RTC_MINUTES_ALARM			0x0A
#define RTC_HOURS					0x03
#define RTC_OSCILLATOR_CONTROL      0x1C
#define RTC_CONFIGURATION_KEY       0x1F
#define RTC_CONTROL1 				0x10
#define RTC_CONTROL2                0x11
#define RTC_INTMASK                 0x12
#define RTC_COUNTDOWN_TIMER_CONTROL 0x18
#define RTC_STATUS                  0x0F
#define RTC_SLEEP_CONTROL			0x17
#define RTC_OUTPUT_CONTROL 			0x30
#define RTC_BREF					0x21
#define RTC_ANALOG_STATUS   		0x2F

#define MAXM86161_ADDR 0xC4

#define INTERRUPT_STATUS_1 0x00
#define INTERRUPT_STATUS_2 0x01
#define INTERRUPT_ENABLE_1 0x02
#define PPG_CONFIGURATION_1 0x11
#define PPG_CONFIGURATION_2 0x12
#define PPG_CONFIGURATION_3 0x13
#define PHOTO_DIODE_BIAS 0x15
#define LED_Sequence_Register_1 0x20
#define LED_Sequence_Register_2 0x21
#define LED_Sequence_Register_3 0x22
#define LED1_PA 0x23
#define LED2_PA 0x24
#define LED3_PA 0x25
#define SYSTEM_CONTROL 0x0D
#define FIFO_CONFIGURATION_1 0x09
#define FIFO_CONFIGURATION_2 0x0A
#define FIFO_DATA_R 0x08
#define FIFO_READ_PTR 0x05
#define FIFO_DATA_COUNTER 0x07

#define NFC_ADDR_e20 0xA6 // user memory, dynamic registers, mailbox
#define NFC_ADDR_e21 0xAE // system area
#define NFC_FTM_START_ADDR 0x2008
#define NFC_MB_MODE_ACCESS_ADDR 0x000D
#define NFC_MB_CTRL_DYN_ADDR 0x2006
#define NFC_I2C_SSO_Dyn 0x2004
#define NFC_I2C_PWD_Access 0x0900
#define NFC_MB_WDG 0x000E
#define NFC_GPO 0x00
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

I2C_HandleTypeDef hi2c1;

SPI_HandleTypeDef hspi1;

/* USER CODE BEGIN PV */
HAL_StatusTypeDef ret , rtc_ok, imu_ok, nfc_ok,ppg_ok;
uint8_t line[20]; // 1 cmd + 1 line + 16 bytes data + 1 dummy
uint8_t lineclear[2];
uint8_t write_cmd_high = 0b11000000;
uint8_t write_cmd_low = 0b10000000;
uint8_t line_number = 7;

uint8_t time[4];

const uint8_t nfc_I2C_PWD_new[17] = { // use factory set password 0x0000000000000000
		0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, // 64 bit password
		0x09, // validation code
		0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
		}; // resend 64 bit password

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_I2C1_Init(void);
static void MX_SPI1_Init(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
// --- SPI Control ---



void LCD_CS_Select(void) {
    HAL_GPIO_WritePin(LCD_CS_GPIO_Port, LCD_CS_Pin, GPIO_PIN_RESET);
}

void LCD_CS_Unselect(void) {
    HAL_GPIO_WritePin(LCD_CS_GPIO_Port, LCD_CS_Pin, GPIO_PIN_SET);
}

// Function to reverse bits in an 8-bit number
uint8_t reverse_bits(uint8_t num) {
	uint8_t rev = 0;
    for (uint8_t i = 0; i < 8; i++) {
        rev <<= 1;           // shift left to make space
        rev |= (num & 1);    // copy LSB of num
        num >>= 1;           // shift num right
    }
    return rev;
}


void mylinewrite(uint8_t ln,uint8_t value){
	if (ln%2 == 0){
		line[0] = write_cmd_high;
	}
	else{
		line[0] = write_cmd_low;
	}

	for(uint8_t i = 2;i<18;i++){
		line[i] = value;
	}

	uint8_t lnr = reverse_bits(ln);

	line[1] = lnr;

	line[18] = 0;
	line[19] = 0;

	LCD_CS_Unselect();
    HAL_SPI_Transmit(&hspi1, line, 20, HAL_MAX_DELAY);
    LCD_CS_Select();
}

void mymanualclear(){

	// fill the command and vcom
	for (uint8_t l=0;l<129;l++){
		if (l%2 == 0){
			line[0] = write_cmd_high;
		}
		else{
			line[0] = write_cmd_low;
		}


		for(uint8_t i = 2;i<18;i++){
			line[i] = 0xFF;
		}

		// reverse the line number and send the line
		uint8_t lnr = reverse_bits(l);
		line[1] = lnr;
		line[18] = 0;
		line[19] = 0;
		LCD_CS_Unselect();
		HAL_SPI_Transmit(&hspi1, line, 20, HAL_MAX_DELAY);
		LCD_CS_Select();
	}
}

void mynumwrite(){
	uint8_t offset = 50;
	// fill the command and vcom
	for (uint8_t l=0;l<129;l++){
		if (l%2 == 0){
			line[0] = write_cmd_high;
		}
		else{
			line[0] = write_cmd_low;
		}


		for(uint8_t i = 2;i<18;i++){
			line[i] = 0xFF;
		}

		if (l>=offset && l<(offset+12)){
			line[7] = ~digit_bitmaps[1][l-offset];
			line[8] = ~digit_bitmaps[0][l-offset];
			line[10] = ~digit_bitmaps[2][l-offset];
			line[11] = ~digit_bitmaps[7][l-offset];
		}

		// reverse the line number and send the line
		uint8_t lnr = reverse_bits(l);
		line[1] = lnr;
		line[18] = 0;
		line[19] = 0;
		LCD_CS_Unselect();
		HAL_SPI_Transmit(&hspi1, line, 20, HAL_MAX_DELAY);
		LCD_CS_Select();
	}
}

void mytimewrite(uint8_t H,uint8_t h, uint8_t M, uint8_t m,uint8_t S, uint8_t s){
	uint8_t offset = 40;
	// fill the command and vcom
	for (uint8_t l=offset;l<(offset+12);l++){
		if (l%2 == 0){
			line[0] = write_cmd_high;
		}
		else{
			line[0] = write_cmd_low;
		}


		for(uint8_t i = 2;i<18;i++){
			line[i] = 0xFF;
		}

		if (l>=offset && l<(offset+12)){
			line[6] = ~digit_bitmaps[H][l-offset];
			line[7] = ~digit_bitmaps[h][l-offset];
			line[9] = ~digit_bitmaps[M][l-offset];
			line[10] = ~digit_bitmaps[m][l-offset];
			line[12] = ~digit_bitmaps[S][l-offset];
			line[13] = ~digit_bitmaps[s][l-offset];
		}

		// reverse the line number and send the line
		uint8_t lnr = reverse_bits(l);
		line[1] = lnr;
		line[18] = 0;
		line[19] = 0;
		LCD_CS_Unselect();
		HAL_SPI_Transmit(&hspi1, line, 20, HAL_MAX_DELAY);
		LCD_CS_Select();
	}
}
void mybelllabs(uint8_t offset){
	// fill the command and vcom
	for (uint8_t l=offset;l<(offset+12);l++){
		if (l%2 == 0){
			line[0] = write_cmd_high;
		}
		else{
			line[0] = write_cmd_low;
		}


		for(uint8_t i = 2;i<18;i++){
			line[i] = 0xFF;
		}
		uint8_t x_offfset = 2;

		if (l>=offset && l<(offset+12)){
//			line[0] = ~letters_bitmaps[10][l-offset];
//			line[1] = ~letters_bitmaps[8][l-offset];
//			line[2] = ~letters_bitmaps[0][l-offset];
//			line[3+x_offfset] = ~letters_bitmaps[1][l-offset];
//			line[4+x_offfset] = ~letters_bitmaps[2][l-offset];
			line[5+x_offfset] = ~letters_bitmaps[2][l-offset];
			line[6+x_offfset] = ~letters_bitmaps[7][l-offset];
			line[7+x_offfset] = ~letters_bitmaps[4][l-offset];
			line[8+x_offfset] = ~letters_bitmaps[4][l-offset];
			line[9+x_offfset] = ~letters_bitmaps[19][l-offset];
			line[10+x_offfset] = ~letters_bitmaps[0][l-offset];
			line[11+x_offfset] = ~letters_bitmaps[7][l-offset];
//			line[12+x_offfset] = ~letters_bitmaps[18][l-offset];
//			line[13] = ~letters_bitmaps[13][l-offset];
//			line[14] = ~letters_bitmaps[13][l-offset];
//			line[15] = ~letters_bitmaps[14][l-offset];
		}

		// reverse the line number and send the line
		uint8_t lnr = reverse_bits(l);
		line[1] = lnr;
		line[18] = 0;
		line[19] = 0;
		LCD_CS_Unselect();
		HAL_SPI_Transmit(&hspi1, line, 20, HAL_MAX_DELAY);
		LCD_CS_Select();
	}
}
void mynokia(uint8_t offset){
//	uint8_t offset = 80;
	// fill the command and vcom
	for (uint8_t l=offset;l<(offset+12);l++){
		if (l%2 == 0){
			line[0] = write_cmd_high;
		}
		else{
			line[0] = write_cmd_low;
		}


		for(uint8_t i = 2;i<18;i++){
			line[i] = 0xFF;
		}

		if (l>=offset && l<(offset+12)){
			line[8] = ~letters_bitmaps[13][l-offset];
			line[9] = ~letters_bitmaps[14][l-offset];
			line[10] = ~letters_bitmaps[10][l-offset];
			line[11] = ~letters_bitmaps[8][l-offset];
			line[12] = ~letters_bitmaps[0][l-offset];
//			line[13] = ~letters_bitmaps[13][l-offset];
		}

		// reverse the line number and send the line
		uint8_t lnr = reverse_bits(l);
		line[1] = lnr;
		line[18] = 0;
		line[19] = 0;
		LCD_CS_Unselect();
		HAL_SPI_Transmit(&hspi1, line, 20, HAL_MAX_DELAY);
		LCD_CS_Select();
	}
}
void myletterswrite(){
	uint8_t offset = 80;
	// fill the command and vcom
	for (uint8_t l=offset;l<(offset+12);l++){
		if (l%2 == 0){
			line[0] = write_cmd_high;
		}
		else{
			line[0] = write_cmd_low;
		}


		for(uint8_t i = 2;i<18;i++){
			line[i] = 0xFF;
		}

		if (l>=offset && l<(offset+12)){
			line[8] = ~letters_bitmaps[13][l-offset];
			line[9] = ~letters_bitmaps[14][l-offset];
			line[10] = ~letters_bitmaps[10][l-offset];
			line[11] = ~letters_bitmaps[8][l-offset];
			line[12] = ~letters_bitmaps[0][l-offset];
//			line[13] = ~letters_bitmaps[13][l-offset];
		}

		// reverse the line number and send the line
		uint8_t lnr = reverse_bits(l);
		line[1] = lnr;
		line[18] = 0;
		line[19] = 0;
		LCD_CS_Unselect();
		HAL_SPI_Transmit(&hspi1, line, 20, HAL_MAX_DELAY);
		LCD_CS_Select();
	}
}

void mywritescreen(uint8_t v){
	  for (uint8_t i=0; i<128;i++) {
		  mylinewrite(i,v);
	  }
}

void myclearscreen(){
	lineclear[0] = 0b00100000;
	lineclear[1] = 0x00;


    LCD_CS_Unselect();
    HAL_SPI_Transmit(&hspi1, lineclear, 2, 100);
    LCD_CS_Select();
}

void set_alarm(uint8_t nseconds){
	//clear the seconds
//	uint8_t seconds_reset = 0x00;
//	HAL_I2C_Mem_Write(&hi2c1, RTC_ADDR,RTC_SECONDS,I2C_MEMADD_SIZE_8BIT, &seconds_reset, 1, 100);
//	HAL_I2C_Mem_Write(&hi2c1, RTC_ADDR,RTC_MINUTES,I2C_MEMADD_SIZE_8BIT, &seconds_reset, 1, 100);
	HAL_I2C_Mem_Write(&hi2c1, RTC_ADDR,RTC_SECONDS_ALARM,I2C_MEMADD_SIZE_8BIT, &nseconds, 1, 100);

	uint8_t value;
	// Set and enable alarm. Should turn off MCU.

	value = 0x9D;
	HAL_I2C_Mem_Write(&hi2c1, RTC_ADDR, RTC_CONFIGURATION_KEY, I2C_MEMADD_SIZE_8BIT, &value, 1, 100);

	value = 0b00001001;
	HAL_I2C_Mem_Write(&hi2c1, RTC_ADDR, RTC_OUTPUT_CONTROL, I2C_MEMADD_SIZE_8BIT, &value, 1, 100);

	value = 0x00;
	HAL_I2C_Mem_Write(&hi2c1, RTC_ADDR, RTC_CONFIGURATION_KEY, I2C_MEMADD_SIZE_8BIT, &value, 1, 100);

	value = 0b00111001;
	HAL_I2C_Mem_Write(&hi2c1, RTC_ADDR, RTC_CONTROL2, I2C_MEMADD_SIZE_8BIT, &value, 1, 100);

	value = 0b10000101;
	HAL_I2C_Mem_Write(&hi2c1, RTC_ADDR, RTC_INTMASK, I2C_MEMADD_SIZE_8BIT, &value, 1, 100);

	value = 0b00011011;
	HAL_I2C_Mem_Write(&hi2c1, RTC_ADDR, RTC_COUNTDOWN_TIMER_CONTROL, I2C_MEMADD_SIZE_8BIT, &value, 1, 100);

	value = 0;
	HAL_I2C_Mem_Write(&hi2c1, RTC_ADDR, RTC_STATUS, I2C_MEMADD_SIZE_8BIT, &value, 1, 100);

	value = 0b10000000; // 0x80
	HAL_I2C_Mem_Write(&hi2c1, RTC_ADDR, RTC_SLEEP_CONTROL, I2C_MEMADD_SIZE_8BIT, &value, 1, 100);

}

void configure_hr2click(uint8_t conf1 ,uint8_t ppg_sr, uint16_t leddrv){

	  //soft reset
	  uint8_t reset = 0x01;
	  ret = HAL_I2C_Mem_Write(&hi2c1, MAXM86161_ADDR, SYSTEM_CONTROL, I2C_MEMADD_SIZE_8BIT, &reset, 1, 100);
	  HAL_Delay(1);

	  uint8_t shdn = 0x02;
	  uint8_t reading;
	  ret = HAL_I2C_Mem_Write(&hi2c1, MAXM86161_ADDR, SYSTEM_CONTROL, I2C_MEMADD_SIZE_8BIT, &shdn, 1, 100);
	  ret = HAL_I2C_Mem_Read(&hi2c1, MAXM86161_ADDR, INTERRUPT_STATUS_1, I2C_MEMADD_SIZE_8BIT, &reading, 1, 100);
	  ret = HAL_I2C_Mem_Read(&hi2c1, MAXM86161_ADDR, INTERRUPT_STATUS_2, I2C_MEMADD_SIZE_8BIT, &reading, 1, 100);

//	  uint8_t conf1 = 0x01; //previously 0B
	  ret = HAL_I2C_Mem_Write(&hi2c1, MAXM86161_ADDR, PPG_CONFIGURATION_1, I2C_MEMADD_SIZE_8BIT, &conf1, 1, 100);

//	  uint8_t ppg_sr = 15;
	  uint8_t conf2 = ppg_sr<<3;
	  ret = HAL_I2C_Mem_Write(&hi2c1, MAXM86161_ADDR, PPG_CONFIGURATION_2, I2C_MEMADD_SIZE_8BIT, &conf2, 1, 100);

	  uint8_t conf3 = 0xC0;
	  ret = HAL_I2C_Mem_Write(&hi2c1, MAXM86161_ADDR, PPG_CONFIGURATION_3, I2C_MEMADD_SIZE_8BIT, &conf3, 1, 100);

	  uint8_t pdbias = 0x01;
	  ret = HAL_I2C_Mem_Write(&hi2c1, MAXM86161_ADDR, PHOTO_DIODE_BIAS, I2C_MEMADD_SIZE_8BIT, &pdbias, 1, 100);

	  uint8_t ledrge = 0x00;
	  ret = HAL_I2C_Mem_Write(&hi2c1, MAXM86161_ADDR, 0x2A, I2C_MEMADD_SIZE_8BIT, &ledrge, 1, 100);

//	  uint16_t leddrv = 224;
	  uint8_t drv = (uint8_t) leddrv;
	  ret = HAL_I2C_Mem_Write(&hi2c1, MAXM86161_ADDR, LED1_PA, I2C_MEMADD_SIZE_8BIT, &drv, 1, 100);
	//  ret = HAL_I2C_Mem_Write(&hi2c1, MAXM86161_ADDR, LED2_PA, I2C_MEMADD_SIZE_8BIT, &leddrv, 1, 100);
	//  ret = HAL_I2C_Mem_Read(&hi2c1, MAXM86161_ADDR, LED1_PA, I2C_MEMADD_SIZE_8BIT, &reading, 1, 100);

	  uint8_t lpmode = 0x06;
	  ret = HAL_I2C_Mem_Write(&hi2c1, MAXM86161_ADDR, SYSTEM_CONTROL, I2C_MEMADD_SIZE_8BIT, &lpmode, 1, 100);

	  uint8_t fifoafull = 0x0F;
	  ret = HAL_I2C_Mem_Write(&hi2c1, MAXM86161_ADDR, FIFO_CONFIGURATION_1, I2C_MEMADD_SIZE_8BIT, &fifoafull, 1, 100);

	  uint8_t fifo_ro = 0x02;
	  ret = HAL_I2C_Mem_Write(&hi2c1, MAXM86161_ADDR, 0x0A, I2C_MEMADD_SIZE_8BIT, &fifo_ro, 1, 100);

	  uint8_t afullen = 0x80;
	  ret = HAL_I2C_Mem_Write(&hi2c1, MAXM86161_ADDR, INTERRUPT_ENABLE_1, I2C_MEMADD_SIZE_8BIT, &afullen, 1, 100);

	  uint8_t ledc1 = 0x01;
	//	  uint8_t ledc2 = 0x00;
	//	  uint8_t ledc3 = 0x00;

	  ret = HAL_I2C_Mem_Write(&hi2c1, MAXM86161_ADDR, LED_Sequence_Register_1, I2C_MEMADD_SIZE_8BIT, &ledc1, 1, 100);
	//	  ret = HAL_I2C_Mem_Write(&hi2c1, MAXM86161_ADDR, LED_Sequence_Register_2, I2C_MEMADD_SIZE_8BIT, &ledc2, 1, 100);
	//	  ret = HAL_I2C_Mem_Write(&hi2c1, MAXM86161_ADDR, 0x22, I2C_MEMADD_SIZE_8BIT, &ledc3, 1, 100);

	  shdn = 0x0C;
	  ret = HAL_I2C_Mem_Write(&hi2c1, MAXM86161_ADDR, SYSTEM_CONTROL, I2C_MEMADD_SIZE_8BIT, &shdn, 1, 100);

//	  if (ret == HAL_OK) sprintf(msg, "i:%d s:%d d=%d\r\n", conf1,ppg_sr,drv);
//	  else sprintf(msg, "I2C Error\r\n");
//	  send_msg();
}

HAL_StatusTypeDef fout_init(){
      HAL_StatusTypeDef retn;
	  //enable the FOUT to OUT bit
	  uint8_t control2;
	  retn = HAL_I2C_Mem_Read(&hi2c1, RTC_ADDR, RTC_CONTROL2, I2C_MEMADD_SIZE_8BIT, &control2, 1, 100);
	  control2 = control2 | 0x01;
	  HAL_I2C_Mem_Write(&hi2c1, RTC_ADDR,RTC_CONTROL2,I2C_MEMADD_SIZE_8BIT, &control2, 1, 100);
	  return retn;
}

HAL_StatusTypeDef set_rsp(){
	HAL_StatusTypeDef retn;
	  // Set the OUT bit
	  uint8_t control1;
	  retn = HAL_I2C_Mem_Read(&hi2c1, RTC_ADDR, RTC_CONTROL1, I2C_MEMADD_SIZE_8BIT, &control1, 1, 100);
	  control1 |= (0x01<<3);
	  retn = HAL_I2C_Mem_Write(&hi2c1, RTC_ADDR,RTC_CONTROL1,I2C_MEMADD_SIZE_8BIT, &control1, 1, 100);
	  return retn;
}

HAL_StatusTypeDef reset_rsp(){
	HAL_StatusTypeDef retn;

	  uint8_t control1;
	  retn = HAL_I2C_Mem_Read(&hi2c1, RTC_ADDR, RTC_CONTROL1, I2C_MEMADD_SIZE_8BIT, &control1, 1, 100);
	  control1 &= ~(0x01<<3);
	  retn = HAL_I2C_Mem_Write(&hi2c1, RTC_ADDR,RTC_CONTROL1,I2C_MEMADD_SIZE_8BIT, &control1, 1, 100);
	  return retn;
}

HAL_StatusTypeDef set_fout(){
	HAL_StatusTypeDef retn;
	  // Set the OUT bit
	  uint8_t control1;
	  retn = HAL_I2C_Mem_Read(&hi2c1, RTC_ADDR, RTC_CONTROL1, I2C_MEMADD_SIZE_8BIT, &control1, 1, 100);
	  control1 |= (0x01<<4);
	  retn = HAL_I2C_Mem_Write(&hi2c1, RTC_ADDR,RTC_CONTROL1,I2C_MEMADD_SIZE_8BIT, &control1, 1, 100);
	  return retn;
}

HAL_StatusTypeDef reset_fout(){
	HAL_StatusTypeDef retn;
	  //clear the OUT bit
	  uint8_t control1;
	  retn = HAL_I2C_Mem_Read(&hi2c1, RTC_ADDR, RTC_CONTROL1, I2C_MEMADD_SIZE_8BIT, &control1, 1, 100);
	  control1 &= ~(0x01<<4);
	  retn = HAL_I2C_Mem_Write(&hi2c1, RTC_ADDR,RTC_CONTROL1,I2C_MEMADD_SIZE_8BIT, &control1, 1, 100);
	  return retn;
}

void turn_on_NFC(){
	  // Set the NFC low to turn it on
	  HAL_GPIO_WritePin(GPIOA,GPIO_PIN_5, 0);
}

void rtc_rc_mode(){
	  uint8_t ckey = 0xA1;
	  ret = HAL_I2C_Mem_Write(&hi2c1, RTC_ADDR, RTC_CONFIGURATION_KEY, I2C_MEMADD_SIZE_8BIT, &ckey, 1, 100);
	  uint8_t osc = 0x80;
	  ret = HAL_I2C_Mem_Write(&hi2c1, RTC_ADDR, RTC_OSCILLATOR_CONTROL, I2C_MEMADD_SIZE_8BIT, &osc, 1, 100);
	  ckey = 0x00;
	  ret = HAL_I2C_Mem_Write(&hi2c1, RTC_ADDR, RTC_CONFIGURATION_KEY, I2C_MEMADD_SIZE_8BIT, &ckey, 1, 100);
}

HAL_StatusTypeDef configure_BREF(){

  uint8_t ckey = 0xA1;
  ret = HAL_I2C_Mem_Write(&hi2c1, RTC_ADDR, RTC_CONFIGURATION_KEY, I2C_MEMADD_SIZE_8BIT, &ckey, 1, 100);
  uint8_t osc = 0x80;
  ret = HAL_I2C_Mem_Write(&hi2c1, RTC_ADDR, RTC_OSCILLATOR_CONTROL, I2C_MEMADD_SIZE_8BIT, &osc, 1, 100);
  ckey = 0x00;
  ret = HAL_I2C_Mem_Write(&hi2c1, RTC_ADDR, RTC_CONFIGURATION_KEY, I2C_MEMADD_SIZE_8BIT, &ckey, 1, 100);

	// set bit 4 BLIE. Bat low will generate an intterupt
	//read int mask
	HAL_StatusTypeDef retn;
	  //set the BLIE bit
	  uint8_t intmask;
	  retn = HAL_I2C_Mem_Read(&hi2c1, RTC_ADDR, RTC_INTMASK, I2C_MEMADD_SIZE_8BIT, &intmask, 1, 100);
	  intmask |= (0x01<<4);
	  retn = HAL_I2C_Mem_Write(&hi2c1, RTC_ADDR,RTC_INTMASK,I2C_MEMADD_SIZE_8BIT, &intmask, 1, 100);

	//write 0x9D to conf key
	  uint8_t key = 0x9D;
	  retn = HAL_I2C_Mem_Write(&hi2c1, RTC_ADDR,RTC_CONFIGURATION_KEY,I2C_MEMADD_SIZE_8BIT, &key, 1, 100);
	//write 0x7D to bref(reg 0x21)
	  uint8_t bref = 0x70;
	  retn = HAL_I2C_Mem_Write(&hi2c1, RTC_ADDR,RTC_BREF,I2C_MEMADD_SIZE_8BIT, &bref, 1, 100);

	  retn = HAL_I2C_Mem_Write(&hi2c1, RTC_ADDR,RTC_CONFIGURATION_KEY,I2C_MEMADD_SIZE_8BIT, &key, 1, 100);
	  uint8_t output_control = 0x19;
	  retn = HAL_I2C_Mem_Write(&hi2c1, RTC_ADDR,RTC_OUTPUT_CONTROL,I2C_MEMADD_SIZE_8BIT, &output_control, 1, 100);
	// clear conf key
	  key = 0x00;
	  retn = HAL_I2C_Mem_Write(&hi2c1, RTC_ADDR,RTC_CONFIGURATION_KEY,I2C_MEMADD_SIZE_8BIT, &key, 1, 100);
 return retn;
}

HAL_StatusTypeDef set_alarm_BLIE(uint8_t nseconds){
	//clear the seconds
	uint8_t seconds_reset = 0x00;
	HAL_I2C_Mem_Write(&hi2c1, RTC_ADDR,RTC_SECONDS,I2C_MEMADD_SIZE_8BIT, &seconds_reset, 1, 100);

	HAL_I2C_Mem_Write(&hi2c1, RTC_ADDR,RTC_SECONDS_ALARM,I2C_MEMADD_SIZE_8BIT, &nseconds, 1, 100);

	uint8_t value;
	// Set and enable alarm. Should turn off MCU.

	value = 0b00111000; // 0x38
	HAL_I2C_Mem_Write(&hi2c1, RTC_ADDR, RTC_CONTROL2, I2C_MEMADD_SIZE_8BIT, &value, 1, 100);

	value = 0b10010101; // 0x84
	HAL_I2C_Mem_Write(&hi2c1, RTC_ADDR, RTC_INTMASK, I2C_MEMADD_SIZE_8BIT, &value, 1, 100);

	value = 0b00011011; // 0x1B
	HAL_I2C_Mem_Write(&hi2c1, RTC_ADDR, RTC_COUNTDOWN_TIMER_CONTROL, I2C_MEMADD_SIZE_8BIT, &value, 1, 100);

	value = 0;
	HAL_I2C_Mem_Write(&hi2c1, RTC_ADDR, RTC_STATUS, I2C_MEMADD_SIZE_8BIT, &value, 1, 100);

	value = 0b11000000; // Set SLP and SRES
	ret = HAL_I2C_Mem_Write(&hi2c1, RTC_ADDR, RTC_SLEEP_CONTROL, I2C_MEMADD_SIZE_8BIT, &value, 1, 100);

	return ret;

}

HAL_StatusTypeDef triggerTimeSynchronisation(uint8_t *timeStamp){
	  // Read NFC tag
	  ret = HAL_I2C_Mem_Read(&hi2c1, NFC_ADDR, 0x00, I2C_MEMADD_SIZE_16BIT, (uint8_t *) timeStamp, 4, 100);

	  //Check if the sync flag (0x9A) is present and then sync time
	  if (time[3] == 0x9A){
		  HAL_I2C_Mem_Write(&hi2c1, RTC_ADDR, RTC_SECONDS, I2C_MEMADD_SIZE_8BIT,(uint8_t *) timeStamp, 3, 100);
		  uint8_t clear_flag = 0x00;
		  HAL_I2C_Mem_Write(&hi2c1, NFC_ADDR, 0x03, I2C_MEMADD_SIZE_16BIT, &clear_flag, 1, 100);
	  }

	  return ret;
}

HAL_StatusTypeDef transferDataMBX(uint8_t *dataStream, uint16_t dataLength){
    // Open a security session
	uint8_t I2C_SSO_Dyn;

	ret = HAL_I2C_Mem_Read(&hi2c1, NFC_ADDR_e20, NFC_I2C_SSO_Dyn, I2C_MEMADD_SIZE_16BIT, &I2C_SSO_Dyn, 1, 100);

	ret = HAL_I2C_Mem_Write(&hi2c1, NFC_ADDR_e21, NFC_I2C_PWD_Access, I2C_MEMADD_SIZE_16BIT, (uint8_t *)&nfc_I2C_PWD_new, 17, 100);
	HAL_Delay(10);
	ret = HAL_I2C_Mem_Read(&hi2c1, NFC_ADDR_e20, NFC_I2C_SSO_Dyn, I2C_MEMADD_SIZE_16BIT, &I2C_SSO_Dyn, 1, 100);
	HAL_Delay(10);
	// Enable MB , Setting MB_MODE and MB_EN bits
	uint8_t mb_mode_enable = 0b00000001;
	HAL_I2C_Mem_Write(&hi2c1, NFC_ADDR_e21, NFC_MB_MODE_ACCESS_ADDR, I2C_MEMADD_SIZE_16BIT, (uint8_t *)&mb_mode_enable, 1, 100);
	HAL_Delay(10);
	uint8_t wdg = 0x03;
	HAL_I2C_Mem_Write(&hi2c1, NFC_ADDR_e21, NFC_MB_WDG, I2C_MEMADD_SIZE_16BIT, (uint8_t *)&wdg, 1, 100);
	HAL_Delay(10);
	HAL_I2C_Mem_Write(&hi2c1, NFC_ADDR_e20, NFC_MB_CTRL_DYN_ADDR, I2C_MEMADD_SIZE_16BIT, (uint8_t *)&mb_mode_enable, 1, 100);
	HAL_Delay(10);
	// making sure the correct interrupts are enabled for good measure
	uint8_t nfc_gpo = 0xB4;
	HAL_I2C_Mem_Write(&hi2c1, NFC_ADDR_e21, NFC_GPO, I2C_MEMADD_SIZE_16BIT, (uint8_t *)&nfc_gpo, 1, 100);
	// write a message to MB
	HAL_StatusTypeDef writeret = HAL_I2C_Mem_Write(&hi2c1, NFC_ADDR_e20, NFC_FTM_START_ADDR, I2C_MEMADD_SIZE_16BIT, dataStream, dataLength, 100);
	return writeret;
}

HAL_StatusTypeDef sensorLowPowerON(uint8_t sensorType, uint16_t sensorStatus){
	ret = set_fout();
	return ret;
}

HAL_StatusTypeDef gotoChargerLowPowerMode(void){
	ret = set_alarm_BLIE(0x10);
	return ret;
}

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
  MX_I2C1_Init();
  MX_SPI1_Init();
  /* USER CODE BEGIN 2 */
  // configure reset polarity of FOUT
  set_rsp();
//  configure_hr2click(3, 6, 255);

  // Power the NFC tag
  turn_on_NFC();
  // Clear the screen
  mymanualclear();
//  for(uint8_t i = 0; i<30; i++){
//	  HAL_Delay(1000);
//	  set_rsp();
//	  configure_BREF();
//  }
  HAL_Delay(2000);

  uint8_t clr = 0x00;
//  HAL_StatusTypeDef ret;
  ret = HAL_I2C_Mem_Write(&hi2c1, IMU_ADDR, 0x10, I2C_MEMADD_SIZE_8BIT,&clr , 1, 100);
  fout_init();
  set_fout();
  set_rsp();
  configure_BREF();


  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
	  set_fout();
	  set_rsp();
	  configure_BREF();
	  //animation of lines accross screen
//	  for (uint8_t i=0;i<129;i++) {
//		  mylinewrite(i,0xF0);
//		  HAL_Delay(5);
//	  }
//	  HAL_Delay(100);
//	  for (uint8_t i=0;i<129;i++) {
//		  if (i%8 >= 4)
//			  mylinewrite(i,0x0F);
//		  else
//			  mylinewrite(i,0xF0);
//		  HAL_Delay(5);
//	  }
//	  HAL_Delay(100);

	  set_fout();

	  triggerTimeSynchronisation(time);

//	  // Read NFC tag
//	  ret = HAL_I2C_Mem_Read(&hi2c1, NFC_ADDR, 0x00, I2C_MEMADD_SIZE_16BIT, (uint8_t *) &time, 4, 100);
//
//	  //Check if the sync flag (0x9A) is present and then sync time
//
//	  if (time[3] == 0x9A){
//		  HAL_I2C_Mem_Write(&hi2c1, RTC_ADDR, RTC_SECONDS, I2C_MEMADD_SIZE_8BIT,(uint8_t *) &time, 3, 100);
//		  uint8_t clear_flag = 0x00;
//		  HAL_I2C_Mem_Write(&hi2c1, NFC_ADDR, 0x03, I2C_MEMADD_SIZE_16BIT, &clear_flag, 1, 100);
//	  }

//	  for (uint8_t i= 0; i<100;i++){
	  rtc_rc_mode();

	  uint8_t hour;
	  HAL_I2C_Mem_Read(&hi2c1, RTC_ADDR, RTC_HOURS, I2C_MEMADD_SIZE_8BIT, &hour, 1, 100);
	  uint8_t min;
	  HAL_I2C_Mem_Read(&hi2c1, RTC_ADDR, RTC_MINUTES, I2C_MEMADD_SIZE_8BIT, &min, 1, 100);
	  uint8_t sec;
	  HAL_I2C_Mem_Read(&hi2c1, RTC_ADDR, RTC_SECONDS, I2C_MEMADD_SIZE_8BIT, &sec, 1, 100);

//	  if (sec == 0x10){
//		  set_alarm(0x20);
//	  }


	  // If you like you can manually set hour min and sec here
	  uint8_t Hb = (hour & 0xF0)>>4;
	  uint8_t hs = (hour & 0x0F)>>0;
	  uint8_t Mb = (min & 0xF0)>>4;
	  uint8_t ms = (min & 0x0F)>>0;
	  uint8_t Sb = (sec & 0xF0)>>4;
	  uint8_t ss = (sec & 0x0F)>>0;


	  mytimewrite(Hb, hs,  Mb,  ms, Sb, ss);
//	  myletterswrite();
//	  mynokia(80);
	  mybelllabs(80);
	  HAL_Delay(50);



//	  mynumwrite();
//	  HAL_Delay(5000);

	  uint8_t rtc_val;
	  rtc_ok = HAL_I2C_Mem_Read(&hi2c1, RTC_ADDR, RTC_WHOAMI, I2C_MEMADD_SIZE_8BIT, &rtc_val, 1, 100);

	  uint8_t imu_val;
	  imu_ok = HAL_I2C_Mem_Read(&hi2c1, IMU_ADDR, IMU_WHOAMI, I2C_MEMADD_SIZE_8BIT, &imu_val, 1, 100);

	  uint8_t nfc_val;
	  nfc_ok = HAL_I2C_Mem_Read(&hi2c1, NFC_ADDR, NFC_WHOAMI, I2C_MEMADD_SIZE_8BIT, &nfc_val, 1, 100);

	  uint8_t ppg_val;
	  ppg_ok = HAL_I2C_Mem_Read(&hi2c1, MAXM86161_ADDR, INTERRUPT_STATUS_1, I2C_MEMADD_SIZE_8BIT, &ppg_val, 1, 100);

	  uint8_t analog_status;
	  ret = HAL_I2C_Mem_Read(&hi2c1, RTC_ADDR, RTC_ANALOG_STATUS, I2C_MEMADD_SIZE_8BIT, &analog_status, 1, 100);
	  uint8_t status;
	  ret = HAL_I2C_Mem_Read(&hi2c1, RTC_ADDR, RTC_STATUS, I2C_MEMADD_SIZE_8BIT, &status, 1, 100);

	  uint8_t im;
	  ret = HAL_I2C_Mem_Read(&hi2c1, RTC_ADDR, RTC_INTMASK, I2C_MEMADD_SIZE_8BIT, &im, 1, 100);
	  uint8_t bref;
	  ret = HAL_I2C_Mem_Read(&hi2c1, RTC_ADDR, RTC_BREF, I2C_MEMADD_SIZE_8BIT, &bref, 1, 100);

//	  uint8_t control1;
//	  ret = HAL_I2C_Mem_Read(&hi2c1, RTC_ADDR, RTC_CONTROL1, I2C_MEMADD_SIZE_8BIT, &control1, 1, 100);

	  HAL_GPIO_TogglePin(GPIOA, GPIO_PIN_8);

//	  set_alarm_BLIE(0x10);

//	  myclearscreen();
//	  reset_fout();
//	  HAL_Delay(5000);
//	  set_fout();

	  //enter seconds in BCD
//	  set_alarm(0x10);

    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
  }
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

  /** Configure the main internal regulator output voltage
  */
  HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE2);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_HSI;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_1) != HAL_OK)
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
  hi2c1.Init.Timing = 0x00303D5B;
  hi2c1.Init.OwnAddress1 = 0;
  hi2c1.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
  hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
  hi2c1.Init.OwnAddress2 = 0;
  hi2c1.Init.OwnAddress2Masks = I2C_OA2_NOMASK;
  hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
  hi2c1.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
  if (HAL_I2C_Init(&hi2c1) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Analogue filter
  */
  if (HAL_I2CEx_ConfigAnalogFilter(&hi2c1, I2C_ANALOGFILTER_ENABLE) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Digital filter
  */
  if (HAL_I2CEx_ConfigDigitalFilter(&hi2c1, 0) != HAL_OK)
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
  hspi1.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_32;
  hspi1.Init.FirstBit = SPI_FIRSTBIT_MSB;
  hspi1.Init.TIMode = SPI_TIMODE_DISABLE;
  hspi1.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;
  hspi1.Init.CRCPolynomial = 7;
  hspi1.Init.CRCLength = SPI_CRC_LENGTH_DATASIZE;
  hspi1.Init.NSSPMode = SPI_NSS_PULSE_ENABLE;
  if (HAL_SPI_Init(&hspi1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN SPI1_Init 2 */

  /* USER CODE END SPI1_Init 2 */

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
  __HAL_RCC_GPIOB_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_3|GPIO_PIN_5|GPIO_PIN_7|GPIO_PIN_8, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_1, GPIO_PIN_RESET);

  /*Configure GPIO pins : PA3 PA5 PA7 PA8 */
  GPIO_InitStruct.Pin = GPIO_PIN_3|GPIO_PIN_5|GPIO_PIN_7|GPIO_PIN_8;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pin : PB1 */
  GPIO_InitStruct.Pin = GPIO_PIN_1;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */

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

#ifdef  USE_FULL_ASSERT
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
