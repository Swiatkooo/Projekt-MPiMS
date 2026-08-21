#pragma once

#include "Modules.h"
#include "stm32f7xx_hal.h"

extern I2C_HandleTypeDef hi2c1;
extern UART_HandleTypeDef huart3;

#define AHT20_ADDR    0x38
#define BMP280_ADDR   0x77

namespace BCForth
{

class SensorModule : public TForthModule
{
    using DS    = TForthCompiler::DataStack;
    using DS_VT = DS::value_type;

    static bool i2c_tx( uint8_t a, const uint8_t * d, uint16_t n )
    { return HAL_I2C_Master_Transmit( &hi2c1, (uint16_t)(a<<1), const_cast<uint8_t*>(d), n, HAL_MAX_DELAY ) == HAL_OK; }
    static bool i2c_rx( uint8_t a, uint8_t * d, uint16_t n )
    { return HAL_I2C_Master_Receive( &hi2c1, (uint16_t)((a<<1)|1), d, n, HAL_MAX_DELAY ) == HAL_OK; }
    static bool read_reg( uint8_t a, uint8_t reg, uint8_t * d, uint16_t n )
        {
            return HAL_I2C_Mem_Read( &hi2c1, (uint16_t)(a<<1), reg,
                                     I2C_MEMADD_SIZE_8BIT, d, n, HAL_MAX_DELAY ) == HAL_OK;
        }
    static bool write_reg( uint8_t a, uint8_t reg, uint8_t val )
        {
            return HAL_I2C_Mem_Write( &hi2c1, (uint16_t)(a<<1), reg,
                                      I2C_MEMADD_SIZE_8BIT, &val, 1, HAL_MAX_DELAY ) == HAL_OK;
        }

    // AHT20
    static bool aht20_init()
    {
        HAL_Delay(40);
        uint8_t st=0; i2c_rx(AHT20_ADDR,&st,1);
        if( st & 0x08 ) return true;
        uint8_t cmd[3]={0xBE,0x08,0x00}; i2c_tx(AHT20_ADDR,cmd,3);
        HAL_Delay(10); return true;
    }
    static bool aht20_measure( uint32_t & rh, uint32_t & rt )
    {
        uint8_t trig[3]={0xAC,0x33,0x00};
        if( !i2c_tx(AHT20_ADDR,trig,3) ) return false;
        HAL_Delay(80);
        uint8_t d[7]={0};
        if( !i2c_rx(AHT20_ADDR,d,7) ) return false;
        if( d[0] & 0x80 ) return false;
        rh = ((uint32_t)d[1]<<12)|((uint32_t)d[2]<<4)|((uint32_t)d[3]>>4);
        rt = (((uint32_t)d[3]&0x0F)<<16)|((uint32_t)d[4]<<8)|(uint32_t)d[5];
        return true;
    }

    // BMP280
    struct BmpCalib {
        uint16_t T1; int16_t T2,T3;
        uint16_t P1; int16_t P2,P3,P4,P5,P6,P7,P8,P9;
        bool loaded;
    };
    static inline BmpCalib bmp{ 0,0,0, 0,0,0,0,0,0,0,0,0, false };
    static inline int32_t bmp_t_fine=0;

    static bool bmp280_init()
    {
        uint8_t id=0;
        if( !read_reg(BMP280_ADDR,0xD0,&id,1) ) return false;
        uint8_t c[24]={0};
        if( !read_reg(BMP280_ADDR,0x88,c,24) ) return false;
        bmp.T1=(uint16_t)(c[0]|(c[1]<<8));  bmp.T2=(int16_t)(c[2]|(c[3]<<8));  bmp.T3=(int16_t)(c[4]|(c[5]<<8));
        bmp.P1=(uint16_t)(c[6]|(c[7]<<8));  bmp.P2=(int16_t)(c[8]|(c[9]<<8));  bmp.P3=(int16_t)(c[10]|(c[11]<<8));
        bmp.P4=(int16_t)(c[12]|(c[13]<<8)); bmp.P5=(int16_t)(c[14]|(c[15]<<8)); bmp.P6=(int16_t)(c[16]|(c[17]<<8));
        bmp.P7=(int16_t)(c[18]|(c[19]<<8)); bmp.P8=(int16_t)(c[20]|(c[21]<<8)); bmp.P9=(int16_t)(c[22]|(c[23]<<8));
        write_reg(BMP280_ADDR,0xF4,0x27);
        write_reg(BMP280_ADDR,0xF5,0x00);
        HAL_Delay(10);
        bmp.loaded=(id==0x58);
        return bmp.loaded;
    }
    static bool bmp280_read_raw( int32_t & aT, int32_t & aP )
    {
        uint8_t d[6]={0};
        if( !read_reg(BMP280_ADDR,0xF7,d,6) ) return false;
        aP=((int32_t)d[0]<<12)|((int32_t)d[1]<<4)|(d[2]>>4);
        aT=((int32_t)d[3]<<12)|((int32_t)d[4]<<4)|(d[5]>>4);
        return true;
    }
    static int32_t bmp280_comp_T( int32_t aT )
    {
        int32_t v1=((((aT>>3)-((int32_t)bmp.T1<<1)))*((int32_t)bmp.T2))>>11;
        int32_t v2=(((((aT>>4)-((int32_t)bmp.T1))*((aT>>4)-((int32_t)bmp.T1)))>>12)*((int32_t)bmp.T3))>>14;
        bmp_t_fine=v1+v2;
        return (bmp_t_fine*5+128)>>8;
    }
    static uint32_t bmp280_comp_P( int32_t aP )
    {
        int64_t v1,v2,p;
        v1=((int64_t)bmp_t_fine)-128000;
        v2=v1*v1*(int64_t)bmp.P6;
        v2=v2+((v1*(int64_t)bmp.P5)<<17);
        v2=v2+(((int64_t)bmp.P4)<<35);
        v1=((v1*v1*(int64_t)bmp.P3)>>8)+((v1*(int64_t)bmp.P2)<<12);
        v1=((((int64_t)1)<<47)+v1)*((int64_t)bmp.P1)>>33;
        if( v1==0 ) return 0;
        p=1048576-aP;
        p=(((p<<31)-v2)*3125)/v1;
        v1=(((int64_t)bmp.P9)*(p>>13)*(p>>13))>>25;
        v2=(((int64_t)bmp.P8)*p)>>19;
        p=((p+v1+v2)>>8)+(((int64_t)bmp.P7)<<4);
        return (uint32_t)p;
    }

public:

    void operator () ( TForthCompiler & fc ) override
    {
        fc.InsertWord_2_Dict( "AHT-INIT",
            std::make_unique< GenericStackOp< TForth > >( fc,
                [](auto& ds)->bool{ return ds.Push((DS_VT)(aht20_init()?1:0)); } ),
            " -- flag  init AHT20" );

        fc.InsertWord_2_Dict( "READ-TEMP",
            std::make_unique< GenericStackOp< TForth > >( fc,
                [](auto& ds)->bool{ uint32_t rh,rt;
                    if(!aht20_measure(rh,rt)) return ds.Push((DS_VT)(-1000));
                    long long t=((long long)rt*2000LL>>20)-500LL; return ds.Push((DS_VT)t); } ),
            " -- temp_x10  AHT20 temp*10" );

        fc.InsertWord_2_Dict( "READ-HUM",
            std::make_unique< GenericStackOp< TForth > >( fc,
                [](auto& ds)->bool{ uint32_t rh,rt;
                    if(!aht20_measure(rh,rt)) return ds.Push((DS_VT)(-1));
                    long long h=((long long)rh*1000LL>>20); return ds.Push((DS_VT)h); } ),
            " -- hum_x10  AHT20 hum*10" );

        fc.InsertWord_2_Dict( "BMP-INIT",
            std::make_unique< GenericStackOp< TForth > >( fc,
                [](auto& ds)->bool{ return ds.Push((DS_VT)(bmp280_init()?1:0)); } ),
            " -- flag  init BMP280" );

        fc.InsertWord_2_Dict( "BMP-ID",
            std::make_unique< GenericStackOp< TForth > >( fc,
                [](auto& ds)->bool{ uint8_t id=0;
                    if(!read_reg(BMP280_ADDR,0xD0,&id,1)) return ds.Push((DS_VT)(-1));
                    return ds.Push((DS_VT)id); } ),
            " -- id  BMP280 chip id (88)" );

        fc.InsertWord_2_Dict( "READ-PRESS",
            std::make_unique< GenericStackOp< TForth > >( fc,
                [](auto& ds)->bool{ if(!bmp.loaded) return ds.Push((DS_VT)(-1));
                    int32_t aT,aP; if(!bmp280_read_raw(aT,aP)) return ds.Push((DS_VT)(-1));
                    bmp280_comp_T(aT); uint32_t q=bmp280_comp_P(aP);
                    long long hPa=(long long)q/256/100; return ds.Push((DS_VT)hPa); } ),
            " -- hPa  pressure hPa" );

        fc.InsertWord_2_Dict( "READ-PRESS10",
            std::make_unique< GenericStackOp< TForth > >( fc,
                [](auto& ds)->bool{ if(!bmp.loaded) return ds.Push((DS_VT)(-1));
                    int32_t aT,aP; if(!bmp280_read_raw(aT,aP)) return ds.Push((DS_VT)(-1));
                    bmp280_comp_T(aT); uint32_t q=bmp280_comp_P(aP);
                    long long hPa10=(long long)q*10/256/100; return ds.Push((DS_VT)hPa10); } ),
            " -- hPa_x10  pressure hPa*10" );

        fc.InsertWord_2_Dict( "READ-TEMP-BMP",
            std::make_unique< GenericStackOp< TForth > >( fc,
                [](auto& ds)->bool{ if(!bmp.loaded) return ds.Push((DS_VT)(-1000));
                    int32_t aT,aP; if(!bmp280_read_raw(aT,aP)) return ds.Push((DS_VT)(-1000));
                    int32_t t=bmp280_comp_T(aT); return ds.Push((DS_VT)(t/10)); } ),
            " -- temp_x10  BMP280 temp*10" );
    }
};

} // namespace BCForth
