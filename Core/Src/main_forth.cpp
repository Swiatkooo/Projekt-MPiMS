#ifdef  DEBUG_ON
#undef  DEBUG_ON
#endif
#define DEBUG_ON 0

#include "ForthCompiler.h"   // TForthCompiler
#include "Modules.h"         // AuxStackWords, DirectTextModule
#include "CoreModule.h"      // CoreEncodedWords, CoreDefinedWords
#include "STM32Tokenizer.h"  // TForthReader (regex-free)
#include "HalModule.hpp"     // slowa Flash / I2C / SPI / GPIO
#include "SensorModule.hpp"
#include "DisplayModule.hpp"
#include "AlarmModule.hpp"
#include "RgbLedModule.hpp"

#include <sstream>


namespace BCForth
{

void RunOnSTM32()
{
    TForthCompiler forth;

    CoreEncodedWords()( forth );
    CoreDefinedWords()( forth );
    AuxStackWords()( forth );

    HalModule()( forth );
    RgbLedModule()( forth );
    SensorModule()( forth );
    AlarmModule()( forth );
    DisplayModule()( forth );

    forth.GetOutStream()
        << "\r\n=============================\r\n"
        << "BCForth on STM32F767ZI\r\n"
        << "=============================\r\n"
        << "Wpisz slowa Forth + ENTER.\r\n"
        << "  2 3 + .        -> 5\r\n"
        << "  WORDS          -> lista slow\r\n"
        << "\r\n> ";

        try
        {
            forth.ExecWord( "RUN" );
        }
        catch( ... )
        {

        }

    TForthReader reader;

    while( true )
    {
        try
        {
            auto tokens = reader( std::cin );

            if( tokens.empty() )
            {
                forth.GetOutStream() << "> ";
                continue;
            }

            const auto & first = tokens[0].fName;
            if( CheckMatch( first, Name("BYE") ) || CheckMatch( first, Name("EXIT") ) )
            {
                forth.CleanUpAfterRunTimeError( true );
                forth.GetOutStream() << "Stos wyczyszczony.\r\n> ";
                continue;
            }

            forth( std::move( tokens ) );
            forth.GetOutStream() << " ok\r\n> ";
        }
        catch( const ForthError & fe )
        {
            forth.GetOutStream() << "\r\nError: " << fe.what() << "\r\n> ";
            forth.CleanUpAfterRunTimeError( fe.MustClearStacks() );
        }
        catch( const std::string & err_str )
        {
            forth.GetOutStream() << "\r\nABORT: " << err_str << "\r\n> ";
            forth.CleanUpAfterRunTimeError( true );
        }
        catch( const std::exception & e )
        {
            forth.GetOutStream() << "\r\nException: " << e.what() << "\r\n> ";
            forth.CleanUpAfterRunTimeError( true );
        }
        catch( ... )
        {
            forth.GetOutStream() << "\r\nUnknown error\r\n> ";
            forth.CleanUpAfterRunTimeError( true );
        }
    }
}

} // namespace BCForth


extern "C" void BCForth_Run( void )
{
    BCForth::RunOnSTM32();
}
