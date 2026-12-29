/* Vendored stb_image & stb_truetype implementation unit.
 * Compiled separately with warnings suppressed (-w) to keep project sources
 * strictly -Wall -Wextra -Werror clean. */
#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_JPEG
#define STBI_ONLY_PNG
#define STBI_NO_STDIO
#define STBI_MAX_DIMENSIONS 8192
#include "stb_image.h"

#define STB_TRUETYPE_IMPLEMENTATION
#include "stb_truetype.h"
