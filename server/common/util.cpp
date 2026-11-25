/**
  *  \file server/common/util.cpp
  *  \brief Common Server Utilities
  */

#include <cstring>
#include "server/common/util.hpp"
#include "afl/string/char.hpp"

String_t
server::common::simplifyUserName(const String_t s)
{
    String_t result;
    bool needsp = false;
    for (String_t::size_type i = 0; i < s.size(); ++i) {
        char ch = s[i];
        if (afl::string::charIsAlphanumeric(ch)) {
            if (needsp) {
                result += '_';
            }
            result += afl::string::charToLower(ch);
            needsp = false;
        } else {
            needsp = (result.size() != 0);
        }
    }
    return result;
}

bool
server::common::splitExtension(const String_t& fullName, const char* ext, String_t& baseName)
{
    size_t n = std::strlen(ext);
    if (fullName.size() > n) {
        size_t splitPoint = fullName.size() - n;
        if (fullName.compare(splitPoint, n, ext, n) == 0) {
            baseName.assign(fullName, 0, splitPoint);
            return true;
        }
    }
    return false;
}
