/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Whack-A-Mole Final Project (STM32F411)
  * @author         : Kelompok 4
  ******************************************************************************
  */
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/
#include "main.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "i2c-lcd.h"  // Wajib ada library ini
#include <stdio.h>    // Untuk sprintf
#include <stdlib.h>   // Untuk rand
/* USER CODE END Includes */

/* Private variables ---------------------------------------------------------*/
I2C_HandleTypeDef hi2c1;
SPI_HandleTypeDef hspi1;
TIM_HandleTypeDef htim2;

/* USER CODE BEGIN PV */
// --- GLOBAL VARIABLES ---
volatile uint8_t gameRunning = 0; // 0: Idle, 1: Playing, 2: Game Over
volatile uint32_t timeLeft = 60;
volatile uint32_t score = 0;
volatile uint8_t currentLevel = 1;
volatile int8_t playerInput = -1; // Menyimpan index tombol yg ditekan (0-8)

// Debounce Timer
uint32_t lastDebounceTime = 0;
const uint32_t DEBOUNCE_DELAY = 200; // ms

// --- HARDWARE MAPPING ---
// Urutan Tombol 1 - 9 (Sesuaikan wiring!)
// Index 0=Btn1, 1=Btn2 ... 5=Btn6(PB12) ... 8=Btn9
GPIO_TypeDef* BTN_PORTS[9] = {GPIOA, GPIOA, GPIOA, GPIOA, GPIOA, GPIOB, GPIOB, GPIOB, GPIOB};
uint16_t BTN_PINS[9] = {GPIO_PIN_0, GPIO_PIN_1, GPIO_PIN_2, GPIO_PIN_3, GPIO_PIN_6, GPIO_PIN_12, GPIO_PIN_0, GPIO_PIN_1, GPIO_PIN_2};

// Definisi Pin Lain
#define START_BTN_PORT GPIOA
#define START_BTN_PIN  GPIO_PIN_8
#define BUZZER_PORT    GPIOB
#define BUZZER_PIN     GPIO_PIN_10
#define LATCH_PORT     GPIOA
#define LATCH_PIN      GPIO_PIN_4 // Pin Latch (RCLK) Shift Register
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_I2C1_Init(void);
static void MX_SPI1_Init(void);
static void MX_TIM2_Init(void);

/* USER CODE BEGIN PFP */
void ShiftRegister_Send(uint16_t data);
void Update_Display(void);
void Buzzer_Beep(uint8_t type); 
void Reset_Game(void);
/* USER CODE END PFP */

int main(void)
{
  /* MCU Configuration--------------------------------------------------------*/
  HAL_Init();
  SystemClock_Config();
  MX_GPIO_Init();
  MX_I2C1_Init();
  MX_SPI1_Init();
  MX_TIM2_Init();

  /* USER CODE BEGIN 2 */
  // 1. Inisialisasi LCD
  lcd_init();
  lcd_clear();
  lcd_put_cur(0, 0); lcd_send_string(" WHACK-A-MOLE ");
  lcd_put_cur(1, 0); lcd_send_string(" PRESS START! ");
  
  // 2. Random Seed
  srand(HAL_GetTick());
  
  // 3. Matikan LED Awal
  ShiftRegister_Send(0x0000);
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    // ================= STATE: IDLE (MENU) =================
    if (gameRunning == 0) {
        // Cek Tombol Start (Polling mode karena cuma tekan sekali)
        if(HAL_GPIO_ReadPin(START_BTN_PORT, START_BTN_PIN) == GPIO_PIN_RESET) {
            HAL_Delay(50); // Debounce sederhana
            if(HAL_GPIO_ReadPin(START_BTN_PORT, START_BTN_PIN) == GPIO_PIN_RESET) {
                Reset_Game(); // Masuk ke game
            }
        }
    }
    
    // ================= STATE: PLAYING =================
    else if (gameRunning == 1) {
        // 1. Pilih Mole (LED) secara acak 0-8
        uint8_t activeMole = rand() % 9;
        
        // 2. Nyalakan LED via SPI (Shift Register Daisy Chain)
        // Bit 0-7 = IC1 (LED 1-8), Bit 8 = IC2 (LED 9)
        uint16_t ledData = (1 << activeMole); 
        ShiftRegister_Send(ledData);
        
        // 3. Tentukan Kecepatan (Interval) berdasarkan Level
        uint32_t interval = 1000; // Level 1 (Default)
        if (currentLevel == 2) interval = 500;
        else if (currentLevel == 3) interval = 250;
        
        // 4. Tunggu Input Pemain
        uint32_t spawnTime = HAL_GetTick();
        uint8_t hitSuccess = 0;
        playerInput = -1; // Reset memory input
        
        while ((HAL_GetTick() - spawnTime) < interval) {
            // Cek jika waktu habis total (Game Over)
            if (timeLeft == 0) {
                gameRunning = 2; 
                break;
            }
            
            // Cek Input Pemain (diset oleh EXTI Callback)
            if (playerInput != -1) {
                if (playerInput == activeMole) {
                    // --- BENAR (HIT) ---
                    score++;
                    Buzzer_Beep(0); // Beep Pendek
                    hitSuccess = 1;
                    
                    // Logic Naik Level
                    if (score >= 20) currentLevel = 3; // Contoh: >20 poin level 3
                    else if (score >= 10) currentLevel = 2;
                    
                    // --- CEK MENANG (WIN CONDITION) ---
                    if (currentLevel == 3 && score >= 10) { 
                        // Jika sudah Level 3 DAN Score >= 10 -> MENANG
                        lcd_clear();
                        lcd_put_cur(0, 4); lcd_send_string("YOU WIN!");
                        lcd_put_cur(1, 2); lcd_send_string("CHAMPION!");
                        Buzzer_Beep(2); // Beep Kemenangan
                        HAL_Delay(3000);
                        gameRunning = 0; // Balik ke menu
                    }
                    
                } else {
                    // --- SALAH PENCET (MISS) ---
                    Buzzer_Beep(1); // Beep Panjang
                    // Penalti: Turun Level (Minimal Level 1)
                    if (currentLevel > 1) currentLevel--;
                }
                break; // Keluar dari loop tunggu
            }
        }
        
        // 5. Cek Timeout (Tidak pencet apa-apa sampai waktu habis)
        if (hitSuccess == 0 && gameRunning == 1 && playerInput == -1) {
             // Penalti: Turun Level
             if (currentLevel > 1) currentLevel--;
             // Opsional: Bunyi beep error kecil
             // Buzzer_Beep(1);
        }

        // 6. Bersihkan (Matikan LED & Update Layar)
        ShiftRegister_Send(0x0000);
        Update_Display();
        
        // Jeda istirahat antar mole agar tidak terlalu stress
        HAL_Delay(100); 
    }
    
    // ================= STATE: GAME OVER =================
    else if (gameRunning == 2) {
        HAL_TIM_Base_Stop_IT(&htim2); // Matikan Timer
        ShiftRegister_Send(0x0000);   // Matikan semua LED
        
        // Tampilkan Skor Akhir
        lcd_clear();
        lcd_put_cur(0, 3); lcd_send_string("GAME OVER");
        char buff[16];
        sprintf(buff, "Score: %lu", score);
        lcd_put_cur(1, 3); lcd_send_string(buff);
        
        Buzzer_Beep(1); // Beep Panjang
        HAL_Delay(4000); // Tahan 4 detik
        
        // Reset ke Menu Awal
        gameRunning = 0;
        lcd_clear();
        lcd_put_cur(0, 0); lcd_send_string(" WHACK-A-MOLE ");
        lcd_put_cur(1, 0); lcd_send_string(" PRESS START! ");
    }

    /* USER CODE END WHILE */
  }
}

/* USER CODE BEGIN 4 */

// --- FUNGSI 1: MENGIRIM DATA KE SHIFT REGISTER (DAISY CHAIN) ---
void ShiftRegister_Send(uint16_t data) {
    // 1. Tarik Latch LOW (Siapkan data)
    HAL_GPIO_WritePin(LATCH_PORT, LATCH_PIN, GPIO_PIN_RESET);
    
    // 2. Pecah data 16-bit jadi 2 byte
    // Karena Daisy Chain: Data pertama yg dikirim akan terdorong ke IC terjauh (IC 2)
    // Data kedua akan diam di IC terdekat (IC 1)
    
    uint8_t dataIC2 = (data >> 8) & 0xFF; // Ambil 8 bit atas (LED 9)
    uint8_t dataIC1 = data & 0xFF;        // Ambil 8 bit bawah (LED 1-8)
    
    // Kirim via SPI
    HAL_SPI_Transmit(&hspi1, &dataIC2, 1, 10); // Dorong ke IC 2
    HAL_SPI_Transmit(&hspi1, &dataIC1, 1, 10); // Isi IC 1
    
    // 3. Tarik Latch HIGH (Tampilkan LED)
    HAL_GPIO_WritePin(LATCH_PORT, LATCH_PIN, GPIO_PIN_SET);
}

// --- FUNGSI 2: UPDATE LCD ---
void Update_Display(void) {
    char buff[16];
    
    // Baris 1: Skor & Level
    lcd_put_cur(0, 0); 
    sprintf(buff, "Sc:%lu Lv:%d   ", score, currentLevel);
    lcd_send_string(buff);
    
    // Baris 2: Waktu
    lcd_put_cur(1, 0);
    sprintf(buff, "Time:%lu s   ", timeLeft);
    lcd_send_string(buff);
}

// --- FUNGSI 3: BUNYI BUZZER ---
void Buzzer_Beep(uint8_t type) {
    HAL_GPIO_WritePin(BUZZER_PORT, BUZZER_PIN, GPIO_PIN_SET); // ON
    
    if(type == 0) {
        HAL_Delay(50); // Beep Pendek (Hit)
    } else if (type == 1) {
        HAL_Delay(300); // Beep Panjang (Salah/Timeout)
    } else {
        // Nada Menang (Tiga beep cepat)
        HAL_Delay(100); HAL_GPIO_WritePin(BUZZER_PORT, BUZZER_PIN, GPIO_PIN_RESET);
        HAL_Delay(50);  HAL_GPIO_WritePin(BUZZER_PORT, BUZZER_PIN, GPIO_PIN_SET);
        HAL_Delay(100); HAL_GPIO_WritePin(BUZZER_PORT, BUZZER_PIN, GPIO_PIN_RESET);
        HAL_Delay(50);  HAL_GPIO_WritePin(BUZZER_PORT, BUZZER_PIN, GPIO_PIN_SET);
        HAL_Delay(200);
    }
    
    HAL_GPIO_WritePin(BUZZER_PORT, BUZZER_PIN, GPIO_PIN_RESET); // OFF
}

// --- FUNGSI 4: RESET GAME ---
void Reset_Game(void) {
    score = 0;
    timeLeft = 60;     // Waktu main 60 detik
    currentLevel = 1;  // Reset level
    gameRunning = 1;   // Status bermain
    
    // Reset Timer Interrupt
    HAL_TIM_Base_Start_IT(&htim2); 
    lcd_clear();
}

// --- INTERRUPT 1: TIMER (Hitung Mundur Waktu) ---
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
  if (htim->Instance == TIM2) {
    if (gameRunning == 1) {
        if (timeLeft > 0) {
            timeLeft--;
        }
    }
  }
}

// --- INTERRUPT 2: GPIO EXTI (Baca Tombol Pemain) ---
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
    // Anti-Bouncing Software
    uint32_t currentMillis = HAL_GetTick();
    if ((currentMillis - lastDebounceTime) < DEBOUNCE_DELAY) return; 

    if (gameRunning == 1) {
        // Cek satu per satu tombol mana yang mengirim interrupt
        for(int i=0; i<9; i++) {
            if(GPIO_Pin == BTN_PINS[i]) {
                playerInput = i; // Simpan index tombol (0-8)
                lastDebounceTime = currentMillis;
                break; // Ketemu, keluar loop
            }
        }
    }
}
/* USER CODE END 4 */

void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Configure the main internal regulator output voltage
  */
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLM = 25;
  RCC_OscInitStruct.PLL.PLLN = 192;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = 4;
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

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_3) != HAL_OK)
  {
    Error_Handler();
  }
}

void Error_Handler(void)
{
  __disable_irq();
  while (1)
  {
  }
}

/* ============================================================================== */
/* TEMPELKAN KODE INI DI BAGIAN PALING BAWAH FILE main.c ANDA            */
/* ============================================================================== */

/* 1. FUNGSI INISIALISASI SISTEM (MX_Functions) */

static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  /* Enable Clock untuk Port A, B, C, H */
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOH_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /* Set Level Awal Output (Matikan Latch & Buzzer) */
  HAL_GPIO_WritePin(GPIOA, LATCH_Pin, GPIO_PIN_RESET);
  HAL_GPIO_WritePin(GPIOB, BUZZER_Pin, GPIO_PIN_RESET);

  /* Konfigurasi Pin LATCH (PA4) */
  GPIO_InitStruct.Pin = LATCH_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /* Konfigurasi Pin START BUTTON (PA8) */
  GPIO_InitStruct.Pin = START_BTN_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(START_BTN_GPIO_Port, &GPIO_InitStruct);

  /* Konfigurasi Pin BUZZER (PB10) */
  GPIO_InitStruct.Pin = BUZZER_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(BUZZER_GPIO_Port, &GPIO_InitStruct);

  /* Konfigurasi BUTTON GAME (PA0-PA3, PA6) - Interrupt Falling */
  GPIO_InitStruct.Pin = BTN1_Pin|BTN2_Pin|BTN3_Pin|BTN4_Pin|BTN5_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_FALLING;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /* Konfigurasi BUTTON GAME (PB12, PB0-PB2) - Interrupt Falling */
  GPIO_InitStruct.Pin = BTN6_Pin|BTN7_Pin|BTN8_Pin|BTN9_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_FALLING;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /* Aktifkan Interrupt (NVIC) untuk Tombol */
  HAL_NVIC_SetPriority(EXTI0_IRQn, 0, 0); HAL_NVIC_EnableIRQ(EXTI0_IRQn);
  HAL_NVIC_SetPriority(EXTI1_IRQn, 0, 0); HAL_NVIC_EnableIRQ(EXTI1_IRQn);
  HAL_NVIC_SetPriority(EXTI2_IRQn, 0, 0); HAL_NVIC_EnableIRQ(EXTI2_IRQn);
  HAL_NVIC_SetPriority(EXTI3_IRQn, 0, 0); HAL_NVIC_EnableIRQ(EXTI3_IRQn);
  HAL_NVIC_SetPriority(EXTI4_IRQn, 0, 0); HAL_NVIC_EnableIRQ(EXTI4_IRQn);
  HAL_NVIC_SetPriority(EXTI9_5_IRQn, 0, 0); HAL_NVIC_EnableIRQ(EXTI9_5_IRQn); // Untuk PA6
  HAL_NVIC_SetPriority(EXTI15_10_IRQn, 0, 0); HAL_NVIC_EnableIRQ(EXTI15_10_IRQn); // Untuk PB12
}

static void MX_I2C1_Init(void)
{
  hi2c1.Instance = I2C1;
  hi2c1.Init.ClockSpeed = 100000; // 100 kHz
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
}

static void MX_SPI1_Init(void)
{
  hspi1.Instance = SPI1;
  hspi1.Init.Mode = SPI_MODE_MASTER;
  hspi1.Init.Direction = SPI_DIRECTION_2LINES;
  hspi1.Init.DataSize = SPI_DATASIZE_8BIT;
  hspi1.Init.CLKPolarity = SPI_POLARITY_LOW;
  hspi1.Init.CLKPhase = SPI_PHASE_1EDGE;
  hspi1.Init.NSS = SPI_NSS_SOFT; // Kita pakai Latch manual (PA4)
  hspi1.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_32; 
  hspi1.Init.FirstBit = SPI_FIRSTBIT_MSB;
  hspi1.Init.TIMode = SPI_TIMODE_DISABLE;
  hspi1.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;
  if (HAL_SPI_Init(&hspi1) != HAL_OK)
  {
    Error_Handler();
  }
}

static void MX_TIM2_Init(void)
{
  TIM_ClockConfigTypeDef sClockSourceConfig = {0};
  TIM_MasterConfigTypeDef sMasterConfig = {0};

  htim2.Instance = TIM2;
  /* Prescaler 9600-1 -> Clock 10kHz (0.1ms). Period 10000-1 -> 1 Detik */
  htim2.Init.Prescaler = 9600 - 1; 
  htim2.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim2.Init.Period = 10000 - 1; 
  htim2.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim2.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_Base_Init(&htim2) != HAL_OK)
  {
    Error_Handler();
  }
  
  sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
  HAL_TIM_ConfigClockSource(&htim2, &sClockSourceConfig);
  
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  HAL_TIMEx_MasterConfigSynchronization(&htim2, &sMasterConfig);

  /* Aktifkan Interrupt Timer */
  HAL_NVIC_SetPriority(TIM2_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(TIM2_IRQn);
}

/* 2. FUNGSI KONFIGURASI PIN (MSP Init) - Pengganti stm32f4xx_hal_msp.c */

void HAL_I2C_MspInit(I2C_HandleTypeDef* hi2c)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  if(hi2c->Instance==I2C1)
  {
    __HAL_RCC_GPIOB_CLK_ENABLE();
    __HAL_RCC_I2C1_CLK_ENABLE(); // Enable Clock I2C

    /* PB6: SCL, PB7: SDA */
    GPIO_InitStruct.Pin = LCD_SCL_Pin|LCD_SDA_Pin;
    GPIO_InitStruct.Mode = GPIO_MODE_AF_OD;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    GPIO_InitStruct.Alternate = GPIO_AF4_I2C1;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
  }
}

void HAL_SPI_MspInit(SPI_HandleTypeDef* hspi)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  if(hspi->Instance==SPI1)
  {
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_SPI1_CLK_ENABLE(); // Enable Clock SPI

    /* PA5: SCK, PA7: MOSI */
    GPIO_InitStruct.Pin = SCK_Pin|DATA_Pin;
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    GPIO_InitStruct.Alternate = GPIO_AF5_SPI1;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
  }
}

void HAL_TIM_Base_MspInit(TIM_HandleTypeDef* htim_base)
{
  if(htim_base->Instance==TIM2)
  {
    __HAL_RCC_TIM2_CLK_ENABLE(); // Enable Clock Timer 2
  }
}

/* 3. INTERRUPT SERVICE ROUTINES */

// Handler untuk EXTI Line 0 (PA0, PB0)
void EXTI0_IRQHandler(void) { HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_0); }
// Handler untuk EXTI Line 1 (PA1, PB1)
void EXTI1_IRQHandler(void) { HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_1); }
// Handler untuk EXTI Line 2 (PA2, PB2)
void EXTI2_IRQHandler(void) { HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_2); }
// Handler untuk EXTI Line 3 (PA3)
void EXTI3_IRQHandler(void) { HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_3); }
// Handler untuk EXTI Line 4 (PA4 - Latch, tapi tidak interrupt, aman)
void EXTI4_IRQHandler(void) { HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_4); }
// Handler untuk EXTI Line 9-5 (PA6)
void EXTI9_5_IRQHandler(void) { HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_6); }
// Handler untuk EXTI Line 15-10 (PB12)
void EXTI15_10_IRQHandler(void) { HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_12); }
// Handler untuk Timer 2
void TIM2_IRQHandler(void) { HAL_TIM_IRQHandler(&htim2); }

void SysTick_Handler(void)
{
  HAL_IncTick();
}