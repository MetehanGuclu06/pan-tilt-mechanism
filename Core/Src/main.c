/* USER CODE BEGIN Header */
/**
 ******************************************************************************
 * @file           : main.c
 * @brief          : Main program body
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
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <stdbool.h>
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
// pan ve lilt delayleri (motorların hızlarının ayarlanması içindir)
/* normalde servonun 1 dereceyi seyehat etmesi 2.8333333 ms sürüyor ve bu değeri yükseltince motor titreme yapıyor bu yüzden bu değere yakın kalması daha iyi
 * titreme yapmasının sebebi motorun o gereksiz olan delay kısmında (mesela 10 yapar isen 7ms boyunca) konumunu sabit tutmaya çalışması ivemden dolayı da
 * sıkıntı yaratıyor bu durum
 * yani max hıza yakın olması gereksiz delay olmaması daha iyi bir durum bu sebepten ötürü */

#define pan_delay 3
#define tilt_delay 5

// başlangıçta sistemin home pozisyonuna gelmesi için gereken delay
#define startup_homeing_delay 5000

// pan ve tilt motorlarının home pozisyonundaki açı değerleri
#define pan_servo_home_angle 90
#define tilt_servo_home_angle 90

// servo motorların güvenli bir şekilde seyehat edebileceği max ve min açı değerleri (mekanizmayı kırmaması için)
#define pan_servo_max_angle 180
#define pan_servo_min_angle 0

#define tilt_servo_max_angle 180
#define tilt_servo_min_angle 0

// hazneden atığın düşmesi için gerekli olan delay
#define drop_delay 3000
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
TIM_HandleTypeDef htim1;

UART_HandleTypeDef huart2;

/* USER CODE BEGIN PV */
uint8_t rxBuffer[10];
uint8_t rxACK[10];

volatile uint8_t panAngle;
volatile uint8_t tiltAngle;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_USART2_UART_Init(void);
static void MX_TIM1_Init(void);
/* USER CODE BEGIN PFP */
//-----------------FONKSİYON PROTOTİPLERİ------------------//
bool komut(uint8_t *dizi1, uint8_t *dizi2);
bool komut3(uint8_t *dizi1, uint8_t *dizi2);
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

//----------------------PWM METODLARI----------------------//
void set_pan_servo_CCR(uint8_t angle) {
	//belirtilen açı değerine göre pan servo motoruna bağlı timer channelinin CCR değerini set eder

	if (0 <= angle && angle <= 180) {

		uint16_t minPulse = 500;   // 0.5 ms
		uint16_t maxPulse = 2500;  // 2.5 ms

		uint16_t pulse = minPulse
				+ ((uint32_t) (maxPulse - minPulse) * angle) / 180;

		__HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_1, pulse);

	} else {

	}
}

void set_tilt_servo_CCR(uint8_t angle) {
	//belirtilen açı değerine göre tilt servo motoruna bağlı timer channelinin CCR değerini set eder
	if (0 <= angle && angle <= 180) {

		uint16_t minPulse = 500;   // 0.5 ms
		uint16_t maxPulse = 2500;  // 2.5 ms

		uint16_t pulse = minPulse
				+ ((uint32_t) (maxPulse - minPulse) * angle) / 180;

		__HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_2, pulse);

	} else {

	}
}

/* set_pan_servo_angle() ve set_tilt_servo_angle 0-180 arasında açı girilmesine izin verir,
 * set_pan_servo_angle_secure() ve set_tilt_servo_angle_secure() belirtilen sistem sınırları içerisinde açı girilmesine
 *  izin verir (bu sistem sınırları define de tanımlıdır) */

void set_pan_servo_angle(uint8_t angle) {

	if (0 <= angle && angle <= 180) {
		if (panAngle == angle) {

		} else if (panAngle > angle) {

			for (int i = panAngle; i >= angle; i--) {
				set_pan_servo_CCR(i);
				HAL_Delay(pan_delay);
			}
		} else if (panAngle < angle) {

			for (int i = panAngle; i <= angle; i++) {
				set_pan_servo_CCR(i);
				HAL_Delay(pan_delay);
			}
		}

		panAngle = angle;

	} else {

	}

}

void set_tilt_servo_angle(uint8_t angle) {

	if (0 <= angle && angle <= 180) {
		if (tiltAngle == angle) {

		} else if (tiltAngle > angle) {

			for (int i = tiltAngle; i >= angle; i--) {
				set_tilt_servo_CCR(i);
				HAL_Delay(tilt_delay);
			}
		} else if (tiltAngle < angle) {

			for (int i = tiltAngle; i <= angle; i++) {
				set_tilt_servo_CCR(i);
				HAL_Delay(tilt_delay);
			}
		}

		tiltAngle = angle;

	} else {

	}

}

void set_pan_servo_angle_secure(uint8_t angle) {

	if (pan_servo_min_angle <= angle && angle <= pan_servo_max_angle) {

		set_pan_servo_angle(angle);

	} else {

	}

}

void set_tilt_servo_angle_secure(uint8_t angle) {

	if (tilt_servo_min_angle <= angle && angle <= tilt_servo_max_angle) {

		set_tilt_servo_angle(angle);

	} else {

	}

}

void startup_homeing(uint8_t pan_angle, uint8_t tilt_angle) {
	//  standart homeing işlemi için kullanılmaz!!!! SADECE başlangıçta homeing işlemi için kullanılır.

	set_pan_servo_CCR(pan_angle);
	set_tilt_servo_CCR(tilt_angle);

	panAngle = pan_angle;
	tiltAngle = tilt_angle;

	HAL_Delay(startup_homeing_delay);
}

void homeing() {
	//standart homeing işlemi için kullanılan fonksiyon

	set_tilt_servo_angle(tilt_servo_home_angle);
	set_pan_servo_angle(pan_servo_home_angle);

}

//-------------------------KOMUTLAR------------------------//
/*
 sistem komutları:
 bu komutlar sistem tarafından otomatik olarak gönderilecek olan komutlardır (emir alacağı pc den otomatik gönderilir)

 BOLME1xyz\n  //yani yapı şu 6 karakter komut,3 karakter ack,\n (1 karakter) toplam 10 karakter den oluşan komut frame leri
 BOLME2xyz\n
 BOLME3xyz\n
 BOLME4xyz\n


 ack için özel komut yok echo yapacak



 kullanıcı komutları:
 bu komutlar kullanıcı tarafından gönderilecek olan komutlardır sistemden gelmezler, amacı mekanizmayı elle manuel test etmektir

 bu komutları kullanıcı terminal moduna girip o şekilde gönderir
 terminal moduna girmek için "ECOCMDxyz\n" komutu kullanılır, çıkmak için: "EXIT00\n"

 PANACI\n
 TLTACI\n
 PVTACI\n  //ilk açı pan ikinci açı tilt motorunun açısını ayarlar
 HOME00\n
 ECHO00\n

 DİKKAT!! datayı gönderirken termitte sonuna '\n' charını koyduğu için senin yazmana gerek yok "BOLME1xyz" yazacaksın sadece

 */

//---------------------SİSTEM KOMUTLARI--------------------//
/* bu komutlar sistem tarafından otomatik olarak gönderilecek olan komutlardır (emir alacağı pc den otomatik gönderilir) */

void BOLME1() {

	set_pan_servo_angle(45);
	set_tilt_servo_angle(45);

	HAL_Delay(drop_delay); //hazneden atığın düşmesi için gerekli olan delay

	homeing();

}

void BOLME2() {

	set_pan_servo_angle(135);
	set_tilt_servo_angle(45);

	HAL_Delay(drop_delay); //hazneden atığın düşmesi için gerekli olan delay

	homeing();

}

void BOLME3() {

	set_pan_servo_angle(45);
	set_tilt_servo_angle(135);

	HAL_Delay(drop_delay); //hazneden atığın düşmesi için gerekli olan delay

	homeing();

}

void BOLME4() {

	set_pan_servo_angle(135);
	set_tilt_servo_angle(135);

	HAL_Delay(drop_delay); //hazneden atığın düşmesi için gerekli olan delay

	homeing();

}

//-------------------KULLANICI KOMUTLARI-------------------//
/* bu komutlar kullanıcı tarafından gönderilecek olan komutlardır sistemden gelmezler, amacı mekanizmayı elle manuel test etmektir */
/* bu komutları kullanıcı terminal moduna girip o şekilde gönderir */
/* terminal moduna girmek için "ECOCMDxyz\n" komutu kullanılır, çıkmak için: EXIT00\n*/

void PANACI() {

	uint8_t rxBufferPAN[4];

	while (1) {
		HAL_UART_Transmit(&huart2,
				(uint8_t*) "PAN SERVO ACI GIR. Cikmak icin: EXT\n", 36, 100);

		if (HAL_UART_Receive(&huart2, rxBufferPAN, 4, HAL_MAX_DELAY)
				== HAL_OK) {
			if (komut3(rxBufferPAN, (uint8_t*) "EXT")) {
				break; // pan açı ayarlamadan çıkar

			} else {
				int sayi = (rxBufferPAN[0] - '0') * 100
						+ (rxBufferPAN[1] - '0') * 10 + (rxBufferPAN[2] - '0');

				if (0 <= sayi && sayi <= 180) {
					set_pan_servo_angle(sayi);
				} else {
					HAL_UART_Transmit(&huart2,
							(uint8_t*) "HATA!_ACI_0-180_ARASINDA_OLMALI\n", 32,
							100);
				}
			}
		}
	}
}

void TLTACI() {

	uint8_t rxBufferTLT[4];

	while (1) {
		HAL_UART_Transmit(&huart2,
				(uint8_t*) "TILT SERVO ACI GIR. Cikmak icin: EXT\n", 37, 100);

		if (HAL_UART_Receive(&huart2, rxBufferTLT, 4, HAL_MAX_DELAY)
				== HAL_OK) {
			if (komut3(rxBufferTLT, (uint8_t*) "EXT")) {
				break; // pan açı ayarlamadan çıkar

			} else {
				int sayi = (rxBufferTLT[0] - '0') * 100
						+ (rxBufferTLT[1] - '0') * 10 + (rxBufferTLT[2] - '0');

				if (0 <= sayi && sayi <= 180) {
					set_tilt_servo_angle(sayi);
				} else {
					HAL_UART_Transmit(&huart2,
							(uint8_t*) "HATA!_ACI_0-180_ARASINDA_OLMALI\n", 32,
							100);
				}
			}
		}
	}

}

void PVTACI() {

}

void HOME00() {

	set_tilt_servo_angle(tilt_servo_home_angle);
	set_pan_servo_angle(pan_servo_home_angle);

}

void ECHO00() {

}

void EcoSort_CMD() {
	// bu fonksiyon CMD moduna geçmek için kullanılır
	uint8_t rxBufferCMD[7];

	HAL_UART_Transmit(&huart2,
			(uint8_t*) "EcoSort CMD lutfen komut giriniz. Cikmak icin: EXIT00\n",
			54, 100);

	while (1) {
		HAL_UART_Transmit(&huart2, (uint8_t*) "EcoSort CMD\n", 12, 100);

		if (HAL_UART_Receive(&huart2, rxBufferCMD, 7, HAL_MAX_DELAY)
				== HAL_OK) {

			if (komut(rxBufferCMD, (uint8_t*) "EXIT00")) {
				HAL_UART_Transmit(&huart2,
						(uint8_t*) "EcoSort CMD Cikiliyor...\n", 25, 100);

				break; // Terminal modundan çıkar

			} else if (komut(rxBufferCMD, (uint8_t*) "PANACI")) {
				PANACI();

			} else if (komut(rxBufferCMD, (uint8_t*) "TLTACI")) {
				TLTACI();

			} else if (komut(rxBufferCMD, (uint8_t*) "PVTACI")) {
				PVTACI();

			} else if (komut(rxBufferCMD, (uint8_t*) "HOME00")) {
				HOME00();

			} else if (komut(rxBufferCMD, (uint8_t*) "ECHO00")) {
				ECHO00();

			} else {
				HAL_UART_Transmit(&huart2,
						(uint8_t*) "HATA!_BILINMEYEN_KOMUT\n", 23, 100);
			}
		}
	}

}

//---------------------UART METODLARI----------------------//
bool equals(uint8_t *dizi1, uint8_t *dizi2) {
	//tüm mesajı karşılaştırır
	for (int i = 0; i < 10; i++) {
		if (dizi1[i] != dizi2[i]) {
			return false;
		}
	}
	return true;
}

bool komut(uint8_t *dizi1, uint8_t *dizi2) {
	// 6 byte den oluşan komutlarda hangi komut olduğunu bulmaya yarar
	for (int i = 0; i < 6; i++) {
		if (dizi1[i] != dizi2[i]) {
			return false;
		}
	}
	return true;
}

bool komut3(uint8_t *dizi1, uint8_t *dizi2) {
	//3 byte den oluşan komutlarda hangi komut olduğunu bulmaya yarar
	for (int i = 0; i < 3; i++) {
		if (dizi1[i] != dizi2[i]) {
			return false;
		}
	}
	return true;
}

void copy_array(uint8_t *dizi1, uint8_t *dizi2) {
	//dizi2 yi dizi1 e kopyalar
	for (int i = 0; i < 10; i++) {
		dizi1[i] = dizi2[i];
	}
}

void just_send_ack() {
	//mevcut ack yı gönderir
	HAL_UART_Transmit(&huart2, rxACK, 10, HAL_MAX_DELAY);
}

void ack_save_and_transmit() {
	//ack yı kaydeder ve gönderir
	copy_array(rxACK, rxBuffer);
	HAL_UART_Transmit(&huart2, rxACK, 10, HAL_MAX_DELAY);
}

void mesaj_isle() {
	//UART dan gelen mesajı işlemeye yarar

	if (equals(rxBuffer, rxACK)) {
		//daha önceden mesaj işlendiyse tekrar işlemez direk ack gönderir. (ack loss durumu)
		HAL_UART_Transmit(&huart2, (uint8_t*) "ack", 3, 100);
		just_send_ack();

	} else if (komut(rxBuffer, (uint8_t*) "BOLME1")) {
		BOLME1();
		ack_save_and_transmit();

	} else if (komut(rxBuffer, (uint8_t*) "BOLME2")) {
		BOLME2();
		ack_save_and_transmit();

	} else if (komut(rxBuffer, (uint8_t*) "BOLME3")) {
		BOLME3();
		ack_save_and_transmit();

	} else if (komut(rxBuffer, (uint8_t*) "BOLME4")) {
		BOLME4();
		ack_save_and_transmit();
	} else if (komut(rxBuffer, (uint8_t*) "ECOCMD")) {
		EcoSort_CMD();
		ack_save_and_transmit();

	} else {
		HAL_UART_Transmit(&huart2, (uint8_t*) "HATA!_BILINMEYEN_KOMUT\n", 23,
				100);

	}
}

//----------------------STRES TESTI------------------------//

void stres_testi() {

	while (1) {
		BOLME1();
		HAL_Delay(5000);
		BOLME2();
		HAL_Delay(5000);
		BOLME3();
		HAL_Delay(5000);
		BOLME4();

		HAL_Delay(5000);
	}

}

/* USER CODE END 0 */

/**
 * @brief  The application entry point.
 * @retval int
 */
int main(void) {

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
	MX_USART2_UART_Init();
	MX_TIM1_Init();
	/* USER CODE BEGIN 2 */
	// timeri pwm modunda başlat
	HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_1);
	HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_2);

	// startup homeing:
	startup_homeing(pan_servo_home_angle, tilt_servo_home_angle);

	// mekanizma stres testi fonksiyonu
	// stres_testi();

	/* USER CODE END 2 */

	/* Infinite loop */
	/* USER CODE BEGIN WHILE */
	while (1) {
		/* USER CODE END WHILE */

		/* USER CODE BEGIN 3 */
		HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13, GPIO_PIN_RESET); // UART dinlemeyi açacak ledi yak (göstermek için sistemin redy olduğunu)

		if (HAL_UART_Receive(&huart2, rxBuffer, 10, HAL_MAX_DELAY) == HAL_OK) {

			HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13, GPIO_PIN_SET); // UART dinlemeyi kapattı ledi söndür (sistem meşgul şu an)

			// veri geldi, işle
			mesaj_isle();

		} else {
			// veri gelmedi
		}
	}
	/* USER CODE END 3 */
}

/**
 * @brief System Clock Configuration
 * @retval None
 */
void SystemClock_Config(void) {
	RCC_OscInitTypeDef RCC_OscInitStruct = { 0 };
	RCC_ClkInitTypeDef RCC_ClkInitStruct = { 0 };

	/** Initializes the RCC Oscillators according to the specified parameters
	 * in the RCC_OscInitTypeDef structure.
	 */
	RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
	RCC_OscInitStruct.HSIState = RCC_HSI_ON;
	RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
	RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
	RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI_DIV2;
	RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL4;
	if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK) {
		Error_Handler();
	}

	/** Initializes the CPU, AHB and APB buses clocks
	 */
	RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK
			| RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
	RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
	RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
	RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
	RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

	if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_0) != HAL_OK) {
		Error_Handler();
	}
}

/**
 * @brief TIM1 Initialization Function
 * @param None
 * @retval None
 */
static void MX_TIM1_Init(void) {

	/* USER CODE BEGIN TIM1_Init 0 */

	/* USER CODE END TIM1_Init 0 */

	TIM_ClockConfigTypeDef sClockSourceConfig = { 0 };
	TIM_MasterConfigTypeDef sMasterConfig = { 0 };
	TIM_OC_InitTypeDef sConfigOC = { 0 };
	TIM_BreakDeadTimeConfigTypeDef sBreakDeadTimeConfig = { 0 };

	/* USER CODE BEGIN TIM1_Init 1 */

	/* USER CODE END TIM1_Init 1 */
	htim1.Instance = TIM1;
	htim1.Init.Prescaler = 15;
	htim1.Init.CounterMode = TIM_COUNTERMODE_UP;
	htim1.Init.Period = 19999;
	htim1.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
	htim1.Init.RepetitionCounter = 0;
	htim1.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
	if (HAL_TIM_Base_Init(&htim1) != HAL_OK) {
		Error_Handler();
	}
	sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
	if (HAL_TIM_ConfigClockSource(&htim1, &sClockSourceConfig) != HAL_OK) {
		Error_Handler();
	}
	if (HAL_TIM_PWM_Init(&htim1) != HAL_OK) {
		Error_Handler();
	}
	sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
	sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
	if (HAL_TIMEx_MasterConfigSynchronization(&htim1, &sMasterConfig)
			!= HAL_OK) {
		Error_Handler();
	}
	sConfigOC.OCMode = TIM_OCMODE_PWM1;
	sConfigOC.Pulse = 0;
	sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
	sConfigOC.OCNPolarity = TIM_OCNPOLARITY_HIGH;
	sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
	sConfigOC.OCIdleState = TIM_OCIDLESTATE_RESET;
	sConfigOC.OCNIdleState = TIM_OCNIDLESTATE_RESET;
	if (HAL_TIM_PWM_ConfigChannel(&htim1, &sConfigOC, TIM_CHANNEL_1)
			!= HAL_OK) {
		Error_Handler();
	}
	if (HAL_TIM_PWM_ConfigChannel(&htim1, &sConfigOC, TIM_CHANNEL_2)
			!= HAL_OK) {
		Error_Handler();
	}
	sBreakDeadTimeConfig.OffStateRunMode = TIM_OSSR_DISABLE;
	sBreakDeadTimeConfig.OffStateIDLEMode = TIM_OSSI_DISABLE;
	sBreakDeadTimeConfig.LockLevel = TIM_LOCKLEVEL_OFF;
	sBreakDeadTimeConfig.DeadTime = 0;
	sBreakDeadTimeConfig.BreakState = TIM_BREAK_DISABLE;
	sBreakDeadTimeConfig.BreakPolarity = TIM_BREAKPOLARITY_HIGH;
	sBreakDeadTimeConfig.AutomaticOutput = TIM_AUTOMATICOUTPUT_DISABLE;
	if (HAL_TIMEx_ConfigBreakDeadTime(&htim1, &sBreakDeadTimeConfig)
			!= HAL_OK) {
		Error_Handler();
	}
	/* USER CODE BEGIN TIM1_Init 2 */

	/* USER CODE END TIM1_Init 2 */
	HAL_TIM_MspPostInit(&htim1);

}

/**
 * @brief USART2 Initialization Function
 * @param None
 * @retval None
 */
static void MX_USART2_UART_Init(void) {

	/* USER CODE BEGIN USART2_Init 0 */

	/* USER CODE END USART2_Init 0 */

	/* USER CODE BEGIN USART2_Init 1 */

	/* USER CODE END USART2_Init 1 */
	huart2.Instance = USART2;
	huart2.Init.BaudRate = 115200;
	huart2.Init.WordLength = UART_WORDLENGTH_8B;
	huart2.Init.StopBits = UART_STOPBITS_1;
	huart2.Init.Parity = UART_PARITY_NONE;
	huart2.Init.Mode = UART_MODE_TX_RX;
	huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
	huart2.Init.OverSampling = UART_OVERSAMPLING_16;
	if (HAL_UART_Init(&huart2) != HAL_OK) {
		Error_Handler();
	}
	/* USER CODE BEGIN USART2_Init 2 */

	/* USER CODE END USART2_Init 2 */

}

/**
 * @brief GPIO Initialization Function
 * @param None
 * @retval None
 */
static void MX_GPIO_Init(void) {
	GPIO_InitTypeDef GPIO_InitStruct = { 0 };
	/* USER CODE BEGIN MX_GPIO_Init_1 */

	/* USER CODE END MX_GPIO_Init_1 */

	/* GPIO Ports Clock Enable */
	__HAL_RCC_GPIOC_CLK_ENABLE();
	__HAL_RCC_GPIOA_CLK_ENABLE();

	/*Configure GPIO pin Output Level */
	HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13, GPIO_PIN_SET);

	/*Configure GPIO pin : PC13 */
	GPIO_InitStruct.Pin = GPIO_PIN_13;
	GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
	GPIO_InitStruct.Pull = GPIO_NOPULL;
	GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
	HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

	/* USER CODE BEGIN MX_GPIO_Init_2 */

	/* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

/**
 * @brief  This function is executed in case of error occurrence.
 * @retval None
 */
void Error_Handler(void) {
	/* USER CODE BEGIN Error_Handler_Debug */
	/* User can add his own implementation to report the HAL error return state */
	__disable_irq();
	while (1) {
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
