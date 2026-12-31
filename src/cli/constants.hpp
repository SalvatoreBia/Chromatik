#pragma once
#include <string>

const std::string C_cli_app_description = "Awesome cli tool!!!";
const std::string C_supported_formats[] = {
    ".png", ".jpg", ".jpeg"
};
const std::string C_default_output = "chromatik-output";

constexpr int C_jpg_quality = 90;

enum Command
{
    CMD_FILE = 0,
    CMD_BLUR,
    CMD_SHARPEN,
    CMD_GRAYSCALE,
    CMD_OUTPUT,
    CMD_OVERWRITE,
    CMD_QUIET,
    CMD_NEGATIVE,
    CMD_BRIGHTNESS,
    CMD_CONTRAST,
    COUNT
};

const std::string C_command_description[COUNT] = {
    "Input image path (.png, .jpg)",
    "Apply blur filter",
    "Apply sharpen filter",
    "Convert image to grayscale",
    "Output file or directory path (inherits format if omitted)",
    "Overwrite source file; ignores -o/--output",
    "Don't show diagnostics",
    "Apply negative filter",
    "Apply brightness factor between -100 and 100 (values outside the range will be clamped)",
    "Apply contrast factor between -100 and 100 (values outside the range will be clamped)"
};