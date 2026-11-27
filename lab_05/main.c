#include <stdint.h>
#include <stm32f10x.h>

volatile uint32_t ms_ticks = 0;
volatile uint8_t  digit    = 0;   // текущая цифра 0..9

void SysTick_Handler(void) {
    ms_ticks++;
}

void delay_ms(uint32_t ms) {
    uint32_t start = ms_ticks;
    while ((ms_ticks - start) < ms) {
        __NOP();
    }
}

/* ---------- Пины ---------- */
#define OLED_SCLK_HIGH()  (GPIOA->BSRR = GPIO_BSRR_BS5)
#define OLED_SCLK_LOW()   (GPIOA->BSRR = GPIO_BSRR_BR5)
#define OLED_SDIN_HIGH()  (GPIOA->BSRR = GPIO_BSRR_BS7)
#define OLED_SDIN_LOW()   (GPIOA->BSRR = GPIO_BSRR_BR7)
#define OLED_RES_HIGH()   (GPIOB->BSRR = GPIO_BSRR_BS0)
#define OLED_RES_LOW()    (GPIOB->BSRR = GPIO_BSRR_BR0)
#define OLED_DC_HIGH()    (GPIOB->BSRR = GPIO_BSRR_BS1)
#define OLED_DC_LOW()     (GPIOB->BSRR = GPIO_BSRR_BR1)
#define OLED_CS_HIGH()    (GPIOB->BSRR = GPIO_BSRR_BS10)
#define OLED_CS_LOW()     (GPIOB->BSRR = GPIO_BSRR_BR10)

/* ---------- Шрифт 5x7 для цифр ---------- */
static const uint8_t font_digits[10][5] = {
    {0x3E,0x51,0x49,0x45,0x3E}, /* 0 */
    {0x00,0x42,0x7F,0x40,0x00}, /* 1 */
    {0x42,0x61,0x51,0x49,0x46}, /* 2 */
    {0x21,0x41,0x45,0x4B,0x31}, /* 3 */
    {0x18,0x14,0x12,0x7F,0x10}, /* 4 */
    {0x27,0x45,0x45,0x45,0x39}, /* 5 */
    {0x3C,0x4A,0x49,0x49,0x30}, /* 6 */
    {0x01,0x71,0x09,0x05,0x03}, /* 7 */
    {0x36,0x49,0x49,0x49,0x36}, /* 8 */
    {0x06,0x49,0x49,0x29,0x1E}, /* 9 */
};

/* ---------- Прототипы ---------- */
void SPI1_Init(void);
void SPI1_Write(uint8_t data);
void OLED_Write(uint8_t data, uint8_t isData);
void OLED_Init(void);
void OLED_Clear(void);
void OLED_SetPos(uint8_t x, uint8_t page);
void OLED_ShowDigit(uint8_t d, uint8_t x, uint8_t page);
void TIM1_Init_1s(void);

/* ---------- SPI (bit-bang) ---------- */
void SPI1_Init(void)
{
    RCC->APB2ENR |= RCC_APB2ENR_IOPAEN | RCC_APB2ENR_IOPBEN;

    GPIOA->CRL &= ~(GPIO_CRL_MODE5 | GPIO_CRL_CNF5);
    GPIOA->CRL |= (GPIO_CRL_MODE5_0 | GPIO_CRL_MODE5_1);

    GPIOA->CRL &= ~(GPIO_CRL_MODE7 | GPIO_CRL_CNF7);
    GPIOA->CRL |= (GPIO_CRL_MODE7_0 | GPIO_CRL_MODE7_1);

    GPIOB->CRL &= ~(GPIO_CRL_MODE0 | GPIO_CRL_CNF0);
    GPIOB->CRL |= (GPIO_CRL_MODE0_0 | GPIO_CRL_MODE0_1);

    GPIOB->CRL &= ~(GPIO_CRL_MODE1 | GPIO_CRL_CNF1);
    GPIOB->CRL |= (GPIO_CRL_MODE1_0 | GPIO_CRL_MODE1_1);

    GPIOB->CRH &= ~(GPIO_CRH_MODE10 | GPIO_CRH_CNF10);
    GPIOB->CRH |= (GPIO_CRH_MODE10_0 | GPIO_CRH_MODE10_1);

    OLED_CS_HIGH();
    OLED_SCLK_LOW();
    OLED_DC_LOW();

    OLED_RES_LOW();
    delay_ms(20);
    OLED_RES_HIGH();
    delay_ms(20);
}

void SPI1_Write(uint8_t data)
{
    for (uint8_t i = 0; i < 8; i++) {
        OLED_SCLK_LOW();
        if (data & 0x80) OLED_SDIN_HIGH();
        else             OLED_SDIN_LOW();
        OLED_SCLK_HIGH();
        data <<= 1;
    }
    OLED_SCLK_LOW();
}

void OLED_Write(uint8_t data, uint8_t isData)
{
    OLED_CS_LOW();
    if (isData) OLED_DC_HIGH();
    else        OLED_DC_LOW();
    SPI1_Write(data);
    OLED_CS_HIGH();
}

/* ---------- Инициализация SSD1306 ---------- */
void OLED_Init(void)
{
    SPI1_Init();

    OLED_Write(0xAE, 0);
    OLED_Write(0xD5, 0); OLED_Write(0x80, 0);
    OLED_Write(0xA8, 0); OLED_Write(0x3F, 0);
    OLED_Write(0xD3, 0); OLED_Write(0x00, 0);
    OLED_Write(0x40, 0);
    OLED_Write(0x8D, 0); OLED_Write(0x14, 0);
    OLED_Write(0x20, 0); OLED_Write(0x02, 0);
    OLED_Write(0xA1, 0);
    OLED_Write(0xC8, 0);
    OLED_Write(0xDA, 0); OLED_Write(0x12, 0);
    OLED_Write(0x81, 0); OLED_Write(0x7F, 0);
    OLED_Write(0xD9, 0); OLED_Write(0xF1, 0);
    OLED_Write(0xDB, 0); OLED_Write(0x40, 0);
    OLED_Write(0xA4, 0);
    OLED_Write(0xA6, 0);
    OLED_Write(0xAF, 0);
}

void OLED_Clear(void)
{
    for (uint8_t page = 0; page < 8; page++) {
        OLED_Write(0xB0 + page, 0);
        OLED_Write(0x00, 0);
        OLED_Write(0x10, 0);
        for (uint8_t col = 0; col < 128; col++)
            OLED_Write(0x00, 1);
    }
}

/* ---------- Позиционирование и вывод цифры ---------- */
void OLED_SetPos(uint8_t x, uint8_t page)
{
    OLED_Write(0xB0 + page, 0);
    OLED_Write(0x00 + (x & 0x0F), 0);
    OLED_Write(0x10 + ((x >> 4) & 0x0F), 0);
}

/* Рисуем одну цифру 5x7 в позиции (x, page) — с очисткой поля 6x8 */
void OLED_ShowDigit(uint8_t d, uint8_t x, uint8_t page)
{
    if (d > 9) d = 0;
    OLED_SetPos(x, page);
    for (uint8_t i = 0; i < 5; i++)
        OLED_Write(font_digits[d][i], 1);
    OLED_Write(0x00, 1);           /* межсимвольный пробел */
    /* нижняя строка страницы — пустая */
    OLED_SetPos(x, page + 1);
    for (uint8_t i = 0; i < 6; i++)
        OLED_Write(0x00, 1);
}

/* ---------- TIM1: период 1 с ---------- */
/*
 * Тактирование: APB2 = 72 МГц, TIM1 на APB2 (x2 если APB2 prescaler !=1).
 * Здесь считаем, что SYSCLK=72МГц, APB2=72МГц -> TIM1 clk = 72 МГц.
 * PSC = 7199  -> 10 кГц
 * ARR = 9999  -> 1 Гц (1 с)
 */
void TIM1_Init_1s(void)
{
    RCC->APB2ENR |= RCC_APB2ENR_TIM1EN;

    TIM1->PSC = 7199;
    TIM1->ARR = 9999;

    TIM1->DIER |= TIM_DIER_UIE;      /* разрешить прерывание по обновлению */
    TIM1->CR1  |= TIM_CR1_CEN;       /* запуск таймера */

    NVIC_EnableIRQ(TIM1_UP_IRQn);
    NVIC_SetPriority(TIM1_UP_IRQn, 1);
}

/* ---------- Обработчик прерывания TIM1 ---------- */
void TIM1_UP_IRQHandler(void)
{
    if (TIM1->SR & TIM_SR_UIF) {
        TIM1->SR &= ~TIM_SR_UIF;     /* сброс флага */

        digit = (digit + 1) % 10;    /* 0 -> 1 -> ... -> 9 -> 0 */
        OLED_ShowDigit(digit, 60, 3);/* центр экрана */
    }
}

/* ---------- main ---------- */
int __attribute__((noreturn)) main(void)
{
    /* SysTick — для delay_ms */
    SysTick->LOAD = 8000 - 1;
    SysTick->VAL  = 0;
    SysTick->CTRL = SysTick_CTRL_CLKSOURCE_Msk |
                    SysTick_CTRL_TICKINT_Msk |
                    SysTick_CTRL_ENABLE_Msk;

    OLED_Init();
    OLED_Clear();

    /* стартовая цифра 0 */
    digit = 0;
    OLED_ShowDigit(digit, 60, 3);

    /* запускаем TIM1 на 1 с */
    TIM1_Init_1s();

    while (1) {
        __WFI();   /* спим до прерывания */
    }
}