#ifndef CVX_FLAGS_H
#define CVX_FLAGS_H

#include "core.h"

/**
 * @brief Status codes for error handling.
 *
 * See also `cvx_flags_description` and `cvx_flags_str`.
 *
 * ## One flag per outcome
 *
 * | Element chosen by | Flag when it doesn't exist | Examples                    |
 * |-------------------|----------------------------|-----------------------------|
 * | a key or value    | CVX_FLAG_NOT_FOUND         | _get, _find, _remove        |
 * | an index          | CVX_FLAG_RANGE             | _get(i), _pop(i), _replace  |
 * | nothing (any)     | CVX_FLAG_EMPTY             | _front, _back, _peek        |
 */
enum CVX_NODISCARD cvx_flags
{ // clang-format off
    CVX_FLAG_OK        =  0, //!< No errors
    CVX_FLAG_WRONG_TAG =  1, //!< Tags are checked so you don't pass the wrong struct to a function
    CVX_FLAG_ALLOC     =  2, //!< Allocation failed
    CVX_FLAG_EMPTY     =  3, //!< Operation can not proceed because the container is empty
    CVX_FLAG_FULL      =  4, //!< When a container that doesn't resize is full
    CVX_FLAG_RANGE     =  5, //!< Index out of range
    CVX_FLAG_NOT_FOUND =  6, //!< Key or value not found
    CVX_FLAG_INVALID   =  7, //!< Invalid argument or operation
    CVX_FLAG_DUPLICATE =  8, //!< Duplicate key or value
    CVX_FLAG_ERROR     =  9, //!< Generic error, or unknown error
    CVX_FLAG_VTAB      = 10, //!< Required vtab function was not provided
}; // clang-format on

/** Short name of a cvx_flags value, e.g. "RANGE". */
static inline const char *cvx_flags_str(enum cvx_flags flag)
{
    // clang-format off
    static const char *const names[] = {
        "OK",          // 0
        "WRONG_TAG",   // 1
        "ALLOC",       // 2
        "EMPTY",       // 3
        "FULL",        // 4
        "RANGE",       // 5
        "NOT_FOUND",   // 6
        "INVALID",     // 7
        "DUPLICATE",   // 8
        "ERROR",       // 9
        "VTAB",        // 10
    };
    // clang-format on
    if ((unsigned)flag >= sizeof(names) / sizeof(names[0]))
        return "UNKNOWN";
    return names[flag];
}

/** Human-readable description of a cvx_flags value. */
static inline const char *cvx_flags_description(enum cvx_flags flag)
{
    // clang-format off
    static const char *const descriptions[] = {
        "No error",                                      // 0
        "Tag did not match",                             // 1
        "Allocation failed",                             // 2
        "The container is empty when it should not be",  // 3
        "Container is full",                             // 4
        "Index out of range",                            // 5
        "Key or value not found",                        // 6
        "Invalid argument or operation",                 // 7
        "Duplicate key or value",                        // 8
        "Generic or unknown error",                      // 9
        "Required VTAB function missing",                // 10
    };
    // clang-format on
    if ((unsigned)flag >= sizeof(descriptions) / sizeof(descriptions[0]))
        return "UNKNOWN";
    return descriptions[flag];
}

#endif /* CVX_FLAGS_H */
