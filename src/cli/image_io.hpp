#pragma once

#include <print>
#include <filesystem>
#include <string>
#include <utility>
#include <stdint.h>

#define STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "../../third_party/stb/stb_image.h"
#include "../../third_party/stb/stb_image_write.h"
#include "constants.hpp"

namespace cli
{

inline std::pair<bool, std::string> valid_extension_check( const std::filesystem::path& file )
{
    std::string ext = file.extension();
    for( const std::string& s : C_supported_formats )
        if( s == ext ) return std::make_pair( true, ext );
    return std::make_pair( false, ext );
}

inline bool valid_path_check( const std::filesystem::path& path, bool quiet )
{
    if( !std::filesystem::exists( path ) )
    {
        if( !quiet ) std::println( stderr, "CHROMATIK::CLI::ERROR -> Path does not exist: {}", path.string() );
        return false;
    }
    return true;
}

inline uint8_t *load_image( const std::string& src_file, int& width, int& height, int& channels, bool quiet )
{
    uint8_t *img_buf = stbi_load( src_file.c_str(), &width, &height, &channels, 0 );
    if( img_buf == nullptr && !quiet ) std::println( "CHROMATIK::CLI::ERROR -> couldn't load source image" );
    return img_buf;
}

inline bool save_image( const std::string& dst_file, const std::string& src_file, bool overwrite_source,
                        const std::string& source_extension, uint8_t *img_buf, int width, int height,
                        int channels, bool quiet )
{
    std::filesystem::path out_path( dst_file );
    std::filesystem::path src_path( src_file );
    if( overwrite_source )
    {
        out_path = src_path;
    }
    else if( dst_file != C_default_output )
    {
        bool ends_with_sep = !dst_file.empty() &&
            ( dst_file.back() == '/' || dst_file.back() == '\\' );

        if( std::filesystem::exists( out_path ) && std::filesystem::is_directory( out_path ) )
        {
            out_path /= C_default_output + source_extension;
        }
        else if( ends_with_sep )
        {
            std::filesystem::create_directories( out_path );
            out_path /= C_default_output + source_extension;
        }
        else if( !out_path.has_extension() )
        {
            out_path += source_extension;
        }
    }
    else if( !out_path.has_extension() )
    {
        out_path += source_extension;
    }

    if( auto parent = out_path.parent_path(); !parent.empty() )
    {
        std::filesystem::create_directories( parent );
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
        return false;
    }

    if( status == 0 )
    {
        if( !quiet ) std::println( "CHROMATIK::CLI::ERROR -> failed to save image" );
        return false;
    }

    std::println( "Image successfully saved to {}", out_string );

    return true;
}

inline void free_image( uint8_t *img_buf )
{
    stbi_image_free( img_buf );
}

}
