#pragma once
#include <kokkos/Kokkos_Core.hpp>
#include <stdint.h>
#include <cstddef>

using view_type = Kokkos::View<uint8_t*>;

struct F_GrayScale
{
    view_type src;
    view_type dst;
    int width;
    int height;
    int channels;

    F_GrayScale( view_type s, view_type d, int w, int h, int c ) :
        src( s ), dst( d ), width( w ), height( h ), channels( c ) { }

    KOKKOS_INLINE_FUNCTION
    void operator( )( const int row, const int col ) const
    {
        if( channels < 1 || channels > 4 ) return;

        const bool has_alpha = channels == 2 || channels == 4;
        const int color_channels = channels - static_cast<int>( has_alpha );
        const std::size_t offset =
            ( static_cast<std::size_t>( row ) * width + col ) * channels;

        if( color_channels == 1 )
        {
            dst( offset ) = src( offset );
        }
        else
        {
            const uint8_t r = src( offset     );
            const uint8_t g = src( offset + 1 );
            const uint8_t b = src( offset + 2 );
            const uint8_t gray = static_cast<uint8_t>( 0.299f * r + 0.587f * g + 0.114f * b );

            dst( offset     ) = gray;
            dst( offset + 1 ) = gray;
            dst( offset + 2 ) = gray;
        }

        if( has_alpha ) dst( offset + channels - 1 ) = src( offset + channels - 1 );
    }
};

struct F_Blur
{
    view_type src;
    view_type dst;
    int width;
    int height;
    int channels;

    F_Blur( view_type s, view_type d, int w, int h, int c ) :
        src( s ), dst( d ), width( w ), height( h ), channels( c ) { }

    KOKKOS_INLINE_FUNCTION
    void operator( )( const int row, const int col ) const
    {
        if( channels < 1 || channels > 4 ) return;

        const bool has_alpha = channels == 2 || channels == 4;
        const int color_channels = channels - static_cast<int>( has_alpha );
        const std::size_t base_dst =
            ( static_cast<std::size_t>( row ) * width + col ) * channels;

        for( int channel = 0; channel < color_channels; ++channel )
        {
            int sum = 0;
            for( int i = -1; i <= 1; ++i )
            {
                for( int j = -1; j <= 1; ++j )
                {
                    int nr = row + i;
                    int nc = col + j;
                    if( nr < 0 ) nr = 0;
                    else if( nr >= height ) nr = height - 1;
                    if( nc < 0 ) nc = 0;
                    else if( nc >= width ) nc = width - 1;

                    const std::size_t idx =
                        ( static_cast<std::size_t>( nr ) * width + nc ) * channels + channel;
                    sum += static_cast<int>( src( idx ) );
                }
            }

            dst( base_dst + channel ) = static_cast<uint8_t>( ( sum + 4 ) / 9 );
        }

        if( has_alpha ) dst( base_dst + channels - 1 ) = src( base_dst + channels - 1 );
    }
};

struct F_Sharpen
{
    view_type src;
    view_type dst;
    int width;
    int height;
    int channels;

    F_Sharpen( view_type s, view_type d, int w, int h, int c ) :
        src( s ), dst( d ), width( w ), height( h ), channels( c ) { }

    KOKKOS_INLINE_FUNCTION
    void operator( )( const int row, const int col ) const
    {
        if( channels < 1 || channels > 4 ) return;

        const bool has_alpha = channels == 2 || channels == 4;
        const int color_channels = channels - static_cast<int>( has_alpha );
        const std::size_t base_dst =
            ( static_cast<std::size_t>( row ) * width + col ) * channels;

        for( int channel = 0; channel < color_channels; ++channel )
        {
            int sum = 0;
            for( int i = -1; i <= 1; ++i )
            {
                for( int j = -1; j <= 1; ++j )
                {
                    const int weight = i == 0 && j == 0
                        ? 5
                        : ( ( i == 0 && ( j == -1 || j == 1 ) ) ||
                            ( j == 0 && ( i == -1 || i == 1 ) ) ? -1 : 0 );
                    if( weight == 0 ) continue;

                    int nr = row + i;
                    int nc = col + j;
                    if( nr < 0 ) nr = 0;
                    else if( nr >= height ) nr = height - 1;
                    if( nc < 0 ) nc = 0;
                    else if( nc >= width ) nc = width - 1;

                    const std::size_t idx =
                        ( static_cast<std::size_t>( nr ) * width + nc ) * channels + channel;
                    sum += static_cast<int>( src( idx ) ) * weight;
                }
            }

            if( sum < 0 ) sum = 0;
            else if( sum > 255 ) sum = 255;
            dst( base_dst + channel ) = static_cast<uint8_t>( sum );
        }

        if( has_alpha ) dst( base_dst + channels - 1 ) = src( base_dst + channels - 1 );
    }
};