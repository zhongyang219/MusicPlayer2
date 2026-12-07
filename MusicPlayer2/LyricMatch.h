#pragma once

#include <cstdlib>
#include <cwctype>
#include <string>

namespace LyricMatch
{
    constexpr int DurationToleranceMs = 3000;

    inline std::wstring NormalizeName(const std::wstring& name)
    {
        std::wstring result;
        bool space = false;
        for (wchar_t character : name)
        {
            if (character >= L'\uff01' && character <= L'\uff5e')
                character -= 0xfee0;
            if (character == L'\u3000' || character == L'\u00a0' || std::iswspace(character))
            {
                space = !result.empty();
                continue;
            }
            if (space)
                result += L' ';
            if (character == L'\u2019')
                character = L'\'';
            result += static_cast<wchar_t>(std::towlower(character));
            space = false;
        }
        return result;
    }

    inline bool DurationMatches(int local_ms, int online_ms)
    {
        return local_ms > 0 && online_ms > 0 && std::abs(local_ms - online_ms) <= DurationToleranceMs;
    }
}
