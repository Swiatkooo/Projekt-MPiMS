#pragma once

#include "Modules.h"
#include "stm32f7xx_hal.h"
#include "main.h"

extern I2C_HandleTypeDef  hi2c1;
extern SPI_HandleTypeDef  hspi1;
extern UART_HandleTypeDef huart3;

#define FORTH_FLASH_CONFIG_ADDR   0x081C0000UL
#define FORTH_FLASH_SECTOR        FLASH_SECTOR_11


namespace BCForth
{

class HalModule : public TForthModule
{
    using DS    = TForthCompiler::DataStack;
    using DS_VT = DS::value_type;

public:

    void operator () ( TForthCompiler & fc ) override
    {
        RegisterI2CWords( fc );
        RegisterSPIWords( fc );
        RegisterDisplayGpioWords( fc );
        RegisterLedWords( fc );
        RegisterBuzzerWords( fc );
        RegisterButtonWords( fc );
        RegisterFlashWords( fc );
        RegisterTimeWords( fc );
    }

private:

    void RegisterI2CWords( TForthCompiler & fc )
    {
        fc.InsertWord_2_Dict( "I2C-WRITE",
            std::make_unique< GenericStackOp< TForth > >( fc,
                [] ( auto & ds ) -> bool {
                    DS_VT buf_addr, len, dev;
                    if( !ds.Pop( buf_addr ) || !ds.Pop( len ) || !ds.Pop( dev ) ) return false;
                    return HAL_I2C_Master_Transmit( &hi2c1,
                            static_cast<uint16_t>( dev << 1 ),
                            reinterpret_cast<uint8_t*>( buf_addr ),
                            static_cast<uint16_t>( len ), HAL_MAX_DELAY ) == HAL_OK;
                } ), " dev len buf --  I2C transmit" );

        fc.InsertWord_2_Dict( "I2C-READ",
            std::make_unique< GenericStackOp< TForth > >( fc,
                [] ( auto & ds ) -> bool {
                    DS_VT buf_addr, len, dev;
                    if( !ds.Pop( buf_addr ) || !ds.Pop( len ) || !ds.Pop( dev ) ) return false;
                    return HAL_I2C_Master_Receive( &hi2c1,
                            static_cast<uint16_t>( ( dev << 1 ) | 1 ),
                            reinterpret_cast<uint8_t*>( buf_addr ),
                            static_cast<uint16_t>( len ), HAL_MAX_DELAY ) == HAL_OK;
                } ), " dev len buf --  I2C receive" );

        fc.InsertWord_2_Dict( "I2C-WRITE-REG",
            std::make_unique< GenericStackOp< TForth > >( fc,
                [] ( auto & ds ) -> bool {
                    DS_VT buf_addr, len, reg, dev;
                    if( !ds.Pop( buf_addr ) || !ds.Pop( len ) ||
                        !ds.Pop( reg ) || !ds.Pop( dev ) ) return false;
                    static uint8_t tmp[ 64 ];
                    if( len + 1 > sizeof( tmp ) ) return false;
                    tmp[ 0 ] = static_cast<uint8_t>( reg );
                    uint8_t * src = reinterpret_cast<uint8_t*>( buf_addr );
                    for( uint16_t i = 0; i < len; ++i ) tmp[ i + 1 ] = src[ i ];
                    return HAL_I2C_Master_Transmit( &hi2c1,
                            static_cast<uint16_t>( dev << 1 ),
                            tmp, static_cast<uint16_t>( len + 1 ), HAL_MAX_DELAY ) == HAL_OK;
                } ), " dev reg len buf --  write reg" );

        fc.InsertWord_2_Dict( "I2C-READ-REG",
            std::make_unique< GenericStackOp< TForth > >( fc,
                [] ( auto & ds ) -> bool {
                    DS_VT buf_addr, len, reg, dev;
                    if( !ds.Pop( buf_addr ) || !ds.Pop( len ) ||
                        !ds.Pop( reg ) || !ds.Pop( dev ) ) return false;
                    uint8_t  r  = static_cast<uint8_t>( reg );
                    uint16_t a7 = static_cast<uint16_t>( dev << 1 );
                    if( HAL_I2C_Master_Transmit( &hi2c1, a7, &r, 1, HAL_MAX_DELAY ) != HAL_OK )
                        return false;
                    return HAL_I2C_Master_Receive( &hi2c1, a7 | 1,
                            reinterpret_cast<uint8_t*>( buf_addr ),
                            static_cast<uint16_t>( len ), HAL_MAX_DELAY ) == HAL_OK;
                } ), " dev reg len buf --  read reg" );

        fc.InsertWord_2_Dict( "I2C-SCAN",
            std::make_unique< GenericStackOp< TForth > >( fc,
                [] ( auto & ) -> bool {
                    for( uint8_t a = 1; a < 128; ++a )
                    {
                        if( HAL_I2C_IsDeviceReady( &hi2c1,
                                static_cast<uint16_t>( a << 1 ), 1, 5 ) == HAL_OK )
                        {
                            char b[ 32 ];
                            int n = 0;
                            const char * hex = "0123456789ABCDEF";
                            b[ n++ ] = '0'; b[ n++ ] = 'x';
                            b[ n++ ] = hex[ ( a >> 4 ) & 0xF ];
                            b[ n++ ] = hex[ a & 0xF ];
                            b[ n++ ] = '\r'; b[ n++ ] = '\n';
                            HAL_UART_Transmit( &huart3, reinterpret_cast<uint8_t*>( b ),
                                               n, HAL_MAX_DELAY );
                        }
                    }
                    return true;
                } ), " --  scan I2C bus, print addresses" );
    }

    void RegisterSPIWords( TForthCompiler & fc )
    {
        fc.InsertWord_2_Dict( "SPI-WRITE-BYTE",
            std::make_unique< GenericStackOp< TForth > >( fc,
                [] ( auto & ds ) -> bool {
                    DS_VT v;
                    if( !ds.Pop( v ) ) return false;
                    uint8_t b = static_cast<uint8_t>( v );
                    return HAL_SPI_Transmit( &hspi1, &b, 1, HAL_MAX_DELAY ) == HAL_OK;
                } ), " byte --  send 1 byte via SPI" );

        fc.InsertWord_2_Dict( "SPI-WRITE",
            std::make_unique< GenericStackOp< TForth > >( fc,
                [] ( auto & ds ) -> bool {
                    DS_VT buf_addr, len;
                    if( !ds.Pop( buf_addr ) || !ds.Pop( len ) ) return false;
                    return HAL_SPI_Transmit( &hspi1,
                            reinterpret_cast<uint8_t*>( buf_addr ),
                            static_cast<uint16_t>( len ), HAL_MAX_DELAY ) == HAL_OK;
                } ), " len buf --  send buffer via SPI" );
    }

    void RegisterDisplayGpioWords( TForthCompiler & fc )
    {
        fc.InsertWord_2_Dict( "LCD-CE",
            std::make_unique< GenericStackOp< TForth > >( fc,
                [] ( auto & ds ) -> bool {
                    DS_VT f; if( !ds.Pop( f ) ) return false;
                    HAL_GPIO_WritePin( LCD_CE_GPIO_Port, LCD_CE_Pin,
                                       f ? GPIO_PIN_SET : GPIO_PIN_RESET );
                    return true;
                } ), " flag --  set LCD CE pin" );

        fc.InsertWord_2_Dict( "LCD-DC",
            std::make_unique< GenericStackOp< TForth > >( fc,
                [] ( auto & ds ) -> bool {
                    DS_VT f; if( !ds.Pop( f ) ) return false;
                    HAL_GPIO_WritePin( LCD_DC_GPIO_Port, LCD_DC_Pin,
                                       f ? GPIO_PIN_SET : GPIO_PIN_RESET );
                    return true;
                } ), " flag --  set LCD DC pin (0=cmd 1=data)" );

        fc.InsertWord_2_Dict( "LCD-RST",
            std::make_unique< GenericStackOp< TForth > >( fc,
                [] ( auto & ds ) -> bool {
                    DS_VT f; if( !ds.Pop( f ) ) return false;
                    HAL_GPIO_WritePin( LCD_RST_GPIO_Port, LCD_RST_Pin,
                                       f ? GPIO_PIN_SET : GPIO_PIN_RESET );
                    return true;
                } ), " flag --  set LCD RST pin" );
    }

    void RegisterLedWords( TForthCompiler & fc )
    {
        auto reg_led = [ &fc, this ] ( const char * name, GPIO_TypeDef * port,
                                       uint16_t pin, bool on, const char * cmt )
        {
            fc.InsertWord_2_Dict( name,
                std::make_unique< GenericStackOp< TForth > >( fc,
                    [ port, pin, on ] ( auto & ) -> bool {
                        HAL_GPIO_WritePin( port, pin, on ? GPIO_PIN_SET : GPIO_PIN_RESET );
                        return true;
                    } ), cmt );
        };

        reg_led( "GREEN-ON",  LD1_GPIO_Port, LD1_Pin, true,  " --  green LED on" );
        reg_led( "GREEN-OFF", LD1_GPIO_Port, LD1_Pin, false, " --  green LED off" );
        reg_led( "BLUE-ON",   LD2_GPIO_Port, LD2_Pin, true,  " --  blue LED on" );
        reg_led( "BLUE-OFF",  LD2_GPIO_Port, LD2_Pin, false, " --  blue LED off" );
        reg_led( "RED-ON",    LD3_GPIO_Port, LD3_Pin, true,  " --  red LED on" );
        reg_led( "RED-OFF",   LD3_GPIO_Port, LD3_Pin, false, " --  red LED off" );

        fc.InsertWord_2_Dict( "LEDS-OFF",
            std::make_unique< GenericStackOp< TForth > >( fc,
                [] ( auto & ) -> bool {
                    HAL_GPIO_WritePin( LD1_GPIO_Port, LD1_Pin, GPIO_PIN_RESET );
                    HAL_GPIO_WritePin( LD2_GPIO_Port, LD2_Pin, GPIO_PIN_RESET );
                    HAL_GPIO_WritePin( LD3_GPIO_Port, LD3_Pin, GPIO_PIN_RESET );
                    return true;
                } ), " --  all LEDs off" );
    }

    void RegisterBuzzerWords( TForthCompiler & fc )
        {

            fc.InsertWord_2_Dict( "BUZZER-ON",
                std::make_unique< GenericStackOp< TForth > >( fc,
                    [] ( auto & ) -> bool {
                        HAL_GPIO_WritePin( Buzzer_GPIO_Port, Buzzer_Pin, GPIO_PIN_RESET );
                        return true;
                    } ), " --  buzzer on" );

            fc.InsertWord_2_Dict( "BUZZER-OFF",
                std::make_unique< GenericStackOp< TForth > >( fc,
                    [] ( auto & ) -> bool {
                        HAL_GPIO_WritePin( Buzzer_GPIO_Port, Buzzer_Pin, GPIO_PIN_SET );
                        return true;
                    } ), " --  buzzer off" );

            fc.InsertWord_2_Dict( "BUZZER-BEEP",
                std::make_unique< GenericStackOp< TForth > >( fc,
                    [] ( auto & ds ) -> bool {
                        DS_VT ms; if( !ds.Pop( ms ) ) return false;
                        HAL_GPIO_WritePin( Buzzer_GPIO_Port, Buzzer_Pin, GPIO_PIN_RESET );  // ON
                        HAL_Delay( static_cast<uint32_t>( ms ) );
                        HAL_GPIO_WritePin( Buzzer_GPIO_Port, Buzzer_Pin, GPIO_PIN_SET );    // OFF
                        return true;
                    } ), " ms --  beep for ms" );
        }

    void RegisterButtonWords( TForthCompiler & fc )
    {
        fc.InsertWord_2_Dict( "BUTTON?",
            std::make_unique< GenericStackOp< TForth > >( fc,
                [] ( auto & ds ) -> bool {
                    GPIO_PinState s = HAL_GPIO_ReadPin( USER_Btn_GPIO_Port, USER_Btn_Pin );
                    return ds.Push( static_cast<DS_VT>( s == GPIO_PIN_SET ? 1 : 0 ) );
                } ), " -- flag  1 if button pressed" );
    }

    void RegisterFlashWords( TForthCompiler & fc )
    {
        fc.InsertWord_2_Dict( "FLASH-ERASE",
            std::make_unique< GenericStackOp< TForth > >( fc,
                [] ( auto & ) -> bool {
                    HAL_FLASH_Unlock();
                    FLASH_EraseInitTypeDef e{};
                    e.TypeErase    = FLASH_TYPEERASE_SECTORS;
                    e.Sector       = FORTH_FLASH_SECTOR;
                    e.NbSectors    = 1;
                    e.VoltageRange = FLASH_VOLTAGE_RANGE_3;   // 2.7-3.6V
                    uint32_t err = 0;
                    HAL_StatusTypeDef st = HAL_FLASHEx_Erase( &e, &err );
                    HAL_FLASH_Lock();
                    return st == HAL_OK;
                } ), " --  erase config sector" );

        fc.InsertWord_2_Dict( "FLASH-WRITE32",
            std::make_unique< GenericStackOp< TForth > >( fc,
                [] ( auto & ds ) -> bool {
                    DS_VT addr, val;
                    if( !ds.Pop( addr ) || !ds.Pop( val ) ) return false;
                    HAL_FLASH_Unlock();
                    HAL_StatusTypeDef st = HAL_FLASH_Program( FLASH_TYPEPROGRAM_WORD,
                            static_cast<uint32_t>( addr ),
                            static_cast<uint32_t>( val ) );
                    HAL_FLASH_Lock();
                    return st == HAL_OK;
                } ), " val addr --  program 32-bit word" );

        fc.InsertWord_2_Dict( "FLASH-READ32",
            std::make_unique< GenericStackOp< TForth > >( fc,
                [] ( auto & ds ) -> bool {
                    DS_VT addr;
                    if( !ds.Pop( addr ) ) return false;
                    uint32_t v = *reinterpret_cast<volatile uint32_t*>( addr );
                    return ds.Push( static_cast<DS_VT>( v ) );
                } ), " addr -- val  read 32-bit word" );

        fc.InsertWord_2_Dict( "FLASH-CONFIG-ADDR",
            std::make_unique< GenericStackOp< TForth > >( fc,
                [] ( auto & ds ) -> bool {
                    return ds.Push( static_cast<DS_VT>( FORTH_FLASH_CONFIG_ADDR ) );
                } ), " -- addr  config sector start" );
    }

    void RegisterTimeWords( TForthCompiler & fc )
    {
        fc.InsertWord_2_Dict( "TICKS",
            std::make_unique< GenericStackOp< TForth > >( fc,
                [] ( auto & ds ) -> bool {
                    return ds.Push( static_cast<DS_VT>( HAL_GetTick() ) );
                } ), " -- ms  ms since boot" );

        fc.InsertWord_2_Dict( "MS-DELAY",
            std::make_unique< GenericStackOp< TForth > >( fc,
                [] ( auto & ds ) -> bool {
                    DS_VT ms; if( !ds.Pop( ms ) ) return false;
                    HAL_Delay( static_cast<uint32_t>( ms ) );
                    return true;
                } ), " ms --  blocking delay" );
    }
};

} // namespace BCForth
