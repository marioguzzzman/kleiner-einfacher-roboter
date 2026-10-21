// Include the vendored DW3000 library without its header warnings leaking
// into our -Wall -Wextra build (static functions declared but never defined
// in dw3000_device_api.h). Use this instead of including dw3000.h directly.
#pragma once

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"
#include "dw3000.h"
#pragma GCC diagnostic pop
