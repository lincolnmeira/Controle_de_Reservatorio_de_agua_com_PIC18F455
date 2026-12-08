/*
 * TESTE DE BANCADA - ACEPIC PRO V3 (PIC18F4550, cristal de 8 MHz)
 * Projeto Final GCET1029 - Lincoln e Antonio
 * Compilador: MPLAB XC8 v3.10 / MPLAB X 6.35
 *
 * O que este programa faz, em ordem:
 *   ETAPA 1: pisca os LEDs L9-L16 (porta D) por 1,5 s
 *            -> se piscarem, a gravacao e a execucao estao OK.
 *   ETAPA 2: inicializa o LCD (RS = RE0, EN = RE1, D0-D7 = RD0-RD7)
 *            -> linha 1: "ACEPIC LCD  OK"
 *            -> linha 2: contador e estado de RB2, RB1, RB0 (botoes)
 *   Todo 1 s: relé (RA3) troca de estado (estalo), buzzer (RC1) faz um
 *            bip, e uma linha sai pela serial (9600 8N1) para o AN1310ui.
 *   A cada 5 s o LCD e inicializado de novo (recupera falha de partida).
 *
 * Se o LCD ficar em branco, mude LCD_RS_PIN para 2 (RS em RE2) e regrave.
 */
#pragma config FOSC = HS, FCMEN = OFF, IESO = OFF
#pragma config PWRT = ON, BOR = OFF, WDT = OFF
#pragma config MCLRE = ON, PBADEN = OFF
#pragma config LVP = OFF, XINST = OFF

#define _XTAL_FREQ 8000000
#include <xc.h>
#include <stdint.h>

#define LCD_RS_PIN  0               /* 0: RS em RE0 (manual ACEPIC)          */
                                    /* 2: RS em RE2 (como na PICGenios)      */
#if LCD_RS_PIN == 0
  #define LCD_RS    LATEbits.LATE0
#else
  #define LCD_RS    LATEbits.LATE2
#endif
#define LCD_EN      LATEbits.LATE1
#define LCD_DATA    LATD
#define RELE        LATAbits.LATA3  /* rele da ACEPIC: RA3 (DIP1-10 ON)      */
#define BUZZER      LATCbits.LATC1  /* buzzer: RC1 (DIP2-5 ON)               */

void __interrupt() isr(void)        /* vazia: obrigatoria com o AN1310       */
{
}

static void lcd_pulse(void)
{
    LCD_EN = 1; __delay_us(5);
    LCD_EN = 0; __delay_us(60);
}

static void lcd_cmd(uint8_t c)
{
    LCD_RS = 0;
    LCD_DATA = c;
    lcd_pulse();
    if (c <= 0x03) __delay_ms(3);
}

static void lcd_putc(char c)
{
    LCD_RS = 1;
    LCD_DATA = (uint8_t)c;
    lcd_pulse();
}

static void lcd_init(void)
{
    LCD_EN = 0; LCD_RS = 0;
    __delay_ms(50);
    LCD_DATA = 0x38; lcd_pulse(); __delay_ms(5);
    LCD_DATA = 0x38; lcd_pulse(); __delay_ms(1);
    LCD_DATA = 0x38; lcd_pulse(); __delay_ms(1);
    lcd_cmd(0x38);                  /* 8 bits, 2 linhas */
    lcd_cmd(0x0C);                  /* display on       */
    lcd_cmd(0x06);                  /* incrementa       */
    lcd_cmd(0x01);                  /* limpa            */
}

static void lcd_line(uint8_t row, const char *s)   /* 16 caracteres */
{
    lcd_cmd(row ? 0xC0 : 0x80);
    for (uint8_t i = 0; i < 16; i++) lcd_putc(s[i]);
}

static void uart_putc(char c) { while (!PIR1bits.TXIF) { } TXREG = (uint8_t)c; }
static void uart_puts(const char *s) { while (*s) uart_putc(*s++); }

void main(void)
{
    uint8_t n = 0;
    char l2[17] = "N=000 RB210=111 ";

    ADCON1 = 0x0F;                  /* todos os pinos digitais */
    CMCON  = 0x07;
    TRISA = 0x00;  LATA = 0x00;     /* RA3 = rele (saida)      */
    TRISB = 0x07;  LATB = 0x00;     /* RB0-RB2 entradas        */
    TRISC = 0xFD;  LATC = 0x00;     /* RC1 = buzzer (saida)    */
    TRISD = 0x00;  LATD = 0x00;     /* LCD / LEDs L9-L16       */
    TRISE = 0x00;  LATE = 0x00;
    TXSTA = 0x24; RCSTA = 0x90; BAUDCON = 0x00;
    SPBRG = 51;                     /* 9600 bps a 8 MHz        */

    /* ETAPA 1: LEDs da porta D */
    for (uint8_t i = 0; i < 6; i++) {
        LATD = (i & 1) ? 0x55 : 0xAA;
        __delay_ms(250);
    }
    LATD = 0x00;

    /* ETAPA 2: LCD */
    lcd_init();
    lcd_line(0, "ACEPIC LCD  OK  ");

    while (1) {
        if ((n % 5) == 0) {         /* reinicializa o LCD de tempos em tempos */
            lcd_init();
            lcd_line(0, "ACEPIC LCD  OK  ");
        }

        RELE = RELE ? 0 : 1;        /* estalo do rele */
        BUZZER = 1; __delay_ms(100); BUZZER = 0;

        l2[2] = (char)('0' + (n / 100) % 10);
        l2[3] = (char)('0' + (n / 10) % 10);
        l2[4] = (char)('0' + n % 10);
        l2[12] = (PORTB & 0x04) ? '1' : '0';
        l2[13] = (PORTB & 0x02) ? '1' : '0';
        l2[14] = (PORTB & 0x01) ? '1' : '0';
        lcd_line(1, l2);

        uart_puts("ACEPIC ok n=");
        uart_putc(l2[2]); uart_putc(l2[3]); uart_putc(l2[4]);
        uart_puts("\r\n");

        n++;
        __delay_ms(900);
    }
}