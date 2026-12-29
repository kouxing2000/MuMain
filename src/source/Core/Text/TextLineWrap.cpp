#include "TextLineWrap.h"

#include <algorithm>
#include <string>
#include <string_view>
#include <cwchar>
#include <cstring>
#include "Core/Platform/SecureCrt.h"  // wcsncpy_s / _TRUNCATE on non-Windows (#462)

bool IsFullWidthCharacter(wchar_t c)
{
    return (c >= 0x1100 && c <= 0x115F)   // Hangul Jamo
        || (c >= 0x2E80 && c <= 0x9FFF)   // CJK radicals / ideographs / kana
        || (c >= 0xA000 && c <= 0xA4CF)   // Yi
        || (c >= 0xAC00 && c <= 0xD7A3)   // Hangul syllables
        || (c >= 0xF900 && c <= 0xFAFF)   // CJK compatibility ideographs
        || (c >= 0xFE30 && c <= 0xFE4F)   // CJK compatibility forms
        || (c >= 0xFF00 && c <= 0xFF60)   // full-width Latin / punctuation
        || (c >= 0xFFE0 && c <= 0xFFE6);  // full-width signs
}

bool CanBreakBetween(wchar_t before, wchar_t after)
{
    if (before == L' ' || after == L' ' || (!IsFullWidthCharacter(before) && !IsFullWidthCharacter(after)))
    {
        return false;
    }

    // , . : ; ! ? and closing brackets and quotes, half-width and full-width: never at the start of a line.
    constexpr std::wstring_view notAtStart =
        L",.:;!?%)]}\u3001\u3002\u3009\u300B\u300D\u300F\u3011\uFF01\uFF09\uFF0C\uFF1A\uFF1B\uFF1F\u2019\u201D\u2026";
    // Opening brackets and quotes: never at the end of a line.
    constexpr std::wstring_view notAtEnd = L"([{\u3008\u300A\u300C\u300E\u3010\uFF08\u2018\u201C";
    return notAtStart.find(after) == std::wstring_view::npos && notAtEnd.find(before) == std::wstring_view::npos;
}

int SeparateTextIntoLines(const wchar_t* lpszText, wchar_t* lpszSeparated, int iMaxLine, int iLineSize)
{
    if (!lpszText || !lpszSeparated || iMaxLine <= 0 || iLineSize <= 0) return 0;

    int iLine = 0;
    const int iVisualLimit = iLineSize - 1;
    const wchar_t* lpSeek = lpszText;
    const wchar_t* lpLastSpaceInSource = nullptr;
    wchar_t* lpDstInCurrentRow = nullptr;

    int iCurrentWidth = 0;
    wchar_t* lpWrite = lpszSeparated;

    while (*lpSeek && iLine < iMaxLine) {
        int iCharWidth = IsFullWidthCharacter(*lpSeek) ? 2 : 1;

        if (*lpSeek == L' ') {
            lpLastSpaceInSource = lpSeek;
            lpDstInCurrentRow = lpWrite;
        }

        if (iCurrentWidth + iCharWidth > iVisualLimit) {
            // Wrap at the preceding space whenever one was seen on this line.
            // Works for the overflow being half-width or full-width — important
            // for mixed strings like "Hello 你好" where the CJK char triggers
            // the overflow but breaking at the space gives cleaner output.
            if (lpLastSpaceInSource && *lpSeek != L' ') {
                *lpDstInCurrentRow = L'\0';
                lpSeek = lpLastSpaceInSource + 1;
            }
            else {
                // Forward-progress guard: at the start of a line with no space
                // to wrap at, a character whose width exceeds the visual limit
                // would otherwise loop forever (iLine increments, lpSeek does
                // not). Place the character on its own row anyway — when there
                // is room for any payload — and advance past it so the loop
                // makes progress.
                if (iCurrentWidth == 0) {
                    if (iLineSize > 1) {
                        *lpWrite++ = *lpSeek;
                    }
                    ++lpSeek;
                }
                *lpWrite = L'\0';
            }

            iLine++;
            if (iLine >= iMaxLine) break;

            lpWrite = lpszSeparated + (iLine * iLineSize);
            iCurrentWidth = 0;
            lpLastSpaceInSource = nullptr;
            lpDstInCurrentRow = nullptr;

            while (*lpSeek == L' ') lpSeek++;
            continue;
        }

        *lpWrite++ = *lpSeek++;
        iCurrentWidth += iCharWidth;
    }

    if (iLine < iMaxLine) {
        *lpWrite = L'\0';
        return iLine + 1;
    }

    return iMaxLine;
}

size_t FindLineBreak(const std::wstring& prefix, const std::wstring& text, int maxWidth,
                     const MeasureTextWidth& measureWidth)
{
    const auto fits = [&](size_t length) {
        const std::wstring line = prefix + text.substr(0, length);
        return measureWidth(line.c_str(), line.length()) <= maxWidth;
    };

    size_t length = text.length();
    while (length > 0 && !fits(length))
    {
        length--;
    }
    if (length == text.length())
    {
        return length;
    }

    for (size_t breakAt = length; breakAt > 0; breakAt--)
    {
        if (text[breakAt] == L' ' || text[breakAt - 1] == L' ' || CanBreakBetween(text[breakAt - 1], text[breakAt]))
        {
            return breakAt;
        }
    }
    return length;
}

namespace
{
// Drops the spaces a line ends with, so that they don't count against the
// width of a line which was broken at one of them.
void TrimTrailingSpaces(std::wstring& line)
{
    while (!line.empty() && line.back() == L' ')
    {
        line.pop_back();
    }
}
} // namespace

std::vector<std::wstring> WrapTextToWidth(const std::wstring& text, int maxWidth, const MeasureTextWidth& measureWidth)
{
    std::vector<std::wstring> lines;
    if (text.empty() || maxWidth <= 0 || !measureWidth)
    {
        return lines;
    }
    if (text.find_first_not_of(L' ') == std::wstring::npos)
    {
        lines.push_back(text);
        return lines;
    }

    std::wstring line;
    // Where the current line may be broken, which is behind the last space it
    // has seen. npos while it has none.
    size_t breakAt = std::wstring::npos;

    const auto fits = [&](size_t length) { return measureWidth(line.c_str(), length) <= maxWidth; };
    // The last place behind breakAt where the line fits when it is broken
    // beside a CJK character, or 0. Those have no spaces between their words.
    const auto lastFittingBreakInWord = [&]() -> size_t
    {
        std::vector<size_t> places;
        for (size_t i = breakAt == std::wstring::npos ? 1 : breakAt + 1; i < line.size(); ++i)
        {
            if (CanBreakBetween(line[i - 1], line[i]))
            {
                places.push_back(i);
            }
        }
        const auto tooWide = std::ranges::partition_point(places, fits);
        return tooWide == places.begin() ? 0 : *(tooWide - 1);
    };
    // Called when a word ends: the line is measured once per word, not after
    // every letter (a tooltip is built every frame, and each measured piece
    // is a new text for the renderer's text cache).
    const auto wrapAfterWord = [&]()
    {
        // Spaces never make a line too wide: it is measured up to its last
        // word, and the spaces it ends with are dropped when it is broken.
        if (line.empty() || line.back() == L' ')
        {
            return;
        }
        while (line.size() > 1 && !fits(line.size()))
        {
            size_t length = lastFittingBreakInWord();
            if (length == 0 && breakAt != std::wstring::npos)
            {
                length = breakAt;
            }
            // A single word which is wider than a whole line. It has to be broken
            // somewhere, otherwise it would never fit: where it stops fitting.
            if (length == 0)
            {
                length = 1;
                while (length + 1 < line.size() && fits(length + 1))
                {
                    ++length;
                }
            }

            std::wstring rest = line.substr(length);
            line.erase(length);
            TrimTrailingSpaces(line);
            // Only spaces before the word (an indented line): no line of
            // their own, or an empty line would appear above the word.
            if (!line.empty())
            {
                lines.push_back(line);
            }
            line = std::move(rest);
            breakAt = std::wstring::npos;
        }
    };

    for (const wchar_t character : text)
    {
        if (character == L'\n')
        {
            wrapAfterWord();
            TrimTrailingSpaces(line);
            lines.push_back(line);
            line.clear();
            breakAt = std::wstring::npos;
            continue;
        }
        if (character == L' ')
        {
            wrapAfterWord();
            line += character;
            breakAt = line.size();
            continue;
        }
        line += character;
    }

    wrapAfterWord();
    TrimTrailingSpaces(line);
    if (!line.empty())
    {
        lines.push_back(line);
    }

    return lines;
}

void CutText(const wchar_t* Text, wchar_t* Text1, wchar_t* Text2, size_t maxLength)
{
    auto sourceText = std::wstring(Text);
    auto halfLength = sourceText.length() / 2;
    size_t splitOffset = sourceText.find_last_of(L' ', halfLength);

    if (splitOffset == std::wstring::npos)
    {
        splitOffset = sourceText.find_first_of(L' ', halfLength);
    }

    if (splitOffset != std::wstring::npos)
    {
        wcsncpy_s(Text1, maxLength, sourceText.substr(0, splitOffset).c_str(), _TRUNCATE);
        wcsncpy_s(Text2, maxLength, sourceText.substr(splitOffset + 1).c_str(), _TRUNCATE);
    }
    else
    {
        // No spaces found, assign everything to Text1
        wcsncpy_s(Text1, maxLength, sourceText.c_str(), _TRUNCATE);
        Text2[0] = L'\0';  // Empty Text2
    }
}
