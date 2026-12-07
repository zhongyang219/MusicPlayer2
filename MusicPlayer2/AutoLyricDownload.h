#pragma once

#include "LyricDownloadCommon.h"
#include <functional>

struct SongInfo;

namespace AutoLyricDownload
{
    using Item = CLyricDownloadCommon::ItemInfo;
    using Source = CLyricDownloadCommon::Source;

    const wchar_t* SourceName(Source source);
    std::wstring OnlineUrl(const Item& item);
    std::wstring OutputPath(const SongInfo& song, bool save_to_song_folder);
    bool SaveNewFile(const std::wstring& path, const std::wstring& lyrics,
                     CodeType code_type = CodeType::UTF8, bool* char_cannot_convert = nullptr);
    int BestMatch(const SongInfo& song, const std::vector<Item>& items);
    bool Search(const SongInfo& song, std::vector<Item>& items, int result_count,
                const std::function<bool()>& canceled);
    DownloadResult Download(const Item& item, bool translate, bool translation_on_same_line,
                            std::wstring& lyrics);
    DownloadResult Find(const SongInfo& song, bool translate, bool translation_on_same_line,
                        std::wstring& lyrics, const std::function<bool()>& canceled);
}
