/*
 * Saneamento: Controle de Reservatorio de Agua com PIC18F4550
 * Projeto Final - Etapa 1 - GCET1029 Sistemas Microcontrolados - UFRB
 *
 * Compilador : MPLAB XC8 v3.10  (MPLAB X IDE 6.35)
 * Alvo       : PICSimLab, placa "PICGenios" (PIC18F4550) e kit fisico
 * Saida de estado: terminal serial do PC (9600 8N1). O LCD fica desativado
 *              quando USE_LCD = 0.
 *
 * Mapa de pinos :
 *   Potenciometro 1 (nivel) ...... RA0/AN0   ADC 10 bits
 *   Rele da bomba ................ RC0 (PICGenios) / RA3 (ACEPIC)
 *   Buzzer ....................... RC1
 *   LED bomba ligada ............. RB4
 *   LED alarme ................... RB5
 *   S1 (modo AUTO/MANUAL) ........ RB0/INT0
 *   S2 (bomba manual) ............ RB1/INT1
 *   S3 (reconhece alarme) ........ RB2/INT2
 *   LCD 16x2 (8 bits) ............ RD0-RD7, EN=RE1, RS=RE2 (PICGenios) / RE0 (ACEPIC)
 *   Timer0 ....................... tick de 10 ms
 *
 * Controle: nivel <= 25 % liga a bomba, >= 85 % desliga (histerese).
 * Alarmes : CRITICO (<= 10 %), TRANSBORDAMENTO (>= 95 %) e FALHA DA BOMBA.
 *
 * ALTERACOES desta versao (log serial ilegivel na ACEPIC):
 *   1) _XTAL_FREQ = 20 MHz (cristal esperado na ACEPIC; ajuste se for outro)
 *   2) UART com gerador de 16 bits (BRG16): funciona para 8, 20 ou 48 MHz
 *   3) ADC com clock Fosc/32 (a 20 MHz, Fosc/8 deixava o TAD abaixo do minimo)
 */

#include <xc.h>
#include <stdint.h>
#include <stdbool.h>

/* ===================== CONFIGURACAO (AJUSTAR SE PRECISO) ================== */
#define BOARD_ACEPIC    1           /* 0: PICGenios (PICSimLab)                  */
                                    /* 1: ACEPIC PRO V3 (placa fisica)           */
                                    /*    muda o RS do LCD (RE2 -> RE0) e o rele */
                                    /*    (RC0 -> RA3), conforme manual ACEPIC   */
#define USE_LCD         0           /* 1: usa o LCD 16x2 ; 0: so serial no PC    */
#define _XTAL_FREQ      20000000UL  /* FREQUENCIA DA CPU: 8000000UL, 20000000UL  */
                                    /* ou 48000000UL conforme a placa            */
#define BTN_AUTODETECT  1           /* 1: descobre a polaridade lendo RB0-RB2 no */
                                    /*    boot (botoes soltos, nao segure nada!) */
#define BTN_ATIVO_ALTO  1           /* usado so se BTN_AUTODETECT = 0:           */
                                    /* 1: pressionado = nivel alto (RB=1)        */
                                    /* 0: pressionado = nivel baixo              */
#define USE_UART        1           /* 1: log serial 9600 8N1                   */
#define LOG_AMOSTRAS    3           /* linha de log a cada 3 x 100 ms = 300 ms  */
#define UART_BAUD       9600UL

/* Regras de controle  */
#define NIVEL_LIGA          25      /* % : liga a bomba                         */
#define NIVEL_DESLIGA       85      /* % : desliga a bomba                      */
#define NIVEL_CRITICO       10      /* % : alarme critico                       */
#define NIVEL_TRANSB        95      /* % : alarme de transbordamento            */
#define ALTURA_CM           200     /* 100 % = 200 cm (slide 6)                 */

/* Falha da bomba: bomba ligada e o nivel nao sobe SUBIDA_MIN % em JANELA */
#define FALHA_JANELA        50      /* amostras de 100 ms = 5 s (demo)          */
#define FALHA_SUBIDA_MIN    2       /* % minimo de subida na janela             */

/* Tempos  */
#define TICK_MS             10
#define AMOSTRA_TICKS       10      /* 100 ms : leitura ADC + controle          */
#define LCD_TICKS           20      /* 200 ms : atualiza display                */
#define DEBOUNCE_TICKS      5       /* 50 ms                                    */

/* Bits de configuracao do PIC18F4550
 * (so valem se gravados com um gravador; pelo bootloader AN1310 com
 *  "Config Bits" desmarcado eles NAO sao aplicados) */
#pragma config PLLDIV = 1, CPUDIV = OSC1_PLL2, USBDIV = 1
#pragma config FOSC = HS, FCMEN = OFF, IESO = OFF
#pragma config PWRT = OFF, BOR = OFF, VREGEN = OFF
#pragma config WDT = OFF, WDTPS = 32768
#pragma config PBADEN = OFF, MCLRE = ON, LPT1OSC = OFF
#pragma config STVREN = ON, LVP = OFF, XINST = OFF, DEBUG = OFF

/* ============================== PINOS ===================================== */
#if BOARD_ACEPIC
  #define PUMP_LAT  LATAbits.LATA3  /* rele da ACEPIC: RA3 (DIP1-10 ON)      */
  #define LCD_RS    LATEbits.LATE0  /* ACEPIC: RS = RE0                      */
#else
  #define PUMP_LAT  LATCbits.LATC0  /* rele 1 da PICGenios                   */
  #define LCD_RS    LATEbits.LATE2  /* PICGenios (simulador): RS = RE2       */
#endif
#define BUZ_LAT     LATCbits.LATC1
#define LED_PUMP    LATBbits.LATB4
#define LED_ALM     LATBbits.LATB5
#define LCD_EN      LATEbits.LATE1
#define LCD_DATA    LATD

/* Mascara de alarmes */
#define ALM_CRIT    0x01
#define ALM_OVER    0x02
#define ALM_FAULT   0x04

/* Timer0: 16 bits, prescaler 1:8 -> tick de 10 ms */
#define T0_PRESET   ((uint16_t)(65536UL - (_XTAL_FREQ / 4UL / 8UL / (1000UL / TICK_MS))))

/* UART: BRG16 = 1 e BRGH = 1 -> baud = Fosc / (4 * (SPBRGH:SPBRG + 1)) */
#define UART_SPBRG  ((uint16_t)((_XTAL_FREQ / 4UL / UART_BAUD) - 1UL))

/* ============================ VARIAVEIS =================================== */
/* Compartilhadas com a ISR */
static volatile uint8_t ticks = 0;        /* ticks de 10 ms pendentes           */
static volatile uint8_t evt_mode = 0;     /* S1 pressionado                     */
static volatile uint8_t evt_pump = 0;     /* S2 pressionado                     */
static volatile uint8_t evt_ack  = 0;     /* S3 pressionado                     */
static volatile uint8_t deb[3] = {0, 0, 0};

/* Estado do sistema (somente laco principal) */
static bool     auto_mode = true;
static bool     pump_on   = false;
static bool     fault     = false;        /* falha da bomba (travada ate S3)    */
static uint8_t  alarms    = 0;
static uint8_t  ack_mask  = 0;            /* alarmes ja reconhecidos            */
static uint8_t  level_pct = 0;
static uint16_t level_cm  = 0;
static uint8_t  fault_ref = 0;
static uint8_t  fault_cnt = 0;
static uint8_t  phase     = 0;            /* fase do pisca (a cada 100 ms)      */

/* =============================== ISR ====================================== */
void __interrupt() isr(void)
{
    /* Timer0: base de tempo de 10 ms e fim do debounce */
    if (INTCONbits.TMR0IE && INTCONbits.TMR0IF) {
        INTCONbits.TMR0IF = 0;
        TMR0H = (uint8_t)(T0_PRESET >> 8);      /* escrever TMR0H antes de TMR0L */
        TMR0L = (uint8_t)(T0_PRESET & 0xFF);
        if (ticks < 250) ticks++;

        if (deb[0] && --deb[0] == 0) { INTCONbits.INT0IF = 0;  INTCONbits.INT0IE = 1; }
        if (deb[1] && --deb[1] == 0) { INTCON3bits.INT1IF = 0; INTCON3bits.INT1IE = 1; }
        if (deb[2] && --deb[2] == 0) { INTCON3bits.INT2IF = 0; INTCON3bits.INT2IE = 1; }
    }

    /* S1: troca de modo. Desabilita a propria INT ate o debounce acabar */
    if (INTCONbits.INT0IE && INTCONbits.INT0IF) {
        INTCONbits.INT0IF = 0;
        INTCONbits.INT0IE = 0;
        deb[0] = DEBOUNCE_TICKS;
        evt_mode = 1;
    }
    /* S2: bomba manual */
    if (INTCON3bits.INT1IE && INTCON3bits.INT1IF) {
        INTCON3bits.INT1IF = 0;
        INTCON3bits.INT1IE = 0;
        deb[1] = DEBOUNCE_TICKS;
        evt_pump = 1;
    }
    /* S3: reconhece alarme */
    if (INTCON3bits.INT2IE && INTCON3bits.INT2IF) {
        INTCON3bits.INT2IF = 0;
        INTCON3bits.INT2IE = 0;
        deb[2] = DEBOUNCE_TICKS;
        evt_ack = 1;
    }
}

/* ============================ FORMATACAO ================================== */
static void fmt3(char *p, uint16_t v)
{
    p[0] = (char)('0' + (v / 100) % 10);
    p[1] = (char)('0' + (v / 10) % 10);
    p[2] = (char)('0' + v % 10);
}

#if USE_LCD
/* ================================ LCD ===================================== */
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
    if (c <= 0x03) __delay_ms(3);       /* clear / home sao lentos */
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
    __delay_ms(40);
    LCD_DATA = 0x38; lcd_pulse(); __delay_ms(5);
    LCD_DATA = 0x38; lcd_pulse(); __delay_ms(1);
    LCD_DATA = 0x38; lcd_pulse(); __delay_ms(1);
    lcd_cmd(0x38);      /* 8 bits, 2 linhas, 5x8  */
    lcd_cmd(0x0C);      /* display on, cursor off */
    lcd_cmd(0x06);      /* incrementa cursor      */
    lcd_cmd(0x01);      /* limpa                  */
}

static void lcd_line(uint8_t row, const char *s)   /* escreve 16 caracteres */
{
    lcd_cmd(row ? 0xC0 : 0x80);
    for (uint8_t i = 0; i < 16; i++) lcd_putc(s[i]);
}

static void alarm_text(char *p)   /* 5 caracteres */
{
    const char *t = "OK   ";
    if      (alarms & ALM_FAULT) t = "FALHA";
    else if (alarms & ALM_OVER)  t = "TRANS";
    else if (alarms & ALM_CRIT)  t = "CRIT ";
    for (uint8_t i = 0; i < 5; i++) p[i] = t[i];
}

static void lcd_refresh(void)
{
    char l1[17] = "Nivel:000% 000cm";
    char l2[17] = "AUTO B:OFF      ";

    fmt3(&l1[6], level_pct);
    fmt3(&l1[11], level_cm);

    /* linha 2: "AUTO B:ON  !FALHA" -> modo, bomba, '!' se alarme nao reconhecido, texto */
    const char *m = auto_mode ? "AUTO" : "MAN ";
    for (uint8_t i = 0; i < 4; i++) l2[i] = m[i];
    l2[4] = ' '; l2[5] = 'B'; l2[6] = ':';
    l2[7] = 'O';
    l2[8] = pump_on ? 'N' : 'F';
    l2[9] = pump_on ? ' ' : 'F';
    l2[10] = (alarms & (uint8_t)~ack_mask) ? '!' : ' ';
    alarm_text(&l2[11]);

    lcd_line(0, l1);
    lcd_line(1, l2);
}
#endif /* USE_LCD */

/* ================================ ADC ===================================== */
static uint16_t adc_read_once(void)
{
    __delay_us(20);                     /* aquisicao */
    ADCON0bits.GO_nDONE = 1;
    while (ADCON0bits.GO_nDONE) { }
    return (uint16_t)(((uint16_t)ADRESH << 8) | ADRESL);
}

static void sample_level(void)
{
    uint16_t sum = 0;
    for (uint8_t i = 0; i < 4; i++) sum += adc_read_once();   /* media de 4 */
    uint16_t adc = sum >> 2;                                  /* 0..1023   */
    level_pct = (uint8_t)(((uint32_t)adc * 100UL + 511UL) / 1023UL);
    level_cm  = (uint16_t)(((uint32_t)adc * ALTURA_CM + 511UL) / 1023UL);
}

/* ================================ UART ==================================== */
#if USE_UART
static void uart_putc(char c) { while (!PIR1bits.TXIF) { } TXREG = (uint8_t)c; }
static void uart_puts(const char *s) { while (*s) uart_putc(*s++); }
static void uart_num3(uint16_t v)
{
    char b[3]; fmt3(b, v);
    uart_putc(b[0]); uart_putc(b[1]); uart_putc(b[2]);
}
static void uart_alarmes(uint8_t a)
{
    if (!a) uart_puts("nenhum");
    if (a & ALM_CRIT)  uart_puts("CRITICO ");
    if (a & ALM_OVER)  uart_puts("TRANSBORDO ");
    if (a & ALM_FAULT) uart_puts("FALHA_BOMBA ");
}
/* Linha periodica: nivel em %, barra, cm, bomba, modo e alarmes */
static void uart_log(void)
{
    uint8_t n = level_pct / 10;
    if (n > 10) n = 10;
    uart_puts("Nivel="); uart_num3(level_pct); uart_puts("% [");
    for (uint8_t i = 0; i < 10; i++) uart_putc(i < n ? '#' : '-');
    uart_puts("] "); uart_num3(level_cm); uart_puts("cm | Bomba=");
    uart_puts(pump_on ? "ON " : "OFF");
    uart_puts(" | "); uart_puts(auto_mode ? "AUTO" : "MAN ");
    uart_puts(" | Alarme="); uart_alarmes(alarms);
    uart_puts("\r\n");
}
/* Eventos: uma linha cada vez que algo muda (util para o roteiro de teste) */
static void ev_texto(const char *t)
{
    uart_puts("[EVENTO] "); uart_puts(t); uart_puts("\r\n");
}
static void ev_bomba(bool on)
{
    uart_puts(on ? "[EVENTO] Bomba LIGADA em " : "[EVENTO] Bomba DESLIGADA em ");
    uart_num3(level_pct); uart_puts("%\r\n");
}
static void ev_alarmes(uint8_t a)
{
    uart_puts("[EVENTO] Alarme: "); uart_alarmes(a); uart_puts("\r\n");
}
#else
#define uart_puts(s)   ((void)0)
#define ev_texto(t)    ((void)0)
#define ev_bomba(on)   ((void)0)
#define ev_alarmes(a)  ((void)0)
#endif

/* ============================== CONTROLE ================================== */
static void set_pump(bool on)
{
    if (on && !pump_on) {               /* nova partida: reinicia monitor de falha */
        fault_ref = level_pct;
        fault_cnt = 0;
    }
    if (on != pump_on) ev_bomba(on);
    pump_on  = on;
    PUMP_LAT = on ? 1 : 0;
    LED_PUMP = on ? 1 : 0;
}

/* Executado a cada 100 ms, apos sample_level() */
static void control_step(void)
{
    uint8_t a = 0;

    /* Intertravamento: nunca bombeia com tanque cheio */
    if (level_pct >= NIVEL_TRANSB) {
        set_pump(false);
    } else if (auto_mode) {
        /* Histerese: so muda de estado nos limites */
        if (level_pct <= NIVEL_LIGA)         set_pump(true);
        else if (level_pct >= NIVEL_DESLIGA) set_pump(false);
    }

    if (fault) set_pump(false);         /* falha travada: bomba bloqueada ate S3 */

    /* Monitor de falha: bomba ligada e nivel nao sobe */
    if (pump_on && level_pct < NIVEL_DESLIGA) {
        if (++fault_cnt >= FALHA_JANELA) {
            if (level_pct < (uint8_t)(fault_ref + FALHA_SUBIDA_MIN)) {
                fault = true;
                set_pump(false);
            } else {
                fault_ref = level_pct;
                fault_cnt = 0;
            }
        }
    } else {
        fault_cnt = 0;
    }

    if (level_pct <= NIVEL_CRITICO) a |= ALM_CRIT;
    if (level_pct >= NIVEL_TRANSB)  a |= ALM_OVER;
    if (fault)                      a |= ALM_FAULT;

    if (a != alarms) ev_alarmes(a);
    alarms    = a;
    ack_mask &= a;                      /* alarme que sumiu volta a poder soar */

    /* Saidas de alarme: buzzer pisca se houver alarme NAO reconhecido */
    if (++phase >= 20) phase = 0;       /* ciclo de 2 s (20 x 100 ms)         */
    uint8_t pend = alarms & (uint8_t)~ack_mask;   /* alarmes nao reconhecidos */
    bool ativo = (pend != 0);
    bool som = false;
    if      (pend & ALM_FAULT) som = true;                    /* FALHA: continuo        */
    else if (pend & ALM_OVER)  som = ((phase & 0x01) == 0);   /* TRANSBORDO: 5 bipes/s  */
    else if (pend & ALM_CRIT)  som = ((phase % 10) < 5);      /* CRITICO: 1 bipe/s      */
    BUZ_LAT = som ? 1 : 0;
    LED_ALM = (alarms && (!ativo || ((phase & 0x01) == 0))) ? 1 : 0;
}

static bool take(volatile uint8_t *f)
{
    bool v;
    INTCONbits.GIE = 0;
    v = (*f != 0);
    *f = 0;
    INTCONbits.GIE = 1;
    return v;
}

static void handle_buttons(void)
{
    if (take(&evt_mode)) {              /* S1: AUTO <-> MANUAL */
        auto_mode = !auto_mode;
        ev_texto(auto_mode ? "Modo AUTOMATICO" : "Modo MANUAL");
    }
    if (take(&evt_pump)) {              /* S2: bomba manual (so no modo MANUAL) */
        if (!auto_mode) {
            if (pump_on) set_pump(false);
            else if (level_pct < NIVEL_TRANSB && !fault) set_pump(true);
        }
    }
    if (take(&evt_ack)) {               /* S3: reconhece alarme / limpa falha */
        if (fault) { fault = false; fault_cnt = 0; alarms &= (uint8_t)~ALM_FAULT; }
        ack_mask = alarms;
        BUZ_LAT = 0;
        ev_texto("Alarme reconhecido (buzzer silenciado)");
    }
}

/* ============================== HARDWARE ================================== */
static void hw_init(void)
{
    ADCON1 = 0x0E;                      /* so AN0 analogico, demais digitais     */
    CMCON  = 0x07;                      /* comparadores desligados               */
    ADCON2 = 0x92;                      /* justif. direita, 4 TAD, Fosc/32       */
    ADCON0 = 0x01;                      /* canal AN0, ADC ligado                 */

    TRISA = 0x01;  LATA = 0x00;         /* RA0 entrada; RA2-RA5 em 0 mantem os   */
                                        /* displays de 7 seg. da placa desligados*/
    TRISB = 0x07;  LATB = 0x00;         /* RB0-RB2 botoes; RB3-RB7 saidas        */
#if BOARD_ACEPIC
    TRISC = 0xFD;  LATC = 0x00;         /* so RC1 (buzzer) saida; RC0 livre      */
#else
    TRISC = 0xFC;  LATC = 0x00;         /* RC0 rele, RC1 buzzer                  */
#endif
    TRISD = 0x00;  LATD = 0x00;         /* barramento do LCD                     */
    TRISE = 0x00;  LATE = 0x00;         /* RE1 = EN, RE2 = RS                    */

    /* Botoes em INT0/1/2: borda da pressao (1 = subida, 0 = descida) */
#if BTN_AUTODETECT
    __delay_ms(100);                    /* deixa os pinos estabilizarem */
    {
        uint8_t idle = PORTB & 0x07;    /* nivel de repouso dos 3 botoes */
        INTCON2bits.INTEDG0 = (idle & 0x01) ? 0 : 1;
        INTCON2bits.INTEDG1 = (idle & 0x02) ? 0 : 1;
        INTCON2bits.INTEDG2 = (idle & 0x04) ? 0 : 1;
    }
    INTCON2bits.RBPU = 1;               /* pull-ups internos desligados */
#else
    INTCON2bits.INTEDG0 = BTN_ATIVO_ALTO;
    INTCON2bits.INTEDG1 = BTN_ATIVO_ALTO;
    INTCON2bits.INTEDG2 = BTN_ATIVO_ALTO;
    INTCON2bits.RBPU    = BTN_ATIVO_ALTO ? 1 : 0;   /* 0 = pull-ups internos ligados */
#endif

    /* Timer0: 16 bits, clock interno, prescaler 1:8 */
    T0CON = 0x02;
    TMR0H = (uint8_t)(T0_PRESET >> 8);
    TMR0L = (uint8_t)(T0_PRESET & 0xFF);
    T0CONbits.TMR0ON = 1;

#if USE_UART
    TXSTA   = 0x24;                     /* TXEN=1, BRGH=1                        */
    RCSTA   = 0x90;                     /* SPEN=1, CREN=1                        */
    BAUDCON = 0x08;                     /* BRG16=1 (gerador de 16 bits)          */
    SPBRGH  = (uint8_t)(UART_SPBRG >> 8);
    SPBRG   = (uint8_t)(UART_SPBRG & 0xFF);
#endif

    /* Interrupcoes */
    RCONbits.IPEN = 0;
    INTCONbits.TMR0IF = 0;  INTCONbits.TMR0IE = 1;
    INTCONbits.INT0IF = 0;  INTCONbits.INT0IE = 1;
    INTCON3bits.INT1IF = 0; INTCON3bits.INT1IE = 1;
    INTCON3bits.INT2IF = 0; INTCON3bits.INT2IE = 1;
    INTCONbits.GIE = 1;
}

/* ================================ MAIN ==================================== */
void main(void)
{
    uint8_t t_amostra = 0;
#if USE_LCD
    uint8_t t_lcd = 0;
#endif
#if USE_UART
    uint8_t t_log = 0;
#endif

    hw_init();
#if USE_LCD
    lcd_init();
#endif
#if USE_UART
    uart_puts("\r\n=== Reservatorio de agua - PIC18F4550 - 9600 8N1 ===\r\n");
    uart_puts("Bomba liga <= 25%, desliga >= 85%. Critico <= 10%, transbordo >= 95%.\r\n");
#endif
    sample_level();
    control_step();
#if USE_LCD
    lcd_refresh();
#endif

    /* Descarta eventos de botao gerados durante a inicializacao */
    INTCONbits.GIE = 0;
    evt_mode = 0; evt_pump = 0; evt_ack = 0;
    INTCONbits.INT0IF = 0; INTCON3bits.INT1IF = 0; INTCON3bits.INT2IF = 0;
    ticks = 0;
    INTCONbits.GIE = 1;

    while (1) {
        while (ticks) {                 /* consome cada tick de 10 ms */
            INTCONbits.GIE = 0; ticks--; INTCONbits.GIE = 1;

            handle_buttons();           /* resposta rapida aos botoes */

            if (++t_amostra >= AMOSTRA_TICKS) {      /* 100 ms */
                t_amostra = 0;
                sample_level();
                control_step();
#if USE_UART
                if (++t_log >= LOG_AMOSTRAS) { t_log = 0; uart_log(); }
#endif
            }
#if USE_LCD
            if (++t_lcd >= LCD_TICKS) {              /* 200 ms */
                t_lcd = 0;
                lcd_refresh();
            }
#endif
        }
    }
}