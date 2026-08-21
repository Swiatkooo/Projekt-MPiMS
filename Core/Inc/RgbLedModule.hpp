#pragma once

#include "Modules.h"
#include "stm32f7xx_hal.h"
#include "main.h"

#include <sstream>

extern TIM_HandleTypeDef htim1;

namespace BCForth
{

class RgbLedModule : public TForthModule
{
    using DS    = TForthCompiler::DataStack;
    using DS_VT = DS::value_type;

    static inline bool started = false;

    static void ensure_started()
    {
        if( started ) return;
        HAL_TIM_PWM_Start( &htim1, TIM_CHANNEL_1 );
        HAL_TIM_PWM_Start( &htim1, TIM_CHANNEL_2 );
        HAL_TIM_PWM_Start( &htim1, TIM_CHANNEL_3 );
        started = true;
    }

    static uint32_t clamp255( DS_VT v )
    {
        long long x = (long long)v;
        if( x < 0 )   x = 0;
        if( x > 255 ) x = 255;
        return (uint32_t)x;
    }

    static void set_rgb( uint32_t r, uint32_t g, uint32_t b )
    {
        ensure_started();
        uint32_t ir = 255u - r, ig = 255u - g, ib = 255u - b;
        __HAL_TIM_SET_COMPARE( &htim1, TIM_CHANNEL_1, ir );
        __HAL_TIM_SET_COMPARE( &htim1, TIM_CHANNEL_2, ig );
        __HAL_TIM_SET_COMPARE( &htim1, TIM_CHANNEL_3, ib );
    }

public:

    void operator () ( TForthCompiler & fc ) override
    {
        fc.InsertWord_2_Dict( "RGB-INIT",
            std::make_unique< GenericStackOp< TForth > >( fc,
                [](auto&)->bool{ ensure_started(); set_rgb(0,0,0); return true; } ),
            " --  start PWM RGB, zgas diode" );

        fc.InsertWord_2_Dict( "RGB",
            std::make_unique< GenericStackOp< TForth > >( fc,
                [](auto& ds)->bool{ DS_VT b,g,r;
                    if( !ds.Pop(b) || !ds.Pop(g) || !ds.Pop(r) ) return false;
                    set_rgb( clamp255(r), clamp255(g), clamp255(b) ); return true; } ),
            " r g b --  ustaw kolor (0..255)" );

        fc.InsertWord_2_Dict( "RED-DUTY",
            std::make_unique< GenericStackOp< TForth > >( fc,
                [](auto& ds)->bool{ DS_VT n; if(!ds.Pop(n)) return false;
                    ensure_started();
                    uint32_t d = 255u - clamp255(n);
                    __HAL_TIM_SET_COMPARE(&htim1,TIM_CHANNEL_1,d); return true; } ),
            " n --  jasnosc R (0..255)" );

        fc.InsertWord_2_Dict( "GREEN-DUTY",
            std::make_unique< GenericStackOp< TForth > >( fc,
                [](auto& ds)->bool{ DS_VT n; if(!ds.Pop(n)) return false;
                    ensure_started();
                    uint32_t d = 255u - clamp255(n);
                    __HAL_TIM_SET_COMPARE(&htim1,TIM_CHANNEL_2,d); return true; } ),
            " n --  jasnosc G (0..255)" );

        fc.InsertWord_2_Dict( "BLUE-DUTY",
            std::make_unique< GenericStackOp< TForth > >( fc,
                [](auto& ds)->bool{ DS_VT n; if(!ds.Pop(n)) return false;
                    ensure_started();
                    uint32_t d = 255u - clamp255(n);
                    __HAL_TIM_SET_COMPARE(&htim1,TIM_CHANNEL_3,d); return true; } ),
            " n --  jasnosc B (0..255)" );

        {
            static const char * defs[] = {
                ": LED-OFF   0   0   0   RGB ;",
                ": RED     255   0   0   RGB ;",
                ": GREEN     0 255   0   RGB ;",
                ": BLUE      0   0 255   RGB ;",
                ": YELLOW  255 255   0   RGB ;",
                ": CYAN      0 255 255   RGB ;",
                ": MAGENTA 255   0 255   RGB ;",
                ": WHITE   255 255 255   RGB ;",
                ": ORANGE  255  80   0   RGB ;",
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
