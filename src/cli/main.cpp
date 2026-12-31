#include <print>
#include <CLI/CLI.hpp>
#include <string>

#include "constants.hpp"
#include "image_io.hpp"
#include "image_processing.hpp"

bool quiet = false;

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
    bool negative = false;
        app.add_flag( "--negative", negative, C_command_description[CMD_NEGATIVE] );
    float brightness = 0.0f;
        app.add_option( "--brightness", brightness, C_command_description[CMD_BRIGHTNESS] );
    float contrast = 0.0f;
        app.add_option( "--contrast", contrast, C_command_description[CMD_CONTRAST] );

    CLI11_PARSE( app, argc, argv );

    if( !cli::valid_path_check( src_file, quiet ) ) return 1;

    const std::pair<bool, std::string> ext = cli::valid_extension_check( src_file );
    if( !ext.first )
    {
        if( !quiet ) std::println( stderr, "CHROMATIK::CLI::ERROR -> source file format is not supported" );
        return 1;
    }

    int width, height, channels;
    uint8_t *img_buf = cli::load_image( src_file, width, height, channels, quiet );
    if( img_buf == nullptr ) return 1;

    cli::ImageFilterOptions options{ blur, sharpen, grayscale, negative, brightness, contrast };
    cli::apply_filters( argc, argv, img_buf, width, height, channels, options );

    const bool saved = cli::save_image( dst_file, src_file, overwrite_source, ext.second,
                                        img_buf, width, height, channels, quiet );

    cli::free_image( img_buf );
    return saved ? 0 : 1;
}
