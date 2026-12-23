#include "io_utils.h"
#include "pattern_utils.h"
#include "testConstants.h"
#include "test_framework.h"
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#ifdef _WIN32
#    include <io.h>
DISABLE_WARNING_4255
#    include <AclAPI.h>
RESTORE_WARNING_4255
#    define dup   _dup
#    define dup2  _dup2
#    define close _close
#else
#    include <unistd.h>
#    if defined(POSIX_1990) && !defined(UEFI_C_SOURCE)
#        include <sys/stat.h>
#    endif
#endif

#define SUCCESS     0
#define FAILURE     1
#define EFI_SUCCESS 0

typedef unsigned long long UINTN;
typedef int                EFI_STATUS;

// console color constants
#define EFI_BLACK             0
#define EFI_BLUE              1
#define EFI_GREEN             2
#define EFI_CYAN              3
#define EFI_RED               4
#define EFI_MAGENTA           5
#define EFI_BROWN             6
#define EFI_LIGHTGRAY         7
#define EFI_DARKGRAY          8
#define EFI_LIGHTBLUE         9
#define EFI_LIGHTGREEN        10
#define EFI_LIGHTCYAN         11
#define EFI_LIGHTRED          12
#define EFI_LIGHTMAGENTA      13
#define EFI_YELLOW            14
#define EFI_WHITE             15

#define EFI_TEXT_ATTR(fg, bg) ((fg) | ((bg) << 4))

#define M_Nibble0(x)          ((x) & 0xF)
#define M_Nibble1(x)          (((x) >> 4) & 0xF)

#define C_CAST(type, val)     ((type)(val))

#ifndef _WIN32
static void test_get_And_Validate_Integer_Input(void)
{
    uint64_t outputInteger;
    TEST_ASSERT(get_And_Validate_Integer_Input("12345", &outputInteger), "Converted string to integer successfully");
    TEST_ASSERT(get_And_Validate_Integer_Input("0xFF", &outputInteger), "Converted string to integer successfully");
    TEST_ASSERT(!get_And_Validate_Integer_Input("xyz", &outputInteger),
                "Could not convert string to integer successfully");
    TEST_ASSERT(!get_And_Validate_Integer_Input("12.5", &outputInteger),
                "Could not convert string to integer successfully");
}
#endif

static void test_get_And_Validate_Integer_Input_Uint64(void)
{
    uint64_t outputInteger;
    char*    unit = NULL;
    TEST_ASSERT(get_And_Validate_Integer_Input_Uint64("0xFF", NULL, ALLOW_UNIT_NONE, &outputInteger),
                "Converted string to integer successfully");
    TEST_ASSERT(get_And_Validate_Integer_Input_Uint64("12ms", &unit, ALLOW_UNIT_TIME, &outputInteger),
                "Converted string to integer successfully");
    TEST_ASSERT(get_And_Validate_Integer_Input_Uint64("12c", &unit, ALLOW_UNIT_TEMPERATURE, &outputInteger),
                "Converted string to integer successfully");
    TEST_ASSERT(!get_And_Validate_Integer_Input_Uint64("xyz", NULL, ALLOW_UNIT_NONE, &outputInteger),
                "Could not convert string to integer successfully");
    TEST_ASSERT(!get_And_Validate_Integer_Input_Uint64("123KB", NULL, ALLOW_UNIT_NONE, &outputInteger),
                "Could not convert string to integer successfully");
    TEST_ASSERT(!get_And_Validate_Integer_Input_Uint64("12.5", NULL, ALLOW_UNIT_NONE, &outputInteger),
                "Could not convert string to integer successfully");
}

static void test_get_And_Validate_Integer_Input_Uint32(void)
{
    uint32_t outputInteger;
    char*    unit = NULL;
    TEST_ASSERT(get_And_Validate_Integer_Input_Uint32("0xFF", NULL, ALLOW_UNIT_NONE, &outputInteger),
                "Converted string to integer successfully");
    TEST_ASSERT(get_And_Validate_Integer_Input_Uint32("123f", &unit, ALLOW_UNIT_TEMPERATURE, &outputInteger),
                "Converted string to integer successfully");
    TEST_ASSERT(get_And_Validate_Integer_Input_Uint32("12ms", &unit, ALLOW_UNIT_TIME, &outputInteger),
                "Converted string to integer successfully");
    TEST_ASSERT(!get_And_Validate_Integer_Input_Uint32("xyz", NULL, ALLOW_UNIT_NONE, &outputInteger),
                "Could not convert string to integer successfully");
    TEST_ASSERT(!get_And_Validate_Integer_Input_Uint32("123KB", NULL, ALLOW_UNIT_NONE, &outputInteger),
                "Could not convert string to integer successfully");
    TEST_ASSERT(!get_And_Validate_Integer_Input_Uint32("12.5", NULL, ALLOW_UNIT_NONE, &outputInteger),
                "Could not convert string to integer successfully");
}

static void test_get_And_Validate_Integer_Input_Uint16(void)
{
    uint16_t outputInteger;
    char*    unit = NULL;
    TEST_ASSERT(get_And_Validate_Integer_Input_Uint16("0xFF", NULL, ALLOW_UNIT_NONE, &outputInteger),
                "Converted string to integer successfully");
    TEST_ASSERT(get_And_Validate_Integer_Input_Uint16("123c", &unit, ALLOW_UNIT_TEMPERATURE, &outputInteger),
                "Converted string to integer successfully");
    TEST_ASSERT(get_And_Validate_Integer_Input_Uint16("12ms", &unit, ALLOW_UNIT_TIME, &outputInteger),
                "Converted string to integer successfully");
    TEST_ASSERT(!get_And_Validate_Integer_Input_Uint16("xyz", NULL, ALLOW_UNIT_NONE, &outputInteger),
                "Could not convert string to integer successfully");
    TEST_ASSERT(!get_And_Validate_Integer_Input_Uint16("123KB", NULL, ALLOW_UNIT_NONE, &outputInteger),
                "Could not convert string to integer successfully");
    TEST_ASSERT(!get_And_Validate_Integer_Input_Uint16("12.5", NULL, ALLOW_UNIT_NONE, &outputInteger),
                "Could not convert string to integer successfully");
    TEST_ASSERT(!get_And_Validate_Integer_Input_Uint16("65536", NULL, ALLOW_UNIT_NONE, &outputInteger),
                "Value larger than UINT16_MAX should fail");
    TEST_ASSERT(!get_And_Validate_Integer_Input_Uint16(NULL, NULL, ALLOW_UNIT_NONE, &outputInteger),
                "Null string should not be converted to integer successfully");
}

static void test_get_And_Validate_Integer_Input_Uint8(void)
{
    uint8_t outputInteger;
    char*   unit = NULL;
    TEST_ASSERT(get_And_Validate_Integer_Input_Uint8("0xFF", NULL, ALLOW_UNIT_NONE, &outputInteger),
                "Converted string to integer successfully");
    TEST_ASSERT(get_And_Validate_Integer_Input_Uint8("20f", &unit, ALLOW_UNIT_TEMPERATURE, &outputInteger),
                "Converted string to integer successfully");
    TEST_ASSERT(get_And_Validate_Integer_Input_Uint8("12ms", &unit, ALLOW_UNIT_TIME, &outputInteger),
                "Converted string to integer successfully");
    TEST_ASSERT(!get_And_Validate_Integer_Input_Uint8("xyz", NULL, ALLOW_UNIT_NONE, &outputInteger),
                "Could not convert string to integer successfully");
    TEST_ASSERT(!get_And_Validate_Integer_Input_Uint8("123KB", NULL, ALLOW_UNIT_NONE, &outputInteger),
                "Could not convert string to integer successfully");
    TEST_ASSERT(!get_And_Validate_Integer_Input_Uint8("12.5", NULL, ALLOW_UNIT_NONE, &outputInteger),
                "Could not convert string to integer successfully");
    TEST_ASSERT(!get_And_Validate_Integer_Input_Uint8("256", NULL, ALLOW_UNIT_NONE, &outputInteger),
                "Value larger than UINT8_MAX should fail");
    TEST_ASSERT(!get_And_Validate_Integer_Input_Uint8(NULL, NULL, ALLOW_UNIT_NONE, &outputInteger),
                "Null string should not be converted to integer successfully");
}

static void test_get_And_Validate_Integer_Input_Int64(void)
{
    int64_t outputInteger;
    char*   unit = NULL;
    TEST_ASSERT(get_And_Validate_Integer_Input_Int64("0xFF", NULL, ALLOW_UNIT_NONE, &outputInteger),
                "Converted string to integer successfully");
    TEST_ASSERT(get_And_Validate_Integer_Input_Int64("5p", &unit, ALLOW_UNIT_SECTOR_TYPE, &outputInteger),
                "Converted string to integer successfully");
    TEST_ASSERT(get_And_Validate_Integer_Input_Int64("5f", &unit, ALLOW_UNIT_TEMPERATURE, &outputInteger),
                "Converted string to integer successfully");
    TEST_ASSERT(get_And_Validate_Integer_Input_Int64("12ms", &unit, ALLOW_UNIT_TIME, &outputInteger),
                "Converted string to integer successfully");
    TEST_ASSERT(!get_And_Validate_Integer_Input_Int64("xyz", NULL, ALLOW_UNIT_NONE, &outputInteger),
                "Could not convert string to integer successfully");
    TEST_ASSERT(!get_And_Validate_Integer_Input_Int64("123KB", NULL, ALLOW_UNIT_NONE, &outputInteger),
                "Could not convert string to integer successfully");
    TEST_ASSERT(!get_And_Validate_Integer_Input_Int64("12.5", NULL, ALLOW_UNIT_NONE, &outputInteger),
                "Could not convert string to integer successfully");
}

static void test_get_And_Validate_Integer_Input_Int32(void)
{
    int32_t outputInteger;
    char*   unit = NULL;
    TEST_ASSERT(get_And_Validate_Integer_Input_Int32("0xFF", NULL, ALLOW_UNIT_NONE, &outputInteger),
                "Converted string to integer successfully");
    TEST_ASSERT(get_And_Validate_Integer_Input_Int32("5p", &unit, ALLOW_UNIT_SECTOR_TYPE, &outputInteger),
                "Converted string to integer successfully");
    TEST_ASSERT(get_And_Validate_Integer_Input_Int32("5f", &unit, ALLOW_UNIT_TEMPERATURE, &outputInteger),
                "Converted string to integer successfully");
    TEST_ASSERT(get_And_Validate_Integer_Input_Int32("12ms", &unit, ALLOW_UNIT_TIME, &outputInteger),
                "Converted string to integer successfully");
    TEST_ASSERT(!get_And_Validate_Integer_Input_Int32("xyz", NULL, ALLOW_UNIT_NONE, &outputInteger),
                "Could not convert string to integer successfully");
    TEST_ASSERT(!get_And_Validate_Integer_Input_Int32("123KB", NULL, ALLOW_UNIT_NONE, &outputInteger),
                "Could not convert string to integer successfully");
    TEST_ASSERT(!get_And_Validate_Integer_Input_Int32("12.5", NULL, ALLOW_UNIT_NONE, &outputInteger),
                "Could not convert string to integer successfully");
}

static void test_get_And_Validate_Integer_Input_Int16(void)
{
    int16_t outputInteger;
    char*   unit = NULL;
    TEST_ASSERT(get_And_Validate_Integer_Input_Int16("0xFF", NULL, ALLOW_UNIT_NONE, &outputInteger),
                "Converted string to integer successfully");
    TEST_ASSERT(get_And_Validate_Integer_Input_Int16("5p", &unit, ALLOW_UNIT_SECTOR_TYPE, &outputInteger),
                "Converted string to integer successfully");
    TEST_ASSERT(get_And_Validate_Integer_Input_Int16("5f", &unit, ALLOW_UNIT_TEMPERATURE, &outputInteger),
                "Converted string to integer successfully");
    TEST_ASSERT(get_And_Validate_Integer_Input_Int16("12ms", &unit, ALLOW_UNIT_TIME, &outputInteger),
                "Converted string to integer successfully");
    TEST_ASSERT(!get_And_Validate_Integer_Input_Int16("xyz", NULL, ALLOW_UNIT_NONE, &outputInteger),
                "Could not convert string to integer successfully");
    TEST_ASSERT(!get_And_Validate_Integer_Input_Int16("123KB", NULL, ALLOW_UNIT_NONE, &outputInteger),
                "Could not convert string to integer successfully");
    TEST_ASSERT(!get_And_Validate_Integer_Input_Int16("12.5", NULL, ALLOW_UNIT_NONE, &outputInteger),
                "Could not convert string to integer successfully");
    // TEST_ASSERT(!get_And_Validate_Integer_Input_Int16("32768", NULL, ALLOW_UNIT_NONE, &outputInteger),"Value larger
    // than INT16_MAX should fail");
    TEST_ASSERT(!get_And_Validate_Integer_Input_Int16("-32769", NULL, ALLOW_UNIT_NONE, &outputInteger),
                "Value smaller than INT16_MIN should fail");
    TEST_ASSERT(!get_And_Validate_Integer_Input_Int16(NULL, NULL, ALLOW_UNIT_NONE, &outputInteger),
                "Null string should not be converted to integer successfully");
}

static void test_get_And_Validate_Integer_Input_Int8(void)
{
    int8_t outputInteger;
    char*  unit = NULL;
    TEST_ASSERT(get_And_Validate_Integer_Input_Int8("0x7F", NULL, ALLOW_UNIT_NONE, &outputInteger),
                "Converted string to integer successfully");
    TEST_ASSERT(get_And_Validate_Integer_Input_Int8("5p", &unit, ALLOW_UNIT_SECTOR_TYPE, &outputInteger),
                "Converted string to integer successfully");
    TEST_ASSERT(get_And_Validate_Integer_Input_Int8("5f", &unit, ALLOW_UNIT_TEMPERATURE, &outputInteger),
                "Converted string to integer successfully");
    TEST_ASSERT(get_And_Validate_Integer_Input_Int8("12ms", &unit, ALLOW_UNIT_TIME, &outputInteger),
                "Converted string to integer successfully");
    TEST_ASSERT(!get_And_Validate_Integer_Input_Int8("xyz", NULL, ALLOW_UNIT_NONE, &outputInteger),
                "Could not convert string to integer successfully");
    TEST_ASSERT(!get_And_Validate_Integer_Input_Int8("123KB", NULL, ALLOW_UNIT_NONE, &outputInteger),
                "Could not convert string to integer successfully");
    TEST_ASSERT(!get_And_Validate_Integer_Input_Int8("12.5", NULL, ALLOW_UNIT_NONE, &outputInteger),
                "Could not convert string to integer successfully");
    TEST_ASSERT(!get_And_Validate_Integer_Input_Int8("128", NULL, ALLOW_UNIT_NONE, &outputInteger),
                "Value larger than INT8_MAX should fail");
    TEST_ASSERT(!get_And_Validate_Integer_Input_Int8("-129", NULL, ALLOW_UNIT_NONE, &outputInteger),
                "Value smaller than INT8_MIN should fail");
    TEST_ASSERT(!get_And_Validate_Integer_Input_Int8(NULL, NULL, ALLOW_UNIT_NONE, &outputInteger),
                "Null string should not be converted to integer successfully");
}

static void test_get_And_Validate_Integer_Input_ULL(void)
{
    unsigned long long outputInteger;
    char*              unit = NULL;
    TEST_ASSERT(get_And_Validate_Integer_Input_ULL("0xFF", NULL, ALLOW_UNIT_NONE, &outputInteger),
                "Converted string to integer successfully");
    TEST_ASSERT(get_And_Validate_Integer_Input_ULL("12H", NULL, ALLOW_UNIT_NONE, &outputInteger),
                "Converted string to integer successfully");
    TEST_ASSERT(get_And_Validate_Integer_Input_ULL("123mw", &unit, ALLOW_UNIT_POWER, &outputInteger),
                "Converted string to integer successfully");
    TEST_ASSERT(get_And_Validate_Integer_Input_ULL("12mv", &unit, ALLOW_UNIT_VOLTS, &outputInteger),
                "Converted string to integer successfully");
    TEST_ASSERT(!get_And_Validate_Integer_Input_ULL("xyz", NULL, ALLOW_UNIT_NONE, &outputInteger),
                "Could not convert string to integer successfully");
    TEST_ASSERT(!get_And_Validate_Integer_Input_ULL("123KB", NULL, ALLOW_UNIT_NONE, &outputInteger),
                "Could not convert string to integer successfully");
    TEST_ASSERT(!get_And_Validate_Integer_Input_ULL("12.5", NULL, ALLOW_UNIT_NONE, &outputInteger),
                "Could not convert string to integer successfully");
    TEST_ASSERT(!get_And_Validate_Integer_Input_ULL("0xFF", NULL, ALLOW_UNIT_VOLTS, &outputInteger),
                "Could not convert string to integer successfully");
    TEST_ASSERT(!get_And_Validate_Integer_Input_ULL("123", NULL, ALLOW_UNIT_POWER, &outputInteger),
                "Could not convert string to integer successfully");
}

static void test_get_And_Validate_Integer_Input_UL(void)
{
    unsigned long outputInteger;
    char*         unit = NULL;
    TEST_ASSERT(get_And_Validate_Integer_Input_UL("0xFF", NULL, ALLOW_UNIT_NONE, &outputInteger),
                "Converted string to integer successfully");
    TEST_ASSERT(get_And_Validate_Integer_Input_UL("123mw", &unit, ALLOW_UNIT_POWER, &outputInteger),
                "Converted string to integer successfully");
    TEST_ASSERT(get_And_Validate_Integer_Input_UL("12mv", &unit, ALLOW_UNIT_VOLTS, &outputInteger),
                "Converted string to integer successfully");
    TEST_ASSERT(!get_And_Validate_Integer_Input_UL("xyz", NULL, ALLOW_UNIT_NONE, &outputInteger),
                "Could not convert string to integer successfully");
    TEST_ASSERT(!get_And_Validate_Integer_Input_UL("123KB", NULL, ALLOW_UNIT_NONE, &outputInteger),
                "Could not convert string to integer successfully");
    TEST_ASSERT(!get_And_Validate_Integer_Input_UL("12.5", NULL, ALLOW_UNIT_NONE, &outputInteger),
                "Could not convert string to integer successfully");
    TEST_ASSERT(!get_And_Validate_Integer_Input_UL("0xFF", NULL, ALLOW_UNIT_VOLTS, &outputInteger),
                "Could not convert string to integer successfully");
    TEST_ASSERT(!get_And_Validate_Integer_Input_UL("123mw", NULL, ALLOW_UNIT_POWER, &outputInteger),
                "Converted string to integer successfully");
}

static void test_get_And_Validate_Integer_Input_UI(void)
{
    unsigned int outputInteger;
    char*        unit = NULL;
    TEST_ASSERT(get_And_Validate_Integer_Input_UI("0xFF", NULL, ALLOW_UNIT_NONE, &outputInteger),
                "Converted string to integer successfully");
    TEST_ASSERT(get_And_Validate_Integer_Input_UI("123w", &unit, ALLOW_UNIT_POWER, &outputInteger),
                "Converted string to integer successfully");
    TEST_ASSERT(get_And_Validate_Integer_Input_UI("12v", &unit, ALLOW_UNIT_VOLTS, &outputInteger),
                "Converted string to integer successfully");
    TEST_ASSERT(!get_And_Validate_Integer_Input_UI("xyz", NULL, ALLOW_UNIT_NONE, &outputInteger),
                "Could not convert string to integer successfully");
    TEST_ASSERT(!get_And_Validate_Integer_Input_UI("123KB", NULL, ALLOW_UNIT_NONE, &outputInteger),
                "Could not convert string to integer successfully");
    TEST_ASSERT(!get_And_Validate_Integer_Input_UI("12.5", NULL, ALLOW_UNIT_NONE, &outputInteger),
                "Could not convert string to integer successfully");
    TEST_ASSERT(!get_And_Validate_Integer_Input_UI("4294967296", NULL, ALLOW_UNIT_NONE, &outputInteger),
                "Value larger than UINT_MAX should fail");
}

static void test_get_And_Validate_Integer_Input_US(void)
{
    unsigned short outputInteger;
    char*          unit = NULL;
    TEST_ASSERT(get_And_Validate_Integer_Input_US("0xFF", NULL, ALLOW_UNIT_NONE, &outputInteger),
                "Converted string to integer successfully");
    TEST_ASSERT(get_And_Validate_Integer_Input_US("12a", &unit, ALLOW_UNIT_AMPS, &outputInteger),
                "Converted string to integer successfully");
    TEST_ASSERT(get_And_Validate_Integer_Input_US("12v", &unit, ALLOW_UNIT_VOLTS, &outputInteger),
                "Converted string to integer successfully");
    TEST_ASSERT(!get_And_Validate_Integer_Input_US("xyz", NULL, ALLOW_UNIT_NONE, &outputInteger),
                "Could not convert string to integer successfully");
    TEST_ASSERT(!get_And_Validate_Integer_Input_US("123KB", NULL, ALLOW_UNIT_NONE, &outputInteger),
                "Could not convert string to integer successfully");
    TEST_ASSERT(!get_And_Validate_Integer_Input_US("12.5", NULL, ALLOW_UNIT_NONE, &outputInteger),
                "Could not convert string to integer successfully");
}

static void test_get_And_Validate_Integer_Input_UC(void)
{
    unsigned char outputInteger;
    char*         unit = NULL;
    TEST_ASSERT(get_And_Validate_Integer_Input_UC("0xFF", NULL, ALLOW_UNIT_NONE, &outputInteger),
                "Converted string to integer successfully");
    TEST_ASSERT(get_And_Validate_Integer_Input_UC("12w", &unit, ALLOW_UNIT_POWER, &outputInteger),
                "Converted string to integer successfully");
    TEST_ASSERT(get_And_Validate_Integer_Input_UC("20a", &unit, ALLOW_UNIT_AMPS, &outputInteger),
                "Converted string to integer successfully");
    TEST_ASSERT(!get_And_Validate_Integer_Input_UC("xyz", NULL, ALLOW_UNIT_NONE, &outputInteger),
                "Could not convert string to integer successfully");
    TEST_ASSERT(!get_And_Validate_Integer_Input_UC("123KB", NULL, ALLOW_UNIT_NONE, &outputInteger),
                "Could not convert string to integer successfully");
    TEST_ASSERT(!get_And_Validate_Integer_Input_UC("12.5", NULL, ALLOW_UNIT_NONE, &outputInteger),
                "Could not convert string to integer successfully");
    TEST_ASSERT(!get_And_Validate_Integer_Input_UC("256", NULL, ALLOW_UNIT_NONE, &outputInteger),
                "Value larger than UINT_MAX should fail");
}

static void test_get_And_Validate_Integer_Input_LL(void)
{
    long long outputInteger;
    char*     unit = NULL;
    TEST_ASSERT(get_And_Validate_Integer_Input_LL("0xFF", NULL, ALLOW_UNIT_NONE, &outputInteger),
                "Converted string to integer successfully");
    TEST_ASSERT(get_And_Validate_Integer_Input_LL("5p", &unit, ALLOW_UNIT_SECTOR_TYPE, &outputInteger),
                "Converted string to integer successfully");
    TEST_ASSERT(get_And_Validate_Integer_Input_LL("50f", &unit, ALLOW_UNIT_TEMPERATURE, &outputInteger),
                "Converted string to integer successfully");
    TEST_ASSERT(get_And_Validate_Integer_Input_LL("12ms", &unit, ALLOW_UNIT_TIME, &outputInteger),
                "Converted string to integer successfully");
    TEST_ASSERT(!get_And_Validate_Integer_Input_LL("xyz", NULL, ALLOW_UNIT_NONE, &outputInteger),
                "Could not convert string to integer successfully");
    TEST_ASSERT(!get_And_Validate_Integer_Input_LL("123KB", NULL, ALLOW_UNIT_NONE, &outputInteger),
                "Could not convert string to integer successfully");
    TEST_ASSERT(!get_And_Validate_Integer_Input_LL("12.5", NULL, ALLOW_UNIT_NONE, &outputInteger),
                "Could not convert string to integer successfully");
    TEST_ASSERT(!get_And_Validate_Integer_Input_LL("50f", NULL, ALLOW_UNIT_TEMPERATURE, &outputInteger),
                "Converted string to integer successfully");
}

static void test_get_And_Validate_Integer_Input_L(void)
{
    long  outputInteger;
    char* unit = NULL;
    TEST_ASSERT(get_And_Validate_Integer_Input_L("0xFF", NULL, ALLOW_UNIT_NONE, &outputInteger),
                "Converted string to integer successfully");
    TEST_ASSERT(get_And_Validate_Integer_Input_L("5p", &unit, ALLOW_UNIT_SECTOR_TYPE, &outputInteger),
                "Converted string to integer successfully");
    TEST_ASSERT(get_And_Validate_Integer_Input_L("50f", &unit, ALLOW_UNIT_TEMPERATURE, &outputInteger),
                "Converted string to integer successfully");
    TEST_ASSERT(get_And_Validate_Integer_Input_L("12ms", &unit, ALLOW_UNIT_TIME, &outputInteger),
                "Converted string to integer successfully");
    TEST_ASSERT(!get_And_Validate_Integer_Input_L("xyz", NULL, ALLOW_UNIT_NONE, &outputInteger),
                "Could not convert string to integer successfully");
    TEST_ASSERT(!get_And_Validate_Integer_Input_L("123KB", NULL, ALLOW_UNIT_NONE, &outputInteger),
                "Could not convert string to integer successfully");
    TEST_ASSERT(!get_And_Validate_Integer_Input_L("12.5", NULL, ALLOW_UNIT_NONE, &outputInteger),
                "Could not convert string to integer successfully");
    TEST_ASSERT(!get_And_Validate_Integer_Input_L("50f", NULL, ALLOW_UNIT_TEMPERATURE, &outputInteger),
                "Converted string to integer successfully");
}

static void test_get_And_Validate_Integer_Input_I(void)
{
    int   outputInteger;
    char* unit = NULL;
    TEST_ASSERT(get_And_Validate_Integer_Input_I("0xFF", NULL, ALLOW_UNIT_NONE, &outputInteger),
                "Converted string to integer successfully");
    TEST_ASSERT(get_And_Validate_Integer_Input_I("5p", &unit, ALLOW_UNIT_SECTOR_TYPE, &outputInteger),
                "Converted string to integer successfully");
    TEST_ASSERT(get_And_Validate_Integer_Input_I("50f", &unit, ALLOW_UNIT_TEMPERATURE, &outputInteger),
                "Converted string to integer successfully");
    TEST_ASSERT(get_And_Validate_Integer_Input_I("12ms", &unit, ALLOW_UNIT_TIME, &outputInteger),
                "Converted string to integer successfully");
    TEST_ASSERT(!get_And_Validate_Integer_Input_I("xyz", NULL, ALLOW_UNIT_NONE, &outputInteger),
                "Could not convert string to integer successfully");
    TEST_ASSERT(!get_And_Validate_Integer_Input_I("123KB", NULL, ALLOW_UNIT_NONE, &outputInteger),
                "Could not convert string to integer successfully");
    TEST_ASSERT(!get_And_Validate_Integer_Input_I("12.5", NULL, ALLOW_UNIT_NONE, &outputInteger),
                "Could not convert string to integer successfully");
    TEST_ASSERT(!get_And_Validate_Integer_Input_I("2147483648", NULL, ALLOW_UNIT_NONE, &outputInteger),
                "Value larger than INT_MAX should fail");
}

static void test_get_And_Validate_Integer_Input_S(void)
{
    short outputInteger;
    char* unit = NULL;
    TEST_ASSERT(get_And_Validate_Integer_Input_S("0xFF", NULL, ALLOW_UNIT_NONE, &outputInteger),
                "Converted string to integer successfully");
    TEST_ASSERT(get_And_Validate_Integer_Input_S("5p", &unit, ALLOW_UNIT_SECTOR_TYPE, &outputInteger),
                "Converted string to integer successfully");
    TEST_ASSERT(get_And_Validate_Integer_Input_S("5f", &unit, ALLOW_UNIT_TEMPERATURE, &outputInteger),
                "Converted string to integer successfully");
    TEST_ASSERT(get_And_Validate_Integer_Input_S("12ms", &unit, ALLOW_UNIT_TIME, &outputInteger),
                "Converted string to integer successfully");
    TEST_ASSERT(!get_And_Validate_Integer_Input_S("xyz", NULL, ALLOW_UNIT_NONE, &outputInteger),
                "Could not convert string to integer successfully");
    TEST_ASSERT(!get_And_Validate_Integer_Input_S("123KB", NULL, ALLOW_UNIT_NONE, &outputInteger),
                "Could not convert string to integer successfully");
    TEST_ASSERT(!get_And_Validate_Integer_Input_S("12.5", NULL, ALLOW_UNIT_NONE, &outputInteger),
                "Could not convert string to integer successfully");
}

static void test_get_And_Validate_Integer_Input_C(void)
{
    char  outputInteger;
    char* unit = NULL;
    TEST_ASSERT(get_And_Validate_Integer_Input_C("0x7F", NULL, ALLOW_UNIT_NONE, &outputInteger),
                "Converted string to integer successfully");
    TEST_ASSERT(get_And_Validate_Integer_Input_C("5a", &unit, ALLOW_UNIT_AMPS, &outputInteger),
                "Converted string to integer successfully");
    TEST_ASSERT(get_And_Validate_Integer_Input_C("20v", &unit, ALLOW_UNIT_VOLTS, &outputInteger),
                "Converted string to integer successfully");
    TEST_ASSERT(!get_And_Validate_Integer_Input_C("xyz", NULL, ALLOW_UNIT_NONE, &outputInteger),
                "Could not convert string to integer successfully");
    TEST_ASSERT(!get_And_Validate_Integer_Input_C("123KB", NULL, ALLOW_UNIT_NONE, &outputInteger),
                "Could not convert string to integer successfully");
    TEST_ASSERT(!get_And_Validate_Integer_Input_C("12.5", NULL, ALLOW_UNIT_NONE, &outputInteger),
                "Could not convert string to integer successfully");
    TEST_ASSERT(!get_And_Validate_Integer_Input_C("128", NULL, ALLOW_UNIT_NONE, &outputInteger),
                "Value larger than CHAR_MAX should fail");
    TEST_ASSERT(!get_And_Validate_Integer_Input_C("-129", NULL, ALLOW_UNIT_NONE, &outputInteger),
                "Value smaller than CHAR_MIN should fail");
}

static void test_get_And_Validate_Float_Input(void)
{
    float outputFloat;
    char* unit = NULL;
    TEST_ASSERT(get_And_Validate_Float_Input("12.34", NULL, ALLOW_UNIT_NONE, &outputFloat),
                "Converted string to float successfully");

    // unittype - ALLOW_UNIT_DATASIZE
    TEST_ASSERT(get_And_Validate_Float_Input("123B", &unit, ALLOW_UNIT_DATASIZE, &outputFloat),
                "Converted string to float successfully");
    TEST_ASSERT(get_And_Validate_Float_Input("123KB", &unit, ALLOW_UNIT_DATASIZE, &outputFloat),
                "Converted string to float successfully");
    TEST_ASSERT(get_And_Validate_Float_Input("123KiB", &unit, ALLOW_UNIT_DATASIZE, &outputFloat),
                "Converted string to float successfully");
    TEST_ASSERT(get_And_Validate_Float_Input("123MB", &unit, ALLOW_UNIT_DATASIZE, &outputFloat),
                "Converted string to float successfully");
    TEST_ASSERT(get_And_Validate_Float_Input("123MiB", &unit, ALLOW_UNIT_DATASIZE, &outputFloat),
                "Converted string to float successfully");
    TEST_ASSERT(get_And_Validate_Float_Input("123GB", &unit, ALLOW_UNIT_DATASIZE, &outputFloat),
                "Converted string to float successfully");
    TEST_ASSERT(get_And_Validate_Float_Input("123GiB", &unit, ALLOW_UNIT_DATASIZE, &outputFloat),
                "Converted string to float successfully");
    TEST_ASSERT(get_And_Validate_Float_Input("123TB", &unit, ALLOW_UNIT_DATASIZE, &outputFloat),
                "Converted string to float successfully");
    TEST_ASSERT(get_And_Validate_Float_Input("123TiB", &unit, ALLOW_UNIT_DATASIZE, &outputFloat),
                "Converted string to float successfully");
    TEST_ASSERT(get_And_Validate_Float_Input("123BLOCKS", &unit, ALLOW_UNIT_DATASIZE, &outputFloat),
                "Converted string to float successfully");
    TEST_ASSERT(get_And_Validate_Float_Input("123SECTORS", &unit, ALLOW_UNIT_DATASIZE, &outputFloat),
                "Converted string to float successfully");
    TEST_ASSERT(get_And_Validate_Float_Input("123", &unit, ALLOW_UNIT_DATASIZE, &outputFloat),
                "Converted string to float successfully");

    // unittype - ALLOW_UNIT_SECTOR_TYPE
    TEST_ASSERT(get_And_Validate_Float_Input("5p", &unit, ALLOW_UNIT_SECTOR_TYPE, &outputFloat),
                "Converted string to float successfully");
    TEST_ASSERT(get_And_Validate_Float_Input("5l", &unit, ALLOW_UNIT_SECTOR_TYPE, &outputFloat),
                "Converted string to float successfully");
    TEST_ASSERT(get_And_Validate_Float_Input("5logical", &unit, ALLOW_UNIT_SECTOR_TYPE, &outputFloat),
                "Converted string to float successfully");
    TEST_ASSERT(get_And_Validate_Float_Input("5physical", &unit, ALLOW_UNIT_SECTOR_TYPE, &outputFloat),
                "Converted string to float successfully");
    TEST_ASSERT(get_And_Validate_Float_Input("5", &unit, ALLOW_UNIT_SECTOR_TYPE, &outputFloat),
                "Converted string to float successfully");

    // unittype - ALLOW_UNIT_TIME
    TEST_ASSERT(get_And_Validate_Float_Input("12ns", &unit, ALLOW_UNIT_TIME, &outputFloat),
                "Converted string to float successfully");
    TEST_ASSERT(get_And_Validate_Float_Input("12us", &unit, ALLOW_UNIT_TIME, &outputFloat),
                "Converted string to float successfully");
    TEST_ASSERT(get_And_Validate_Float_Input("12ms", &unit, ALLOW_UNIT_TIME, &outputFloat),
                "Converted string to float successfully");
    TEST_ASSERT(get_And_Validate_Float_Input("12s", &unit, ALLOW_UNIT_TIME, &outputFloat),
                "Converted string to float successfully");
    TEST_ASSERT(get_And_Validate_Float_Input("12m", &unit, ALLOW_UNIT_TIME, &outputFloat),
                "Converted string to float successfully");
    TEST_ASSERT(get_And_Validate_Float_Input("12h", &unit, ALLOW_UNIT_TIME, &outputFloat),
                "Converted string to float successfully");
    TEST_ASSERT(get_And_Validate_Float_Input("12", &unit, ALLOW_UNIT_TIME, &outputFloat),
                "Converted string to float successfully");

    // unittype - ALLOW_UNIT_POWER
    TEST_ASSERT(get_And_Validate_Float_Input("123w", &unit, ALLOW_UNIT_POWER, &outputFloat),
                "Converted string to float successfully");
    TEST_ASSERT(get_And_Validate_Float_Input("123mw", &unit, ALLOW_UNIT_POWER, &outputFloat),
                "Converted string to float successfully");
    TEST_ASSERT(get_And_Validate_Float_Input("123", &unit, ALLOW_UNIT_POWER, &outputFloat),
                "Converted string to float successfully");

    // unittype - ALLOW_UNIT_VOLTS
    TEST_ASSERT(get_And_Validate_Float_Input("12v", &unit, ALLOW_UNIT_VOLTS, &outputFloat),
                "Converted string to float successfully");
    TEST_ASSERT(get_And_Validate_Float_Input("12mv", &unit, ALLOW_UNIT_VOLTS, &outputFloat),
                "Converted string to float successfully");
    TEST_ASSERT(get_And_Validate_Float_Input("12", &unit, ALLOW_UNIT_VOLTS, &outputFloat),
                "Converted string to float successfully");

    // ALLOW_UNIT_AMPS
    TEST_ASSERT(get_And_Validate_Float_Input("12a", &unit, ALLOW_UNIT_AMPS, &outputFloat),
                "Converted string to float successfully");
    TEST_ASSERT(get_And_Validate_Float_Input("12ma", &unit, ALLOW_UNIT_AMPS, &outputFloat),
                "Converted string to float successfully");
    TEST_ASSERT(get_And_Validate_Float_Input("12", &unit, ALLOW_UNIT_AMPS, &outputFloat),
                "Converted string to float successfully");

    // ALLOW_UNIT_TEMPERATURE
    TEST_ASSERT(get_And_Validate_Float_Input("20.06", &unit, ALLOW_UNIT_TEMPERATURE, &outputFloat),
                "Converted string to float successfully");
    TEST_ASSERT(get_And_Validate_Float_Input("20.34c", &unit, ALLOW_UNIT_TEMPERATURE, &outputFloat),
                "Converted string to float successfully");
    TEST_ASSERT(get_And_Validate_Float_Input("20.34f", &unit, ALLOW_UNIT_TEMPERATURE, &outputFloat),
                "Converted string to float successfully");
    TEST_ASSERT(get_And_Validate_Float_Input("20.34k", &unit, ALLOW_UNIT_TEMPERATURE, &outputFloat),
                "Converted string to float successfully");

    unit = NULL;
    TEST_ASSERT(get_And_Validate_Float_Input("20", &unit, ALLOW_UNIT_NONE, &outputFloat),
                "Converted string to float successfully");
    TEST_ASSERT(get_And_Validate_Float_Input("20.34", NULL, ALLOW_UNIT_NONE, &outputFloat),
                "Converted string to float successfully");
    TEST_ASSERT(get_And_Validate_Float_Input("20.34f", &unit, ALLOW_UNIT_TEMPERATURE, &outputFloat),
                "Converted string to float successfully");
    TEST_ASSERT(!get_And_Validate_Float_Input("xyz", NULL, ALLOW_UNIT_NONE, &outputFloat),
                "Could not convert string to float successfully");
    TEST_ASSERT(!get_And_Validate_Float_Input("123KB", &unit, ALLOW_UNIT_NONE, &outputFloat),
                "Could not convert string to float successfully");
}

static void test_get_And_Validate_Double_Input(void)
{
    double outputFloat;
    char*  unit = NULL;
    TEST_ASSERT(get_And_Validate_Double_Input("20.34f", &unit, ALLOW_UNIT_TEMPERATURE, &outputFloat),
                "Converted string to double successfully");
    TEST_ASSERT(get_And_Validate_Double_Input("12.34", NULL, ALLOW_UNIT_NONE, &outputFloat),
                "Converted string to double successfully");
    TEST_ASSERT(get_And_Validate_Double_Input("56.78ms", &unit, ALLOW_UNIT_TIME, &outputFloat),
                "Converted string to double successfully");
    TEST_ASSERT(!get_And_Validate_Double_Input("xyz", NULL, ALLOW_UNIT_NONE, &outputFloat),
                "Could not convert string to double successfully");
    TEST_ASSERT(!get_And_Validate_Double_Input("123KB", &unit, ALLOW_UNIT_NONE, &outputFloat),
                "Could not convert string to double successfully");
}

static void test_get_And_Validate_LDouble_Input(void)
{
    long double outputFloat;
    char*       unit = NULL;
    TEST_ASSERT(get_And_Validate_LDouble_Input("20.34f", &unit, ALLOW_UNIT_TEMPERATURE, &outputFloat),
                "Converted string to long double successfully");
    TEST_ASSERT(get_And_Validate_LDouble_Input("12.34", NULL, ALLOW_UNIT_NONE, &outputFloat),
                "Converted string to long double successfully");
    TEST_ASSERT(get_And_Validate_LDouble_Input("56.78ms", &unit, ALLOW_UNIT_TIME, &outputFloat),
                "Converted string to long double successfully");
    TEST_ASSERT(!get_And_Validate_LDouble_Input("xyz", NULL, ALLOW_UNIT_NONE, &outputFloat),
                "Could not convert string to long double successfully");
    TEST_ASSERT(!get_And_Validate_LDouble_Input("123KB", &unit, ALLOW_UNIT_NONE, &outputFloat),
                "Could not convert string to long double successfully");
}

#if defined(USING_C11) && defined(get_Valid_Integer_Input)
static void test_get_Valid_Integer_Input(void)
{
    uint64_t outputInteger;
    float    outputFloat;
    TEST_ASSERT(get_Valid_Integer_Input("12", NULL, ALLOW_UNIT_NONE, &outputInteger),
                "Converted string to integer successfully");
    TEST_ASSERT(get_Valid_Integer_Input("12345789", NULL, ALLOW_UNIT_NONE, &outputInteger),
                "Converted string to integer successfully");
    TEST_ASSERT(get_Valid_Integer_Input("0xFF", NULL, ALLOW_UNIT_NONE, &outputInteger),
                "Converted string to integer successfully");
    TEST_ASSERT(get_Valid_Integer_Input("12.5", NULL, ALLOW_UNIT_NONE, &outputFloat),
                "Converted string to float successfully");
    TEST_ASSERT(!get_Valid_Integer_Input("xyz", NULL, ALLOW_UNIT_NONE, &outputInteger),
                "Could not convert string to integer successfully");
}
#endif

static void test_getline(void)
{
    char*  buffer = NULL;
    size_t size   = 0;

    FILE* testFile = fopen("test_input.txt", "w");
    fprintf(testFile, "This is a test line.\n");
    fclose(testFile);

    testFile = fopen("test_input.txt", "r");
    TEST_ASSERT(testFile != NULL, "Test file opened successfully");

    ssize_t len = getline(&buffer, &size, testFile);

    TEST_ASSERT(len != -1, "Read line from file successfully");
    TEST_ASSERT(strcmp(buffer, "This is a test line.\n") == 0, "Line read matches expected content");

    fclose(testFile);
    free(buffer);
}

static void test_getdelim(void)
{
    char*  buffer = NULL;
    size_t size   = 0;

    FILE* testFile = fopen("test_input.txt", "w");
    fprintf(testFile, "This is a test line. This is another test line.\n");
    fclose(testFile);

    testFile = fopen("test_input.txt", "r");
    TEST_ASSERT(testFile != NULL, "Test file opened successfully");

    ssize_t len = getdelim(&buffer, &size, '.', testFile);

    TEST_ASSERT(len != -1, "Read line from file successfully");
    TEST_ASSERT(strcmp(buffer, "This is a test line.") == 0, "Line read matches expected content");

    fclose(testFile);
    free(buffer);
}

static void test_asprintf(void)
{
    char* str;
    int   result = asprintf(&str, "Hello, %s!", "world");
    TEST_ASSERT(result != -1, "asprintf succeeded");
    TEST_ASSERT(strcmp(str, "Hello, world!") == 0, "asprintf produced expected string");
    free(str);
}

static int test_vasprintf_wrapper(char** out, const char* fmt, ...)
{
    va_list args;
    int     ret;

    va_start(args, fmt);
    ret = vasprintf(out, fmt, args);
    va_end(args);

    return ret;
}

static void test_vasprintf(void)
{
    char* str = NULL;

    int result = test_vasprintf_wrapper(&str, "Hello, %s! It's a %s", "world", "beautiful day");
    TEST_ASSERT(result != -1, "vasprintf succeeded");
    TEST_ASSERT(strcmp(str, "Hello, world! It's a beautiful day") == 0, "vasprintf produced expected string");
    free(str);
}

static void test_snprintf(void)
{
    char buffer[50] = {0};
    int  result     = snprintf(buffer, sizeof(buffer), "Hello, %s!", "world");
    TEST_ASSERT(result >= 0 && result < sizeof(buffer), "snprintf succeeded and did not truncate");
    TEST_ASSERT(strcmp(buffer, "Hello, world!") == 0, "snprintf produced expected string");
}

static int test_snprintf_wrapper(char* buffer, size_t size, const char* fmt, ...)
{
    va_list args;
    int     ret;

    va_start(args, fmt);
    ret = vsnprintf(buffer, size, fmt, args);
    va_end(args);

    return ret;
}

static void test_vsnprintf(void)
{
    char buffer[50] = {0};
    int  result     = test_snprintf_wrapper(buffer, sizeof(buffer), "Hello, %s! It's a %s", "world", "beautiful day");
    TEST_ASSERT(result >= 0 && result < sizeof(buffer), "vsnprintf succeeded and did not truncate");
    TEST_ASSERT(strcmp(buffer, "Hello, world! It's a beautiful day") == 0, "vsnprintf produced expected string");
}

/* Handles error correctly - calls abort_handler
static void test_snprintf_err_handle(void) {
    char buffer[10] = {0};
    int result = snprintf_err_handle(buffer, sizeof(buffer), "Hello, %s!", "world");
    TEST_ASSERT(result >= 0, "snprintf_err_handle succeeded");
    TEST_ASSERT(result >= sizeof(buffer), "snprintf_err_handle correctly identified truncation");
    TEST_ASSERT(strcmp(buffer, "Hello, wo") == 0, "snprintf_err_handle produced truncated string as expected");
} */

static int test_verify_Format_String_And_Args_wrapper(const char* fmt, ...)
{
    va_list args;
    int     ret;

    va_start(args, fmt);
    ret = verify_Format_String_And_Args(fmt, args);
    va_end(args);

    return ret;
}

static void test_verify_Format_String_And_Args(void)
{
    const char* formatString = "Hello, %s!";

    int result = test_verify_Format_String_And_Args_wrapper(formatString, "world");
    TEST_ASSERT(result != -1, "Format string and arguments are valid");

    // A valid format with no specifiers must also succeed. Success is
    // guaranteed to be non-zero (specifier count + 1), so `> 0` is a valid
    // success test — this is the regression that broke secure_vfprintf_File
    // for specifier-free formats before the verifier started counting.
    int resultSpecFree = test_verify_Format_String_And_Args_wrapper("Hello, world! status line\n");
    TEST_ASSERT(resultSpecFree > 0, "Specifier-free format string is valid and returns non-zero");
    TEST_ASSERT(resultSpecFree == 1, "Specifier-free format reports zero specifiers");

    int result2 = test_verify_Format_String_And_Args_wrapper("Hello %s", NULL);
    TEST_ASSERT(result2 == -1, "Returns -1 for invalid argument");
}

/* function test_get_Secure_User_Input added to file test_secure_inputs.c as
it is an interactive test function and requires user input from terminal

typedef struct {
    UINTN Attribute;
} SIMPLE_TEXT_OUTPUT_MODE;

typedef struct _EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL {
    EFI_STATUS (*SetAttribute)(
        struct _EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL *This,
        UINTN Attribute);
    SIMPLE_TEXT_OUTPUT_MODE *Mode;
} EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL;

static UINTN last_attribute = 0;
static int set_attribute_called = 0;

EFI_STATUS MockSetAttribute(
    EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL *This,
    UINTN Attribute)
{
    last_attribute = Attribute;
    set_attribute_called++;
    // Update protocol state
    This->Mode->Attribute = Attribute;

    return EFI_SUCCESS;
}

static SIMPLE_TEXT_OUTPUT_MODE mockMode = {
    .Attribute = EFI_TEXT_ATTR(EFI_LIGHTGRAY, EFI_BLACK)
};

static EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL mockProtocol = {
    .SetAttribute = MockSetAttribute,
    .Mode = &mockMode
};

int get_Simple_Text_Output_Protocol_Ptr(void **ptr)
{
    *ptr = &mockProtocol;
    return SUCCESS;
}

void close_Simple_Text_Output_Protocol_Ptr(void **ptr)
{
    *ptr = NULL;
}

UINTN get_Default_Console_Colors(void)
{
    return EFI_TEXT_ATTR(EFI_LIGHTGRAY, EFI_BLACK);
}

typedef struct
{
    eConsoleColors color;
    uint8_t expectedEFIColor;
} ColorTestCase;

Skip for now as it is complicated to test
The test can differ as the OS or the terminal changes. Can be tested for windows.

static void test_set_Console_Colors(void) {
    ColorTestCase tests[] =
    {
        { CONSOLE_COLOR_BLUE,  EFI_LIGHTBLUE },
        { CONSOLE_COLOR_GREEN, EFI_LIGHTGREEN },
        { CONSOLE_COLOR_RED,   EFI_LIGHTRED },
        { CONSOLE_COLOR_GRAY,  EFI_LIGHTGRAY }
    };

    for (size_t i = 0; i < sizeof(tests)/sizeof(tests[0]); i++)
    {
        //Test Foreground
        set_attribute_called = 0;

        set_Console_Colors(true, tests[i].color);
        printf("set_attribute_called for fg: %d\n", set_attribute_called);

        uint8_t fg = M_Nibble0(last_attribute);

        printf("fg: %u, expected: %u\n", fg, tests[i].expectedEFIColor);
        TEST_ASSERT_EQ(fg,
                       tests[i].expectedEFIColor,
                       "Foreground color mismatch");

        //Test Background
        set_attribute_called = 0;

        set_Console_Colors(false, tests[i].color);
        printf("set_attribute_called for bg: %d\n", set_attribute_called);

        uint8_t bg = M_Nibble1(last_attribute);

        printf("bg: %u, expected: %u\n", bg, tests[i].expectedEFIColor);
        TEST_ASSERT_EQ(bg,
                       tests[i].expectedEFIColor,
                       "Background color mismatch");
    }
}
*/

static void test_print_Data_Buffer(void)
{
    uint8_t data[32];
    memset(data, 0xAA, sizeof(data));

    FILE* fp = fopen("output.txt", "w+");

    fflush(stdout);

    int saved_stdout = dup(fileno(stdout));
    dup2(fileno(fp), fileno(stdout));

    // Cover cases 0 → 15
    for (uint32_t len = 0; len <= 15; len++)
    {
        print_Data_Buffer(data, len, true);
    }

    // Cover default case (≥16)
    print_Data_Buffer(data, 16, true);

    fflush(stdout);

    dup2(saved_stdout, fileno(stdout));
    close(saved_stdout);

    fflush(stdout);

    // Test for dataBuffer = NULL
    print_Data_Buffer(NULL, sizeof(data), true);

    // Test for bufferLen = 0
    print_Data_Buffer(data, 0, true);

    // UINT16_MAX branch (>255)
    uint32_t mediumSize = 1000;
    uint8_t* mediumBuf  = malloc(mediumSize);
    memset(mediumBuf, 0xAA, mediumSize);
    print_Data_Buffer(mediumBuf, mediumSize, true);
    free(mediumBuf);

    // 0xFFFFFF branch (>65535)
    uint32_t largeSize = 70000;
    uint8_t* largeBuf  = malloc(largeSize);
    memset(largeBuf, 0xAA, largeSize);
    print_Data_Buffer(largeBuf, largeSize, true);
    free(largeBuf);

    // Test for printable characters
    uint8_t printableBuf[] = {'A', 'B', 'C', '1', '2', '3'};
    print_Data_Buffer(printableBuf, sizeof(printableBuf), true);

    fclose(fp);
}

static void test_print_Pipe_Data(void)
{
    uint8_t data[] = {0xDE, 0xAD, 0xBE, 0xEF};

    FILE* fp = fopen("pipe_output.bin", "w+");

    fflush(stdout);

    int saved_stdout = dup(fileno(stdout));
    dup2(fileno(fp), fileno(stdout));

    print_Pipe_Data(data, sizeof(data));

    fflush(stdout);

    dup2(saved_stdout, fileno(stdout));
    close(saved_stdout);

    fflush(stdout);

    fseek(fp, 0, SEEK_SET);

    char   buffer[256] = {0};
    size_t n           = fread(buffer, 1, sizeof(buffer) - 1, fp);
    buffer[n]          = '\0';

    printf("Captured output:\n%s\n", buffer);

    TEST_ASSERT(strstr(buffer, "DE AD BE EF") != NULL, "Pipe data printed correctly");

    fclose(fp);
}

static void test_print_Return_Enum(void)
{
    FILE* fp = tmpfile();
    TEST_ASSERT(fp != NULL, "Output capture file opened");
    if (fp == NULL)
    {
        return;
    }
    int saved_stdout = dup(fileno(stdout));
    TEST_ASSERT(saved_stdout >= 0, "Standard output saved");
    if (saved_stdout < 0)
    {
        fclose(fp);
        return;
    }

    // Assertions write to stdout; flush their output before redirecting it.
    int flushed = fflush(stdout);
    if (flushed != 0)
    {
        close(saved_stdout);
        fclose(fp);
        TEST_ASSERT(flushed == 0, "Standard output flushed before capture");
        return;
    }
    int redirected = dup2(fileno(fp), fileno(stdout));
    if (redirected < 0)
    {
        close(saved_stdout);
        fclose(fp);
        TEST_ASSERT(redirected >= 0, "Standard output redirected");
        return;
    }
    print_Return_Enum("get_Secure_User_Input", FAILURE);
    flushed          = fflush(stdout);
    int restored     = dup2(saved_stdout, fileno(stdout));
    int restoreError = errno;
    close(saved_stdout);
    if (restored < 0)
    {
        fprintf(stderr, "TEST FAILED: Could not restore stdout after return-enum capture: %s\n",
                strerror(restoreError));
        fclose(fp);
        exit(EXIT_FAILURE);
    }
    TEST_ASSERT(restored >= 0, "Standard output restored");
    TEST_ASSERT(flushed == 0, "Captured output flushed");

    int seekResult = fseek(fp, 0, SEEK_SET);
    TEST_ASSERT(seekResult == 0, "Captured output rewound");
    if (seekResult != 0)
    {
        fclose(fp);
        return;
    }
    char   buffer[256] = {0};
    size_t n           = fread(buffer, 1, sizeof(buffer) - 1, fp);
    int    readError   = ferror(fp);
    buffer[n]          = '\0';
    fclose(fp);
    TEST_ASSERT(readError == 0, "Captured output read successfully");
    TEST_ASSERT(strstr(buffer, "get_Secure_User_Input returning: FAILURE") != NULL, "Return enum printed correctly");

    // Test when funcName is NULL
    print_Return_Enum(NULL, FAILURE);

    // Test when returnValue is SUCCESS
    uint8_t       buffer1[10];
    eReturnValues result_success = fill_Random_Pattern_In_Buffer(buffer1, sizeof(buffer1));
    print_Return_Enum("fill_Random_Pattern_In_Buffer", result_success);

    // Test when returnValue is BAD_PARAMETER
    uint8_t       startValue       = 0x00;
    eReturnValues result_bad_param = fill_Incrementing_Pattern_In_Buffer(startValue, NULL, sizeof(buffer1));
    print_Return_Enum("fill_Incrementing_Pattern_In_Buffer", result_bad_param);

    // Test dummy return values for code-coverage
    // Test when returnValue is NOT_SUPPORTED
    eReturnValues not_supported_result = NOT_SUPPORTED;
    print_Return_Enum("some_Function", not_supported_result);

    // Test when returnValue is COMMAND_FAILURE
    eReturnValues command_failure_result = COMMAND_FAILURE;
    print_Return_Enum("some_Command", command_failure_result);

    // Test when returnValue is IN_PROGRESS
    eReturnValues in_progress_result = IN_PROGRESS;
    print_Return_Enum("some_Other_Command", in_progress_result);

    // Test when returnValue is ABORTED
    eReturnValues aborted_result = ABORTED;
    print_Return_Enum("some_Operation", aborted_result);

    // Test when returnValue is MEMORY_FAILURE
    eReturnValues memory_failure_result = MEMORY_FAILURE;
    print_Return_Enum("some_Memory_Operation", memory_failure_result);

    // Test when returnValue is OS_PASSTHROUGH_FAILURE
    eReturnValues os_passthrough_failure_result = OS_PASSTHROUGH_FAILURE;
    print_Return_Enum("some_OS_Operation", os_passthrough_failure_result);

    // Test when returnValue is LIBRARY_MISMATCH
    eReturnValues library_mismatch_result = LIBRARY_MISMATCH;
    print_Return_Enum("some_Library_Function", library_mismatch_result);

    // Test when returnValue is FROZEN
    eReturnValues frozen_result = FROZEN;
    print_Return_Enum("some_Frozen_Function", frozen_result);

    // Test when returnValue is PERMISSION_DENIED
    eReturnValues permission_denied_result = PERMISSION_DENIED;
    print_Return_Enum("some_Restricted_Function", permission_denied_result);

    // Test when returnValue is FILE_OPEN_ERROR
    eReturnValues file_open_error_result = FILE_OPEN_ERROR;
    print_Return_Enum("some_File_Operation", file_open_error_result);

    // Test when returnValue is WARN_INCOMPLETE_RFTRS
    eReturnValues warn_incomplete_rftrs_result = WARN_INCOMPLETE_RFTRS;
    print_Return_Enum("some_RFTRS_Operation", warn_incomplete_rftrs_result);

    // Test when returnValue is OS_COMMAND_TIMEOUT
    eReturnValues os_command_timeout_result = OS_COMMAND_TIMEOUT;
    print_Return_Enum("some_OS_Command", os_command_timeout_result);

    // Test when returnValue WARN_NOT_ALL_DEVICES_ENUMERATED
    eReturnValues warn_not_all_devices_enumerated_result = WARN_NOT_ALL_DEVICES_ENUMERATED;
    print_Return_Enum("some_Enumeration_Function", warn_not_all_devices_enumerated_result);

    // Test when returnValue is WARN_INVALID_CHECKSUM
    eReturnValues warn_invalid_checksum_result = WARN_INVALID_CHECKSUM;
    print_Return_Enum("some_Checksum_Function", warn_invalid_checksum_result);

    // Test when returnValue is OS_COMMAND_NOT_AVAILABLE
    eReturnValues os_command_not_available_result = OS_COMMAND_NOT_AVAILABLE;
    print_Return_Enum("some_OS_Command", os_command_not_available_result);

    // Test when returnValue is OS_COMMAND_BLOCKED
    eReturnValues os_command_blocked_result = OS_COMMAND_BLOCKED;
    print_Return_Enum("some_OS_Command", os_command_blocked_result);

    // Test when returnValue is COMMAND_INTERRUPTED
    eReturnValues command_interrupted_result = COMMAND_INTERRUPTED;
    print_Return_Enum("some_Command", command_interrupted_result);

    // Test when returnValue is VALIDATION_FAILURE
    eReturnValues validation_failure_result = VALIDATION_FAILURE;
    print_Return_Enum("some_Validation_Function", validation_failure_result);

    // Test when returnValue is STRIP_HDR_FOOTER_FAILURE
    eReturnValues strip_hdr_footer_failure_result = STRIP_HDR_FOOTER_FAILURE;
    print_Return_Enum("some_Header_Footer_Function", strip_hdr_footer_failure_result);

    // Test when returnValue is PARSE_FAILURE
    eReturnValues parse_failure_result = PARSE_FAILURE;
    print_Return_Enum("some_Parsing_Function", parse_failure_result);

    // Test when returnValue is INVALID_LENGTH
    eReturnValues invalid_length_result = INVALID_LENGTH;
    print_Return_Enum("some_Length_Function", invalid_length_result);

    // Test when returnValue is ERROR_WRITING_FILE
    eReturnValues error_writing_file_result = ERROR_WRITING_FILE;
    print_Return_Enum("some_File_Writing_Function", error_writing_file_result);

    // Test when returnValue is TIMEOUT
    eReturnValues timeout_result = TIMEOUT;
    print_Return_Enum("some_Operation", timeout_result);

    // Test when returnValue is OS_TIMEOUT_TOO_LARGE
    eReturnValues os_timeout_too_large_result = OS_TIMEOUT_TOO_LARGE;
    print_Return_Enum("some_OS_Operation", os_timeout_too_large_result);

    // Test when returnValue is PARSING_EXCEPTION_FAILURE
    eReturnValues parsing_exception_failure_result = PARSING_EXCEPTION_FAILURE;
    print_Return_Enum("some_Parsing_Function", parsing_exception_failure_result);

    // Test when returnValue is POWER_CYCLE_REQUIRED
    eReturnValues power_cycle_required_result = POWER_CYCLE_REQUIRED;
    print_Return_Enum("some_Operation", power_cycle_required_result);

    // Test when returnValue is DIR_CREATION_FAILED
    eReturnValues dir_creation_failed_result = DIR_CREATION_FAILED;
    print_Return_Enum("some_Directory_Operation", dir_creation_failed_result);

    // Test when returnValue is FILE_READ_ERROR
    eReturnValues file_read_error_result = FILE_READ_ERROR;
    print_Return_Enum("some_File_Reading_Function", file_read_error_result);

    // Test when returnValue is DEVICE_ACCESS_DENIED
    eReturnValues device_access_denied_result = DEVICE_ACCESS_DENIED;
    print_Return_Enum("some_Device_Access_Function", device_access_denied_result);

    // Test when returnValue is NOT_PARSED
    eReturnValues not_parsed_result = NOT_PARSED;
    print_Return_Enum("some_Parsing_Function", not_parsed_result);

    // Test when returnValue is MISSING_INFORMATION
    eReturnValues missing_information_result = MISSING_INFORMATION;
    print_Return_Enum("some_Information_Function", missing_information_result);

    // Test when returnValue is TRUNCATED_FILE
    eReturnValues truncated_file_result = TRUNCATED_FILE;
    print_Return_Enum("some_File_Function", truncated_file_result);

    // Test when returnValue is INSECURE_PATH
    eReturnValues insecure_path_result = INSECURE_PATH;
    print_Return_Enum("some_Path_Function", insecure_path_result);

    // Test when returnValue is DEVICE_BUSY
    eReturnValues device_busy_result = DEVICE_BUSY;
    print_Return_Enum("some_Device_Function", device_busy_result);

    // Test when returnValue is DEVICE_INVALID
    eReturnValues device_invalid_result = DEVICE_INVALID;
    print_Return_Enum("some_Device_Function", device_invalid_result);

    // Test when returnValue is DEVICE_DISCONNECTED
    eReturnValues device_disconnected_result = DEVICE_DISCONNECTED;
    print_Return_Enum("some_Device_Function", device_disconnected_result);

    // Test when returnValue is UNKNOWN
    eReturnValues unknown_result = UNKNOWN;
    print_Return_Enum("some_Function", unknown_result);
}

static void test_flush_stdout(void)
{
    FILE* fp = fopen("flush_output.txt", "w+");

    fflush(stdout);

    int saved_stdout = dup(fileno(stdout));
    dup2(fileno(fp), fileno(stdout));

    printf("This is a test for flush_stdout.");
    flush_stdout();

    fflush(stdout);

    dup2(saved_stdout, fileno(stdout));
    close(saved_stdout);

    fflush(stdout);

    fseek(fp, 0, SEEK_SET);

    char   buffer[256] = {0};
    size_t n           = fread(buffer, 1, sizeof(buffer) - 1, fp);
    buffer[n]          = '\0';

    printf("Captured output:\n%s\n", buffer);

    TEST_ASSERT(strstr(buffer, "This is a test for flush_stdout.") != NULL,
                "flush_stdout flushed the output correctly");

    fclose(fp);
}

static void test_flush_stderr(void)
{
    FILE* fp = fopen("flush_stderr_output.txt", "w+");

    fflush(stderr);

    int saved_stderr = dup(fileno(stderr));
    dup2(fileno(fp), fileno(stderr));

    fprintf(stderr, "This is a test for flush_stderr.");
    flush_stderr();

    fflush(stderr);

    dup2(saved_stderr, fileno(stderr));
    close(saved_stderr);

    fflush(stderr);

    fseek(fp, 0, SEEK_SET);

    char   buffer[256] = {0};
    size_t n           = fread(buffer, 1, sizeof(buffer) - 1, fp);
    buffer[n]          = '\0';

    printf("Captured output:\n%s\n", buffer);

    TEST_ASSERT(strstr(buffer, "This is a test for flush_stderr.") != NULL,
                "flush_stderr flushed the output correctly");

    fclose(fp);
}

static void test_safe_fopen(void)
{
    FILE*   file;
    errno_t err = safe_fopen(&file, "test_safe_fopen.txt", "w");
    TEST_ASSERT(file != NULL, "safe_fopen opened the file successfully");
    if (file == NULL)
    {
        return;
    }
    fprintf(file, "Testing safe_fopen.\n");
    fclose(file);

    err = safe_fopen(&file, "test_safe_fopen.txt", "r");
    TEST_ASSERT(file != NULL, "safe_fopen opened the file successfully for reading");
    if (file == NULL)
    {
        return;
    }

    char   buffer[256] = {0};
    size_t n           = fread(buffer, 1, sizeof(buffer) - 1, file);
    buffer[n]          = '\0';

    printf("Read from file:\n%s\n", buffer);
    TEST_ASSERT(strstr(buffer, "Testing safe_fopen.") != NULL, "safe_fopen read the correct content");

    fclose(file);

    // Test when streamptr == M_NULLPTR
    err = safe_fopen(NULL, "test_safe_fopen.txt", "r");
    TEST_ASSERT(errno == EINVAL, "safe_fopen returned EINVAL for NULL streamptr");
    TEST_ASSERT(err == errno, "safe_fopen returned the correct error code for NULL streamptr");

    // Test when filename == M_NULLPTR
    file = stdout;
    err = safe_fopen(&file, NULL, "r");
    TEST_ASSERT(errno == EINVAL, "safe_fopen returned EINVAL for NULL filename");
    TEST_ASSERT(err == errno, "safe_fopen returned the correct error code for NULL filename");
    TEST_ASSERT(file == NULL, "safe_fopen cleared output for NULL filename");

    // Test when mode == M_NULLPTR
    file = stdout;
    err = safe_fopen(&file, "test_safe_fopen.txt", NULL);
    TEST_ASSERT(errno == EINVAL, "safe_fopen returned EINVAL for NULL mode");
    TEST_ASSERT(err == errno, "safe_fopen returned the correct error code for NULL mode");
    TEST_ASSERT(file == NULL, "safe_fopen cleared output for NULL mode");
}

// NULL-filename reopening is intentionally not tested: native libc support and
// permitted mode changes depend on the platform and runtime configuration.
static void test_safe_freopen(void)
{
    printf("Testing safe_freopen. This should not be captured in the file.\n");

    FILE* file = NULL;

    int saved_stdout = dup(fileno(stdout));

    errno_t err = safe_freopen(&file, "test_safe_freopen.txt", "w", stdout);

    TEST_ASSERT(err == 0, "safe_freopen returned success");
    TEST_ASSERT(file != NULL, "safe_freopen redirected stdout successfully");

    printf("Testing safe_freopen.\n");
    fflush(stdout);

    dup2(saved_stdout, fileno(stdout));
    close(saved_stdout);

    fflush(stdout);

    char  buffer[256] = {0};
    FILE* readFile    = fopen("test_safe_freopen.txt", "r");

    TEST_ASSERT(readFile != NULL, "output file opened");
    if (readFile == NULL)
    {
        return;
    }

    size_t n  = fread(buffer, 1, sizeof(buffer) - 1, readFile);
    buffer[n] = '\0';

    printf("Read from file:\n%s\n", buffer);

    TEST_ASSERT(strstr(buffer, "Testing safe_freopen.") != NULL, "safe_freopen wrote the correct content to the file");

    fclose(readFile);

    // Test when newstreamptr == M_NULLPTR
    err = safe_freopen(NULL, "test_safe_freopen.txt", "w", stdout);
    TEST_ASSERT(errno == EINVAL, "safe_freopen returned EINVAL for NULL newstreamptr");
    TEST_ASSERT(err == errno, "safe_freopen returned the correct error code for NULL newstreamptr");

    // Test when stream == M_NULLPTR
    file = stdout;
    err = safe_freopen(&file, "test_safe_freopen.txt", "w", NULL);
    TEST_ASSERT(errno == EINVAL, "safe_freopen returned EINVAL for NULL stream");
    TEST_ASSERT(err == errno, "safe_freopen returned the correct error code for NULL stream");
    TEST_ASSERT(file == NULL, "safe_freopen cleared output for NULL stream");

    // Test when mode == M_NULLPTR
    FILE* original = tmpfile();
    TEST_ASSERT(original != NULL, "temp file opened for constraint test");
    if (original == NULL)
    {
        return;
    }
    file = original;
    err  = safe_freopen(&file, "test_safe_freopen.txt", NULL, original);
    TEST_ASSERT(errno == EINVAL, "safe_freopen returned EINVAL for NULL mode");
    TEST_ASSERT(err == errno, "safe_freopen returned the correct error code for NULL mode");
    TEST_ASSERT(file == NULL, "safe_freopen cleared output for NULL mode");
    int writeResult = fputc('x', original);
    TEST_ASSERT(writeResult != EOF, "constraint violation left the original stream open");
    fclose(original);

    // Test with invalid filename
    FILE* invalidfile = tmpfile();
    TEST_ASSERT(invalidfile != NULL, "temp file opened");
    if (invalidfile == NULL)
    {
        return;
    }

    err = safe_freopen(&invalidfile, "test_safe_freopen.txt/child", "w", invalidfile);

    TEST_ASSERT(err != 0, "safe_freopen returned error for invalid filename");
    TEST_ASSERT(invalidfile == NULL, "safe_freopen cleared output after a failed reopen");

    if (invalidfile != NULL)
    {
        fclose(invalidfile);
    }
}

#if (defined(POSIX_1990) || defined(_WIN32)) && !defined(UEFI_C_SOURCE)
#    if defined(_WIN32)
static void test_file_open_dacl(FILE* file, PACL defaultDacl, bool defaultPermissions)
{
    PSECURITY_DESCRIPTOR security = NULL;
    PACL                 dacl     = NULL;
    DWORD result = GetSecurityInfo((HANDLE)_get_osfhandle(_fileno(file)), SE_FILE_OBJECT, DACL_SECURITY_INFORMATION,
                                   NULL, NULL, &dacl, NULL, &security);
    TEST_ASSERT(result == ERROR_SUCCESS && dacl != NULL, "opened file has a retrievable DACL");
    if (result == ERROR_SUCCESS && dacl != NULL)
    {
        if (defaultPermissions)
        {
            TEST_ASSERT(dacl->AclSize == defaultDacl->AclSize && memcmp(dacl, defaultDacl, dacl->AclSize) == 0,
                        "native/default creation used ordinary inherited permissions");
        }
        else
        {
            SECURITY_DESCRIPTOR_CONTROL control   = 0;
            DWORD                       revision  = 0;
            BOOL                        retrieved = GetSecurityDescriptorControl(security, &control, &revision);
            TEST_ASSERT(retrieved && (control & SE_DACL_PROTECTED) != 0, "private creation prevented inherited access");
            TEST_ASSERT(dacl->AceCount == 1, "private creation granted access to only one SID");
            void* entry = NULL;
            if (dacl->AceCount == 1)
            {
                BOOL found = GetAce(dacl, 0, &entry);
                TEST_ASSERT(found, "private access entry retrieved");
                if (found)
                {
                    ACCESS_ALLOWED_ACE* ace = entry;
                    TEST_ASSERT(ace->Header.AceType == ACCESS_ALLOWED_ACE_TYPE, "private access entry grants access");
                    TEST_ASSERT((ace->Mask & (FILE_GENERIC_READ | FILE_GENERIC_WRITE)) ==
                                    (FILE_GENERIC_READ | FILE_GENERIC_WRITE),
                                "creator has read/write access");
                    HANDLE token  = NULL;
                    BOOL   opened = OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &token);
                    TEST_ASSERT(opened, "current user token retrieved");
                    if (opened)
                    {
                        union
                        {
                            TOKEN_USER user;
                            BYTE       bytes[sizeof(TOKEN_USER) + SECURITY_MAX_SID_SIZE];
                        } info        = {0};
                        DWORD length  = 0;
                        BOOL  queried = GetTokenInformation(token, TokenUser, &info, sizeof(info), &length);
                        TEST_ASSERT(queried, "current user SID retrieved");
                        if (queried)
                        {
                            TEST_ASSERT(EqualSid(&ace->SidStart, info.user.User.Sid),
                                        "private access belongs to the invoking user");
                        }
                        CloseHandle(token);
                    }
                }
            }
        }
    }
    if (security != NULL)
    {
        LocalFree(security);
    }
}
#    endif

static void test_safe_file_open_permissions(bool reopen)
{
    const char* filename = "test_safe_file_open_permissions.txt";
    remove(filename);
    FILE* baseline = fopen(filename, "w");
    TEST_ASSERT(baseline != NULL, "baseline file opened for default permissions");
    if (baseline == NULL)
    {
        return;
    }
#    if defined(_WIN32)
    PSECURITY_DESCRIPTOR defaultSecurity = NULL;
    PACL                 defaultDacl     = NULL;
    DWORD                securityResult  = GetSecurityInfo((HANDLE)_get_osfhandle(_fileno(baseline)), SE_FILE_OBJECT,
                                                           DACL_SECURITY_INFORMATION, NULL, NULL, &defaultDacl, NULL, &defaultSecurity);
    bool                 attributesRetrieved = securityResult == ERROR_SUCCESS && defaultDacl != NULL;
#    else
    struct stat defaultAttributes   = {0};
    int         statResult          = fstat(fileno(baseline), &defaultAttributes);
    bool        attributesRetrieved = statResult == 0;
#    endif
    fclose(baseline);
    remove(filename);
    TEST_ASSERT(attributesRetrieved, "default file permissions retrieved");
    if (!attributesRetrieved)
    {
#    if defined(_WIN32)
        if (defaultSecurity != NULL)
        {
            LocalFree(defaultSecurity);
        }
#    endif
        return;
    }

    const char* modes[] = {
        "w+",   "a+b", "uw+x", "uab+",
#    if defined(_WIN32) && defined(HAVE_MSFT_SECURE_LIB)
        "uw+N",
#    endif
    };
    for (size_t index = 0; index < sizeof(modes) / sizeof(modes[0]); ++index)
    {
        FILE* original = reopen ? tmpfile() : NULL;
        if (reopen)
        {
            TEST_ASSERT(original != NULL, "temp file opened for permission test");
            if (original == NULL)
            {
                break;
            }
        }
        FILE*   reopened   = NULL;
        errno_t err        = reopen ? safe_freopen(&reopened, filename, modes[index], original)
                                    : safe_fopen(&reopened, filename, modes[index]);
        TEST_ASSERT(err == 0, "safe file opening accepted a standard creation mode");
        if (reopened != NULL)
        {
            if (reopen)
            {
                TEST_ASSERT(reopened == original, "safe_freopen preserved stream identity");
            }
#    if defined(_WIN32)
            test_file_open_dacl(reopened, defaultDacl, reopen || modes[index][0] == 'u');
            if (strchr(modes[index], 'N') != NULL)
            {
                DWORD handleFlags = 0;
                BOOL  queried     = GetHandleInformation((HANDLE)_get_osfhandle(_fileno(reopened)), &handleFlags);
                TEST_ASSERT(queried && (handleFlags & HANDLE_FLAG_INHERIT) == 0,
                            "native N mode kept the file handle non-inheritable");
            }
            HANDLE shared = CreateFileA(filename, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING,
                                        FILE_ATTRIBUTE_NORMAL, NULL);
            DWORD  sharingError = GetLastError();
            TEST_ASSERT(shared == INVALID_HANDLE_VALUE && sharingError == ERROR_SHARING_VIOLATION,
                        "writing prevents another open while the stream is held");
            if (shared != INVALID_HANDLE_VALUE)
            {
                CloseHandle(shared);
            }
#    else
            struct stat attributes = {0};
            statResult             = fstat(fileno(reopened), &attributes);
            TEST_ASSERT(statResult == 0, "reopened file permissions retrieved");
            if (statResult == 0)
            {
                if (reopen || modes[index][0] == 'u')
                {
                    TEST_ASSERT((attributes.st_mode & 0777) == (defaultAttributes.st_mode & 0777),
                                "native/default creation used ordinary file permissions");
                }
                else
                {
                    TEST_ASSERT((attributes.st_mode & 0077) == 0,
                                "new files are inaccessible to group and other users");
                }
            }
#    endif
            int writeResult = fputs("hello", reopened);
            TEST_ASSERT(writeResult >= 0, "reopened stream accepted output");
            int seekResult = fseek(reopened, 0, SEEK_SET);
            TEST_ASSERT(seekResult == 0, "reopened update stream can seek");
            char   buffer[6] = {0};
            size_t bytesRead = fread(buffer, 1, 5, reopened);
            TEST_ASSERT(bytesRead == 5, "reopened update stream can read");
            TEST_ASSERT(strcmp(buffer, "hello") == 0, "reopened stream retained written data");
            fclose(reopened);
        }
        original = reopen ? tmpfile() : NULL;
        if (reopen)
        {
            TEST_ASSERT(original != NULL, "temp file opened for exclusive creation test");
            if (original == NULL)
            {
                remove(filename);
                break;
            }
        }
        err = reopen ? safe_freopen(&reopened, filename, "wx", original) : safe_fopen(&reopened, filename, "wx");
        TEST_ASSERT(err == EEXIST, "exclusive creation rejected an existing file");
        TEST_ASSERT(reopened == NULL, "exclusive creation failure cleared output");
        if (reopened != NULL)
        {
            fclose(reopened);
        }
        remove(filename);
    }
#    if defined(_WIN32)
    LocalFree(defaultSecurity);
#    endif
}

static void test_safe_file_open_append(bool reopen)
{
    const char* filename = "test_safe_file_open_append.txt";
    FILE*       original = fopen(filename, "w+");
    TEST_ASSERT(original != NULL, "original file opened for append test");
    if (original == NULL)
    {
        return;
    }
#    if defined(_WIN32)
    PSECURITY_DESCRIPTOR originalSecurity = NULL;
    PACL                 originalDacl     = NULL;
    DWORD                securityResult =
        GetSecurityInfo((HANDLE)_get_osfhandle(_fileno(original)), SE_FILE_OBJECT, DACL_SECURITY_INFORMATION, NULL,
                        NULL, &originalDacl, NULL, &originalSecurity);
    TEST_ASSERT(securityResult == ERROR_SUCCESS && originalDacl != NULL, "original permissions retrieved");
#    else
    struct stat originalAttributes = {0};
    int         statResult         = fstat(fileno(original), &originalAttributes);
    TEST_ASSERT(statResult == 0, "original permissions retrieved");
#    endif
    fputs("hello", original);
    if (!reopen)
    {
        fclose(original);
    }
    FILE*   reopened = NULL;
    errno_t err = reopen ? safe_freopen(&reopened, filename, "a+", original) : safe_fopen(&reopened, filename, "a+");
    TEST_ASSERT(err == 0, "safe_freopen reopened the same file for append");
    if (reopened != NULL)
    {
        int seekResult = fseek(reopened, 0, SEEK_SET);
        TEST_ASSERT(seekResult == 0, "append stream can seek before writing");
        int writeResult = fputc('!', reopened);
        TEST_ASSERT(writeResult != EOF, "append stream accepted output");
        rewind(reopened);
        char   buffer[7] = {0};
        size_t bytesRead = fread(buffer, 1, 6, reopened);
        TEST_ASSERT(bytesRead == 6, "append retained buffered output from the original stream");
        TEST_ASSERT(strcmp(buffer, "hello!") == 0, "append writes stay at EOF after seeking");
#    if defined(_WIN32)
        if (securityResult == ERROR_SUCCESS && originalDacl != NULL)
        {
            test_file_open_dacl(reopened, originalDacl, true);
        }
#    else
        struct stat attributes         = {0};
        int         reopenedStatResult = fstat(fileno(reopened), &attributes);
        TEST_ASSERT(reopenedStatResult == 0, "existing file permissions retrieved");
        if (statResult == 0 && reopenedStatResult == 0)
        {
            TEST_ASSERT((attributes.st_mode & 0777) == (originalAttributes.st_mode & 0777),
                        "safe_freopen left existing permissions unchanged");
        }
#    endif
        fclose(reopened);
    }
#    if defined(_WIN32)
    if (originalSecurity != NULL)
    {
        LocalFree(originalSecurity);
    }
#    endif
    remove(filename);
}

#    if defined(_WIN32)
static void test_safe_file_open_translation(bool reopen)
{
    const struct
    {
        const char* mode;
        const char* expected;
        bool        wide;
    } cases[] = {
        {"w+b", "a\nb", false},
        {"uw+t", "a\r\nb", false},
#        if defined(HAVE_MSFT_SECURE_LIB)
        {"w+, ccs=UTF-8",
         "\xEF\xBB\xBF"
         "a\r\nb",
         true},
        {"uw+, ccs=UTF-8",
         "\xEF\xBB\xBF"
         "a\r\nb",
         true},
#        endif
    };
    const char* filename = "test_safe_file_open_translation.txt";
    for (size_t index = 0; index < sizeof(cases) / sizeof(cases[0]); ++index)
    {
        remove(filename);
        FILE* original = reopen ? tmpfile() : NULL;
        if (reopen)
        {
            TEST_ASSERT(original != NULL, "temp file opened for translation test");
            if (original == NULL)
            {
                break;
            }
        }
        FILE*   file = NULL;
        errno_t err  = reopen ? safe_freopen(&file, filename, cases[index].mode, original)
                              : safe_fopen(&file, filename, cases[index].mode);
        TEST_ASSERT(err == 0 && file != NULL, "safe file opening accepted the translation mode");
        if (file != NULL)
        {
            int writeResult = cases[index].wide ? fputws(L"a\nb", file) : fputs("a\nb", file);
            TEST_ASSERT(writeResult >= 0, "translation stream accepted output");
            fclose(file);
            file = fopen(filename, "rb");
            TEST_ASSERT(file != NULL, "translation output opened as raw bytes");
            if (file != NULL)
            {
                char   buffer[16]     = {0};
                size_t bytesRead      = fread(buffer, 1, sizeof(buffer), file);
                size_t expectedLength = strlen(cases[index].expected);
                TEST_ASSERT(bytesRead == expectedLength, "translation produced the expected byte count");
                TEST_ASSERT(memcmp(buffer, cases[index].expected, expectedLength) == 0,
                            "text, binary and native encoding behavior were preserved");
                fclose(file);
            }
        }
    }
    remove(filename);
}
#    endif
#endif

static void test_safe_tmpfile(void)
{
    FILE*   file;
    errno_t err = safe_tmpfile(&file);
    TEST_ASSERT(file != NULL, "safe_tmpfile created a temporary file successfully");
    fprintf(file, "Testing safe_tmpfile.\n");
    fflush(file);

    fseek(file, 0, SEEK_SET);

    char   buffer[256] = {0};
    size_t n           = fread(buffer, 1, sizeof(buffer) - 1, file);
    buffer[n]          = '\0';

    printf("Read from temporary file:\n%s\n", buffer);
    TEST_ASSERT(strstr(buffer, "Testing safe_tmpfile.") != NULL,
                "safe_tmpfile wrote the correct content to the temporary file");

    fclose(file);

    // Test when streamptr == M_NULLPTR
    err = safe_tmpfile(NULL);
    TEST_ASSERT(errno == EINVAL, "safe_tmpfile returned EINVAL for NULL streamptr");
    TEST_ASSERT(err == errno, "safe_tmpfile returned the correct error code for NULL streamptr");
}

static void test_safe_gets(void)
{
    char buffer[64] = {0};

    FILE* fp = fopen("test_input.txt", "w");
    TEST_ASSERT(fp != NULL, "input file created");

    fprintf(fp, "hello world\n");
    fclose(fp);

    fp = fopen("test_input.txt", "r");
    TEST_ASSERT(fp != NULL, "input file opened");

    int saved_stdin = dup(fileno(stdin));

    dup2(fileno(fp), fileno(stdin));

    char* res = safe_gets(buffer, sizeof(buffer));

    dup2(saved_stdin, fileno(stdin));
    close(saved_stdin);

    fclose(fp);

    TEST_ASSERT(res != NULL, "safe_gets returned non-null");
    TEST_ASSERT(strcmp(buffer, "hello world") == 0, "safe_gets read correct string");

    // Test for n = 1
    res = safe_gets(buffer, 1);

    // Test for n = 0
    res = safe_gets(buffer, 0);
    TEST_ASSERT(res == NULL, "safe_gets returned NULL for n = 0");
    TEST_ASSERT(errno == EINVAL, "safe_gets set errno to EINVAL for n = 0");

#if defined(HAVE_MSFT_SECURE_LIB)
    // Test for n > RSIZE_MAX
    res = safe_gets(buffer, (size_t)RSIZE_MAX + 1);
    TEST_ASSERT(res == NULL, "safe_gets returned NULL for n > RSIZE_MAX");
    TEST_ASSERT(errno == EINVAL, "safe_gets set errno to EINVAL for n > RSIZE_MAX");
#else
    // Test for n > INT_MAX
    res = safe_gets(buffer, (size_t)INT_MAX + 1);
    TEST_ASSERT(res == NULL, "safe_gets returned NULL for n > INT_MAX");
    TEST_ASSERT(errno == EINVAL, "safe_gets set errno to EINVAL for n > INT_MAX");
#endif

    // Test for str = NULL
    errno = 0; // Clear errno before test
    res   = safe_gets(NULL, sizeof(buffer));
    TEST_ASSERT(res == NULL, "safe_gets returned NULL for str = NULL");
    TEST_ASSERT(errno == EINVAL, "safe_gets set errno to EINVAL for str = NULL");

    // Test when fgets returns NULL due to EOF - test only for Linux
#ifdef __linux__
    errno = 0; // Clear errno before test
    fp    = fopen("test_input.txt", "r");
    TEST_ASSERT(fp != NULL, "input file opened for EOF test");
    fseek(fp, 0, SEEK_END); // Move to end of file to simulate EOF
    res = safe_gets(buffer, sizeof(buffer));
    TEST_ASSERT(res == NULL, "safe_gets returned NULL at EOF");
    TEST_ASSERT(errno == EINVAL, "safe_gets set errno to EINVAL at EOF");
    fclose(fp);
#endif
}

static void test_safe_strtol(void)
{
    long    result;
    char*   endptr;
    errno_t err = safe_strtol(&result, "12345", &endptr, 10);
    TEST_ASSERT(result == 12345, "safe_strtol converted string to long correctly for base 10");
    TEST_ASSERT(*endptr == '\0', "safe_strtol consumed the entire string");
    TEST_ASSERT(errno == 0, "safe_strtol did not set errno for valid input");

    err = safe_strtol(&result, "0xFF", &endptr, 0);
    TEST_ASSERT(result == 255, "safe_strtol converted string to long correctly for base 0 (hexadecimal)");
    TEST_ASSERT(*endptr == '\0', "safe_strtol consumed the entire string");
    TEST_ASSERT(errno == 0, "safe_strtol did not set errno for valid input");

    err = safe_strtol(&result, "10101", &endptr, 2);
    TEST_ASSERT(result == 21, "safe_strtol converted string to long correctly for base 2");
    TEST_ASSERT(*endptr == '\0', "safe_strtol consumed the entire string");
    TEST_ASSERT(errno == 0, "safe_strtol did not set errno for valid input");

    err = safe_strtol(&result, "17", &endptr, 8);
    TEST_ASSERT(result == 15, "safe_strtol converted string to long correctly for base 8");
    TEST_ASSERT(*endptr == '\0', "safe_strtol consumed the entire string");
    TEST_ASSERT(errno == 0, "safe_strtol did not set errno for valid input");

    err = safe_strtol(&result, "FF", &endptr, 16);
    TEST_ASSERT(result == 255, "safe_strtol converted string to long correctly for base 16");
    TEST_ASSERT(*endptr == '\0', "safe_strtol consumed the entire string");
    TEST_ASSERT(errno == 0, "safe_strtol did not set errno for valid input");

    err = safe_strtol(&result, "V", &endptr, 32);
    TEST_ASSERT(result == 31, "safe_strtol converted string to long correctly for base 32");
    TEST_ASSERT(*endptr == '\0', "safe_strtol consumed the entire string");
    TEST_ASSERT(errno == 0, "safe_strtol did not set errno for valid input");

    err = safe_strtol(&result, "   -42abc", &endptr, 10);
    TEST_ASSERT(result == -42, "safe_strtol converted string to long correctly with leading whitespace and sign");
    TEST_ASSERT(strcmp(endptr, "abc") == 0, "safe_strtol set endptr to the correct position");
    TEST_ASSERT(errno == 0, "safe_strtol did not set errno for valid input");

    err = safe_strtol(&result, "99999999999999999999", &endptr, 10);
    TEST_ASSERT(result == LONG_MAX, "safe_strtol returned LONG_MAX for overflow");
    TEST_ASSERT(errno == ERANGE, "safe_strtol set errno to ERANGE for overflow");

    err = safe_strtol(&result, "-99999999999999999999", &endptr, 10);
    TEST_ASSERT(result == LONG_MIN, "safe_strtol returned LONG_MIN for underflow");
    TEST_ASSERT(errno == ERANGE, "safe_strtol set errno to ERANGE for underflow");

    err = safe_strtol(&result, "abc", &endptr, 10);
    TEST_ASSERT(result == 0, "safe_strtol returned 0 for invalid input");
    TEST_ASSERT(endptr == NULL || *endptr == 'a', "safe_strtol set endptr correctly for invalid input");
    TEST_ASSERT(errno == EINVAL || errno == 0,
                "safe_strtol set errno to EINVAL or left it unchanged for invalid input");

    // Test when value = NULL
    err = safe_strtol(NULL, "123", &endptr, 10);
    TEST_ASSERT(errno == EINVAL, "safe_strtol returned EINVAL for NULL value pointer");
    TEST_ASSERT(err == errno, "safe_strtol returned the correct error code for NULL value pointer");

    // Test when str = NULL
    err = safe_strtol(&result, NULL, &endptr, 10);
    TEST_ASSERT(errno == EINVAL, "safe_strtol returned EINVAL for NULL string");
    TEST_ASSERT(err == errno, "safe_strtol returned the correct error code for NULL string");

    // Test when base > 36
    err = safe_strtol(&result, "123", &endptr, 37);
    TEST_ASSERT(errno == EINVAL, "safe_strtol returned EINVAL for invalid base");
    TEST_ASSERT(err == errno, "safe_strtol returned the correct error code for invalid base");
}

static void test_safe_strtoll(void)
{
    long long result;
    char*     endptr;
    errno_t   err = safe_strtoll(&result, "12345", &endptr, 10);
    TEST_ASSERT(result == 12345, "safe_strtoll converted string to long long correctly for base 10");
    TEST_ASSERT(*endptr == '\0', "safe_strtoll consumed the entire string");
    TEST_ASSERT(errno == 0, "safe_strtoll did not set errno for valid input");

    err = safe_strtoll(&result, "0xFFFF", &endptr, 0);
    TEST_ASSERT(result == 65535, "safe_strtoll converted string to long long correctly for base 0 (hexadecimal)");
    TEST_ASSERT(*endptr == '\0', "safe_strtoll consumed the entire string");
    TEST_ASSERT(errno == 0, "safe_strtoll did not set errno for valid input");

    err = safe_strtoll(&result, "10101", &endptr, 2);
    TEST_ASSERT(result == 21, "safe_strtoll converted string to long long correctly for base 2");
    TEST_ASSERT(*endptr == '\0', "safe_strtoll consumed the entire string");
    TEST_ASSERT(errno == 0, "safe_strtoll did not set errno for valid input");

    err = safe_strtoll(&result, "17", &endptr, 8);
    TEST_ASSERT(result == 15, "safe_strtoll converted string to long long correctly for base 8");
    TEST_ASSERT(*endptr == '\0', "safe_strtoll consumed the entire string");
    TEST_ASSERT(errno == 0, "safe_strtoll did not set errno for valid input");

    err = safe_strtoll(&result, "FFFF", &endptr, 16);
    TEST_ASSERT(result == 65535, "safe_strtoll converted string to long long correctly for base 16");
    TEST_ASSERT(*endptr == '\0', "safe_strtoll consumed the entire string");
    TEST_ASSERT(errno == 0, "safe_strtoll did not set errno for valid input");

    err = safe_strtoll(&result, "V", &endptr, 32);
    TEST_ASSERT(result == 31, "safe_strtoll converted string to long long correctly for base 32");
    TEST_ASSERT(*endptr == '\0', "safe_strtoll consumed the entire string");
    TEST_ASSERT(errno == 0, "safe_strtoll did not set errno for valid input");

    err = safe_strtoll(&result, "   -42abc", &endptr, 10);
    TEST_ASSERT(result == -42, "safe_strtoll converted string to long long correctly with leading whitespace and sign");
    TEST_ASSERT(strcmp(endptr, "abc") == 0, "safe_strtoll set endptr to the correct position");
    TEST_ASSERT(errno == 0, "safe_strtoll did not set errno for valid input");

    err = safe_strtoll(&result, "abc", &endptr, 10);
    TEST_ASSERT(result == 0, "Result should be 0 for invalid input");
    TEST_ASSERT(endptr != NULL && *endptr == 'a', "endptr should point to start of string");
    TEST_ASSERT(err == EINVAL, "Function should return EINVAL");
    TEST_ASSERT(errno == EINVAL, "errno should be set to EINVAL");

    // Test when value = NULL
    err = safe_strtoll(NULL, "123", &endptr, 10);
    TEST_ASSERT(errno == EINVAL, "safe_strtoll returned EINVAL for NULL value pointer");
    TEST_ASSERT(err == errno, "safe_strtoll returned the correct error code for NULL value pointer");

    // Test when str = NULL
    err = safe_strtoll(&result, NULL, &endptr, 10);
    TEST_ASSERT(errno == EINVAL, "safe_strtoll returned EINVAL for NULL string");
    TEST_ASSERT(err == errno, "safe_strtoll returned the correct error code for NULL string");

    // Test when base > 36
    err = safe_strtoll(&result, "123", &endptr, 37);
    TEST_ASSERT(errno == EINVAL, "safe_strtoll returned EINVAL for invalid base");
    TEST_ASSERT(err == errno, "safe_strtoll returned the correct error code for invalid base");
}

static void test_safe_strtoul(void)
{
    unsigned long result;
    char*         endptr;
    errno_t       err = safe_strtoul(&result, "12345", &endptr, 10);
    TEST_ASSERT(result == 12345, "safe_strtoul converted string to unsigned long correctly for base 10");
    TEST_ASSERT(*endptr == '\0', "safe_strtoul consumed the entire string");
    TEST_ASSERT(errno == 0, "safe_strtoul did not set errno for valid input");

    err = safe_strtoul(&result, "0xFFFF", &endptr, 0);
    TEST_ASSERT(result == 65535, "safe_strtoul converted string to unsigned long correctly for base 0 (hexadecimal)");
    TEST_ASSERT(*endptr == '\0', "safe_strtoul consumed the entire string");
    TEST_ASSERT(errno == 0, "safe_strtoul did not set errno for valid input");

    err = safe_strtoul(&result, "10101", &endptr, 2);
    TEST_ASSERT(result == 21, "safe_strtoul converted string to unsigned long correctly for base 2");
    TEST_ASSERT(*endptr == '\0', "safe_strtoul consumed the entire string");
    TEST_ASSERT(errno == 0, "safe_strtoul did not set errno for valid input");

    err = safe_strtoul(&result, "17", &endptr, 8);
    TEST_ASSERT(result == 15, "safe_strtoul converted string to unsigned long correctly for base 8");
    TEST_ASSERT(*endptr == '\0', "safe_strtoul consumed the entire string");
    TEST_ASSERT(errno == 0, "safe_strtoul did not set errno for valid input");

    err = safe_strtoul(&result, "FFFF", &endptr, 16);
    TEST_ASSERT(result == 65535, "safe_strtoul converted string to unsigned long correctly for base 16");
    TEST_ASSERT(*endptr == '\0', "safe_strtoul consumed the entire string");
    TEST_ASSERT(errno == 0, "safe_strtoul did not set errno for valid input");

    err = safe_strtoul(&result, "V", &endptr, 32);
    TEST_ASSERT(result == 31, "safe_strtoul converted string to unsigned long correctly for base 32");
    TEST_ASSERT(*endptr == '\0', "safe_strtoul consumed the entire string");
    TEST_ASSERT(errno == 0, "safe_strtoul did not set errno for valid input");

    err = safe_strtoul(&result, "   -42abc", &endptr, 10);
    TEST_ASSERT(strcmp(endptr, "abc") == 0, "safe_strtoul set endptr to the correct position");
    TEST_ASSERT(errno == 0, "safe_strtoul did not set errno for valid input");

    err = safe_strtoul(&result, "abc", &endptr, 10);
    TEST_ASSERT(result == 0, "Result should be 0 for invalid input");
    TEST_ASSERT(endptr != NULL && *endptr == 'a', "endptr should point to start of string");
    TEST_ASSERT(err == EINVAL, "Function should return EINVAL");
    TEST_ASSERT(errno == EINVAL, "errno should be set to EINVAL");

    // Test when value = NULL
    err = safe_strtoul(NULL, "123", &endptr, 10);
    TEST_ASSERT(errno == EINVAL, "safe_strtoul returned EINVAL for NULL value pointer");
    TEST_ASSERT(err == errno, "safe_strtoul returned the correct error code for NULL value pointer");

    // Test when str = NULL
    err = safe_strtoul(&result, NULL, &endptr, 10);
    TEST_ASSERT(errno == EINVAL, "safe_strtoul returned EINVAL for NULL string");
    TEST_ASSERT(err == errno, "safe_strtoul returned the correct error code for NULL string");

    // Test when base > 36
    err = safe_strtoul(&result, "123", &endptr, 37);
    TEST_ASSERT(errno == EINVAL, "safe_strtoul returned EINVAL for invalid base");
    TEST_ASSERT(err == errno, "safe_strtoul returned the correct error code for invalid base");
}

static void test_safe_strtoull(void)
{
    unsigned long long result;
    char*              endptr;
    errno_t            err = safe_strtoull(&result, "12345", &endptr, 10);
    TEST_ASSERT(result == 12345, "safe_strtoull converted string to unsigned long long correctly for base 10");
    TEST_ASSERT(*endptr == '\0', "safe_strtoull consumed the entire string");
    TEST_ASSERT(errno == 0, "safe_strtoull did not set errno for valid input");

    err = safe_strtoull(&result, "0xFFFFFFFF", &endptr, 0);
    TEST_ASSERT(result == 4294967295ULL,
                "safe_strtoull converted string to unsigned long long correctly for base 0 (hexadecimal)");
    TEST_ASSERT(*endptr == '\0', "safe_strtoull consumed the entire string");
    TEST_ASSERT(errno == 0, "safe_strtoull did not set errno for valid input");

    err = safe_strtoull(&result, "10101", &endptr, 2);
    TEST_ASSERT(result == 21, "safe_strtoull converted string to unsigned long long correctly for base 2");
    TEST_ASSERT(*endptr == '\0', "safe_strtoull consumed the entire string");
    TEST_ASSERT(errno == 0, "safe_strtoull did not set errno for valid input");

    err = safe_strtoull(&result, "17", &endptr, 8);
    TEST_ASSERT(result == 15, "safe_strtoull converted string to unsigned long long correctly for base 8");
    TEST_ASSERT(*endptr == '\0', "safe_strtoull consumed the entire string");
    TEST_ASSERT(errno == 0, "safe_strtoull did not set errno for valid input");

    err = safe_strtoull(&result, "FFFFFFFF", &endptr, 16);
    TEST_ASSERT(result == 4294967295ULL, "safe_strtoull converted string to unsigned long long correctly for base 16");
    TEST_ASSERT(*endptr == '\0', "safe_strtoull consumed the entire string");
    TEST_ASSERT(errno == 0, "safe_strtoull did not set errno for valid input");

    err = safe_strtoull(&result, "V", &endptr, 32);
    TEST_ASSERT(result == 31, "safe_strtoull converted string to unsigned long long correctly for base 32");
    TEST_ASSERT(*endptr == '\0', "safe_strtoull consumed the entire string");
    TEST_ASSERT(errno == 0, "safe_strtoull did not set errno for valid input");

    err = safe_strtoull(&result, "abc", &endptr, 10);
    TEST_ASSERT(result == 0, "Result should be 0 for invalid input");
    TEST_ASSERT(endptr != NULL && *endptr == 'a', "endptr should point to start of string");
    TEST_ASSERT(err == EINVAL, "Function should return EINVAL");
    TEST_ASSERT(errno == EINVAL, "errno should be set to EINVAL");

    // Test when value = NULL
    err = safe_strtoull(NULL, "123", &endptr, 10);
    TEST_ASSERT(errno == EINVAL, "safe_strtoull returned EINVAL for NULL value pointer");
    TEST_ASSERT(err == errno, "safe_strtoull returned the correct error code for NULL value pointer");

    // Test when str = NULL
    err = safe_strtoull(&result, NULL, &endptr, 10);
    TEST_ASSERT(errno == EINVAL, "safe_strtoull returned EINVAL for NULL string");
    TEST_ASSERT(err == errno, "safe_strtoull returned the correct error code for NULL string");

    // Test when base > 36
    err = safe_strtoull(&result, "123", &endptr, 37);
    TEST_ASSERT(errno == EINVAL, "safe_strtoull returned EINVAL for invalid base");
    TEST_ASSERT(err == errno, "safe_strtoull returned the correct error code for invalid base");
}

static void test_safe_strtoimax(void)
{
    intmax_t result;
    char*    endptr;
    errno_t  err = safe_strtoimax(&result, "12345", &endptr, 10);
    TEST_ASSERT(result == 12345, "safe_strtoimax converted string to intmax_t correctly for base 10");
    TEST_ASSERT(*endptr == '\0', "safe_strtoimax consumed the entire string");
    TEST_ASSERT(errno == 0, "safe_strtoimax did not set errno for valid input");

    err = safe_strtoimax(&result, "0x7FFFFFFFFFFFFFFF", &endptr, 0);
    TEST_ASSERT(result == INTMAX_MAX, "safe_strtoimax converted string to intmax_t correctly for base 0 (hexadecimal)");
    TEST_ASSERT(*endptr == '\0', "safe_strtoimax consumed the entire string");
    TEST_ASSERT(errno == 0, "safe_strtoimax did not set errno for valid input");

    err = safe_strtoimax(&result, "10101", NULL, 2);
    TEST_ASSERT(result == 21, "safe_strtoimax converted string to intmax_t correctly for base 2");
    TEST_ASSERT(*endptr == '\0', "safe_strtoimax consumed the entire string");
    TEST_ASSERT(errno == 0, "safe_strtoimax did not set errno for valid input");

    err = safe_strtoimax(&result, "-99999999999999999999", &endptr, 10);
    TEST_ASSERT(result == INTMAX_MIN, "safe_strtoimax returned INTMAX_MIN for underflow");
    TEST_ASSERT(errno == ERANGE, "safe_strtoimax set errno to ERANGE for underflow");

    err = safe_strtoimax(&result, "abc", &endptr, 10);
    TEST_ASSERT(err == EINVAL, "safe_strtoimax returned EINVAL for invalid input");
    TEST_ASSERT(endptr == NULL || *endptr == 'a', "safe_strtoimax set endptr correctly for invalid input");
    TEST_ASSERT(errno == EINVAL || errno == 0,
                "safe_strtoimax set errno to EINVAL or left it unchanged for invalid input");

    // Test when value = NULL
    err = safe_strtoimax(NULL, "123", &endptr, 10);
    TEST_ASSERT(errno == EINVAL, "safe_strtoimax returned EINVAL for NULL value pointer");
    TEST_ASSERT(err == errno, "safe_strtoimax returned the correct error code for NULL value pointer");

    // Test when str = NULL
    err = safe_strtoimax(&result, NULL, &endptr, 10);
    TEST_ASSERT(errno == EINVAL, "safe_strtoimax returned EINVAL for NULL string");
    TEST_ASSERT(err == errno, "safe_strtoimax returned the correct error code for NULL string");

    // Test when base > 36
    err = safe_strtoimax(&result, "123", &endptr, 37);
    TEST_ASSERT(errno == EINVAL, "safe_strtoimax returned EINVAL for invalid base");
    TEST_ASSERT(err == errno, "safe_strtoimax returned the correct error code for invalid base");
}

static void test_safe_strtoumax(void)
{
    uintmax_t result;
    char*     endptr;
    errno_t   err = safe_strtoumax(&result, "12345", &endptr, 10);
    TEST_ASSERT(result == 12345, "safe_strtoumax converted string to uintmax_t correctly for base 10");
    TEST_ASSERT(*endptr == '\0', "safe_strtoumax consumed the entire string");
    TEST_ASSERT(errno == 0, "safe_strtoumax did not set errno for valid input");

    err = safe_strtoumax(&result, "10101", NULL, 2);
    TEST_ASSERT(result == 21, "safe_strtoumax converted string to uintmax_t correctly for base 2");
    TEST_ASSERT(*endptr == '\0', "safe_strtoumax consumed the entire string");
    TEST_ASSERT(errno == 0, "safe_strtoumax did not set errno for valid input");

    err = safe_strtoumax(&result, "0xFFFFFFFFFFFFFFFF", &endptr, 0);
    TEST_ASSERT(result == UINTMAX_MAX,
                "safe_strtoumax converted string to uintmax_t correctly for base 0 (hexadecimal)");
    TEST_ASSERT(*endptr == '\0', "safe_strtoumax consumed the entire string");
    TEST_ASSERT(errno == 0, "safe_strtoumax did not set errno for valid input");

    err = safe_strtoumax(&result, "abc", &endptr, 10);
    TEST_ASSERT(err == EINVAL, "safe_strtoumax returned EINVAL for invalid input");
    TEST_ASSERT(endptr == NULL || *endptr == 'a', "safe_strtoumax set endptr correctly for invalid input");
    TEST_ASSERT(errno == EINVAL || errno == 0,
                "safe_strtoumax set errno to EINVAL or left it unchanged for invalid input");

    // Test when value = NULL
    err = safe_strtoumax(NULL, "123", &endptr, 10);
    TEST_ASSERT(errno == EINVAL, "safe_strtoumax returned EINVAL for NULL value pointer");
    TEST_ASSERT(err == errno, "safe_strtoumax returned the correct error code for NULL value pointer");

    // Test when str = NULL
    err = safe_strtoumax(&result, NULL, &endptr, 10);
    TEST_ASSERT(errno == EINVAL, "safe_strtoumax returned EINVAL for NULL string");
    TEST_ASSERT(err == errno, "safe_strtoumax returned the correct error code for NULL string");

    // Test when base > 36
    err = safe_strtoumax(&result, "123", &endptr, 37);
    TEST_ASSERT(errno == EINVAL, "safe_strtoumax returned EINVAL for invalid base");
    TEST_ASSERT(err == errno, "safe_strtoumax returned the correct error code for invalid base");
}

static void test_safe_strtof(void)
{
    float   result;
    char*   endptr;
    errno_t err = safe_strtof(&result, "123.45", &endptr);
    TEST_ASSERT(result == 123.45f, "safe_strtof converted string to float correctly");
    TEST_ASSERT(*endptr == '\0', "safe_strtof consumed the entire string");
    TEST_ASSERT(errno == 0, "safe_strtof did not set errno for valid input");

    err = safe_strtof(&result, "12", &endptr);
    TEST_ASSERT(result == 12.0f, "safe_strtof converted string to float correctly");
    TEST_ASSERT(*endptr == '\0', "safe_strtof consumed the entire string");
    TEST_ASSERT(errno == 0, "safe_strtof did not set errno for valid input");

    err = safe_strtof(&result, "1e-10", &endptr);
    TEST_ASSERT(result == 1e-10f, "safe_strtof converted string to float correctly for scientific notation");
    TEST_ASSERT(*endptr == '\0', "safe_strtof consumed the entire string");
    TEST_ASSERT(errno == 0, "safe_strtof did not set errno for valid input");

    err = safe_strtof(&result, "abc", &endptr);
    TEST_ASSERT(err == EINVAL, "safe_strtof returned EINVAL for invalid input");
    TEST_ASSERT(endptr == NULL || *endptr == 'a', "safe_strtof set endptr correctly for invalid input");
    TEST_ASSERT(errno == EINVAL || errno == 0,
                "safe_strtof set errno to EINVAL or left it unchanged for invalid input");

    // Test when value = NULL
    err = safe_strtof(NULL, "123", &endptr);
    TEST_ASSERT(errno == EINVAL, "safe_strtof returned EINVAL for NULL value pointer");
    TEST_ASSERT(err == errno, "safe_strtof returned the correct error code for NULL value pointer");

    // Test when str = NULL
    err = safe_strtof(&result, NULL, &endptr);
    TEST_ASSERT(errno == EINVAL, "safe_strtof returned EINVAL for NULL string");
    TEST_ASSERT(err == errno, "safe_strtof returned the correct error code for NULL string");
}

static void test_safe_strtod(void)
{
    double  result;
    char*   endptr;
    errno_t err = safe_strtod(&result, "123.45", &endptr);
    TEST_ASSERT(result == 123.45, "safe_strtod converted string to double correctly");
    TEST_ASSERT(*endptr == '\0', "safe_strtod consumed the entire string");
    TEST_ASSERT(errno == 0, "safe_strtod did not set errno for valid input");

    err = safe_strtod(&result, "12", &endptr);
    TEST_ASSERT(result == 12.0, "safe_strtod converted string to double correctly");
    TEST_ASSERT(*endptr == '\0', "safe_strtod consumed the entire string");
    TEST_ASSERT(errno == 0, "safe_strtod did not set errno for valid input");

    err = safe_strtod(&result, "1e-10", &endptr);
    TEST_ASSERT(result == 1e-10, "safe_strtod converted string to double correctly for scientific notation");
    TEST_ASSERT(*endptr == '\0', "safe_strtod consumed the entire string");
    TEST_ASSERT(errno == 0, "safe_strtod did not set errno for valid input");

    err = safe_strtod(&result, "abc", &endptr);
    TEST_ASSERT(err == EINVAL, "safe_strtod returned EINVAL for invalid input");
    TEST_ASSERT(endptr == NULL || *endptr == 'a', "safe_strtod set endptr correctly for invalid input");
    TEST_ASSERT(errno == EINVAL || errno == 0,
                "safe_strtod set errno to EINVAL or left it unchanged for invalid input");

    // Test when value = NULL - calls constraint handler
    err = safe_strtod(NULL, "123", &endptr);
    TEST_ASSERT(errno == EINVAL, "safe_strtod returned EINVAL for NULL value pointer");
    TEST_ASSERT(err == errno, "safe_strtod returned the correct error code for NULL value pointer");

    // Test when str = NULL - calls constraint handler
    err = safe_strtod(&result, NULL, &endptr);
    TEST_ASSERT(errno == EINVAL, "safe_strtod returned EINVAL for NULL string");
    TEST_ASSERT(err == errno, "safe_strtod returned the correct error code for NULL string");
}

static void test_safe_strtold(void)
{
    long double result;
    char*       endptr;
    errno_t     err = safe_strtold(&result, "123.45", &endptr);
    TEST_ASSERT(result == 123.45L, "safe_strtold converted string to long double correctly");
    TEST_ASSERT(*endptr == '\0', "safe_strtold consumed the entire string");
    TEST_ASSERT(errno == 0, "safe_strtold did not set errno for valid input");

    err = safe_strtold(&result, "12", &endptr);
    TEST_ASSERT(result == 12.0L, "safe_strtold converted string to long double correctly");
    TEST_ASSERT(*endptr == '\0', "safe_strtold consumed the entire string");
    TEST_ASSERT(errno == 0, "safe_strtold did not set errno for valid input");

    err = safe_strtold(&result, "1e-10", &endptr);
    TEST_ASSERT(result == 1e-10L, "safe_strtold converted string to long double correctly for scientific notation");
    TEST_ASSERT(*endptr == '\0', "safe_strtold consumed the entire string");
    TEST_ASSERT(errno == 0, "safe_strtold did not set errno for valid input");

    err = safe_strtold(&result, "abc", &endptr);
    TEST_ASSERT(err == EINVAL, "safe_strtold returned EINVAL for invalid input");
    TEST_ASSERT(endptr == NULL || *endptr == 'a', "safe_strtold set endptr correctly for invalid input");
    TEST_ASSERT(errno == EINVAL || errno == 0,
                "safe_strtold set errno to EINVAL or left it unchanged for invalid input");

    // Test when value = NULL
    err = safe_strtold(NULL, "123", &endptr);
    TEST_ASSERT(errno == EINVAL, "safe_strtold returned EINVAL for NULL value pointer");
    TEST_ASSERT(err == errno, "safe_strtold returned the correct error code for NULL value pointer");

    // Test when str = NULL
    err = safe_strtold(&result, NULL, &endptr);
    TEST_ASSERT(errno == EINVAL, "safe_strtold returned EINVAL for NULL string");
    TEST_ASSERT(err == errno, "safe_strtold returned the correct error code for NULL string");
}

// Value is set to 0 on error
static void test_safe_atoi(void)
{
    int     result;
    errno_t err = safe_atoi(&result, "12345");
    TEST_ASSERT(result == 12345, "safe_atoi converted string to int correctly");
    TEST_ASSERT(errno == 0, "safe_atoi did not set errno for valid input");

    err = safe_atoi(&result, "   -42abc");
    TEST_ASSERT(result == 0, "safe_atoi converted string to int correctly with leading whitespace and sign");
    TEST_ASSERT(errno == EINVAL, "safe_atoi set errno for invalid input");

    err = safe_atoi(&result, "99999999999999999999");
    TEST_ASSERT(result == 0, "safe_atoi returned INT_MAX for overflow");
    TEST_ASSERT(errno == ERANGE, "safe_atoi set errno to ERANGE for overflow");

    err = safe_atoi(&result, "-99999999999999999999");
    TEST_ASSERT(result == 0, "safe_atoi returned INT_MIN for underflow");
    TEST_ASSERT(errno == ERANGE, "safe_atoi set errno to ERANGE for underflow");

    // Test when value is NULL
    err = safe_atoi(NULL, "12345");
    TEST_ASSERT(err == EINVAL, "safe_atoi returned EINVAL when value is NULL");
    TEST_ASSERT(errno == EINVAL, "safe_atoi set errno to EINVAL when value is NULL");

    // Test when value > INT_MAX
    err = safe_atoi(&result, "2147483648");
    TEST_ASSERT(err == ERANGE, "safe_atoi returned ERANGE for value greater than INT_MAX");
    TEST_ASSERT(errno == ERANGE, "safe_atoi set errno to ERANGE for value greater than INT_MAX");

    // Test when value < INT_MIN
    err = safe_atoi(&result, "-2147483649");
    TEST_ASSERT(err == ERANGE, "safe_atoi returned ERANGE for value less than INT_MIN");
    TEST_ASSERT(errno == ERANGE, "safe_atoi set errno to ERANGE for value less than INT_MIN");
}

static void test_safe_atol(void)
{
    long    result;
    errno_t err = safe_atol(&result, "12345");
    TEST_ASSERT(result == 12345, "safe_atol converted string to long correctly");
    TEST_ASSERT(errno == 0, "safe_atol did not set errno for valid input");

    err = safe_atol(&result, "   -42abc");
    TEST_ASSERT(result == 0, "safe_atol returns 0 for string with leading whitespace and sign");
    TEST_ASSERT(errno == EINVAL, "safe_atol set errno for invalid input");

    err = safe_atol(&result, "99999999999999999999");
    TEST_ASSERT(result == LONG_MAX, "safe_atol returned LONG_MAX for overflow");
    TEST_ASSERT(errno == ERANGE, "safe_atol set errno to ERANGE for overflow");

    err = safe_atol(&result, "-99999999999999999999");
    TEST_ASSERT(result == LONG_MIN, "safe_atol returned LONG_MIN for underflow");
    TEST_ASSERT(errno == ERANGE, "safe_atol set errno to ERANGE for underflow");
}

static void test_safe_atoll(void)
{
    long long result;
    errno_t   err = safe_atoll(&result, "12345");
    TEST_ASSERT(result == 12345, "safe_atoll converted string to long long correctly");
    TEST_ASSERT(errno == 0, "safe_atoll did not set errno for valid input");

    err = safe_atoll(&result, "   -42abc");
    TEST_ASSERT(result == 0, "safe_atoll returns 0 for string with leading whitespace and sign");
    TEST_ASSERT(errno == EINVAL, "safe_atoll set errno for invalid input");

    err = safe_atoll(&result, "99999999999999999999");
    TEST_ASSERT(result == LLONG_MAX, "safe_atoll returned LLONG_MAX for overflow");
    TEST_ASSERT(errno == ERANGE, "safe_atoll set errno to ERANGE for overflow");

    err = safe_atoll(&result, "-99999999999999999999");
    TEST_ASSERT(result == LLONG_MIN, "safe_atoll returned LLONG_MIN for underflow");
    TEST_ASSERT(errno == ERANGE, "safe_atoll set errno to ERANGE for underflow");
}

static void test_safe_atof(void)
{
    double  result;
    errno_t err = safe_atof(&result, "123.45");
    TEST_ASSERT(result == 123.45, "safe_atof converted string to double correctly");
    TEST_ASSERT(errno == 0, "safe_atof did not set errno for valid input");

    err = safe_atof(&result, "123abc");
    TEST_ASSERT(result == 0, "safe_atof should return 0 for string with valid number followed by invalid characters");
    TEST_ASSERT(errno == EINVAL, "safe_atof set errno to EINVAL for valid input with trailing characters");

    err = safe_atof(&result, "12");
    TEST_ASSERT(result == 12.0, "safe_atof converted string to double correctly");
    TEST_ASSERT(errno == 0, "safe_atof did not set errno for valid input");

    err = safe_atof(&result, "1e-10");
    TEST_ASSERT(result == 1e-10, "safe_atof converted string to double correctly for scientific notation");
    TEST_ASSERT(errno == 0, "safe_atof did not set errno for valid input");

    err = safe_atof(&result, "abc");
    TEST_ASSERT(err == EINVAL, "safe_atof returned EINVAL for invalid input");
    TEST_ASSERT(errno == EINVAL || errno == 0, "safe_atof set errno to EINVAL or left it unchanged for invalid input");
}

static void test_checked_fputs(void)
{
    FILE* fp = fopen("test_checked_fputs.txt", "w");
    TEST_ASSERT(fp != NULL, "File opened successfully for checked_fputs test");

    errno_t err = checked_fputs("Hello, World!\n", fp);
    TEST_ASSERT(err == 0, "checked_fputs wrote to file successfully");

    fclose(fp);

    fp = fopen("test_checked_fputs.txt", "r");
    TEST_ASSERT(fp != NULL, "File opened successfully for reading in checked_fputs test");

    char   buffer[256] = {0};
    size_t n           = fread(buffer, 1, sizeof(buffer) - 1, fp);
    buffer[n]          = '\0';

    printf("Read from file:\n%s\n", buffer);
    TEST_ASSERT(strstr(buffer, "Hello, World!") != NULL, "checked_fputs wrote the correct content to the file");

    // Test when nofmt is NULL
    err = checked_fputs(NULL, fp);
    TEST_ASSERT(err == EINVAL, "checked_fputs returned EINVAL for NULL string");

    // Test when out is NULL
    err = checked_fputs("Hello, World!\n", NULL);
    TEST_ASSERT(err == EINVAL, "checked_fputs returned EINVAL for NULL file pointer");

    fclose(fp);

#ifdef __linux__
    // Test write failure for linux
    FILE* newfp = fopen("/dev/full", "w");
    TEST_ASSERT(newfp != NULL, "opened /dev/full");

    // Disable buffering to ensure the write happens immediately and we can detect the error
    setvbuf(newfp, NULL, _IONBF, 0);

    err = checked_fputs("hello", newfp);
    TEST_ASSERT(err != 0, "Expected write failure on /dev/full");
    fclose(newfp);
#endif
}

static void test_print_str(void)
{
    const char* testStr = "This is a test string.";
    FILE*       fp      = fopen("test_print_str.txt", "w+");
    TEST_ASSERT(fp != NULL, "File opened successfully for test_print_str");

    fflush(stdout);

    int saved_stdout = dup(fileno(stdout));
    dup2(fileno(fp), fileno(stdout));

    print_str(testStr);

    fflush(stdout);

    dup2(saved_stdout, fileno(stdout));
    close(saved_stdout);

    fflush(stdout);

    fseek(fp, 0, SEEK_SET);

    char   buffer[256] = {0};
    size_t n           = fread(buffer, 1, sizeof(buffer) - 1, fp);
    buffer[n]          = '\0';

    printf("Captured output:\n%s\n", buffer);
    TEST_ASSERT(strstr(buffer, testStr) != NULL, "print_str printed the correct string");

    fclose(fp);
}

void run_io_utils_tests(void)
{
#ifndef _WIN32
    test_get_And_Validate_Integer_Input();
#endif
    test_get_And_Validate_Integer_Input_Uint64();
    test_get_And_Validate_Integer_Input_Uint32();
    test_get_And_Validate_Integer_Input_Uint16();
    test_get_And_Validate_Integer_Input_Uint8();
    test_get_And_Validate_Integer_Input_Int64();
    test_get_And_Validate_Integer_Input_Int32();
    test_get_And_Validate_Integer_Input_Int16();
    test_get_And_Validate_Integer_Input_Int8();
    test_get_And_Validate_Integer_Input_ULL();
    test_get_And_Validate_Integer_Input_UL();
    test_get_And_Validate_Integer_Input_UI();
    test_get_And_Validate_Integer_Input_US();
    test_get_And_Validate_Integer_Input_UC();
    test_get_And_Validate_Integer_Input_LL();
    test_get_And_Validate_Integer_Input_L();
    test_get_And_Validate_Integer_Input_I();
    test_get_And_Validate_Integer_Input_S();
    test_get_And_Validate_Integer_Input_C();
    test_get_And_Validate_Float_Input();
    test_get_And_Validate_Double_Input();
    test_get_And_Validate_LDouble_Input();
#if defined(USING_C11) && defined(get_Valid_Integer_Input)
    test_get_Valid_Integer_Input();
#endif
    test_getline();
    test_getdelim();
    test_asprintf();
    test_vasprintf();
    test_snprintf();
    test_vsnprintf();
    // test_snprintf_err_handle(); needs to be commented
    test_verify_Format_String_And_Args();
    // test_set_Console_Colors(); Skip for now as it is complicated to test
    test_print_Data_Buffer();
    test_print_Pipe_Data();
    test_print_Return_Enum();
    test_flush_stdout();
    test_flush_stderr();
    test_safe_fopen();
    test_safe_freopen();
#if (defined(POSIX_1990) || defined(_WIN32)) && !defined(UEFI_C_SOURCE)
    test_safe_file_open_permissions(false);
    test_safe_file_open_permissions(true);
    test_safe_file_open_append(false);
    test_safe_file_open_append(true);
#    if defined(_WIN32)
    test_safe_file_open_translation(false);
    test_safe_file_open_translation(true);
#    endif
#endif
    test_safe_tmpfile();
#ifndef _WIN32
    test_safe_gets();
#endif
    test_safe_strtol();
    test_safe_strtoll();
    test_safe_strtoul();
    test_safe_strtoull();
    test_safe_strtoimax();
    test_safe_strtoumax();
    test_safe_strtof();
    test_safe_strtod();
    test_safe_strtold();
    test_safe_atoi();
    test_safe_atol();
    test_safe_atoll();
    test_safe_atof();
    test_checked_fputs();
    test_print_str();
}
