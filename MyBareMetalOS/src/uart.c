#include "uart.h"

/**
 * Set baud rate and characteristics and map to GPIO
 */
void uart_init()
{
    unsigned int r;

    /* Turn off UART0 */
    UART0_CR = 0x0;

    /* Setup GPIO pins 14 and 15 */

    /* Set GPIO14 and GPIO15 to be pl011 TX/RX which is ALT0 */
    r = *GPFSEL1;
    r &= ~((7U << 12) | (7U << 15)); //clear bits 17-12 (FSEL15, FSEL14)
    r |= (0b100 << 12) | (0b100 << 15); //Set value 0b100 (select ALT0: TXD0/RXD0)

    /* Setup CTS0(GPIO16) and RTS0(GPIO17) for hardware handshaking */
    r &= ~((7U << 18) | (7U << 21)); // Clear bits 23-18 (FSEL17, FSEL16)
    r |= (0b111 << 18) | (0b111 << 21); // Select ALT3: CTS0/RTS0
    *GPFSEL1 = r;


    /* enable GPIO 14, 15 */
#ifdef RPI3 //RPI3
    *GPPUD = 0; //No pull up/down control

    //Toogle clock to flush GPIO setup
    r = 150; while(r--) { asm volatile("nop"); } //waiting 150 cycles

    *GPPUDCLK0 = (1 << 14) | (1 << 15); //enable clock for GPIO 14, 15

    r = 150; while(r--) { asm volatile("nop"); } //waiting 150 cycles

    *GPPUDCLK0 = 0; // flush GPIO setup

    /* Setup GPIO16 and GPIO17 for CTS/RTS */
    *GPPUD = 0;

    r = 150; while(r--) { asm volatile("nop"); } //waiting 150 cycles

    *GPPUDCLK0 = (1 << 16) | (1 << 17); // Enable clock for GPIO16, 17

    r = 150; while(r--) { asm volatile("nop"); } //waiting 150 cycles

    *GPPUDCLK0 = 0; // flush GPIO setup

#else //RPI4

    r = *GPIO_PUP_PDN_CNTRL_REG0;
    r &= ~((3U << 28) | (3U << 30)); //No resistor is selected for GPIO 14, 15
    *GPIO_PUP_PDN_CNTRL_REG0 = r;

    /* Setup GPIO16 and GPIO17 for CTS/RTS */
    r = *GPIO_PUP_PDN_CNTRL_REG1;
    r &= ~((3U << 0) | (3U << 2)); // Clear pull settings for GPIO16, 17
    *GPIO_PUP_PDN_CNTRL_REG1 = r;

#endif

    /* Mask all interrupts. */
    UART0_IMSC = 0;

    /* Clear pending interrupts. */
    UART0_ICR = 0x7FF;

    /* Set integer & fractional part of Baud rate
    Divider = UART_CLOCK/(16 * Baud)
    Default UART_CLOCK = 48MHz (old firmware it was 3MHz);
    Integer part register UART0_IBRD  = integer part of Divider
    Fraction part register UART0_FBRD = (Fractional part * 64) + 0.5 */

    //115200 baud
    UART0_IBRD = 26;
    UART0_FBRD = 3;

    /* Set up the Line Control Register */
    /* Enable FIFO */
    /* Set length to 8 bit */
    /* Defaults for other bit are No parity, 1 stop bit */
    UART0_LCRH = UART0_LCRH_FEN | UART0_LCRH_WLEN_8BIT;

    /* Enable UART0, receive, and transmit */
    UART0_CR = 0x301; // enable Tx, Rx, FIFO
}



/**
 * Send a character
 */
void uart_sendc(char c)
{
    /* Check Flags Register */
    /* And wait until transmitter is not full */
    do {
        asm volatile("nop");
    } while (UART0_FR & UART0_FR_TXFF);

    /* Write our data byte out to the data register */
    UART0_DR = c;
}


/* Enable or disable CTS/RTS hardware handshaking */
void uart_set_handshake(unsigned int enable)
{
    if (enable == 1)
    {
        // Enable RTS and CTS hardware flow control (UART0_CR = UART Control Register)
        UART0_CR |= (1 << 14) | (1 << 15); // Set RTSEN and CTSEN to 1
    }
    else
    {
        // Disable RTS and CTS hardware flow control
        UART0_CR &= ~((1 << 14) | (1 << 15)); // Clear RTSEN and CTSEN to 0
    }
}


/* Check the current CTS/RTS hardware handshaking status */
unsigned int uart_get_handshake()
{
    // Extract bits 14 and 15 and check whether both bits are 1
    if ((UART0_CR & ((1 << 14) | (1 << 15)))
        == ((1 << 14) | (1 << 15)))
    {
        return 1; // Both CTS and RTS are enabled
    }
    else
    {
        return 0; // Hardware handshaking is not fully enabled
    }
}


// ============================================================================
// 2. CHANGE UART BAUD RATE
// ============================================================================

// ============================================================================
// GET CURRENT UART BAUD RATE
// ============================================================================

unsigned int uart_get_baudrate(void)
{
    unsigned int current_divisor;
    unsigned int current_baudrate;

    // Read current integer and fractional divisors
    current_divisor = (UART0_IBRD * 64U) + UART0_FBRD;

    // Prevent division by zero
    if (current_divisor == 0)
    {
        return 0;
    }

    // Calculate current baud rate with rounding
    current_baudrate = (UART_CLOCK * 4U + current_divisor / 2U)
                       / current_divisor;

    return current_baudrate;
}


// ============================================================================
// CHANGE UART BAUD RATE
// ============================================================================

void uart_set_baudrate(unsigned int baudrate)
{
    unsigned int divisor;
    unsigned int NEW_UART0_IBRD;
    unsigned int NEW_UART0_FBRD;
    unsigned int OLD_UART0_CR;
    unsigned int OLD_UART0_LCRH;

    // ------------------------------------------------------------------------
    // STEP 1: CALCULATE INTEGER AND FRACTIONAL BAUD RATE DIVISORS
    // ------------------------------------------------------------------------

    // Prevent division by zero
    if (baudrate == 0)
    {
        return;
    }

    // Calculate scaled divisor with rounding
    divisor = (UART_CLOCK * 4U + baudrate / 2U) / baudrate;

    // Calculate integer part of baud rate divisor
    NEW_UART0_IBRD = divisor / 64;

    // Calculate fractional part of baud rate divisor
    NEW_UART0_FBRD = divisor % 64;

    // Check whether the integer divisor is valid
    if (NEW_UART0_IBRD == 0 || NEW_UART0_IBRD > 65535)
    {
        return;
    }

    // ------------------------------------------------------------------------
    // STEP 2: WAIT UNTIL UART FINISHES TRANSMITTING
    // ------------------------------------------------------------------------

    // BUSY = 1: UART is still transmitting
    // BUSY = 0: UART is no longer busy

    while (UART0_FR & (1 << 3))
    {
        asm volatile("nop");
    }

    // ------------------------------------------------------------------------
    // STEP 3: SAVE THE CURRENT UART CONFIGURATION
    // ------------------------------------------------------------------------

    OLD_UART0_CR = UART0_CR;
    OLD_UART0_LCRH = UART0_LCRH;

    // ------------------------------------------------------------------------
    // STEP 4: DISABLE UART0
    // ------------------------------------------------------------------------

    UART0_CR = 0x0;

    // ------------------------------------------------------------------------
    // STEP 5: UPDATE BAUD RATE REGISTERS
    // ------------------------------------------------------------------------

    UART0_IBRD = NEW_UART0_IBRD;
    UART0_FBRD = NEW_UART0_FBRD;

    // ------------------------------------------------------------------------
    // STEP 6: APPLY THE NEW BAUD RATE CONFIGURATION
    // ------------------------------------------------------------------------

    UART0_LCRH = OLD_UART0_LCRH;

    // ------------------------------------------------------------------------
    // STEP 7: RESTORE THE UART CONTROL REGISTER
    // ------------------------------------------------------------------------

    UART0_CR = OLD_UART0_CR;
}


/**
 * Receive a character
 */
char uart_getc()
{
    char c = 0;

    /* Check Flags Register */
    /* Wait until Receiver is not empty
     * (at least one byte data in receive fifo)*/
    do {
        asm volatile("nop");
    } while (UART0_FR & UART0_FR_RXFE);

    /* read it and return */
    c = (unsigned char)(UART0_DR);

    /* convert carriage return to newline */
    return (c == '\r' ? '\n' : c);
}


/**
 * Display a string
 */
void uart_puts(char *s)
{
    while (*s)
    {
        /* convert newline to carriage return + newline */
        if (*s == '\n')
            uart_sendc('\r');

        uart_sendc(*s++);
    }
}


/**
 * Display a binary value in hexadecimal
 */
void uart_hex(unsigned int d)
{
    unsigned int n;
    int c;

    uart_puts("0x");

    for (c = 28; c >= 0; c = c - 4)
    {
        // Get highest 4-bit nibble
        n = (d >> c) & 0xF;

        // 0-9 => '0'-'9', 10-15 => 'A'-'F'
        n += (n > 9) ? (-10 + 'A') : '0';

        uart_sendc(n);
    }
}


/**
 * Display a value in decimal by
 */
void uart_dec(int num)
{
    char str[33] = "";
    int i, rem, len = 0, n;

    n = num;

    while (n != 0)
    {
        len++;
        n /= 10;
    }

    if (num == 0)
        len = 1;

    for (i = 0; i < len; i++)
    {
        rem = num % 10;
        num = num / 10;
        str[len - (i + 1)] = rem + '0';
    }

    str[len] = '\0';

    uart_puts(str);
}



unsigned int uart_ReadByteReady()
{
    return (!(UART0_FR & UART0_FR_RXFE));
}

unsigned char getUart()
{
    unsigned char ch = 0;

    if (uart_ReadByteReady())
        ch = uart_getc();

    return ch;
}