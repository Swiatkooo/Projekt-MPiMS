#pragma once

#include "Modules.h"
#include "stm32f7xx_hal.h"
#include "main.h"
#include "HalModule.hpp"   // FORTH_FLASH_CONFIG_ADDR, FORTH_FLASH_SECTOR

#include <sstream>

namespace BCForth
{

struct AlarmConfig
{
    int32_t temp_min_x10  = 150;    //  15.0 *C
    int32_t temp_max_x10  = 300;    //  30.0 *C
    int32_t hum_min_x10   = 200;    //  20.0 %
    int32_t hum_max_x10   = 700;    //  70.0 %
    int32_t press_min_x10 = 9500;   // 950.0 hPa
    int32_t press_max_x10 = 10500;  //1050.0 hPa
    bool    armed         = true;
};

struct AlarmState
{
    bool temp_bad  = false;
    bool hum_bad   = false;
    bool press_bad = false;
    bool active    = false;
    bool warn      = false;   // blisko progu (strefa ostrzegawcza) — zolty kolor
};


class AlarmModule : public TForthModule
{
    using DS    = TForthCompiler::DataStack;
    using DS_VT = DS::value_type;

    static inline AlarmConfig cfg{};
    static inline AlarmState  state{};

    static inline TForthCompiler * fc_ptr = nullptr;

    static constexpr uint32_t kConfigMagic = 0xA1A2A3A4u;

    static bool near_edge( int32_t x, int32_t lo, int32_t hi )
    {
        int32_t span = hi - lo;
        if( span <= 0 ) return false;
        int32_t margin = span / 10;          // 10% szerokosci zakresu
        if( margin <= 0 ) margin = 1;
        return ( x >= lo && x < lo + margin ) || ( x <= hi && x > hi - margin );
    }

    static void set_rgb_by_state()
    {
        if( fc_ptr == nullptr ) return;
        const char * word =
            ( !cfg.armed )      ? "BLUE"   :
            ( state.active )    ? "RED"    :
            ( state.warn )      ? "YELLOW" :
                                  "GREEN";
        fc_ptr->ExecWord( word );
    }

    static void set_leds_buzzer()
    {
        if( cfg.armed && state.active )
        {
            HAL_GPIO_WritePin( LD3_GPIO_Port, LD3_Pin, GPIO_PIN_SET );     // czerwona ON
            HAL_GPIO_WritePin( LD1_GPIO_Port, LD1_Pin, GPIO_PIN_RESET );   // zielona OFF
            HAL_GPIO_WritePin( Buzzer_GPIO_Port, Buzzer_Pin, GPIO_PIN_RESET );  // buzzer ON (LOW-trig)
        }
        else
        {
            HAL_GPIO_WritePin( LD3_GPIO_Port, LD3_Pin, GPIO_PIN_RESET );
            HAL_GPIO_WritePin( LD1_GPIO_Port, LD1_Pin,
                                cfg.armed ? GPIO_PIN_SET : GPIO_PIN_RESET );
            HAL_GPIO_WritePin( Buzzer_GPIO_Port, Buzzer_Pin, GPIO_PIN_SET );     // buzzer OFF (LOW-trig)
        }
    }

    static bool eval( int32_t t, int32_t h, int32_t p )
    {
        state.temp_bad  = ( t < cfg.temp_min_x10 )  || ( t > cfg.temp_max_x10 );
        state.hum_bad   = ( h < cfg.hum_min_x10 )   || ( h > cfg.hum_max_x10 );
        state.press_bad = ( p < cfg.press_min_x10 ) || ( p > cfg.press_max_x10 );
        state.active    = state.temp_bad || state.hum_bad || state.press_bad;

        state.warn = !state.active &&
                     ( near_edge( t, cfg.temp_min_x10,  cfg.temp_max_x10 )  ||
                       near_edge( h, cfg.hum_min_x10,   cfg.hum_max_x10 )   ||
                       near_edge( p, cfg.press_min_x10, cfg.press_max_x10 ) );

        set_leds_buzzer();
        set_rgb_by_state();
        return state.active;
    }

    static void config_defaults()
    {
        bool armed_backup = cfg.armed;
        cfg = AlarmConfig{};
        cfg.armed = armed_backup;
    }

    static bool config_save()
    {
        HAL_FLASH_Unlock();

        FLASH_EraseInitTypeDef e{};
        e.TypeErase    = FLASH_TYPEERASE_SECTORS;
        e.Sector       = FORTH_FLASH_SECTOR;
        e.NbSectors    = 1;
        e.VoltageRange = FLASH_VOLTAGE_RANGE_3;
        uint32_t err = 0;
        if( HAL_FLASHEx_Erase( &e, &err ) != HAL_OK )
        {
            HAL_FLASH_Lock();
            return false;
        }

        const uint32_t words[7] = {
            kConfigMagic,
            (uint32_t)cfg.temp_min_x10,  (uint32_t)cfg.temp_max_x10,
            (uint32_t)cfg.hum_min_x10,   (uint32_t)cfg.hum_max_x10,
            (uint32_t)cfg.press_min_x10, (uint32_t)cfg.press_max_x10
        };

        bool ok = true;
        for( int i = 0; i < 7 && ok; ++i )
            ok = ( HAL_FLASH_Program( FLASH_TYPEPROGRAM_WORD,
                       FORTH_FLASH_CONFIG_ADDR + (uint32_t)i * 4, words[i] ) == HAL_OK );

        HAL_FLASH_Lock();
        return ok;
    }

    static bool config_load()
    {
        auto rd = []( int i ) -> int32_t
        {
            return (int32_t)*reinterpret_cast<volatile uint32_t*>(
                       FORTH_FLASH_CONFIG_ADDR + (uint32_t)i * 4 );
        };

        if( (uint32_t)rd(0) != kConfigMagic )
            return false;

        cfg.temp_min_x10  = rd(1);  cfg.temp_max_x10  = rd(2);
        cfg.hum_min_x10   = rd(3);  cfg.hum_max_x10   = rd(4);
        cfg.press_min_x10 = rd(5);  cfg.press_max_x10 = rd(6);
        return true;
    }

public:

    void operator () ( TForthCompiler & fc ) override
    {

        fc_ptr = &fc;

        auto reg_get = [ &fc ] ( const char * name, int32_t * field, const char * cmt )
        {
            fc.InsertWord_2_Dict( name,
                std::make_unique< GenericStackOp< TForth > >( fc,
                    [ field ] ( auto & ds ) -> bool { return ds.Push( (DS_VT)(*field) ); } ),
                cmt );
        };
        auto reg_set = [ &fc ] ( const char * name, int32_t * field, const char * cmt )
        {
            fc.InsertWord_2_Dict( name,
                std::make_unique< GenericStackOp< TForth > >( fc,
                    [ field ] ( auto & ds ) -> bool {
                        DS_VT v; if( !ds.Pop( v ) ) return false;
                        *field = (int32_t)v; return true; } ),
                cmt );
        };

        reg_get( "TEMP-MIN@",  &cfg.temp_min_x10,  " -- n  prog min temp (x10)" );
        reg_set( "TEMP-MIN!",  &cfg.temp_min_x10,  " n --  ustaw prog min temp (x10)" );
        reg_get( "TEMP-MAX@",  &cfg.temp_max_x10,  " -- n  prog max temp (x10)" );
        reg_set( "TEMP-MAX!",  &cfg.temp_max_x10,  " n --  ustaw prog max temp (x10)" );

        reg_get( "HUM-MIN@",   &cfg.hum_min_x10,   " -- n  prog min wilg (x10)" );
        reg_set( "HUM-MIN!",   &cfg.hum_min_x10,   " n --  ustaw prog min wilg (x10)" );
        reg_get( "HUM-MAX@",   &cfg.hum_max_x10,   " -- n  prog max wilg (x10)" );
        reg_set( "HUM-MAX!",   &cfg.hum_max_x10,   " n --  ustaw prog max wilg (x10)" );

        reg_get( "PRESS-MIN@", &cfg.press_min_x10, " -- n  prog min cisn (hPa x10)" );
        reg_set( "PRESS-MIN!", &cfg.press_min_x10, " n --  ustaw prog min cisn (hPa x10)" );
        reg_get( "PRESS-MAX@", &cfg.press_max_x10, " -- n  prog max cisn (hPa x10)" );
        reg_set( "PRESS-MAX!", &cfg.press_max_x10, " n --  ustaw prog max cisn (hPa x10)" );

        fc.InsertWord_2_Dict( "ALARM-ARM",
            std::make_unique< GenericStackOp< TForth > >( fc,
                [](auto&)->bool{ cfg.armed = true; set_leds_buzzer(); return true; } ),
            " --  wlacz monitorowanie alarmow" );

        fc.InsertWord_2_Dict( "ALARM-DISARM",
            std::make_unique< GenericStackOp< TForth > >( fc,
                [](auto&)->bool{ cfg.armed = false; state.active = false;
                                  set_leds_buzzer(); return true; } ),
            " --  wylacz monitorowanie alarmow" );

        fc.InsertWord_2_Dict( "ALARM-ARMED?",
            std::make_unique< GenericStackOp< TForth > >( fc,
                [](auto& ds)->bool{ return ds.Push( (DS_VT)( cfg.armed ? 1 : 0 ) ); } ),
            " -- flag  1 jesli monitorowanie wlaczone" );

        fc.InsertWord_2_Dict( "ALARM-EVAL",
            std::make_unique< GenericStackOp< TForth > >( fc,
                [](auto& ds)->bool{
                    DS_VT p, h, t;
                    if( !ds.Pop( p ) || !ds.Pop( h ) || !ds.Pop( t ) ) return false;
                    bool a = eval( (int32_t)t, (int32_t)h, (int32_t)p );
                    return ds.Push( (DS_VT)( a ? 1 : 0 ) ); } ),
            " temp hum press -- flag  ocen progi, steruj LED/buzzer" );

        fc.InsertWord_2_Dict( "TEMP-BAD?",
            std::make_unique< GenericStackOp< TForth > >( fc,
                [](auto& ds)->bool{ return ds.Push( (DS_VT)( state.temp_bad ? 1 : 0 ) ); } ),
            " -- flag  temperatura poza zakresem (ost. eval)" );

        fc.InsertWord_2_Dict( "HUM-BAD?",
            std::make_unique< GenericStackOp< TForth > >( fc,
                [](auto& ds)->bool{ return ds.Push( (DS_VT)( state.hum_bad ? 1 : 0 ) ); } ),
            " -- flag  wilgotnosc poza zakresem (ost. eval)" );

        fc.InsertWord_2_Dict( "PRESS-BAD?",
            std::make_unique< GenericStackOp< TForth > >( fc,
                [](auto& ds)->bool{ return ds.Push( (DS_VT)( state.press_bad ? 1 : 0 ) ); } ),
            " -- flag  cisnienie poza zakresem (ost. eval)" );

        fc.InsertWord_2_Dict( "ALARM-ACTIVE?",
            std::make_unique< GenericStackOp< TForth > >( fc,
                [](auto& ds)->bool{ return ds.Push( (DS_VT)( state.active ? 1 : 0 ) ); } ),
            " -- flag  1 jesli jakikolwiek alarm aktywny (ost. eval)" );

        fc.InsertWord_2_Dict( "WARN?",
            std::make_unique< GenericStackOp< TForth > >( fc,
                [](auto& ds)->bool{ return ds.Push( (DS_VT)( state.warn ? 1 : 0 ) ); } ),
            " -- flag  1 jesli w strefie ostrzegawczej (ost. eval)" );

        fc.InsertWord_2_Dict( "ALARM-COLOR",
            std::make_unique< GenericStackOp< TForth > >( fc,
                [](auto&)->bool{ set_rgb_by_state(); return true; } ),
            " --  ustaw kolor RGB wg stanu (green/yellow/red/blue)" );

        fc.InsertWord_2_Dict( "CONFIG-DEFAULTS",
            std::make_unique< GenericStackOp< TForth > >( fc,
                [](auto&)->bool{ config_defaults(); return true; } ),
            " --  przywroc domyslne progi" );

        fc.InsertWord_2_Dict( "CONFIG-SAVE",
            std::make_unique< GenericStackOp< TForth > >( fc,
                [](auto& ds)->bool{ return ds.Push( (DS_VT)( config_save() ? 1 : 0 ) ); } ),
            " -- flag  zapisz progi do Flash" );

        fc.InsertWord_2_Dict( "CONFIG-LOAD",
            std::make_unique< GenericStackOp< TForth > >( fc,
                [](auto& ds)->bool{ return ds.Push( (DS_VT)( config_load() ? 1 : 0 ) ); } ),
            " -- flag  wczytaj progi z Flash" );

        {
            static const char * defs[] = {
                ": ALARM-CHECK   READ-TEMP READ-HUM READ-PRESS10 ALARM-EVAL ;",
                ": ALARM-UPDATE  ALARM-CHECK DROP ;",
            };
            for( const char * d : defs )
            {
                try
                {
                    std::istringstream ss( d );
                    fc( TForthReader()( ss ) );
                }
                catch( ... )
                {

                }
            }
        }
    }
};

} // namespace BCForth
