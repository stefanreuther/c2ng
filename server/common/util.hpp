/**
  *  \file server/common/util.hpp
  *  \brief Common Server Utilities
  */
#ifndef C2NG_SERVER_COMMON_UTIL_HPP
#define C2NG_SERVER_COMMON_UTIL_HPP

#include "afl/string/string.hpp"

namespace server { namespace common {

    /** Simplify a user name.
        @param s     Name as entered by user
        @return Simplified name: lowercased, runs of invalid characters replaced by '_' */
    String_t simplifyUserName(const String_t s);

    /** Split extension off a file name.
        @param fullName [in] Full file name (without directory etc.)
        @param ext      [in] Expected extension
        @param baseName [out] Basename
        @retval true Extension matched, baseName has been set
        @retval false Extension did not match */
    bool splitExtension(const String_t& fullName, const char* ext, String_t& baseName);

} }

#endif
