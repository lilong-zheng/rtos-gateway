#pragma once

/* 在 gateway_local.h 中保存自己的配置。默认值用于隔离的演示局域网。 */
#if __has_include("gateway_local.h")
#include "gateway_local.h"
#else
#include "gateway_example.h"
#endif
