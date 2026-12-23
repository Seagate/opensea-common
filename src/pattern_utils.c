// SPDX-License-Identifier: MPL-2.0

//! \file pattern_utils.c
//! \brief Implements various functions for filling patterns into user provided
//! buffers
//! \copyright
//! Do NOT modify or remove this copyright and license
//!
//! Copyright (c) 2024-2026 Seagate Technology LLC and/or its Affiliates, All Rights Reserved
//!
//! This software is subject to the terms of the Mozilla Public License, v. 2.0.
//! If a copy of the MPL was not distributed with this file, You can obtain one at http://mozilla.org/MPL/2.0/.

#include "pattern_utils.h"
#include "math_utils.h"
#include "memory_safety.h"
#include "prng.h"
#include "string_utils.h"
#include "type_conversion.h"

#include <stdlib.h>
#include <string.h>

M_PARAM_WO_SIZE(1, 2)
eReturnValues fill_Random_Pattern_In_Buffer(uint8_t* M_NONNULL ptrData, uint32_t dataLength)
    // clang-format off
    M_DIAG_ERROR(dataLength == 0, "dataLength must be non-zero")
// clang-format on
{
    if (dataLength == UINT32_C(0))
    {
        return M_ACCESS_ENUM(eReturnValues, BAD_PARAMETER);
    }
    size_t localPtrDataLen =
        ((dataLength + sizeof(uint32_t)) - 1) / sizeof(uint32_t); // round up to nearest uint32 amount
    uint32_t* localPtr = M_REINTERPRET_CAST(uint32_t*, safe_calloc(localPtrDataLen, sizeof(uint32_t)));
    if (localPtr == M_NULLPTR)
    {
        return M_ACCESS_ENUM(eReturnValues, MEMORY_FAILURE);
    }
    // Fill all words including any final partial one (dataLength rounded up)
    // so no trailing bytes of the destination are left zeroed
    seed_32(C_CAST(uint32_t, time(M_NULLPTR)));
    for (size_t iter = SIZE_T_C(0); iter < localPtrDataLen; ++iter)
    {
        localPtr[iter] = xorshiftplus32();
    }
    if (0 != safe_memcpy(ptrData, dataLength, localPtr,
                         dataLength)) // copy only the length of the original pointer since we
                                      // may have overallocated and rounded up earlier.
    {
        safe_free(&localPtr);
        return M_ACCESS_ENUM(eReturnValues, MEMORY_FAILURE);
    }
    safe_free(&localPtr);
    return M_ACCESS_ENUM(eReturnValues, SUCCESS);
}

M_PARAM_WO_SIZE(2, 3)
eReturnValues fill_Hex_Pattern_In_Buffer(uint32_t hexPattern, uint8_t* M_NONNULL ptrData, uint32_t dataLength)
    // clang-format off
    M_DIAG_ERROR(dataLength == 0, "dataLength must be non-zero")
// clang-format on
{
    if (dataLength == UINT32_C(0))
    {
        return M_ACCESS_ENUM(eReturnValues, BAD_PARAMETER);
    }
    size_t localPtrDataLen =
        ((dataLength + sizeof(uint32_t)) - 1) / sizeof(uint32_t); // round up to nearest uint32 amount
    uint32_t* localPtr = M_REINTERPRET_CAST(uint32_t*, safe_calloc(localPtrDataLen, sizeof(uint32_t)));
    if (localPtr == M_NULLPTR)
    {
        return M_ACCESS_ENUM(eReturnValues, MEMORY_FAILURE);
    }
    // Fill all words including any final partial one (dataLength rounded up)
    // so no trailing bytes of the destination are left zeroed
    for (size_t iter = SIZE_T_C(0); iter < localPtrDataLen; ++iter)
    {
        localPtr[iter] = hexPattern;
    }
    if (0 != safe_memcpy(ptrData, dataLength, localPtr,
                         dataLength)) // copy only the length of the original pointer since we
                                      // may have overallocated and rounded up earlier.
    {
        safe_free(&localPtr);
        return M_ACCESS_ENUM(eReturnValues, MEMORY_FAILURE);
    }
    safe_free(&localPtr);
    return M_ACCESS_ENUM(eReturnValues, SUCCESS);
}

M_PARAM_WO_SIZE(2, 3)
eReturnValues fill_Incrementing_Pattern_In_Buffer(uint8_t            incrementStartValue,
                                                  uint8_t* M_NONNULL ptrData,
                                                  uint32_t           dataLength)
    // clang-format off
    M_DIAG_ERROR(dataLength == 0, "dataLength must be non-zero")
// clang-format on
{
    if (ptrData == M_NULLPTR || dataLength == UINT32_C(0))
    {
        return M_ACCESS_ENUM(eReturnValues, BAD_PARAMETER);
    }
    for (uint32_t iter = UINT32_C(0); iter < dataLength; ++iter)
    {
        ptrData[iter] = incrementStartValue++;
    }
    return M_ACCESS_ENUM(eReturnValues, SUCCESS);
}

M_PARAM_RO_SIZE(1, 2)
M_PARAM_WO_SIZE(3, 4)
eReturnValues fill_ASCII_Pattern_In_Buffer(const char* M_NONNULL asciiPattern,
                                           uint32_t              patternLength,
                                           uint8_t* M_NONNULL    ptrData,
                                           uint32_t              dataLength)
    // clang-format off
    M_DIAG_ERROR(dataLength == 0, "dataLength must be non-zero")
// clang-format on
{
    if (ptrData == M_NULLPTR || patternLength == 0 || asciiPattern == M_NULLPTR || dataLength == UINT32_C(0))
    {
        return M_ACCESS_ENUM(eReturnValues, BAD_PARAMETER);
    }
    for (uint32_t iter = UINT32_C(0); iter < dataLength; iter += patternLength)
    {
        if (0 != safe_memcpy(&ptrData[iter], dataLength - iter, asciiPattern, M_Min(patternLength, dataLength - iter)))
        {
            return M_ACCESS_ENUM(eReturnValues, MEMORY_FAILURE);
        }
    }
    return M_ACCESS_ENUM(eReturnValues, SUCCESS);
}

M_PARAM_RO_SIZE(1, 2)
M_PARAM_WO_SIZE(3, 4)
eReturnValues fill_Pattern_Buffer_Into_Another_Buffer(uint8_t* M_NONNULL inPattern,
                                                      uint32_t           inpatternLength,
                                                      uint8_t* M_NONNULL ptrData,
                                                      uint32_t           dataLength)
    // clang-format off
    M_DIAG_ERROR(dataLength == 0, "dataLength must be non-zero")
    M_DIAG_ERROR(inpatternLength == 0, "inpatternLength must be non-zero")
// clang-format on
{
    if (ptrData == M_NULLPTR || inpatternLength == 0 || inPattern == M_NULLPTR || dataLength == 0)
    {
        return M_ACCESS_ENUM(eReturnValues, BAD_PARAMETER);
    }
    for (uint32_t iter = UINT32_C(0); iter < dataLength; iter += inpatternLength)
    {
        if (0 != safe_memcpy(&ptrData[iter], dataLength - iter, inPattern, M_Min(inpatternLength, dataLength - iter)))
        {
            return M_ACCESS_ENUM(eReturnValues, MEMORY_FAILURE);
        }
    }
    return M_ACCESS_ENUM(eReturnValues, SUCCESS);
}
