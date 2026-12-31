#pragma once

#include <algorithm>
#include <cstddef>
#include <stdint.h>
#include <kokkos/Kokkos_Core.hpp>

#include "filters.hpp"

namespace cli
{

struct ImageFilterOptions
{
    bool blur;
    bool sharpen;
    bool grayscale;
    bool negative;
    float brightness;
    float contrast;
};

inline void apply_filters( int argc, char **argv, uint8_t *img_buf, int width, int height, int channels,
                           const ImageFilterOptions& options )
{
    Kokkos::initialize( argc, argv );
    {
        using UnmanagedView = Kokkos::MemoryTraits<Kokkos::Unmanaged>;

        const std::size_t img_size = static_cast<std::size_t>( width ) * height;
        const std::size_t buf_size = img_size * static_cast<std::size_t>( channels );

        Kokkos::View<uint8_t*> d_src( "d_src", buf_size );
        Kokkos::View<uint8_t*> d_dst( "d_dst", buf_size );
        Kokkos::View<uint8_t*, Kokkos::HostSpace, UnmanagedView> h_img_buf( img_buf, buf_size );

        Kokkos::deep_copy( d_src, h_img_buf );

        using Policy2D = Kokkos::MDRangePolicy<Kokkos::Rank<2>>;

        if( options.grayscale )
        {
            Kokkos::parallel_for( "gray_scale_k", Policy2D( { 0, 0 }, { height, width } ), F_GrayScale( d_src, d_dst, width, height, channels ) );
            Kokkos::fence();
            Kokkos::deep_copy( d_src, d_dst );
        }

        if( options.brightness != 0.0f )
        {
            float val = std::clamp( options.brightness, -100.0f, 100.0f );
            Kokkos::parallel_for( "brightness_k", Policy2D( { 0, 0 }, { height, width } ), F_Brightness( d_src, d_dst, width, height, channels, val ) );
            Kokkos::fence();
            Kokkos::deep_copy( d_src, d_dst );
        }

        if( options.contrast != 0.0f )
        {
            float val = std::clamp( options.contrast, -100.0f, 100.0f );
            Kokkos::parallel_for( "contrast_k", Policy2D( { 0, 0 }, { height, width } ), F_Contrast( d_src, d_dst, width, height, channels, val ) );
            Kokkos::fence();
            Kokkos::deep_copy( d_src, d_dst );
        }

        if( options.blur )
        {
            Kokkos::parallel_for( "blur_k", Policy2D( { 0, 0 }, { height, width } ), F_Blur( d_src, d_dst, width, height, channels ) );
            Kokkos::fence();
            Kokkos::deep_copy( d_src, d_dst );
        }

        if( options.sharpen )
        {
            Kokkos::parallel_for( "sharpen_k", Policy2D( { 0, 0 }, { height, width } ), F_Sharpen( d_src, d_dst, width, height, channels ) );
            Kokkos::fence();
            Kokkos::deep_copy( d_src, d_dst );
        }

        if( options.negative )
        {
            Kokkos::parallel_for( "negative_k", Policy2D( { 0, 0 }, { height, width } ), F_Negative( d_src, d_dst, width, height, channels ) );
            Kokkos::fence();
            Kokkos::deep_copy( d_src, d_dst );
        }

        Kokkos::fence();
        Kokkos::deep_copy( h_img_buf, d_src );
    }
    Kokkos::finalize( );
}

}
