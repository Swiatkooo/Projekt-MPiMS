// DisplayModule.hpp — Nokia 5110 (PCD8544), sprzetowy SPI1, tekst
#pragma once

#include "Modules.h"
#include "stm32f7xx_hal.h"
#include "main.h"

extern SPI_HandleTypeDef hspi1;

namespace BCForth
{

static const uint8_t LCD_FONT[][5] = {
    {0x00,0x00,0x00,0x00,0x00}, // 0x20 spacja
    {0x00,0x00,0x5f,0x00,0x00}, // !
    {0x00,0x07,0x00,0x07,0x00}, // "
    {0x14,0x7f,0x14,0x7f,0x14}, // #
    {0x24,0x2a,0x7f,0x2a,0x12}, // $
    {0x23,0x13,0x08,0x64,0x62}, // %
    {0x36,0x49,0x55,0x22,0x50}, // &
    {0x00,0x05,0x03,0x00,0x00}, // '
    {0x00,0x1c,0x22,0x41,0x00}, // (
    {0x00,0x41,0x22,0x1c,0x00}, // )
    {0x14,0x08,0x3e,0x08,0x14}, // *
    {0x08,0x08,0x3e,0x08,0x08}, // +
    {0x00,0x50,0x30,0x00,0x00}, // ,
    {0x08,0x08,0x08,0x08,0x08}, // -
    {0x00,0x60,0x60,0x00,0x00}, // .
    {0x20,0x10,0x08,0x04,0x02}, // /
    {0x3e,0x51,0x49,0x45,0x3e}, // 0
    {0x00,0x42,0x7f,0x40,0x00}, // 1
    {0x42,0x61,0x51,0x49,0x46}, // 2
    {0x21,0x41,0x45,0x4b,0x31}, // 3
    {0x18,0x14,0x12,0x7f,0x10}, // 4
    {0x27,0x45,0x45,0x45,0x39}, // 5
    {0x3c,0x4a,0x49,0x49,0x30}, // 6
    {0x01,0x71,0x09,0x05,0x03}, // 7
    {0x36,0x49,0x49,0x49,0x36}, // 8
    {0x06,0x49,0x49,0x29,0x1e}, // 9
    {0x00,0x36,0x36,0x00,0x00}, // :
    {0x00,0x56,0x36,0x00,0x00}, // ;
    {0x08,0x14,0x22,0x41,0x00}, //
    {0x14,0x14,0x14,0x14,0x14}, // =
    {0x00,0x41,0x22,0x14,0x08}, // >
    {0x02,0x01,0x51,0x09,0x06}, // ?
    {0x32,0x49,0x79,0x41,0x3e}, // @
    {0x7e,0x11,0x11,0x11,0x7e}, // A
    {0x7f,0x49,0x49,0x49,0x36}, // B
    {0x3e,0x41,0x41,0x41,0x22}, // C
    {0x7f,0x41,0x41,0x22,0x1c}, // D
    {0x7f,0x49,0x49,0x49,0x41}, // E
    {0x7f,0x09,0x09,0x09,0x01}, // F
    {0x3e,0x41,0x49,0x49,0x7a}, // G
    {0x7f,0x08,0x08,0x08,0x7f}, // H
    {0x00,0x41,0x7f,0x41,0x00}, // I
    {0x20,0x40,0x41,0x3f,0x01}, // J
    {0x7f,0x08,0x14,0x22,0x41}, // K
    {0x7f,0x40,0x40,0x40,0x40}, // L
    {0x7f,0x02,0x0c,0x02,0x7f}, // M
    {0x7f,0x04,0x08,0x10,0x7f}, // N
    {0x3e,0x41,0x41,0x41,0x3e}, // O
    {0x7f,0x09,0x09,0x09,0x06}, // P
    {0x3e,0x41,0x51,0x21,0x5e}, // Q
    {0x7f,0x09,0x19,0x29,0x46}, // R
    {0x46,0x49,0x49,0x49,0x31}, // S
    {0x01,0x01,0x7f,0x01,0x01}, // T
    {0x3f,0x40,0x40,0x40,0x3f}, // U
    {0x1f,0x20,0x40,0x20,0x1f}, // V
    {0x3f,0x40,0x38,0x40,0x3f}, // W
    {0x63,0x14,0x08,0x14,0x63}, // X
    {0x07,0x08,0x70,0x08,0x07}, // Y
    {0x61,0x51,0x49,0x45,0x43}, // Z
    {0x00,0x7f,0x41,0x41,0x00}, // [
    {0x02,0x04,0x08,0x10,0x20}, // backslash
    {0x00,0x41,0x41,0x7f,0x00}, // ]
    {0x04,0x02,0x01,0x02,0x04}, // ^
    {0x40,0x40,0x40,0x40,0x40}, // _
    {0x00,0x01,0x02,0x04,0x00}, // `
    {0x20,0x54,0x54,0x54,0x78}, // a
    {0x7f,0x48,0x44,0x44,0x38}, // b
    {0x38,0x44,0x44,0x44,0x20}, // c
    {0x38,0x44,0x44,0x48,0x7f}, // d
    {0x38,0x54,0x54,0x54,0x18}, // e
    {0x08,0x7e,0x09,0x01,0x02}, // f
    {0x0c,0x52,0x52,0x52,0x3e}, // g
    {0x7f,0x08,0x04,0x04,0x78}, // h
    {0x00,0x44,0x7d,0x40,0x00}, // i
    {0x20,0x40,0x44,0x3d,0x00}, // j
    {0x7f,0x10,0x28,0x44,0x00}, // k
    {0x00,0x41,0x7f,0x40,0x00}, // l
    {0x7c,0x04,0x18,0x04,0x78}, // m
    {0x7c,0x08,0x04,0x04,0x78}, // n
    {0x38,0x44,0x44,0x44,0x38}, // o
    {0x7c,0x14,0x14,0x14,0x08}, // p
    {0x08,0x14,0x14,0x18,0x7c}, // q
    {0x7c,0x08,0x04,0x04,0x08}, // r
    {0x48,0x54,0x54,0x54,0x20}, // s
    {0x04,0x3f,0x44,0x40,0x20}, // t
    {0x3c,0x40,0x40,0x20,0x7c}, // u
    {0x1c,0x20,0x40,0x20,0x1c}, // v
    {0x3c,0x40,0x30,0x40,0x3c}, // w
    {0x44,0x28,0x10,0x28,0x44}, // x
    {0x0c,0x50,0x50,0x50,0x3c}, // y
    {0x44,0x64,0x54,0x4c,0x44}, // z
};

class DisplayModule : public TForthModule
{
    using DS    = TForthCompiler::DataStack;
    using DS_VT = DS::value_type;

    static inline uint8_t SCREEN[504] = {0};
    static inline uint8_t cur_x = 0;   // 0..83
    static inline uint8_t cur_y = 0;   // bank 0..5

    static void ce( bool hi )
    { HAL_GPIO_WritePin( LCD_CE_GPIO_Port, LCD_CE_Pin, hi?GPIO_PIN_SET:GPIO_PIN_RESET ); }
    static void dc( bool data )
    { HAL_GPIO_WritePin( LCD_DC_GPIO_Port, LCD_DC_Pin, data?GPIO_PIN_SET:GPIO_PIN_RESET ); }
    static void rst( bool hi )
    { HAL_GPIO_WritePin( LCD_RST_GPIO_Port, LCD_RST_Pin, hi?GPIO_PIN_SET:GPIO_PIN_RESET ); }

    static void wr( uint8_t b, bool isdata )
    { ce(false); dc(isdata); HAL_SPI_Transmit(&hspi1,&b,1,HAL_MAX_DELAY); ce(true); }
    static void cmd( uint8_t c ) { wr(c,false); }
    static void dat( uint8_t d ) { wr(d,true); }

    static void lcd_init()
    {
        rst(true); ce(true); HAL_Delay(10);
        rst(false); HAL_Delay(70); rst(true);
        cmd(0x21); cmd(0x13); cmd(0x06); cmd(0xC2); cmd(0x20); cmd(0x09);
        cmd(0x80); cmd(0x40);
        for(int i=0;i<504;++i) dat(0x00);
        cmd(0x08); cmd(0x0C);
    }
    static void render()
    {
        cmd(0x80); cmd(0x40);
        ce(false); dc(true);
        HAL_SPI_Transmit(&hspi1, SCREEN, 504, HAL_MAX_DELAY);
        ce(true);
    }

    static void put_char( char c )
    {
        if( c < 0x20 || c > 0x7A ) c = 0x20;
        const uint8_t * g = LCD_FONT[ c - 0x20 ];
        int base = cur_y * 84 + cur_x;
        for( int i = 0; i < 5; ++i )
            if( base + i < 504 ) SCREEN[ base + i ] = g[i];
        if( base + 5 < 504 ) SCREEN[ base + 5 ] = 0x00; // odstep
        cur_x += 6;
        if( cur_x > 83 - 6 ) { cur_x = 0; cur_y = (cur_y + 1) % 6; }
    }

public:

    void operator () ( TForthCompiler & fc ) override
    {
        fc.InsertWord_2_Dict( "LCD-INIT",
            std::make_unique< GenericStackOp< TForth > >( fc,
                [](auto&)->bool{ lcd_init(); cur_x=0; cur_y=0; return true; } ),
            " --  init" );

        fc.InsertWord_2_Dict( "LCD-FILL",
            std::make_unique< GenericStackOp< TForth > >( fc,
                [](auto&)->bool{ for(int i=0;i<504;++i) SCREEN[i]=0xFF; render(); return true; } ),
            " --  fill black" );

        fc.InsertWord_2_Dict( "LCD-CLEAR",
            std::make_unique< GenericStackOp< TForth > >( fc,
                [](auto&)->bool{ for(int i=0;i<504;++i) SCREEN[i]=0x00; cur_x=0; cur_y=0; render(); return true; } ),
            " --  clear" );

        fc.InsertWord_2_Dict( "LCD-AT",
            std::make_unique< GenericStackOp< TForth > >( fc,
                [](auto& ds)->bool{ DS_VT b,x; if(!ds.Pop(b)||!ds.Pop(x)) return false;
                    cur_x=(uint8_t)(x&0xFF); cur_y=(uint8_t)(b%6); return true; } ),
            " x bank --  set cursor" );

        fc.InsertWord_2_Dict( "LCD-EMIT",
            std::make_unique< GenericStackOp< TForth > >( fc,
                [](auto& ds)->bool{ DS_VT c; if(!ds.Pop(c)) return false;
                    put_char((char)(c&0xFF)); return true; } ),
            " char --  put char to buffer" );

        fc.InsertWord_2_Dict( "LCD-SHOW",
            std::make_unique< GenericStackOp< TForth > >( fc,
                [](auto&)->bool{ render(); return true; } ),
            " --  flush buffer to screen" );

        fc.InsertWord_2_Dict( "LCD-NUM",
            std::make_unique< GenericStackOp< TForth > >( fc,
                [](auto& ds)->bool{ DS_VT n; if(!ds.Pop(n)) return false;
                    long long v=(long long)n; char tmp[20]; int k=0;
                    if(v<0){ put_char('-'); v=-v; }
                    if(v==0){ put_char('0'); return true; }
                    while(v>0 && k<19){ tmp[k++]=(char)('0'+v%10); v/=10; }
                    while(k>0) put_char(tmp[--k]);
                    return true; } ),
            " n --  put number to buffer" );

                {
                    static const char * defs[] = {
                        ": EMIT-SP 32 LCD-EMIT ;",
                        ": EMIT-DOT 46 LCD-EMIT ;",
                        ": EMIT-C 67 LCD-EMIT ;",
                        ": EMIT-PCT 37 LCD-EMIT ;",
                        ": LCD-X10 DUP 10 / LCD-NUM EMIT-DOT 10 MOD LCD-NUM ;",
                        ": LBL-TEMP 84 LCD-EMIT 58 LCD-EMIT EMIT-SP ;",
                        ": LBL-HUM 72 LCD-EMIT 58 LCD-EMIT EMIT-SP ;",
                        ": LBL-PRESS 80 LCD-EMIT 58 LCD-EMIT EMIT-SP ;",
                        ": SHOW-T 0 0 LCD-AT LBL-TEMP READ-TEMP LCD-X10 EMIT-SP EMIT-C ;",
                        ": SHOW-H 0 1 LCD-AT LBL-HUM READ-HUM LCD-X10 EMIT-SP EMIT-PCT ;",
                        ": SHOW-P 0 2 LCD-AT LBL-PRESS READ-PRESS LCD-NUM ;",
                        ": SHOW-ALARM 0 3 LCD-AT 65 LCD-EMIT 76 LCD-EMIT 65 LCD-EMIT 82 LCD-EMIT 77 LCD-EMIT ;",
                        ": SHOW-ALL LCD-CLEAR SHOW-T SHOW-H SHOW-P ALARM-ACTIVE? IF SHOW-ALARM THEN LCD-SHOW ;",
                        ": MONITOR-INIT LCD-INIT AHT-INIT DROP BMP-INIT DROP ;",
                        ": MONITOR MONITOR-INIT BEGIN ALARM-CHECK DROP SHOW-ALL 1000 MS-DELAY BUTTON? UNTIL ;",
                        ": MONITOR-ONCE MONITOR-INIT ALARM-CHECK DROP SHOW-ALL ;",
                        "VARIABLE PAGE",
                        "0 PAGE !",
                        "5 CONSTANT PAGE-COUNT",
                        ": WORD-ARMED 65 LCD-EMIT 82 LCD-EMIT 77 LCD-EMIT 69 LCD-EMIT 68 LCD-EMIT ;",  // ARMED
                        ": WORD-OFF   68 LCD-EMIT 73 LCD-EMIT 83 LCD-EMIT 65 LCD-EMIT 82 LCD-EMIT 77 LCD-EMIT ;", // DISARM
                        ": WORD-OK    79 LCD-EMIT 75 LCD-EMIT ;",                                       // OK
                        ": WORD-WARN  87 LCD-EMIT 65 LCD-EMIT 82 LCD-EMIT 78 LCD-EMIT ;",              // WARN
                        ": WORD-ALARM 65 LCD-EMIT 76 LCD-EMIT 65 LCD-EMIT 82 LCD-EMIT 77 LCD-EMIT ;",  // ALARM
                        ": WORD-TEMP  84 LCD-EMIT 69 LCD-EMIT 77 LCD-EMIT 80 LCD-EMIT ;",              // TEMP
                        ": WORD-HUM   72 LCD-EMIT 85 LCD-EMIT 77 LCD-EMIT ;",                          // HUM
                        ": WORD-PRESS 80 LCD-EMIT 82 LCD-EMIT 69 LCD-EMIT 83 LCD-EMIT 83 LCD-EMIT ;",  // PRESS
                        ": WORD-TMAX  84 LCD-EMIT 45 LCD-EMIT 77 LCD-EMIT 88 LCD-EMIT 58 LCD-EMIT EMIT-SP ;", // T-MX:
                        ": PAGE0-SHOW SHOW-ALL ;",
                        ": PAGE1-STATE ALARM-ACTIVE? IF WORD-ALARM ELSE WARN? IF WORD-WARN ELSE WORD-OK THEN THEN ;",
                        ": PAGE1-SHOW  LCD-CLEAR"
                        "  0 0 LCD-AT ALARM-ARMED? IF WORD-ARMED ELSE WORD-OFF THEN"
                        "  0 1 LCD-AT PAGE1-STATE"
                        "  0 2 LCD-AT WORD-TMAX TEMP-MAX@ LCD-X10"
                        "  LCD-SHOW ;",
                        ": PAGE2-SHOW  LCD-CLEAR"
                        "  0 0 LCD-AT WORD-TEMP"
                        "  0 2 LCD-AT READ-TEMP LCD-X10 EMIT-SP EMIT-C"
                        "  LCD-SHOW ;",
                        ": PAGE3-SHOW  LCD-CLEAR"
                        "  0 0 LCD-AT WORD-HUM"
                        "  0 2 LCD-AT READ-HUM LCD-X10 EMIT-SP EMIT-PCT"
                        "  LCD-SHOW ;",
                        ": PAGE4-SHOW  LCD-CLEAR"
                        "  0 0 LCD-AT WORD-PRESS"
                        "  0 2 LCD-AT READ-PRESS LCD-NUM"
                        "  LCD-SHOW ;",
                        ": PAGE-SHOW PAGE @"
                        "  DUP 0 = IF DROP PAGE0-SHOW ELSE"
                        "  DUP 1 = IF DROP PAGE1-SHOW ELSE"
                        "  DUP 2 = IF DROP PAGE2-SHOW ELSE"
                        "  DUP 3 = IF DROP PAGE3-SHOW ELSE"
                        "      DROP PAGE4-SHOW THEN THEN THEN THEN ;",
                        ": PAGE-NEXT PAGE @ 1 + PAGE-COUNT MOD PAGE ! ;",
                        ": BTN-RELEASE BEGIN BUTTON? 0 = UNTIL ;",
                        "800 CONSTANT LONGPRESS-MS",
                        "VARIABLE BTN-T0",
                        "VARIABLE BTN-LONG",
                        ": BTN-CLASSIFY"
                        "  TICKS BTN-T0 !"
                        "  0 BTN-LONG !"
                        "  BEGIN"
                        "    BUTTON? 0 = IF"
                        "      1"
                        "    ELSE"
                        "      TICKS BTN-T0 @ - LONGPRESS-MS > IF"
                        "        1 BTN-LONG !"
                        "        BTN-RELEASE"
                        "        1"
                        "      ELSE"
                        "        10 MS-DELAY"
                        "        0"
                        "      THEN"
                        "    THEN"
                        "  UNTIL"
                        "  BTN-LONG @ ;",

                        ": MENU"
                        "  BEGIN"
                        "    ALARM-CHECK DROP"
                        "    PAGE-SHOW"
                        "    BUTTON?"
                        "    IF BTN-CLASSIFY IF 1 ELSE PAGE-NEXT 0 THEN ELSE 0 THEN"
                        "    DUP 0 = IF 300 MS-DELAY THEN"
                        "  UNTIL ;",

                        ": START"
                        "  MONITOR-INIT"
                        "  RGB-INIT"
                        "  CONFIG-LOAD DROP"
                        "  ALARM-ARM"
                        "  SHOW-ALL ;",

                        ": RUN START 0 PAGE ! MENU ;",
                    };
                    for( const char * d : defs )
                    {
                        std::istringstream ss( d );
                        fc( TForthReader()( ss ) );
                    }
                }
    }
};

} // namespace BCForth
