#include "uart.h"
#include "framebf.h"
#include "data.h"
#include "cli.h"
#include "game.h"
#include "mbox.h"
#define MAX_HISTORY_SIZE 10//remmber last 10 command
/**
 * Command Line Interpreter (CLI)
 */

// ============================================================
// DEFINITIONS
// ============================================================

#define MAX_CMD_SIZE   256
#define MAX_PRINT_SIZE 256
#define OS_NAME "\033[38;5;208mPortal2OS:> "
#define OS_RCV "\033[38;5;39m"


//auto complete:
char command_list[][20] =
{
    "help",
    "clear",
    "showinfo",
    "baudrate",
    "handshake",
    "handshake on",
    "handshake off",
    "handshake test",
    "vid",
    "game",

    // Help command options
    "help help",
    "help clear",
    "help showinfo",
    "help baudrate",
    "help handshake"
};
//how many commands are stored
#define COMMAND_COUNT (sizeof(command_list) / sizeof(command_list[0]))
// ============================================================
// STRING COMPARISON
// ============================================================

// Compare two strings
int strcmp(char *a, char *b)
{
    while (*a && *a == *b)// *a != '\0' and *a == *b
    {
        ++a;
        ++b;
    }

    return (int)(*a) - (int)(*b);
}
// Compare command prefix for auto-completion
int prefix_match(char *a, char *b)
{
    while (*a && *a == *b)
    {
        ++a;
        ++b;
    }

    if (*a == '\0'){//is it end of user input
        return 1;
    }
    else{
        return 0;
    }
}

// ============================================================
// COMMAND EXECUTION
// ============================================================

void cmd_exec(char *command)
{
    // Ignore empty commands
    if (command[0] == '\0')
    {
        return;
    }


    // --------------------------------------------------------
    // COMMAND 1: HELP
    // --------------------------------------------------------

    if (strcmp(command, "help") == 0)
    {  
        uart_puts("Available commands:\r\n");
   
        uart_puts("help      - Show available commands\r\n");
    
        uart_puts("clear     - Clear terminal screen\r\n");
        
        uart_puts("showinfo  - Show board information\r\n");
        uart_puts("baudrate  - Change UART baud rate\r\n");
        uart_puts("handshake - Configure CTS/RTS\r\n");
        uart_puts("vid - play  Video\r\n");
        uart_puts("game - play  game demo\r\n");
    }

    // Detailed information about help
    else if (strcmp(command, "help help") == 0)
    {
        uart_puts("Usage: Show brief information of all commands (help [commands name])\n");
        uart_puts("Example: help showinfo\r\n");
    }

    // Detailed information about clear
    else if (strcmp(command, "help clear") == 0)
    {
        uart_puts("Usage: Clear the terminal screen.\r\n");
    }

    // Detailed information about showinfo
    else if (strcmp(command, "help showinfo") == 0)
    {
        uart_puts("Usage: showinfo: ");
        uart_puts("Display Raspberry Pi board revision, ");
        uart_puts("board information and MAC address.\r\n");
    }

    // Detailed information about baudrate
    else if (strcmp(command, "help baudrate") == 0)
    {
        uart_puts("Usage: ");
        uart_puts("Change the current UART baud rate, ");
        uart_puts("Supported baud rates: ");
        uart_puts("9600, 19200, 38400, 57600, 115200\r\n");
        uart_puts("Example: baudrate 9600\r\n");
    }

    // Detailed information about handshake
    else if (strcmp(command, "help handshake") == 0)
    {
        uart_puts("Usage: ");
        uart_puts("Allow the user to turn on/off CTS/RTS handsharking on current UART.\r\n");
        uart_puts("Example: handshake on\r\n");
        uart_puts("\nAvailable handshake commands:\n");
        uart_puts("handshake on   - Enable hardware handshaking\n");
        uart_puts("handshake off  - Disable hardware handshaking\n");
        uart_puts("handshake test - Test UART data transmission\n");
    }


    // --------------------------------------------------------
    // COMMAND 2: CLEAR
    // --------------------------------------------------------

    else if (strcmp(command, "clear") == 0)
    {   for (int i = 0; i < 50; i++){
            uart_puts("\n");
        }
        // Clear the entire terminal screen
        uart_puts("\033[2J");

        // Move cursor to the top-left corner
        uart_puts("\033[H");
        uart_puts(OS_NAME);
        uart_puts("\033[38;5;208mEnter 'help' for more info.\r\n");

    }


    // --------------------------------------------------------
    // COMMAND 3: SHOWINFO
    // --------------------------------------------------------

    else if (strcmp(command, "showinfo") == 0)
    {
        // Display board information heading
        uart_puts("Raspberry Pi Board Information:");


        // ----------------------------------------------------
        // STEP 1: PREPARE MAILBOX BUFFER
        // ----------------------------------------------------

        // Message header
        mbox[0] = 12 * 4;  // Total message size in bytes
        mbox[1] = MBOX_REQUEST;

        // Tag 1: Get board revision
        mbox[2] = MBOX_TAG_GETREVISION;
        mbox[3] = 4;       // Value buffer size
        mbox[4] = 0;       // Request code
        mbox[5] = 0;       // Board revision response

        // Tag 2: Get MAC address
        mbox[6]  = MBOX_TAG_GETMAC;
        mbox[7]  = 6;      // Value buffer size
        mbox[8]  = 0;      // Request code
        mbox[9]  = 0;      // First 4 response bytes
        mbox[10] = 0;      // Last 2 response bytes + padding

        // End tag
        mbox[11] = MBOX_TAG_LAST;


        // ----------------------------------------------------
        // STEP 2: SEND MAILBOX REQUEST
        // ----------------------------------------------------

        if (mbox_call(ADDR(mbox), MBOX_CH_PROP))
        {
            // Display board revision value
            uart_puts("\nBOARD REVISION: ");
            uart_hex(mbox[5]);
            uart_puts("\n");

            // Store board revision
            unsigned int revision = mbox[5];


            // ------------------------------------------------
            // STEP 3: CHECK REVISION CODE FORMAT
            // ------------------------------------------------

            // Extract bit 23 to determine the revision format
            // Bit 23 = 0: Old-style revision
            // Bit 23 = 1: New-style revision

            if ((revision >> 23) & 0b1)
            {
                // --------------------------------------------
                // STEP 4: EXTRACT BOARD INFORMATION
                // --------------------------------------------

                unsigned int memory       = (revision >> 20) & 0b111;
                unsigned int manufacturer = (revision >> 16) & 0b1111;
                unsigned int processor    = (revision >> 12) & 0b1111;
                unsigned int model        = (revision >> 4)  & 0b11111111;
                unsigned int pcb_rev      = revision         & 0b1111;


                // --------------------------------------------
                // STEP 5: DISPLAY BOARD MODEL
                // --------------------------------------------

                uart_puts("BOARD MODEL: ");

                switch (model)
                {
                    case 0x08:
                        uart_puts("Raspberry Pi 3B\r\n");
                        break;

                    case 0x11:
                        uart_puts("Raspberry Pi 4B\r\n");
                        break;

                    default:
                        uart_puts("Unknown model\r\n");
                        break;
                }


                // --------------------------------------------
                // STEP 6: DISPLAY PCB VERSION
                // --------------------------------------------

                uart_puts("PCB VERSION: ");

                // Display revision using the 1.x format
                // PCB revision must be a single decimal digit

                if ((model == 0x08 || model == 0x11) && pcb_rev <= 9)
                {
                    uart_puts("1.");

                    // Convert numerical value to ASCII
                    // Example: 2 becomes '2'
                    uart_sendc('0' + pcb_rev);

                    uart_puts("\r\n");
                }


                // --------------------------------------------
                // STEP 7: DISPLAY RAM CAPACITY
                // --------------------------------------------

                uart_puts("RAM CAPACITY: ");

                switch (memory)
                {
                    case 0: uart_puts("256 MB\n");    break;
                    case 1: uart_puts("512 MB\n");    break;
                    case 2: uart_puts("1 GB\n");      break;
                    case 3: uart_puts("2 GB\n");      break;
                    case 4: uart_puts("4 GB\n");      break;
                    case 5: uart_puts("8 GB\n");      break;
                    case 6: uart_puts("16 GB\n");     break;

                    default:
                        uart_puts("Other\r\n");
                        break;
                }


                // --------------------------------------------
                // STEP 8: DISPLAY PROCESSOR
                // --------------------------------------------

                uart_puts("PROCESSOR: ");

                switch (processor)
                {
                    case 0: uart_puts("BCM2835\n"); break;
                    case 1: uart_puts("BCM2836\n"); break;
                    case 2: uart_puts("BCM2837\n"); break;
                    case 3: uart_puts("BCM2711\n"); break;
                    case 4: uart_puts("BCM2712\n"); break;

                    default:
                        uart_puts("Unknown\r\n");
                        break;
                }


                // --------------------------------------------
                // STEP 9: DISPLAY MANUFACTURER
                // --------------------------------------------

                uart_puts("MANUFACTURER: ");

                switch (manufacturer)
                {
                    case 0: uart_puts("Sony UK\r\n");    break;
                    case 1: uart_puts("Egoman\r\n");     break;
                    case 2: uart_puts("Embest\r\n");     break;
                    case 3: uart_puts("Sony Japan\r\n"); break;
                    case 4: uart_puts("Embest\r\n");     break;
                    case 5: uart_puts("Stadium\r\n");    break;

                    default:
                        uart_puts("Unknown\r\n");
                        break;
                }
            }

            // Handle old-style revision codes
            else
            {
                uart_puts("Old-style revision code\r\n");
            }


            // ------------------------------------------------
            // STEP 10: DISPLAY RAW MAC ADDRESS
            // ------------------------------------------------

            uart_puts("MAC ADDRESS:");
            //mac size =6byte but we have only 4byte for mbox[i] and each byte is 8 bit
            //mbox[9]: 0x12005452 
            //mbox[10]:0x00005734
            
            // Create an array to store the 6 MAC address bytes
            unsigned char mac[6];
            // Extract the first 4 bytes from mbox[9]
            mac[0] =  mbox[9]        & 0b11111111;//5 2 = bit 7-4,   3-0
            mac[1] = (mbox[9] >> 8)  & 0b11111111;//5 4 = bit 15-12, 11-8
            mac[2] = (mbox[9] >> 16) & 0b11111111;//0 0 = bit 23-20, 19-16
            mac[3] = (mbox[9] >> 24) & 0b11111111;//1 2 = bit 31-28, 27-24

            // Extract the remaining 2 bytes from mbox[10]
            mac[4] =  mbox[10]       & 0b11111111;//3 4 = bit 7-0
            mac[5] = (mbox[10] >> 8) & 0b11111111;//5 7 = bit 15-8
            uart_puts("\n");
            //to print 5 not 50 we need tos split upper and lower bit
            // Display all 6 MAC address bytes
        char hex[] = "0123456789ABCDEF";
        //creat hex arry that return the value of hex[number]

        for (int i = 0; i < 6; i++)
        {
            // Extract upper 4 bits
            unsigned char upper = (mac[i] >> 4) & 0b1111;

            // Extract lower 4 bits
            unsigned char lower = mac[i] & 0b1111;

            // Convert numerical values to ASCII characters
            char upper_char = hex[upper];//upper = 5-> hex[5]= 5
            char lower_char = hex[lower];//lower = 2-> hex[2]= 2

            // Display hexadecimal characters
            uart_sendc(upper_char);
            uart_sendc(lower_char);

            // Add colon between bytes, except the last byte
            if (i < 5)
            {
                uart_sendc(':');
            }
        }

        // Move to the next line
        uart_puts("\r\n");
        }

        // Handle mailbox request failure
        else
        {
            uart_puts("Mailbox request failed.\r\n");
        }
    }
// --------------------------------------------------------
// COMMAND 4: BAUDRATE
// --------------------------------------------------------

else if (strcmp(command, "baudrate") == 0)
{
    unsigned int baudrate = 0;
    char c;

    // Display the current baud rate
    uart_puts("Current baud rate: ");
    uart_dec(uart_get_baudrate());
    uart_puts("\n");

    // Ask the user for a new baud rate
    uart_puts("Enter the new baud rate: ");

    // Read all characters until ENTER is pressed
    while (1)
    {
        c = uart_getc();

        // Detect ENTER
        if (c == '\r' || c == '\n')
        {
            break;
        }

        // Detect numerical characters
        else if (c >= '0' && c <= '9')
        {
            // Prevent integer overflow (maximum 32-bit value)
            if (baudrate > (4294967295U - (c - '0')) / 10)
            {
                uart_puts("\nInput too large.\n");
                return;
            }

            // Convert characters into an integer
            baudrate = baudrate * 10 + (c - '0');

            // Display the typed character
            uart_sendc(c);
        }

        // Detect BACKSPACE
        else if (c == '\b' || c == 127)
        {
            if (baudrate > 0)
            {
                // Remove the last digit
                baudrate = baudrate / 10;

                // Remove character from terminal
                uart_puts("\b \b");
            }
        }
    }

    // Prevent invalid zero baud rate
    if (baudrate == 0)
    {
        uart_puts("\nInvalid baud rate.\n");
        return;
    }

    // Display the requested baud rate
    uart_puts("\nNew baud rate requested: ");
    uart_dec(baudrate);
    uart_puts("\n");

    // Change UART baud rate
    uart_set_baudrate(baudrate);
}
    // --------------------------------------------------------
    // COMMAND 5: HANDSHAKE
    // --------------------------------------------------------
   
else if (strcmp(command, "handshake") == 0){
    if (uart_get_handshake() == 1)
    {
        uart_puts("Hardware handshaking: ON\n");
    }
    else
    {
        uart_puts("Hardware handshaking: OFF\n");
    }
}

/* Enable hardware handshaking */
else if (strcmp(command, "handshake on") == 0)
{
    // Check whether CTS is asserted
    if (UART0_FR & (1U << 0))
    {
        uart_puts("Enabling hardware handshaking...\n");

        // Wait until UART finishes transmitting
        while (UART0_FR & (1U << 3))
        {
            asm volatile("nop");
        }

        uart_set_handshake(1);
    }
    else
    {
        uart_puts("ERROR: CTS is not asserted.\n");
        uart_puts("Check CTS/RTS wiring.\n");
        uart_puts("Hardware handshaking remains OFF.\n");
    }
}

/* Disable hardware handshaking */
else if (strcmp(command, "handshake off") == 0)
{
    uart_set_handshake(0);
    uart_puts("Hardware handshaking disabled.\n");
}

/* Test UART data transmission */
else if (strcmp(command, "handshake test") == 0)
{
    uart_puts("Starting UART transmission test...\n");

    for (int i = 0; i < 100; i++)
    {
        uart_puts("Transmitting data: ");
        uart_dec(i);
        uart_puts("\n");
    }

    uart_puts("Transmission test completed.\n");
}
    // --------------------------------------------------------
    // UNKNOWN COMMAND
    // --------------------------------------------------------

    else
    {
        uart_puts("Command not recognized: ");
        uart_puts(command);
        uart_puts("\r\n");
    }
    
}

// ============================================================
// COMMAND LINE INTERPRETER
// ============================================================

void cli()
{
    char command[MAX_CMD_SIZE];//256 bytes of memory.
    int index = 0;
    char c;
    // Command history
    char history[MAX_HISTORY_SIZE][MAX_CMD_SIZE];
    int history_count = 0;
    int history_index = 0;
    // Initialize command buffer
    command[0] = '\0';

    // Display orange command prompt
    uart_puts(OS_NAME);
    uart_puts("\033[38;5;208mEnter 'help' for more info.\r\n");
    uart_puts(OS_NAME);


    // --------------------------------------------------------
    // MAIN CLI LOOP
    // --------------------------------------------------------

    while (1)
    {
        // Receive character from UART
        c = uart_getc();


// ----------------------------------------------------
// STEP 1: DETECT ENTER
// ----------------------------------------------------

if (c == '\r' || c == '\n')
{
    // Remove trailing spaces (ASCII 32)
    while (index > 0 && command[index - 1] == ' ')
    {
        index--;
        command[index] = '\0';
    }

    // Move to the next line
    uart_puts("\r\n");

    // Don't execute empty commands
    if (index > 0)
    {
        // --------------------------------------------
        // STEP 1.1: CHECK IF HISTORY IS FULL
        // --------------------------------------------

        if (history_count == MAX_HISTORY_SIZE)
        {
            // Shift all stored commands backwards
            for (int i = 0; i < MAX_HISTORY_SIZE - 1; i++)
            {
                // Copy each character
                for (int j = 0; j < MAX_CMD_SIZE; j++)
                {
                    history[i][j] = history[i + 1][j];

                    // Stop at the end of the string
                    if (history[i][j] == '\0')
                    {
                        break;
                    }
                }
            }

            // Make space for the new command
            history_count--;
        }

        // --------------------------------------------
        // STEP 1.2: SAVE COMMAND INTO HISTORY
        // --------------------------------------------

        for (int i = 0; i <= index; i++)
        {
            history[history_count][i] = command[i];
        }

        // Increase the number of stored commands
        history_count++;

        // --------------------------------------------
        // STEP 1.3: EXECUTE COMMAND
        // --------------------------------------------

        // Display blue system response
        uart_puts(OS_RCV);

        // Execute the received command
        cmd_exec(command);
    }

    // Reset history browsing position
    history_index = history_count;

    // Reset command buffer
    index = 0;
    command[0] = '\0';

    // Display command prompt again
    uart_puts(OS_NAME);
}

// ----------------------------------------------------
// STEP 2: DETECT BACKSPACE
// ----------------------------------------------------

else if (c == '\b' || c == 127)
{
    // Prevent deleting the OS prompt
    if (index > 0)
    {
        // Move index backwards
        index--;

        // Remove character from command buffer
        command[index] = '\0';

        // Remove character from terminal
        uart_puts("\b \b");
    }
}

// ----------------------------------------------------
// STEP 3: DETECT TAB
// ----------------------------------------------------

else if (c == '\t')
{
    int match_count = 0;
    int match_index = 0;

    // STEP 1: SEARCH THROUGH ALL AVAILABLE COMMANDS
    for (int i = 0; i < COMMAND_COUNT; i++)
    {
        // Check whether the command prefix matches
        if (prefix_match(command, command_list[i]))
        {
            match_count++;
            match_index = i;
        }
    }

    // STEP 2: CHECK IF AT LEAST ONE COMMAND MATCHES
    if (match_count > 0)
    {
        // STEP 3: COPY THE REMAINING COMMON CHARACTERS
        // Loop until reaching the end of the matching command
        while (command_list[match_index][index] != '\0')
        {
            // STEP 3.1: GET THE NEXT CHARACTER
            char next_char = command_list[match_index][index];

            // Assume all matching commands share the same character
            int common = 1;

            // STEP 3.2: COMPARE ALL MATCHING COMMANDS
            for (int i = 0; i < COMMAND_COUNT; i++)
            {
                // Check whether the command prefix matches
                if (prefix_match(command, command_list[i]))
                {
                    // Check whether the next characters are different
                    if (command_list[i][index] != next_char)
                    {
                        common = 0;
                        break;
                    }
                }
            }

            // STEP 3.3: STOP IF THE CHARACTERS ARE DIFFERENT
            if (common == 0)
            {
                break;
            }

            // STEP 3.4: STORE AND DISPLAY THE COMMON CHARACTER

            // Store character in the list to command buffer
            command[index] = next_char;

            // Display character on terminal
            uart_sendc(command[index]);

            // Move to the next position
            index++;

            // STEP 3.5: TERMINATE THE COMMAND STRING
            command[index] = '\0';
        }
    }
}

// ----------------------------------------------------
// STEP 4: DETECT COMMAND HISTORY KEYS
// ----------------------------------------------------

else if (c == '_' || c == '+')
{
    // ------------------------------------------------
    // STEP 4.1: DETECT UP ARROW (_)
    // ------------------------------------------------

    if (c == '_')
    {
        // Check if an older command is available
        if (history_index > 0)
        {
            // Move to the previous command
            history_index--;
        }
    }

    // ------------------------------------------------
    // STEP 4.2: DETECT DOWN ARROW (+)
    // ------------------------------------------------

    else if (c == '+')
    {
        // Check if a newer command is available
        if (history_index < history_count)
        {
            // Move to the next command
            history_index++;
        }
    }

    // ------------------------------------------------
    // STEP 4.3: REMOVE CURRENT COMMAND
    // ------------------------------------------------

    while (index > 0)
    {
        // Remove character from terminal
        uart_puts("\b \b");

        // Move index backwards
        index--;
    }

    // Clear command buffer
    command[0] = '\0';

    // ------------------------------------------------
    // STEP 4.4: RETRIEVE COMMAND FROM HISTORY
    // ------------------------------------------------

    if (history_index < history_count)
    {
        // Copy characters until the end of the string
        while (history[history_index][index] != '\0')
        {
            // Copy character into command buffer
            command[index] = history[history_index][index];

            // Display character on terminal
            uart_sendc(command[index]);

            // Move to the next character
            index++;
        }
    }

    // ------------------------------------------------
    // STEP 4.5: TERMINATE COMMAND STRING
    // ------------------------------------------------

    command[index] = '\0';
}

// ----------------------------------------------------
// STEP 5: DETECT PRINTABLE CHARACTERS
// ----------------------------------------------------

    else if (c >= 32 && c <= 126)
    {
        // Prevent buffer overflow
        if (index < MAX_CMD_SIZE - 1)
        {
            // Store received character
            command[index] = c;

            // Move index forward
            index++;

            // Terminate the command string
            command[index] = '\0';

            // Display the typed character
            uart_sendc(c);
        }
    }
}
}


// ============================================================
// WELCOME SCREEN
// ============================================================

void print_welcome()
{
    // Resize terminal to 50 rows and 160 columns
    uart_puts("\033[8;50;160t");

    // Set bright yellow foreground
    uart_puts("\033[38;5;220m");

    // Clear the entire terminal
    uart_puts("\033[2J");

    // Move cursor to the top-left corner
    uart_puts("\033[H");

    // Print welcome message from data.h
    uart_puts(WELCOME);

    // Move to the next line
    uart_puts("\r\n");
}