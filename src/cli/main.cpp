#include <print>
#include <stdint.h>
#include <filesystem>
#include <CLI/CLI.hpp>
#include <kokkos/Kokkos_Core.hpp>

#define STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "../../third_party/stb/stb_image.h"
#include "../../third_party/stb/stb_image_write.h"
#include "constants.hpp"
#include "filters.hpp"

namespace fs = std::filesystem;

bool quiet = false;

std::pair<bool, std::string> valid_extension_check( const fs::path& file )
{
    std::string ext = file.extension();
    for( const std::string& s : C_supported_formats )
        if( s == ext ) return std::make_pair( true, ext );
    return std::make_pair( false, ext );
}

bool valid_path_check( const fs::path& path )
{
    if( !fs::exists( path ) )
    {
        if( !quiet ) std::println( stderr, "CHROMATIK::CLI::ERROR -> Path does not exist: {}", path.string() );
        return false;
    }
    return true;
}

int main( int argc, char **argv )
{
    CLI::App app{ C_cli_app_description };
    argv = app.ensure_utf8( argv );

    app.add_flag( "-q, --quiet", quiet, C_command_description[CMD_QUIET] );
    
    std::string src_file = "default";
        app.add_option( "-f, --file", src_file, C_command_description[CMD_FILE] );
    std::string dst_file = C_default_output;
        app.add_option( "-o, --output", dst_file, C_command_description[CMD_OUTPUT] );
    bool overwrite_source = false;
        app.add_flag( "-O, --over-write", overwrite_source, C_command_description[CMD_OVERWRITE] );
    bool blur = false;
        app.add_flag( "--blur", blur, C_command_description[CMD_BLUR] );
    bool sharpen = false;
        app.add_flag( "--sharpen", sharpen, C_command_description[CMD_SHARPEN] );
    bool grayscale = false;
        app.add_flag( "--gray-scale", grayscale, C_command_description[CMD_GRAYSCALE] );

    CLI11_PARSE( app, argc, argv );

    if( !valid_path_check( src_file ) ) return 1;

    const std::pair<bool, std::string> ext = valid_extension_check( src_file );
    if( !ext.first )
    {
        if( !quiet ) std::println( stderr, "CHROMATIK::CLI::ERROR -> source file format is not supported" );
        return 1;
    }

    int width, height, channels;
    uint8_t *img_buf = stbi_load( src_file.c_str(), &width, &height, &channels, 0 );
    if( img_buf == NULL )
    {
        if( !quiet ) std::println("CHROMATIK::CLI::ERROR -> couldn't load source image" );
        return 1;
    }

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

        if( grayscale )
        {
            Kokkos::parallel_for(
                "gray_scale_k",
                Policy2D( { 0, 0 }, { height, width } ),
                F_GrayScale( d_src, d_dst, width, height, channels )
            );
            Kokkos::fence();
            Kokkos::deep_copy( d_src, d_dst );
        }

        if( blur )
        {
            Kokkos::parallel_for(
                "blur_k",
                Policy2D( { 0, 0 }, { height, width } ),
                F_Blur( d_src, d_dst, width, height, channels )
            );
            Kokkos::fence();
            Kokkos::deep_copy( d_src, d_dst );
        }

        if( sharpen )
        {
            Kokkos::parallel_for(
                "sharpen_k",
                Policy2D( { 0, 0 }, { height, width } ),
                F_Sharpen( d_src, d_dst, width, height, channels )
            );
            Kokkos::fence();
            Kokkos::deep_copy( d_src, d_dst );
        }

        Kokkos::fence();
        Kokkos::deep_copy( h_img_buf, d_src );
    }
    Kokkos::finalize( );

    fs::path out_path( dst_file );
    fs::path src_path( src_file );
    if( overwrite_source )
    {
        out_path = src_path;
    }
    else if( dst_file != C_default_output )
    {
        bool ends_with_sep = !dst_file.empty() &&
            ( dst_file.back() == '/' || dst_file.back() == '\\' );

        if( fs::exists( out_path ) && fs::is_directory( out_path ) )
        {
            out_path /= C_default_output + ext.second;
        }
        else if( ends_with_sep )
        {
            fs::create_directories( out_path );
            out_path /= C_default_output + ext.second;
        }
        else if( !out_path.has_extension() )
        {
            out_path += ext.second;
        }
    }
    else if( !out_path.has_extension() )
    {
        out_path += ext.second;
    }

    if( auto parent = out_path.parent_path(); !parent.empty() )
    {
        fs::create_directories( parent );
    }

    std::string out_ext    = out_path.extension().string();
    std::string out_string = out_path.string();
    int status = 0;
    if( out_ext == ".png" )       status = stbi_write_png( out_string.c_str(), width, height, channels, img_buf, width * channels );
    else if( out_ext == ".jpg" ||
             out_ext == ".jpeg" ) status = stbi_write_jpg( out_string.c_str(), width, height, channels, img_buf, C_jpg_quality    );
    else
    {
        if( !quiet ) std::println( stderr, "CHROMATIK::CLI::ERROR -> unsupported output format: {}", out_ext );
        stbi_image_free( img_buf );
        return 1;
    }

    if( status == 0 )
    {
        if( !quiet ) std::println( "CHROMATIK::CLI::ERROR -> failed to save image" );
        stbi_image_free( img_buf );
        return 1;
    }

    stbi_image_free( img_buf );
    return 0;
}
