#include <LPC17xx.h>
#include <stdio.h>

#define TRIG      (1U << 15)
#define ECHO      (1U << 16)

#define LCD_DATA  0x07800000
#define LCD_RS    (1U << 27)
#define LCD_EN    (1U << 28)
#define LCD_CTRL  (LCD_RS | LCD_EN)

// LED connections
#define LED_MASK1 0x07800000 // P1.23 - P1.26
#define LED_MASK2 0x00003C00 // P2.10 - P2.13

// Buzzer connection
#define BUZ_PIN   11
#define BUZ_MASK  (1U << BUZ_PIN)
#define ACTIVE_HIGH 1

void delay_us(unsigned int us)
{
    volatile unsigned int i, j;

    for (i = 0; i < us; i++)
        for (j = 0; j < 10; j++);
}

void delay_ms(unsigned int ms)
{
    while (ms--)
        delay_us(1000);
}

// Buzzer control
void buz_set(int on)
{
    if (on == ACTIVE_HIGH)
        LPC_GPIO0->FIOSET = BUZ_MASK;
    else
        LPC_GPIO0->FIOCLR = BUZ_MASK;
}

// Generate tone
void tone(unsigned int half_us, unsigned int cycles)
{
    while (cycles--)
    {
        buz_set(1);
        delay_us(half_us);

        buz_set(0);
        delay_us(half_us);
    }
}

// Wailing sound
void wail(void)
{
    unsigned int h;

    for (h = 400; h > 150; h -= 5)
        tone(h, 6);

    for (h = 150; h < 400; h += 5)
        tone(h, 6);
}

// LCD functions
void lcd_write(unsigned char data)
{
    LPC_GPIO0->FIOCLR = LCD_DATA;
    LPC_GPIO0->FIOSET = ((unsigned int)(data & 0x0F) << 23);

    LPC_GPIO0->FIOSET = LCD_EN;
    delay_us(2);

    LPC_GPIO0->FIOCLR = LCD_EN;
    delay_us(50);
}

void lcd_com(unsigned char cmd)
{
    LPC_GPIO0->FIOCLR = LCD_RS;

    lcd_write(cmd >> 4);
    lcd_write(cmd & 0x0F);

    if (cmd == 0x01 || cmd == 0x02)
        delay_ms(2);
}

void lcd_data(unsigned char data)
{
    LPC_GPIO0->FIOSET = LCD_RS;

    lcd_write(data >> 4);
    lcd_write(data & 0x0F);
}

void lcd_puts(char *str)
{
    while (*str)
        lcd_data(*str++);
}

void lcd_init(void)
{
    delay_ms(20);

    LPC_GPIO0->FIOCLR = LCD_RS | LCD_EN;

    lcd_write(0x03);
    delay_ms(5);

    lcd_write(0x03);
    delay_us(150);

    lcd_write(0x03);
    lcd_write(0x02);

    lcd_com(0x28);
    lcd_com(0x0C);
    lcd_com(0x06);
    lcd_com(0x01);
    delay_ms(2);
}

// Ultrasonic sensor
unsigned int get_distance(void)
{
    unsigned int timeout = 0;
    unsigned int duration = 0;

    LPC_GPIO0->FIOCLR = TRIG;
    delay_us(2);

    LPC_GPIO0->FIOSET = TRIG;
    delay_us(10);

    LPC_GPIO0->FIOCLR = TRIG;

    // Wait for ECHO HIGH
    while (!(LPC_GPIO0->FIOPIN & ECHO))
    {
        delay_us(1);

        if (++timeout > 30000)
            return 999;
    }

    // Measure ECHO duration
    while (LPC_GPIO0->FIOPIN & ECHO)
    {
        delay_us(1);

        if (++duration > 30000)
            return 999;
    }

    return duration / 58;
}

// Display distance using 8 LEDs
void display_leds(unsigned int distance)
{
    unsigned int n;
    unsigned int low_count, high_count;
    unsigned int pattern1, pattern2;

    if (distance == 999 || distance > 80)
        n = 0;
    else if (distance <= 10)
        n = 8;
    else
        n = (80 - distance) / 10 + 1;

    // First four LEDs: P1.23 to P1.26
    low_count = (n > 4) ? 4 : n;

    // Next four LEDs: P2.10 to P2.13
    high_count = (n > 4) ? n - 4 : 0;

    pattern1 = ((1U << low_count) - 1U) << 23;
    pattern2 = ((1U << high_count) - 1U) << 10;

    LPC_GPIO1->FIOCLR = LED_MASK1;
    LPC_GPIO2->FIOCLR = LED_MASK2;

    LPC_GPIO1->FIOSET = pattern1;
    LPC_GPIO2->FIOSET = pattern2;
}

int main(void)
{
    unsigned int distance;
    char line[17];

    SystemInit();
    SystemCoreClockUpdate();

    // Configure buzzer P0.11 as GPIO
    LPC_PINCON->PINSEL0 &= ~(3U << 22);

    // Configure TRIG P0.15 as GPIO
    LPC_PINCON->PINSEL0 &= ~(3U << 30);

    // Configure ECHO P0.16 as GPIO
    LPC_PINCON->PINSEL1 &= ~(3U << 0);

    // Configure LCD P0.23 to P0.28 as GPIO
    LPC_PINCON->PINSEL1 &= ~(0xFFFU << 14);

    // Configure LED pins as GPIO
    LPC_PINCON->PINSEL3 &= ~(
        (3U << 14) |
        (3U << 16) |
        (3U << 18) |
        (3U << 20)
    );

    LPC_PINCON->PINSEL4 &= ~(
        (3U << 20) |
        (3U << 22) |
        (3U << 24) |
        (3U << 26)
    );

    // Configure directions
    LPC_GPIO0->FIODIR |= TRIG | LCD_DATA |
                         LCD_CTRL | BUZ_MASK;

    LPC_GPIO0->FIODIR &= ~ECHO;

    LPC_GPIO1->FIODIR |= LED_MASK1;
    LPC_GPIO2->FIODIR |= LED_MASK2;

    // Clear outputs
    LPC_GPIO0->FIOCLR = TRIG | LCD_DATA | LCD_CTRL;

    LPC_GPIO1->FIOCLR = LED_MASK1;
    LPC_GPIO2->FIOCLR = LED_MASK2;

    buz_set(0);

    lcd_init();

    while (1)
    {
        distance = get_distance();

        // Update LEDs
        display_leds(distance);

        // LCD first line
        lcd_com(0x80);
        if (distance == 999)
            lcd_puts("Distance: Error ");
        else
        {
            sprintf(line, "Distance: %3u cm", distance);
            lcd_puts(line);
        }

        // LCD second line
        lcd_com(0xC0);

        if (distance == 999)
        {
            lcd_puts("Check Sensor    ");
            buz_set(0);
        }
        else if (distance < 25)
        {
            lcd_puts("TOO CLOSE!      ");

            wail();

            buz_set(0);
        }
        else if (distance > 80)
        {
            lcd_puts("Out of range    ");
            buz_set(0);
        }
        else
        {
            lcd_puts("Measuring...    ");
            buz_set(0);
        }

        delay_ms(150);
    }
}
