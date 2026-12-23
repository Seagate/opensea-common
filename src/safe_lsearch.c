// SPDX-License-Identifier: LicenseRef-RobertDrehmel-2002 and MPL-2.0

//! \file safe_lsearch.c
//! \brief Defines bounds checked versions of lsearch and lfind similar to qsort_s and bsearch_s checks
//! a context parameter.
//! \details This code is adapted from FreeBSD's lsearch.c under Robert Drehmel's original license.
//! Modifications are licensed under MPL 2.0
//! Modifications:
//! - checks for null, sizes as required for C11 annex k bounds
//!
//! - checking functions set errno as needed added version with
//!
//! - comparison function with context parameter casts changed to
//!
//! - M_CONST_CAST to resolve warnings functions are named safe_ to imply the bounds checking capabilities.
//!
//! - calls constraint handler on errors
//! \copyright
//! Do NOT modify or remove this copyright and license
//!
//! Copyright (c) 2024-2026 Seagate Technology LLC and/or its Affiliates, All Rights Reserved
//!
//! This software is subject to the terms of the Mozilla Public License, v. 2.0.
//! If a copy of the MPL was not distributed with this file, You can obtain one at http://mozilla.org/MPL/2.0/.

#include "common_types.h"
#include "constraint_handling.h"
#include "memory_safety.h"
#include "sort_and_search.h"
#include "type_conversion.h"

/*
 * Initial implementation:
 * Copyright (c) 2002 Robert Drehmel
 * All rights reserved.
 *
 * As long as the above copyright statement and this notice remain
 * unchanged, you can do what ever you want with this file.
 */

typedef enum eLworkModeEnum
{
    LWORK_MODE_SEARCH = 1,
    LWORK_MODE_FIND   = 0
} eLworkMode;

M_PARAM_RO(1)
M_PARAM_RO(2)
M_PARAM_RW(3)
M_NODISCARD
static void* M_NULLABLE safe_lwork(const void* M_NONNULL  key,
                                   const void* M_NONNULL  base,
                                   rsize_t* M_NONNULL     nelp,
                                   rsize_t                width,
                                   comparefn M_NONNULL    compar,
                                   eLworkMode             addelem,
                                   const char* M_NULLABLE file,
                                   const char* M_NULLABLE function,
                                   int                    line,
                                   const char* M_NULLABLE expression);

M_PARAM_RO(1)
M_PARAM_RW(2)
M_PARAM_RW(3)
M_NODISCARD
void* M_NULLABLE safe_lsearch_impl(const void* M_NONNULL  key,
                                   void* M_NONNULL        base,
                                   rsize_t* M_NONNULL     nelp,
                                   rsize_t                width,
                                   comparefn M_NONNULL    compar,
                                   const char* M_NULLABLE file,
                                   const char* M_NULLABLE function,
                                   int                    line,
                                   const char* M_NULLABLE expression)
{
    return (safe_lwork(key, base, nelp, width, compar, LWORK_MODE_SEARCH, file, function, line, expression));
}

M_PARAM_RO(1)
M_PARAM_RO(2)
M_PARAM_RW(3)
M_NODISCARD
void* M_NULLABLE safe_lfind_impl(const void* M_NONNULL  key,
                                 const void* M_NONNULL  base,
                                 rsize_t* M_NONNULL     nelp,
                                 rsize_t                width,
                                 comparefn M_NONNULL    compar,
                                 const char* M_NULLABLE file,
                                 const char* M_NULLABLE function,
                                 int                    line,
                                 const char* M_NULLABLE expression)
{
    return (safe_lwork(key, base, nelp, width, compar, LWORK_MODE_FIND, file, function, line, expression));
}
M_PARAM_RO(1)
M_PARAM_RO(2)
M_PARAM_RW(3)
M_NODISCARD
static void* M_NULLABLE safe_lwork(const void* M_NONNULL  key,
                                   const void* M_NONNULL  base,
                                   rsize_t* M_NONNULL     nelp,
                                   rsize_t                width,
                                   comparefn M_NONNULL    compar,
                                   eLworkMode             addelem,
                                   const char* M_NULLABLE file,
                                   const char* M_NULLABLE function,
                                   int                    line,
                                   const char* M_NULLABLE expression)
{
    errno_t           error = 0;
    constraintEnvInfo envInfo;
    if (nelp == M_NULLPTR)
    {
        error = EINVAL;
        if (addelem == LWORK_MODE_FIND)
        {
            invoke_Constraint_Handler("safe_lfind: nelp == NULL",
                                      set_Env_Info(&envInfo, file, function, expression, line), error);
        }
        else
        {
            invoke_Constraint_Handler("safe_lsearch: nelp == NULL",
                                      set_Env_Info(&envInfo, file, function, expression, line), error);
        }
        errno = error;
        return M_NULLPTR;
    }
    if (*nelp > RSIZE_T_C(0) && base == M_NULLPTR)
    {
        error = EINVAL;
        if (addelem == LWORK_MODE_FIND)
        {
            invoke_Constraint_Handler("safe_lfind: *nelp > 0 && base == NULL",
                                      set_Env_Info(&envInfo, file, function, expression, line), error);
        }
        else
        {
            invoke_Constraint_Handler("safe_lsearch: *nelp > 0 && base == NULL",
                                      set_Env_Info(&envInfo, file, function, expression, line), error);
        }
        errno = error;
        return M_NULLPTR;
    }
    else if (*nelp > RSIZE_T_C(0) && compar == M_NULLPTR)
    {
        error = EINVAL;
        if (addelem == LWORK_MODE_FIND)
        {
            invoke_Constraint_Handler("safe_lfind: *nelp > 0 && compar == NULL",
                                      set_Env_Info(&envInfo, file, function, expression, line), error);
        }
        else
        {
            invoke_Constraint_Handler("safe_lsearch: *nelp > 0 && compar == NULL",
                                      set_Env_Info(&envInfo, file, function, expression, line), error);
        }
        errno = error;
        return M_NULLPTR;
    }
    else if (*nelp > RSIZE_T_C(0) && key == M_NULLPTR)
    {
        error = EINVAL;
        if (addelem == LWORK_MODE_FIND)
        {
            invoke_Constraint_Handler("safe_lfind:*nelp > 0 && key == NULL",
                                      set_Env_Info(&envInfo, file, function, expression, line), error);
        }
        else
        {
            invoke_Constraint_Handler("safe_lsearch: *nelp > 0 && key == NULL",
                                      set_Env_Info(&envInfo, file, function, expression, line), error);
        }
        errno = error;
        return M_NULLPTR;
    }
    else if (*nelp > RSIZE_MAX)
    {
        error = ERANGE;
        if (addelem == LWORK_MODE_FIND)
        {
            invoke_Constraint_Handler("safe_lfind: *nelp > RSIZE_MAX",
                                      set_Env_Info(&envInfo, file, function, expression, line), error);
        }
        else
        {
            invoke_Constraint_Handler("safe_lsearch: *nelp > RSIZE_MAX",
                                      set_Env_Info(&envInfo, file, function, expression, line), error);
        }
        errno = error;
        return M_NULLPTR;
    }
    else if (width > RSIZE_MAX)
    {
        error = ERANGE;
        if (addelem == LWORK_MODE_FIND)
        {
            invoke_Constraint_Handler("safe_lfind: width > RSIZE_MAX",
                                      set_Env_Info(&envInfo, file, function, expression, line), error);
        }
        else
        {
            invoke_Constraint_Handler("safe_lsearch: width > RSIZE_MAX",
                                      set_Env_Info(&envInfo, file, function, expression, line), error);
        }
        errno = error;
        return M_NULLPTR;
    }
    else if (width == RSIZE_T_C(0))
    {
        error = ERANGE;
        if (addelem == LWORK_MODE_FIND)
        {
            invoke_Constraint_Handler("safe_lfind: width == 0",
                                      set_Env_Info(&envInfo, file, function, expression, line), error);
        }
        else
        {
            invoke_Constraint_Handler("safe_lsearch: width == 0",
                                      set_Env_Info(&envInfo, file, function, expression, line), error);
        }
        errno = error;
        return M_NULLPTR;
    }
    else if (*nelp > RSIZE_MAX / width)
    {
        // NOTE(fix): catch *nelp * width wrap before it is used to compute the
        // table end pointer (ep + width * *nelp). Without this, hostilely large
        // nelp/width wrap the product into a small "end" pointer, making the
        // search walk off the end of the table (OOB read) or lsearch memcpy past
        // the region the caller sized for *nelp elements. C11 Annex K (K.3.9.1.4)
        // specifies ERANGE when *nelp * width exceeds RSIZE_MAX.
        error = ERANGE;
        if (addelem == LWORK_MODE_FIND)
        {
            invoke_Constraint_Handler("safe_lfind: *nelp * width exceeds RSIZE_MAX",
                                      set_Env_Info(&envInfo, file, function, expression, line), error);
        }
        else
        {
            invoke_Constraint_Handler("safe_lsearch: *nelp * width exceeds RSIZE_MAX",
                                      set_Env_Info(&envInfo, file, function, expression, line), error);
        }
        errno = error;
        return M_NULLPTR;
    }
    else
    {
        uint8_t* ep   = M_CONST_CAST(uint8_t*, M_REINTERPRET_CAST(const uint8_t*, base));
        uint8_t* endp = M_NULLPTR;
        for (endp = M_REINTERPRET_CAST(uint8_t*, ep + width * (*nelp)); ep < endp; ep += width)
        {
            if (compar(key, ep) == 0)
            {
                errno = error;
                return (ep);
            }
        }

        /* lfind() shall return when the key was not found. */
        if (addelem == LWORK_MODE_FIND)
        {
            errno = error;
            return (M_NULLPTR);
        }
        /*
         * lsearch() adds the key to the end of the table and increments
         * the number of elements.
         */
        errno_t copyerr = safe_memcpy(endp, width, key, width);
        if (copyerr != 0)
        {
            if (addelem == LWORK_MODE_FIND)
            {
                invoke_Constraint_Handler("safe_lfind: memcpy failed",
                                          set_Env_Info(&envInfo, file, function, expression, line), copyerr);
                errno = copyerr;
                return M_NULLPTR;
            }
            else
            {
                invoke_Constraint_Handler("safe_lsearch: memcpy failed",
                                          set_Env_Info(&envInfo, file, function, expression, line), copyerr);
                errno = copyerr;
                return M_NULLPTR;
            }
        }
        ++*nelp;

        return (endp);
    }
}

// following versions are written by Seagate technology to allow compare
// function to provide context The modification is simply to provide a context
// pointer to the functions to pass to the context function
M_PARAM_RO(1)
M_PARAM_RO(2)
M_PARAM_RW(3)
M_NODISCARD
static void* M_NULLABLE safe_lwork_context(const void* M_NONNULL  key,
                                           const void* M_NONNULL  base,
                                           rsize_t* M_NONNULL     nelp,
                                           rsize_t                width,
                                           ctxcomparefn M_NONNULL compar,
                                           void* M_NULLABLE       context,
                                           eLworkMode             addelem,
                                           const char* M_NULLABLE file,
                                           const char* M_NULLABLE function,
                                           int                    line,
                                           const char* M_NULLABLE expression);

M_PARAM_RO(1)
M_PARAM_RW(2)
M_PARAM_RW(3)
M_NODISCARD
void* M_NULLABLE safe_lsearch_context_impl(const void* M_NONNULL  key,
                                           void* M_NONNULL        base,
                                           rsize_t* M_NONNULL     nelp,
                                           rsize_t                width,
                                           ctxcomparefn M_NONNULL compar,
                                           void* M_NULLABLE       context,
                                           const char* M_NULLABLE file,
                                           const char* M_NULLABLE function,
                                           int                    line,
                                           const char* M_NULLABLE expression)
{
    return (safe_lwork_context(key, base, nelp, width, compar, context, LWORK_MODE_SEARCH, file, function, line,
                               expression));
}

M_PARAM_RO(1)
M_PARAM_RO(2)
M_PARAM_RW(3)
M_NODISCARD
void* M_NULLABLE safe_lfind_context_impl(const void* M_NONNULL  key,
                                         const void* M_NONNULL  base,
                                         rsize_t* M_NONNULL     nelp,
                                         rsize_t                width,
                                         ctxcomparefn M_NONNULL compar,
                                         void* M_NULLABLE       context,
                                         const char* M_NULLABLE file,
                                         const char* M_NULLABLE function,
                                         int                    line,
                                         const char* M_NULLABLE expression)
{
    return (
        safe_lwork_context(key, base, nelp, width, compar, context, LWORK_MODE_FIND, file, function, line, expression));
}

M_PARAM_RO(1)
M_PARAM_RO(2)
M_PARAM_RW(3)
M_NODISCARD
static void* M_NULLABLE safe_lwork_context(const void* M_NONNULL  key,
                                           const void* M_NONNULL  base,
                                           rsize_t* M_NONNULL     nelp,
                                           rsize_t                width,
                                           ctxcomparefn M_NONNULL compar,
                                           void* M_NULLABLE       context,
                                           eLworkMode             addelem,
                                           const char* M_NULLABLE file,
                                           const char* M_NULLABLE function,
                                           int                    line,
                                           const char* M_NULLABLE expression)
{
    errno_t           error = 0;
    constraintEnvInfo envInfo;
    if (nelp == M_NULLPTR)
    {
        error = EINVAL;
        if (addelem == LWORK_MODE_FIND)
        {
            invoke_Constraint_Handler("safe_lfind_context: nelp == NULL",
                                      set_Env_Info(&envInfo, file, function, expression, line), error);
        }
        else
        {
            invoke_Constraint_Handler("safe_lsearch_context: nelp == NULL",
                                      set_Env_Info(&envInfo, file, function, expression, line), error);
        }
        errno = error;
        return M_NULLPTR;
    }
    if (*nelp > RSIZE_T_C(0) && base == M_NULLPTR)
    {
        error = EINVAL;
        if (addelem == LWORK_MODE_FIND)
        {
            invoke_Constraint_Handler("safe_lfind_context: *nelp > 0 && base == NULL",
                                      set_Env_Info(&envInfo, file, function, expression, line), error);
        }
        else
        {
            invoke_Constraint_Handler("safe_lsearch_context: *nelp > 0 && base == NULL",
                                      set_Env_Info(&envInfo, file, function, expression, line), error);
        }
        errno = error;
        return M_NULLPTR;
    }
    else if (*nelp > RSIZE_T_C(0) && compar == M_NULLPTR)
    {
        error = EINVAL;
        if (addelem == LWORK_MODE_FIND)
        {
            invoke_Constraint_Handler("safe_lfind_context: *nelp > 0 && compar == NULL",
                                      set_Env_Info(&envInfo, file, function, expression, line), error);
        }
        else
        {
            invoke_Constraint_Handler("safe_lsearch_context: *nelp > 0 && compar == NULL",
                                      set_Env_Info(&envInfo, file, function, expression, line), error);
        }
        errno = error;
        return M_NULLPTR;
    }
    else if (*nelp > RSIZE_T_C(0) && key == M_NULLPTR)
    {
        error = EINVAL;
        if (addelem == LWORK_MODE_FIND)
        {
            invoke_Constraint_Handler("safe_lfind_context: *nelp > 0 && key == NULL",
                                      set_Env_Info(&envInfo, file, function, expression, line), error);
        }
        else
        {
            invoke_Constraint_Handler("safe_lsearch_context: *nelp > 0 && key == NULL",
                                      set_Env_Info(&envInfo, file, function, expression, line), error);
        }
        errno = error;
        return M_NULLPTR;
    }
    else if (*nelp > RSIZE_MAX)
    {
        error = ERANGE;
        if (addelem == LWORK_MODE_FIND)
        {
            invoke_Constraint_Handler("safe_lfind_context: *nelp > RSIZE_MAX",
                                      set_Env_Info(&envInfo, file, function, expression, line), error);
        }
        else
        {
            invoke_Constraint_Handler("safe_lsearch_context: *nelp > RSIZE_MAX",
                                      set_Env_Info(&envInfo, file, function, expression, line), error);
        }
        errno = error;
        return M_NULLPTR;
    }
    else if (width > RSIZE_MAX)
    {
        error = ERANGE;
        if (addelem == LWORK_MODE_FIND)
        {
            invoke_Constraint_Handler("safe_lfind_context: width > RSIZE_MAX",
                                      set_Env_Info(&envInfo, file, function, expression, line), error);
        }
        else
        {
            invoke_Constraint_Handler("safe_lsearch_context: width > RSIZE_MAX",
                                      set_Env_Info(&envInfo, file, function, expression, line), error);
        }
        errno = error;
        return M_NULLPTR;
    }
    else if (width == RSIZE_T_C(0))
    {
        error = ERANGE;
        if (addelem == LWORK_MODE_FIND)
        {
            invoke_Constraint_Handler("safe_lfind_context: width == 0",
                                      set_Env_Info(&envInfo, file, function, expression, line), error);
        }
        else
        {
            invoke_Constraint_Handler("safe_lsearch_context: width == 0",
                                      set_Env_Info(&envInfo, file, function, expression, line), error);
        }
        errno = error;
        return M_NULLPTR;
    }
    else if (*nelp > RSIZE_MAX / width)
    {
        // NOTE(fix): catch *nelp * width wrap before it is used to compute the
        // table end pointer (ep + width * *nelp). Without this, hostilely large
        // nelp/width wrap the product into a small "end" pointer, making the
        // search walk off the end of the table (OOB read) or lsearch memcpy past
        // the region the caller sized for *nelp elements. C11 Annex K (K.3.9.1.4)
        // specifies ERANGE when *nelp * width exceeds RSIZE_MAX.
        error = ERANGE;
        if (addelem == LWORK_MODE_FIND)
        {
            invoke_Constraint_Handler("safe_lfind_context: *nelp * width exceeds RSIZE_MAX",
                                      set_Env_Info(&envInfo, file, function, expression, line), error);
        }
        else
        {
            invoke_Constraint_Handler("safe_lsearch_context: *nelp * width exceeds RSIZE_MAX",
                                      set_Env_Info(&envInfo, file, function, expression, line), error);
        }
        errno = error;
        return M_NULLPTR;
    }
    else
    {
        uint8_t* ep   = M_CONST_CAST(uint8_t*, M_REINTERPRET_CAST(const uint8_t*, base));
        uint8_t* endp = M_NULLPTR;
        for (endp = M_REINTERPRET_CAST(uint8_t*, ep + width * (*nelp)); ep < endp; ep += width)
        {
            if (compar(key, ep, context) == 0)
            {
                errno = error;
                return (ep);
            }
        }

        /* lfind() shall return when the key was not found. */
        if (addelem == LWORK_MODE_FIND)
        {
            errno = error;
            return (M_NULLPTR);
        }
        /*
         * lsearch() adds the key to the end of the table and increments
         * the number of elements.
         */
        errno_t copyerr = safe_memcpy(endp, width, key, width);
        if (copyerr != 0)
        {
            if (addelem == LWORK_MODE_FIND)
            {
                invoke_Constraint_Handler("safe_lfind_context: memcpy failed",
                                          set_Env_Info(&envInfo, file, function, expression, line), copyerr);
            }
            else
            {
                invoke_Constraint_Handler("safe_lsearch_context: memcpy failed",
                                          set_Env_Info(&envInfo, file, function, expression, line), copyerr);
            }
            errno = copyerr;
            return M_NULLPTR;
        }
        ++*nelp;

        return (endp);
    }
}
