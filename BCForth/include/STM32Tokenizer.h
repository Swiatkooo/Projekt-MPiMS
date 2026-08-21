#pragma once

#include "BaseDefinitions.h"   // Token, TokenStream, Name, kColon, kSemColon, kBackSlash


namespace BCForth
{

	class TForthReader
	{
	public:

		virtual ~TForthReader() = default;

	protected:

		void StripLineComment( Name & ln )
		{
			if( auto pos = ln.find( kBackSlash ); pos != Name::npos )
				ln.erase( pos );
		}

		bool IsBlank( char c ) const
		{
			return c == ' ' || c == '\t';
		}

		bool HasStandaloneChar( const Name & ln, char target ) const
		{
			for( size_t i = 0; i < ln.size(); ++i )
			{
				if( ln[i] == target )
				{
					bool left_ok  = ( i == 0 || IsBlank( ln[i-1] ) );
					bool right_ok = ( i + 1 == ln.size() || IsBlank( ln[i+1] ) );
					if( left_ok && right_ok )
						return true;
				}
			}
			return false;
		}

		void TokenizeLine( const Name & ln, TokenStream & out )
		{
			size_t i = 0;
			const size_t n = ln.size();

			while( i < n )
			{
				while( i < n && IsBlank( ln[i] ) ) ++i;
				if( i >= n ) break;

				size_t start = i;
				while( i < n && !IsBlank( ln[i] ) ) ++i;

				Name tok = ln.substr( start, i - start );
				if( !tok.empty() )
					out.emplace_back( Token{ std::move( tok ) } );
			}
		}

		bool ReadLine( std::istream & in, Name & line )
		{
			line.clear();
			char c;
			bool got_any = false;

			while( in.get( c ) )
			{
				got_any = true;

				if( c == '\n' )
				{
					return true;
				}
				if( c == '\r' )
				{
					if( in.peek() == '\n' )
						in.get( c );
					return true;
				}

				line += c;
			}

			return got_any;
		}

	public:

		virtual TokenStream operator()( std::istream & in )
		{
			TokenStream result;

			Name line;
			if( !ReadLine( in, line ) )
				return result;

			StripLineComment( line );

			bool in_definition = HasStandaloneChar( line, kColon );

			TokenizeLine( line, result );

			if( in_definition )
			{
				while( !HasStandaloneChar( line, kSemColon ) && ReadLine( in, line ) )
				{
					StripLineComment( line );
					TokenizeLine( line, result );
				}
			}

			return result;
		}
	};


}	// namespace BCForth
